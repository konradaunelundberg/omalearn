// Smoke tests of the omalearn command: each command run as a process on the fixture course.
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"

#include <nlohmann/json.hpp>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

namespace fs = std::filesystem;
using nlohmann::json;

namespace {

const fs::path WORK = WORK_DIR;

std::string read(const fs::path &path)
{
    std::ifstream in(path, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

struct Run
{
    int status;
    std::string out, err;
};

/** Runs `omalearn ARGS`, with `input` on stdin. */
Run run(const std::string &args, const std::string &input = "")
{
    fs::create_directories(WORK);
    std::ofstream(WORK / "stdin") << input;
    const std::string command = "\"" OMALEARN_BIN "\" " + args + " <\"" + (WORK / "stdin").string() + "\" >\"" +
                                (WORK / "stdout").string() + "\" 2>\"" + (WORK / "stderr").string() + "\"";
    const int status = std::system(command.c_str());
    return {status, read(WORK / "stdout"), read(WORK / "stderr")};
}

std::string q(const fs::path &p) { return "\"" + p.string() + "\""; }

const std::string COURSE = q(FIXTURE_DIR);

} // namespace

TEST_CASE("cli: course check")
{
    const Run ok = run("course check " + COURSE);
    CHECK(ok.status == 0);
    CHECK(ok.out.find("ok") == 0);

    const fs::path bad = WORK / "bad";
    fs::create_directories(bad / "topics");
    std::ofstream(bad / "course.yaml") << "id: Bad Id\n";
    const Run fail = run("course check " + q(bad));
    CHECK(fail.status != 0);
    CHECK(fail.err.find("error: course.yaml: id:") != std::string::npos);
    CHECK(run("course check " + q(WORK / "nowhere")).status != 0);
}

TEST_CASE("cli: course build is deterministic")
{
    const Run a = run("course build " + COURSE + " " + q(WORK / "a.json"));
    REQUIRE(a.status == 0);
    const Run b = run("course build " + COURSE);
    REQUIRE(b.status == 0);
    CHECK(read(WORK / "a.json") == b.out);
    const json pack = json::parse(b.out);
    CHECK(pack["id"] == "test.colours");
    CHECK(pack["contentVersion"].get<std::string>().size() == 64);
}

TEST_CASE("cli: course graph and preview")
{
    const Run g = run("course graph " + COURSE);
    CHECK(g.status == 0);
    CHECK(g.out.find("flowchart TD") == 0);
    CHECK(g.out.find("primaries -.-> secondaries") != std::string::npos);

    const Run p = run("course preview " + COURSE + " primaries");
    CHECK(p.status == 0);
    CHECK(p.out.find("# Primary colours") == 0);
    CHECK(p.out.find("solution: Red is one of the three.") != std::string::npos);
    CHECK(run("course preview " + COURSE + " nothing").status != 0);
}

TEST_CASE("cli: study and status")
{
    const fs::path data = WORK / "data";
    fs::remove_all(data);
    const std::string opts = " --data " + q(data);
    CHECK(run("status" + opts).status != 0); // no course yet

    const Run fresh = run("status" + opts + " --course " + COURSE);
    CHECK(fresh.status == 0);
    CHECK(fresh.out.find("Not started") != std::string::npos);

    // PLACE.5: the placement test first ("?" for "I don't know"), then the first lesson: read the
    // intro and the example, quit at the question.
    const Run study = run("study" + opts, "1\n?\n\n1\n\n\nq\n");
    CHECK(study.status == 0);
    CHECK(study.out.find("lesson: Primary colours (4 XP)") != std::string::npos); // XP.4, XP.5: the menu's nominal XP
    CHECK(study.out.find("== Primary colours ==") != std::string::npos);
    // spec/record-format.md: DATA/courses/<id>.json and DATA/study/<id>/, as on the desktop.
    CHECK(fs::exists(data / "courses" / "test.colours.json"));
    const fs::path folder = data / "study" / "test.colours";
    const std::string record = read(folder / "record.jsonl");
    CHECK(record.find("{\"record\":\"omalearn\",\"version\":2}\n") == 0);
    CHECK(record.find("\"type\":\"enrolled\"") != std::string::npos);
    CHECK(fs::exists(folder / "active.json"));

    // LES.22: the open lesson comes back on the next run, at the same question. Which question
    // that is depends on the enrollment seed, so it is read from the record's last "asked" event
    // and its prompt looked up in the course.
    json asked;
    {
        std::istringstream lines(record);
        for (std::string line; std::getline(lines, line);) {
            const json e = json::parse(line);
            if (e.value("type", "") == "asked")
                asked = e;
        }
    }
    REQUIRE(asked.is_object());
    const std::string tag = "[" + asked["item"].get<std::string>() + ", ";
    const Run preview = run("course preview " + COURSE + " " + asked["topic"].get<std::string>());
    REQUIRE(preview.status == 0);
    const auto at = preview.out.find(tag);
    REQUIRE(at != std::string::npos);
    const auto from = preview.out.find("] ", at) + 2;
    const std::string prompt = preview.out.substr(from, preview.out.find('\n', from) - from);
    REQUIRE_FALSE(prompt.empty());
    CHECK(study.out.find("\n" + prompt + "\n") != std::string::npos);

    const Run again = run("study" + opts, "q\n");
    CHECK(again.status == 0);
    CHECK(again.out.find("\n" + prompt + "\n") != std::string::npos);

    const Run status = run("status --json" + opts);
    REQUIRE(status.status == 0);
    const json s = json::parse(status.out);
    CHECK(s["enrolled"] == true);
    CHECK(s["topics"].size() == 3);
    CHECK(s["xp"]["goal"] == 40); // XP.24
    CHECK(s["progress"] == 0);    // XP.27
    CHECK(s["pace"].is_number()); // XP.25
    CHECK(s.contains("completion")); // XP.26
    const Run human = run("status" + opts);
    CHECK(human.out.find(" of 40 today.") != std::string::npos);
    CHECK(human.out.find("0% of the course") != std::string::npos);
    CHECK(human.out.find("League, tier 1:  1. you") != std::string::npos); // XP.30, XP.31

    // XP.24: the goal is set from 1 up, and 0 refused; XP.29: leagues left, the tier kept.
    CHECK(run("goal 0" + opts).status != 0);
    CHECK(run("goal 25" + opts).status == 0);
    CHECK(json::parse(run("status --json" + opts).out)["xp"]["goal"] == 25);
    CHECK(run("leagues out" + opts).status == 0);
    CHECK(run("status" + opts).out.find("Not in a league (tier 1 kept).") != std::string::npos);
    CHECK(run("leagues in" + opts).status == 0);

    // LES.7 (Q38): version-1 confidences and predictions load and are never reported; there is
    // no calibration command.
    {
        std::ofstream add(folder / "record.jsonl", std::ios::app);
        add << R"({"type":"answered","at":20000,"task":"review","topic":"primaries","item":"x","correct":true,"predicted":0.9,"confidence":"sure"})" "\n";
    }
    const json after = json::parse(run("status --json" + opts).out);
    CHECK(!after.contains("calibration"));
    CHECK(!after.contains("prediction"));
    CHECK(run("status" + opts).out.find("When sure") == std::string::npos);
    CHECK(run("calibration" + opts).status != 0);

    // A data folder in the old layout (one course, its record at the top) is moved on first use.
    const fs::path old = WORK / "old";
    fs::remove_all(old);
    fs::create_directories(old);
    fs::copy_file(folder / "record.jsonl", old / "record.jsonl");
    fs::copy_file(folder / "active.json", old / "active.json");
    fs::copy_file(data / "courses" / "test.colours.json", old / "course.json");
    const Run moved = run("status --json --data " + q(old));
    REQUIRE(moved.status == 0);
    CHECK(json::parse(moved.out)["enrolled"] == true);
    CHECK(!fs::exists(old / "record.jsonl"));
    CHECK(!fs::exists(old / "course.json"));
    CHECK(read(old / "study" / "test.colours" / "record.jsonl") == read(folder / "record.jsonl"));
    CHECK(fs::exists(old / "study" / "test.colours" / "active.json"));
    CHECK(fs::exists(old / "courses" / "test.colours.json"));
}

TEST_CASE("cli: reference mode, look-back and flags in study (LES.9, LES.27, LES.28)")
{
    const fs::path data = WORK / "aside";
    fs::remove_all(data);
    const std::string opts = " --data " + q(data) + " --course " + COURSE;
    // The placement test, then on the menu a topic not learned yet; in the lesson's introduction
    // a look back and a flag on the introduction; then quit at the example.
    const Run study = run("study" + opts, "1\n?\n\nref primaries\n1\nback\n\nflag 1 Too short.\n\nq\n");
    CHECK(study.status == 0);
    CHECK(study.out.find("! only a topic already learned can be read here") != std::string::npos);
    CHECK(study.out.find("== Looking back ==") != std::string::npos);
    CHECK(study.out.find("flag <n> <words>") != std::string::npos);
    const std::string record = read(data / "study" / "test.colours" / "record.jsonl");
    CHECK(record.find(R"("item":"primaries:intro")") != std::string::npos);
    CHECK(record.find(R"("text":"Too short.")") != std::string::npos);
    CHECK(record.find(R"("type":"flag")") != std::string::npos);
}

TEST_CASE("cli: usage errors")
{
    const Run r = run("frobnicate");
    CHECK(r.status != 0);
    CHECK(r.err.find("usage:") == 0);
    CHECK(run("--help").status == 0);
}

TEST_CASE("cli: the courses of a package, enrol and holistic (GRAPH.37, GRAPH.38, GRAPH.40)")
{
    const fs::path data = WORK / "sequence";
    fs::remove_all(data);
    const std::string opts = " --data " + q(data);
    const std::string package = q(fs::path(FIXTURE_DIR).parent_path() / "sequence");
    // GRAPH.38: a promotion-only course is refused; another course enrols the learner in it.
    const Run refused = run("enrol test.sequence.three" + opts + " --course " + package);
    CHECK(refused.status != 0);
    CHECK(refused.err.find("finishing the one before") != std::string::npos);
    CHECK(run("enrol nowhere" + opts).status != 0);
    const Run enrol = run("enrol test.sequence.two" + opts);
    CHECK(enrol.status == 0);
    CHECK(enrol.out == "In Typing twos and threes (test course).\n");
    const Run holistic = run("holistic on" + opts);
    CHECK(holistic.status == 0);
    CHECK(holistic.out.find("holistic mode on") != std::string::npos);
    const Run status = run("status" + opts);
    CHECK(status.out.find("  * test.sequence.two\tTyping twos and threes (test course) (holistic)\n") != std::string::npos);
    CHECK(status.out.find("    test.sequence.three\tTyping fours (test course) (reached by finishing the one before)\n") !=
          std::string::npos);
    const std::string record = read(data / "study" / "test.sequence" / "record.jsonl");
    CHECK(record.find(R"("type":"course")") != std::string::npos);
    CHECK(record.find(R"("type":"holistic")") != std::string::npos);
}

TEST_CASE("cli: topics wanted sooner, at most 5 per course (SEL.27)")
{
    const fs::path data = WORK / "sooner";
    fs::remove_all(data);
    const std::string opts = " --data " + q(data);
    const std::string package = q(fs::path(FIXTURE_DIR).parent_path() / "sequence");
    CHECK(run("sooner threes on" + opts + " --course " + package).status != 0); // not enrolled yet
    CHECK(run("enrol test.sequence.two" + opts).status == 0);
    const Run on = run("sooner threes on" + opts);
    CHECK(on.status == 0);
    CHECK(on.out == "Wanted sooner (1 of 5): threes\n");
    CHECK(run("status" + opts).out.find("not-started\tTyping threes (wanted sooner)\n") != std::string::npos);
    // A topic of another course is refused; an unknown one too.
    const Run other = run("sooner zeros on" + opts);
    CHECK(other.status != 0);
    CHECK(other.err.find("not one of the course's own") != std::string::npos);
    CHECK(run("sooner nowhere on" + opts).status != 0);
    CHECK(run("sooner threes off" + opts).out == "Wanted sooner (0 of 5):\n");
    const std::string record = read(data / "study" / "test.sequence" / "record.jsonl");
    CHECK(record.find(R"("type":"gravity")") != std::string::npos);
}

TEST_CASE("cli: the learner asks for a refresher (PLACE.36, PLACE.37, PLACE.5)")
{
    const fs::path data = WORK / "refresher";
    fs::remove_all(data);
    const std::string opts = " --data " + q(data);
    CHECK(run("refresher" + opts + " --course " + COURSE).status != 0); // not enrolled yet
    REQUIRE(run("study" + opts + " --course " + COURSE, "1\n?\nq\n").status == 0);
    const Run asked = run("refresher" + opts);
    CHECK(asked.status == 0);
    CHECK(asked.out == "A refresher test is on the menu: omalearn study\n");
    const Run again = run("refresher" + opts); // PLACE.5: one diagnostic at a time
    CHECK(again.status != 0);
    CHECK(again.err.find("placement test on the menu") != std::string::npos);
    const Run study = run("study" + opts, "1\n?\nq\n");
    CHECK(study.status == 0);
    CHECK(study.out.find("Refresher question 1") != std::string::npos);
    CHECK(study.out.find("Refreshed: ") != std::string::npos);
    const std::string record = read(data / "study" / "test.colours" / "record.jsonl");
    CHECK(record.find(R"("kind":"refresher")") != std::string::npos);
}

TEST_CASE("cli: the learner asks for a clean slate, and confirms it (PLACE.38, PLACE.5)")
{
    const fs::path data = WORK / "cleanslate";
    fs::remove_all(data);
    const std::string opts = " --data " + q(data);
    REQUIRE(run("study" + opts + " --course " + COURSE, "1\n?\nq\n").status == 0);
    const fs::path recordFile = data / "study" / "test.colours" / "record.jsonl";
    const std::string before = read(recordFile);
    // Not confirmed: nothing is recorded.
    const Run declined = run("cleanslate" + opts, "no\n");
    CHECK(declined.status == 0);
    CHECK(declined.out.find("Type yes") != std::string::npos);
    CHECK(declined.out.find("Nothing changed.") != std::string::npos);
    CHECK(read(recordFile) == before);
    const Run wiped = run("cleanslate" + opts, "yes\n");
    CHECK(wiped.status == 0);
    CHECK(wiped.out.find("A placement test is on the menu") != std::string::npos);
    CHECK(read(recordFile).find(R"("type":"clean-slate")") != std::string::npos);
    // PLACE.5: a first diagnostic follows.
    const Run study = run("study" + opts, "1\n?\nq\n");
    CHECK(study.status == 0);
    CHECK(study.out.find("Placement question 1") != std::string::npos);
}

TEST_CASE("cli: test-prep mode for a course the learner could choose (SEL.29, GRAPH.38)")
{
    const fs::path data = WORK / "testprep";
    fs::remove_all(data);
    const std::string opts = " --data " + q(data);
    const std::string package = q(fs::path(FIXTURE_DIR).parent_path() / "sequence");
    CHECK(run("testprep on" + opts + " --course " + package).status != 0); // not enrolled yet
    CHECK(run("enrol test.sequence.two" + opts).status == 0);
    const Run on = run("testprep on" + opts); // the course being studied
    CHECK(on.status == 0);
    CHECK(on.out == "Test-prep mode on in Typing twos and threes (test course).\nIn Typing twos and threes (test course).\n");
    // Another course the learner could choose; a promotion-only one they are not in is refused.
    CHECK(run("testprep on test.sequence" + opts).status == 0);
    const Run refused = run("testprep on test.sequence.three" + opts);
    CHECK(refused.status != 0);
    CHECK(refused.err.find("finishing the one before") != std::string::npos);
    const Run status = run("status" + opts);
    CHECK(status.out.find("  * test.sequence.two\tTyping twos and threes (test course) (test prep)\n") != std::string::npos);
    CHECK(status.out.find("    test.sequence\tTyping small numbers (test course) (test prep)\n") != std::string::npos);
    CHECK(run("testprep off" + opts).out.find("Test-prep mode off") != std::string::npos);
    const std::string record = read(data / "study" / "test.sequence" / "record.jsonl");
    CHECK(record.find(R"("type":"test-prep")") != std::string::npos);
}

TEST_CASE("cli: course exam settings (QUIZ.39, QUIZ.43, SEL.31)")
{
    const fs::path data = WORK / "exams";
    fs::remove_all(data);
    const std::string opts = " --data " + q(data);
    const std::string package = q(fs::path(FIXTURE_DIR).parent_path() / "sequence");
    CHECK(run("final on" + opts + " --course " + package).status != 0); // not enrolled yet
    CHECK(run("enrol test.sequence.two" + opts).status == 0);
    // QUIZ.39: the final is off and there are no midterms until the learner sets them.
    const Run final = run("final on" + opts);
    CHECK(final.status == 0);
    CHECK(final.out.find("Course exams in Typing twos and threes (test course): final exam on; midterms none.\n") == 0);
    const Run two = run("midterms 2" + opts);
    CHECK(two.status == 0);
    CHECK(two.out.find("final exam on; midterms 33% 67%.\n") != std::string::npos);
    CHECK(run("midterms 0.5,0.8" + opts).out.find("midterms 50% 80%.\n") != std::string::npos);
    CHECK(run("midterms 1.5" + opts).status != 0); // QUIZ.39: a marker is a share strictly inside the course
    CHECK(run("midterms half" + opts).status != 0);
    // QUIZ.43: a window of dates, both included; none again.
    const Run window = run("examwindow 2026-03-01 2026-03-07" + opts);
    CHECK(window.status == 0);
    CHECK(window.out.find("; exams can be started 2026-03-01 to 2026-03-07.\n") != std::string::npos);
    CHECK(run("examwindow 2026-03-07 2026-03-01" + opts).status != 0);
    CHECK(run("examwindow tomorrow 2026-03-01" + opts).status != 0);
    CHECK(run("examwindow none" + opts).out.find("exams can be started") == std::string::npos);
    CHECK(run("status" + opts).out.find("  * test.sequence.two\tTyping twos and threes (test course) (final exam)\n") !=
          std::string::npos);
    CHECK(run("final off" + opts).out.find("final exam off") != std::string::npos);
    const std::string record = read(data / "study" / "test.sequence" / "record.jsonl");
    CHECK(record.find(R"("type":"exams")") != std::string::npos);
}

TEST_CASE("cli: the learner's other courses (REP.7, G-REP.11)")
{
    const fs::path data = WORK / "graphs";
    fs::remove_all(data);
    const std::string opts = " --data " + q(data);
    const std::string contrast = q(fs::path(FIXTURE_DIR).parent_path() / "contrast");
    REQUIRE(run("study" + opts + " --course " + COURSE, "1\n?\nq\n").status == 0);
    // The colours course is another graph of a learner studying the rectangles course.
    const Run status = run("status" + opts + " --course " + contrast);
    CHECK(status.status == 0);
    CHECK(status.out.find("  Colour mixing (test course): 0 review(s) due\n") != std::string::npos);
    const json graphs = json::parse(run("status --json" + opts + " --course " + contrast).out)["graphs"];
    CHECK(graphs == json::array({{{"id", "test.colours"}, {"title", "Colour mixing (test course)"}, {"due", 0}, {"missing", false}}}));

    // G-REP.11: without its pack it is skipped, and nothing fails.
    fs::remove(data / "courses" / "test.colours.json");
    const Run missing = run("status" + opts + " --course " + contrast);
    CHECK(missing.status == 0);
    CHECK(missing.out.find("  test.colours: course missing, its reviews skipped\n") != std::string::npos);
}
