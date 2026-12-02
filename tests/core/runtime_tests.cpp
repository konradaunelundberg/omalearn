// Whole study sessions driven through the runtime's JSON boundary, on the fixture course.
#include "doctest.h"
#include "fixture.h"
#include "session.h"

#include <omalearn/runtime.h>

#include <cmath>
#include <map>
#include <set>
#include <sstream>

using nlohmann::json;
using omalearn::Runtime;
using namespace session;

TEST_CASE("runtime: before enrolling only the placement test is offered (PLACE.5)")
{
    Learner l;
    REQUIRE(l.screen["kind"] == "menu");
    REQUIRE(l.screen["tasks"].size() == 1); // PLACE.5
    CHECK(l.screen["tasks"][0]["kind"] == "placement");
    CHECK(l.rt.status(l.now)["enrolled"] == false);
    CHECK_THROWS(l.begin({{"kind", "lesson"}, {"topic", "primaries"}}));
    CHECK(l.record.empty());

    // PLACE.5: the version-1 way in without the test, `start`, is not on the menu: refused.
    CHECK_THROWS(l.begin({{"kind", "start"}}));
    CHECK(l.record.empty());
    l.begin({{"kind", "placement"}});
    CHECK(l.screen["kind"] == "placement-question");
    REQUIRE(l.record.size() == 4);
    CHECK(l.record[0] == R"({"record":"omalearn","version":2})");
    CHECK(json::parse(l.record[1])["type"] == "enrolled");
    CHECK(json::parse(l.record[2])["type"] == "diagnostic-started");
    CHECK(json::parse(l.record[3])["type"] == "asked"); // LES.26: its first question
    CHECK(l.rt.status(l.now)["placing"] == true);
}

TEST_CASE("runtime: the first diagnostic, paused and finished (PLACE.14, PLACE.33, LES.26, XP.8)")
{
    Learner l;
    l.begin({{"kind", "placement"}});
    REQUIRE(l.screen["kind"] == "placement-question");
    CHECK(l.screen["number"] == 1);
    const json first = l.screen["item"];
    // LES.26, Q37: a diagnostic question on screen is asked, and recorded so.
    REQUIRE(events(l, "asked").size() == 1);
    CHECK(events(l, "asked")[0]["task"] == "diagnostic");
    CHECK(events(l, "asked")[0]["item"] == first["id"]);
    const std::string firstTopic = events(l, "asked")[0]["topic"];

    // PLACE.33: stopping pauses it; the menu offers it again and nothing else.
    l.answer({{"stop", true}});
    REQUIRE(l.screen["kind"] == "menu");
    REQUIRE(l.screen["tasks"].size() == 1);
    CHECK(l.screen["tasks"][0]["kind"] == "placement");
    CHECK(l.rt.status(l.now)["placing"] == true);
    CHECK(events(l, "placement-answered").empty());
    CHECK(l.rt.status(l.now)["xp"]["total"] == 0); // XP.8: nothing until it ends

    // PLACE.33: the question left at the pause is not held open. The next is picked afresh
    // (PLACE.11: the same topic, no answer having changed a balance), and the history steers
    // PLACE.13 to another question of its knowledge point (the fixture's has four).
    l.begin(l.screen["tasks"][0]);
    REQUIRE(l.screen["kind"] == "placement-question");
    CHECK(l.screen["number"] == 1);
    CHECK(l.screen["item"] != first);
    REQUIRE(events(l, "asked").size() == 2);
    CHECK(events(l, "asked")[1]["topic"] == firstTopic);
    CHECK(events(l, "asked")[1]["item"] == l.screen["item"]["id"]);
    CHECK(events(l, "diagnostic-started").size() == 1);

    // PLACE.14: "I don't know" is a wrong answer.
    for (int guard = 0; guard < 50 && l.screen["kind"] == "placement-question"; ++guard)
        l.answer({{"dontKnow", true}});
    REQUIRE(l.screen["kind"] == "placed");
    const std::vector<json> answered = events(l, "placement-answered");
    REQUIRE(!answered.empty());
    for (const json &e : answered) {
        CHECK(e["dontKnow"] == true);
        CHECK(e["response"] == "incorrect");
    }
    CHECK(events(l, "placed").size() == 1);
    CHECK(l.screen["learned"] == 0);
    CHECK(l.screen["topics"] == 3);
    REQUIRE(l.screen["ready"].size() == 1); // GRAPH.13: only the root is ready
    CHECK(l.screen["ready"][0]["topic"] == "primaries");

    const json status = l.rt.status(l.now);
    CHECK(status["placing"] == false);
    // XP.8, Q40: 1 per question answered ("I don't know" included); the one shown at the pause earns nothing.
    CHECK(status["xp"]["total"] == int(answered.size()));
    CHECK(events(l, "asked").size() == answered.size() + 1);
    Runtime again(l.pack);
    CHECK(again.replay(l.record, l.now) == status);
    CHECK_THROWS(l.begin({{"kind", "placement"}}));        // the first diagnostic is done
    l.proceed();
    CHECK(l.screen["kind"] == "menu");
    CHECK(l.task("lesson", "primaries") != nullptr);
}

TEST_CASE("runtime: a diagnostic resumed after a restart picks its question afresh (PLACE.33, LES.26, XP.8)")
{
    Learner l;
    l.begin({{"kind", "placement"}});
    REQUIRE(l.screen["kind"] == "placement-question");
    REQUIRE(l.screen["number"] == 1);
    const json shown = l.screen["item"];
    const json saved = l.rt.active();
    REQUIRE(saved["kind"] == "placement");

    // The app closes with the question on screen. The record holds it as asked; the save would
    // put it back, but a diagnostic question is not held open across a pause (PLACE.33).
    for (const json &restart : {saved, json(nullptr)}) {
        Learner back(json{{"seed", 7}}, l.pack);
        back.now = l.now + 1;
        back.record = l.record;
        back.rt.replay(back.record, back.now);
        back.keep(back.rt.resume(restart, back.now));
        if (restart.is_null()) {
            REQUIRE(back.screen["kind"] == "menu"); // a paused diagnostic waits on the menu
            CHECK(back.screen["tasks"][0]["kind"] == "placement");
            back.begin(back.screen["tasks"][0]);
        }
        REQUIRE(back.screen["kind"] == "placement-question");
        CHECK(back.screen["number"] == 1);
        CHECK(back.screen["item"] != shown); // LES.26: the history, from the record, steers PLACE.13
        CHECK(events(back, "asked").back()["task"] == "diagnostic");
        CHECK(events(back, "asked").back()["item"] == back.screen["item"]["id"]);

        // XP.8, Q40: only answers earn, so the pause added nothing.
        int answered = int(events(back, "placement-answered").size());
        for (int guard = 0; guard < 50 && back.screen["kind"] == "placement-question"; ++guard) {
            back.answer({{"dontKnow", true}});
            ++answered;
        }
        REQUIRE(back.screen["kind"] == "placed");
        CHECK(back.rt.status(back.now)["xp"]["total"] == answered);
        CHECK(int(events(back, "asked").size()) == answered + 1);
    }
}

TEST_CASE("runtime: a diagnostic answered right credits topics (PLACE.21)")
{
    Learner l;
    l.begin({{"kind", "placement"}});
    for (int guard = 0; guard < 50 && l.screen["kind"] == "placement-question"; ++guard)
        l.answer(l.input(true)); // CONT.38: the engine grades every diagnostic question
    REQUIRE(l.screen["kind"] == "placed");
    CHECK(l.screen["learned"].get<int>() > 0);
    for (const json &e : events(l, "placement-answered"))
        CHECK(e["response"] == "correct");
    CHECK(l.rt.status(l.now)["learned"] == l.screen["learned"]);
    // PLACE.39: the placement is the course progress; nothing reports the share of answers right.
    CHECK(l.screen["progress"] == l.rt.status(l.now)["progress"]);
    CHECK(!l.screen.contains("right"));
    CHECK(!l.screen.contains("score"));
}

namespace {

/**
 * A → D and A → Z → Y, listed Y, D, A, Z: the diagnostic asks Y, D, then A while Z is still at 0
 * (PLACE.8, PLACE.10, PLACE.11). Each topic has one knowledge point of three questions.
 */
json conflictCourse()
{
    const std::vector<std::pair<std::string, std::string>> topics{{"A", ""}, {"D", "A"}, {"Z", "A"}, {"Y", "Z"}};
    omalearn::PackageFiles files;
    for (const auto &[id, after] : topics) {
        std::string yaml = "title: Topic " + id + "\nprerequisites: [" + after + "]\nknowledgePoints:\n" +
                           "  - id: k\n    title: Point\n    explanation: Add.\n    items:\n";
        for (int i = 0; i < 3; ++i)
            yaml += "      - {id: q" + std::to_string(i) + ", kind: number, prompt: What is " + std::to_string(i) +
                    " + 1?, value: " + std::to_string(i + 1) + ", solution: Add.}\n";
        files["topics/" + id + ".yaml"] = yaml + "provenance: {draftedBy: human, sources: [], reviewedBy: [tests]}\n";
    }
    files["course.yaml"] = "id: test.conflict\nversion: 1.0.0\ntitle: C\nlanguage: en\nauthors: [t]\nlicence: CC0-1.0\n"
                           "topics: [Y, D, A, Z]\nmasteryFloor: []\n";
    return omalearn::buildPack(files);
}

} // namespace

TEST_CASE("runtime: a suspect diagnostic answer is re-asked with a new question and replaced (PLACE.35, PLACE.39, XP.8)")
{
    Learner l({{"seed", 3}}, conflictCourse());
    l.begin({{"kind", "placement"}});
    // PLACE.5, PLACE.35: the kind and re-assessment are recorded with the start.
    REQUIRE(events(l, "diagnostic-started").size() == 1);
    CHECK(events(l, "diagnostic-started")[0]["kind"] == "first");
    CHECK(events(l, "diagnostic-started")[0]["reassess"] == true);
    std::vector<std::string> asked;
    for (int guard = 0; guard < 10 && l.screen["kind"] == "placement-question"; ++guard) {
        const std::string topic = events(l, "asked").back()["topic"];
        asked.push_back(topic);
        // Y and A wrong, D right; A right when asked again.
        const bool right = topic == "D" || (topic == "A" && std::count(asked.begin(), asked.end(), "A") == 2);
        l.answer(l.input(right));
    }
    REQUIRE(l.screen["kind"] == "placed");
    CHECK(asked == std::vector<std::string>{"Y", "D", "A", "A"});
    const std::vector<json> shown = events(l, "asked");
    CHECK(shown[2]["item"] != shown[3]["item"]); // a question not asked before
    const std::vector<json> answers = events(l, "placement-answered");
    REQUIRE(answers.size() == 4);
    for (size_t i = 0; i < 3; ++i)
        CHECK(!answers[i].contains("replaces"));
    CHECK(answers[3]["replaces"] == true); // for reading
    // A stands right: A and D placed, Z and Y not; the placement is 2 of 4 topics (PLACE.39).
    CHECK(l.screen["learned"] == 2);
    CHECK(l.screen["progress"] == 0.5);
    const json status = l.rt.status(l.now);
    CHECK(status["xp"]["total"] == 4); // XP.8: the re-assessment's answer counts too
    Runtime again(l.pack);
    CHECK(again.replay(l.record, l.now) == status);

    // A record written before re-assessment (no `reassess`) replays as it ran then: the
    // diagnostic ended at A's wrong answer, which cancelled D's right one.
    std::vector<std::string> old;
    int placementAnswers = 0;
    for (const std::string &line : l.record) {
        json e = json::parse(line);
        if (e.value("type", "") == "placement-answered" && ++placementAnswers > 3)
            break;
        if (e.value("type", "") == "diagnostic-started") {
            e.erase("kind");
            e.erase("reassess");
        }
        old.push_back(e.dump());
    }
    Runtime before(l.pack);
    const json was = before.replay(old, l.now);
    CHECK(was["placing"] == false);
    CHECK(was["learned"] == 0);
    CHECK(was["xp"]["total"] == 3);
}

TEST_CASE("runtime: the learner asks for a refresher (PLACE.5, PLACE.36, PLACE.37, SEL.5, SEL.26, XP.8)")
{
    Learner l;
    CHECK_THROWS_AS(l.rt.set({{"refresher", true}}, l.now), std::invalid_argument); // enrol first
    l.begin({{"kind", "placement"}});
    l.answer({{"stop", true}});
    // One diagnostic at a time: not while the first one is owed or paused (PLACE.5).
    std::size_t lines = l.record.size();
    CHECK(l.rt.set({{"refresher", true}}, l.now).contains("issue"));
    l.keep(l.rt.screen(l.now));
    CHECK(l.record.size() == lines);
    l.place();

    // Not while a lesson is open.
    const json lesson = l.task("lesson");
    REQUIRE(!lesson.is_null());
    const std::string topic = lesson["topic"];
    l.begin(lesson);
    lines = l.record.size();
    CHECK(l.rt.set({{"refresher", true}}, l.now).contains("issue"));
    l.keep(l.rt.screen(l.now));
    CHECK(l.record.size() == lines);
    l.finish();
    REQUIRE(l.screen["passed"] == true);
    l.proceed();
    REQUIRE(l.topicStatus(topic)["state"] == "learned");
    l.now += 2; // the lesson's review is due
    const json due = l.rt.menu(l.now);

    CHECK_THROWS_AS(l.rt.set({{"refresher", false}}, l.now), std::invalid_argument); // only true asks
    const json asked = l.rt.set({{"refresher", true}}, l.now);
    l.keep(l.rt.screen(l.now));
    CHECK(!asked.contains("issue"));
    CHECK(asked["placing"] == true);
    // PLACE.5, PLACE.35, PLACE.36: the refresher's start is recorded with its kind.
    const json started = events(l, "diagnostic-started").back();
    CHECK(started["kind"] == "refresher");
    CHECK(started["reassess"] == true);
    // SEL.26: it is on the menu as an added task, first, beside the tasks offered before it.
    const json menu = l.rt.menu(l.now);
    REQUIRE(menu.size() == due.size() + 1);
    CHECK(menu[0]["kind"] == "placement");
    CHECK(menu[0]["title"] == "Refresher");
    CHECK(menu[0]["refresher"] == true);
    for (std::size_t i = 0; i < due.size(); ++i)
        CHECK(menu[i + 1] == due[i]);
    lines = l.record.size();
    CHECK(l.rt.set({{"refresher", true}}, l.now).contains("issue")); // one is open already
    l.keep(l.rt.screen(l.now));
    CHECK(l.record.size() == lines);

    // PLACE.36: it runs like the first diagnostic; PLACE.37: every answer right keeps the topic learned.
    l.begin(menu[0]);
    REQUIRE(l.screen["kind"] == "placement-question");
    CHECK(l.screen["refresher"] == true);
    CHECK(l.screen["number"] == 1);
    int answered = 1;
    l.answer(l.input(true));
    // PLACE.33: paused, it waits on the menu and resumes where it stopped.
    l.answer({{"stop", true}});
    REQUIRE(l.screen["kind"] == "menu");
    CHECK(l.screen["tasks"][0]["refresher"] == true);
    {
        Runtime again(l.pack);
        CHECK(again.replay(l.record, l.now)["placing"] == true);
        CHECK(again.menu(l.now)[0]["refresher"] == true);
    }
    l.begin(l.screen["tasks"][0]);
    CHECK(l.screen["refresher"] == true);
    CHECK(l.screen["number"] == 2);
    for (int guard = 0; guard < 60 && l.screen["kind"] == "placement-question"; ++guard, ++answered)
        l.answer(l.input(true));
    REQUIRE(l.screen["kind"] == "placed");
    CHECK(l.screen["refresher"] == true);
    CHECK(l.topicStatus(topic)["state"] == "learned");
    const json status = l.rt.status(l.now);
    CHECK(status["placing"] == false);
    CHECK(l.screen["learned"] == status["learned"]);
    CHECK(events(l, "placement-answered").size() > std::size_t(answered)); // the first diagnostic's too
    Runtime again(l.pack);
    CHECK(again.replay(l.record, l.now) == status);
    l.proceed();
    CHECK(l.screen["kind"] == "menu");
    CHECK(l.task("placement").is_null());
}

TEST_CASE("runtime: the learner asks for a clean slate (PLACE.38, G-PLACE.20, PLACE.5, XP.22, LES.26)")
{
    Learner l;
    CHECK_THROWS_AS(l.rt.set({{"cleanSlate", true}}, l.now), std::invalid_argument); // enrol first
    l.place();
    const json first = l.task("lesson");
    REQUIRE(!first.is_null());
    const std::string learned = first["topic"];
    l.learn(learned);
    REQUIRE(l.topicStatus(learned)["state"] == "learned");
    CHECK_THROWS_AS(l.rt.set({{"cleanSlate", false}}, l.now), std::invalid_argument); // only true asks

    // G-PLACE.20: an unfinished lesson goes with the slate.
    const json open = l.await("lesson");
    REQUIRE(!open.is_null());
    const std::string started = open["topic"];
    l.begin(open);
    REQUIRE(l.topicStatus(started)["state"] == "in-progress");
    const json before = l.rt.status(l.now);
    const std::size_t asked = events(l, "asked").size();
    const json wiped = l.rt.set({{"cleanSlate", true}}, l.now);
    l.keep(l.rt.screen(l.now));
    CHECK(!wiped.contains("issue"));
    REQUIRE(events(l, "clean-slate").size() == 1);
    // PLACE.38: nothing of the graph is learned; XP and the question history stay (XP.22, LES.26).
    CHECK(wiped["learned"] == 0);
    CHECK(wiped["placing"] == true);
    CHECK(wiped["xp"]["total"] == before["xp"]["total"]);
    CHECK(events(l, "asked").size() == asked);
    CHECK(l.topicStatus(learned)["state"] == "not-started");
    CHECK(l.topicStatus(started)["state"] == "not-started");
    // PLACE.5: the first diagnostic is the only task of the course on the menu.
    CHECK(l.screen["kind"] == "menu");
    const json menu = l.rt.menu(l.now);
    REQUIRE(menu.size() == 1);
    CHECK(menu[0]["kind"] == "placement");
    CHECK(!menu[0].contains("refresher"));
    {
        Runtime again(l.pack);
        CHECK(again.replay(l.record, l.now) == wiped);
        CHECK(again.screen(l.now)["kind"] == "menu"); // the dropped lesson is not resumed
    }

    // PLACE.5: it runs as a first diagnostic, and lessons come back after it.
    l.place();
    CHECK(events(l, "diagnostic-started").back()["kind"] == "first");
    CHECK(!l.task("lesson").is_null());
    Runtime again(l.pack);
    CHECK(again.replay(l.record, l.now) == l.rt.status(l.now));
}

TEST_CASE("runtime: a lesson with a miss (LES.2, LES.7, LES.12, XP.5, XP.10, XP.11)")
{
    Learner l;
    l.place();
    const int placementXp = l.rt.status(l.now)["xp"]["total"];
    const json lesson = l.task("lesson", "primaries");
    REQUIRE(!lesson.is_null());
    CHECK(!lesson.contains("minutes")); // the effort shown is XP (XP.4), not an estimate in minutes
    CHECK(lesson["xp"] == 4); // XP.4, XP.5: the menu shows the nominal XP, 4 per KP
    CHECK(lesson["topicTitle"] == "Primary colours");

    // LES.2: the introduction, then the KP's worked example, then its questions.
    l.begin(lesson);
    CHECK(l.screen["kind"] == "lesson-intro");
    CHECK(l.screen["intro"].get<std::string>().find("primary") != std::string::npos);
    l.proceed();
    REQUIRE(l.screen["kind"] == "example");
    CHECK(l.screen["example"]["answer"] == "No.");
    l.proceed();
    REQUIRE(l.screen["kind"] == "question");
    CHECK(l.screen["canShowExample"] == true);
    // LES.26: the question the diagnostic asked is not asked again while others are left.
    CHECK(l.screen["item"]["id"] != events(l, "placement-answered")[0]["item"]);

    // LES.9 (Q41): a lesson has no "I don't know": the same question with an issue, nothing marked.
    const json shown = l.screen["item"];
    l.answer({{"dontKnow", true}});
    CHECK(l.screen["kind"] == "question");
    CHECK(l.screen.contains("issue"));
    CHECK(l.screen["item"] == shown);
    CHECK(events(l, "answered").empty());

    // LES.7: a confidence is accepted and counts for nothing.
    json sure = l.input(false);
    sure["confidence"] = "sure";
    l.answer(sure);
    REQUIRE(l.screen["kind"] == "feedback");
    CHECK(l.screen["correct"] == false);
    CHECK(!l.screen["solution"].get<std::string>().empty());
    CHECK(!l.screen["expected"].get<std::string>().empty());
    CHECK(!l.screen.contains("misconception")); // CONT.41: the fixture has no note for this answer
    l.questions = 1;
    l.finish();

    // LES.12: passed at the second right answer: W, R, R.
    CHECK(l.screen["passed"] == true);
    CHECK(l.questions == 3);
    // XP.5: 4 per KP; XP.10, XP.11: passed with one wrong answer is the full band.
    CHECK(l.screen["xp"] == 4);
    const std::vector<json> finished = events(l, "finished");
    REQUIRE(finished.size() == 1);
    CHECK(finished[0]["xp"] == 4);
    CHECK(finished[0]["nominal"] == 4);
    CHECK(finished[0]["band"] == "full");
    CHECK(finished[0]["outcome"]["passed"] == true);
    CHECK(events(l, "started").size() == 1);
    int lessonAsked = 0; // LES.26: the diagnostic's questions were asked too
    for (const json &e : events(l, "asked"))
        lessonAsked += e["task"] == "lesson" ? 1 : 0;
    CHECK(lessonAsked == 3);
    CHECK(events(l, "answered").size() == 3);
    for (const json &e : events(l, "answered"))
        CHECK(!e.contains("confidence"));
    l.proceed();
    CHECK(l.screen["kind"] == "menu");

    const json status = l.rt.status(l.now);
    CHECK(status["learned"] == 1);
    CHECK(status["xp"]["total"] == placementXp + 4); // XP.22
    CHECK(status["topics"][0]["state"] == "learned");
    CHECK(status["topics"][1]["state"] == "not-started");
    // LES.7: only right or wrong counts; the status reports no confidence or prediction.
    CHECK(!status.contains("calibration"));
    CHECK(!status.contains("prediction"));
    CHECK(l.task("lesson", "secondaries") == nullptr); // SEL.7: not on the day its prerequisite was learned
}

TEST_CASE("runtime: a perfect lesson earns the bonus (XP.10, XP.11)")
{
    Learner l;
    l.place();
    l.begin(l.task("lesson", "primaries"));
    l.finish();
    CHECK(l.questions == 2);
    CHECK(l.screen["xp"] == 6);
    CHECK(events(l, "finished")[0]["band"] == "bonus");
    // XP.10, XP.17: the summary shows the band and that the task was not blown off.
    CHECK(l.screen["band"] == "bonus");
    CHECK(l.screen["blownOff"] == false);
}

TEST_CASE("runtime: a failed lesson (LES.13, XP.10)")
{
    Learner l;
    l.place();
    l.begin(l.task("lesson", "primaries"));
    l.finish({0, 1, 2, 3, 4, 5, 6, 7, 8, 9});
    CHECK(l.screen["passed"] == false);
    CHECK(l.questions == 4); // LES.13: W, W, W, W fails with no fifth question
    CHECK(l.screen["xp"] == 0);
    const json finished = events(l, "finished")[0];
    CHECK(finished["band"] == "zero");
    CHECK(l.screen["band"] == "zero"); // XP.10
    CHECK(finished["outcome"]["passed"] == false);
    l.proceed();
    CHECK(l.topicStatus("primaries")["state"] == "in-progress");
    CHECK(l.rt.status(l.now)["learned"] == 0);
}

TEST_CASE("runtime: an unreadable answer is not marked; decimal commas in Norwegian")
{
    auto files = fixture::package();
    files["course.yaml"].replace(files["course.yaml"].find("language: en"), 12, "language: nb");
    files["topics/primaries.yaml"].replace(files["topics/primaries.yaml"].find("value: 3"), 8, "value: 2.5");
    Learner l({{"seed", 1}}, omalearn::buildPack(files));
    l.place();
    l.begin(l.task("lesson", "primaries"));
    for (int guard = 0; guard < 20 && !(l.screen["kind"] == "question" && l.screen["item"]["kind"] == "number"); ++guard)
        l.screen["kind"] == "question" ? l.answer(l.input(false)) : l.proceed();
    REQUIRE(l.screen["item"]["kind"] == "number");
    CHECK(l.screen["item"]["decimalMark"] == ",");
    l.answer({{"answer", "2.5"}});
    CHECK(l.screen["kind"] == "question");
    CHECK(l.screen["issue"].get<std::string>().find("comma") != std::string::npos);
    l.answer({{"answer", "2,5"}});
    CHECK(l.screen["kind"] == "feedback");
    CHECK(l.screen["correct"] == true);
    CHECK(l.screen["expected"] == "2,5");
}

TEST_CASE("runtime: an option order belongs to the question (CONT.25)")
{
    // CONT.25: one order per question, drawn from its identity: the same for every learner.
    std::map<std::string, json> orders;
    std::set<size_t> places;
    const Learner reader;
    for (int seed = 1; seed <= 12; ++seed) {
        Learner l({{"seed", seed}});
        l.place();
        l.begin(l.task("lesson", "primaries"));
        for (int guard = 0; guard < 20 && l.screen["kind"] != "summary"; ++guard) {
            if (l.screen["kind"] == "question" && l.screen["item"].contains("options")) {
                const std::string id = l.screen["item"]["id"];
                if (orders.count(id))
                    CHECK(orders[id] == l.screen["item"]["options"]);
                orders[id] = l.screen["item"]["options"];
            }
            l.screen["kind"] == "question" ? l.answer(l.input(true)) : l.proceed();
        }
    }
    CHECK(orders.size() == 2);
    // The fixture's two questions have their right option first as written; drawn, they need not.
    for (const auto &[id, shown] : orders) {
        const json &item = reader.item(id);
        const json &correct = item["correct"].is_array() ? item["correct"][0] : item["correct"];
        for (size_t k = 0; k < shown.size(); ++k)
            if (shown[k] == item["options"][correct.get<size_t>()])
                places.insert(k);
    }
    CHECK(!places.empty());
}

TEST_CASE("runtime: a lesson on a point with self-rated items asks only the served one (CONT.38)")
{
    // The fixture's mixing point has m1 and m2 (self-rated) and m3 (a choice).
    Learner l({{"seed", 3}});
    l.place();
    l.learn("primaries");
    l.learn("secondaries");
    l.begin(l.await("lesson", "mixing"));
    for (int guard = 0; guard < 5 && l.screen["kind"] != "question"; ++guard)
        l.proceed();
    REQUIRE(l.screen["kind"] == "question");
    CHECK(l.screen["item"]["id"] == "m3");
    // A self-rating is no answer: nothing is marked.
    const size_t before = events(l, "answered").size();
    l.answer({{"rating", "good"}});
    CHECK(l.screen.contains("issue"));
    CHECK(events(l, "answered").size() == before);
    // The answer counts as given; there is no rating to keep.
    l.answer(l.input(false));
    REQUIRE(l.screen["kind"] == "feedback");
    CHECK(events(l, "answered").size() == before + 1);
    const json feedback = l.screen;
    CHECK(!feedback.contains("selfRating"));
    CHECK(l.rt.screen(l.now) == feedback);
    CHECK_THROWS(l.rt.answer({{"keep", true}}, l.now));
    l.finish();
    for (const json &e : events(l, "asked"))
        if (e["topic"] == "mixing")
            CHECK(e["item"] == "m3");
}

TEST_CASE("runtime: an open question no longer served is asked again from its point (CONT.38)")
{
    Learner l({{"seed", 3}});
    l.place();
    l.learn("primaries");
    l.learn("secondaries");
    l.begin(l.await("lesson", "mixing"));
    for (int guard = 0; guard < 5 && l.screen["kind"] != "question"; ++guard)
        l.proceed();
    REQUIRE(l.screen["kind"] == "question");
    REQUIRE(json::parse(l.record.back())["type"] == "asked");

    // An older runtime asked m1 (self-rated) here.
    std::vector<std::string> older = l.record;
    json asked = json::parse(older.back());
    asked["item"] = "m1";
    older.back() = asked.dump();
    json saved = l.rt.active();
    saved["item"] = "m1";
    {
        Runtime rt(l.pack);
        rt.replay(older, l.now);
        const json screen = rt.resume(saved, l.now); // the save on m1 is dropped
        CHECK(screen["kind"] == "question");
        CHECK(screen["item"]["id"] == "m3");
        const std::vector<std::string> added = rt.takeEvents();
        REQUIRE(added.size() == 1);
        CHECK(json::parse(added[0])["type"] == "asked");
        CHECK(json::parse(added[0])["item"] == "m3");
    }

    // ... and the learner answered it: no feedback on it, the lesson goes on with a served item.
    json answered = {{"type", "answered"}, {"task", "lesson"}, {"topic", "mixing"}, {"item", "m1"},
                     {"correct", true}, {"seconds", 20.0}, {"response", "Mix red and yellow."}, {"at", asked["at"]}};
    older.push_back(answered.dump());
    Runtime rt(l.pack);
    rt.replay(older, l.now);
    const json screen = rt.resume(nullptr, l.now);
    CHECK(screen["kind"] == "question");
    CHECK(screen["item"]["id"] == "m3");
}

TEST_CASE("runtime: a review days later (REV.9, REV.13, REV.16, XP.6, REP.10)")
{
    Learner l;
    l.place();
    l.learn("primaries");
    json review;
    for (int day = 1; day <= 120 && review.is_null(); ++day) {
        l.now = 100 + day;
        review = l.task("review", "primaries");
    }
    REQUIRE(!review.is_null());
    CHECK(!review.contains("minutes"));
    CHECK(review["xp"] == 4); // XP.6
    const double dueBefore = l.topicStatus("primaries")["dueAt"];
    CHECK(dueBefore <= l.now); // REP.10: offered once due
    CHECK(l.rt.status(l.now)["due"] == 1);
    l.begin(review);
    CHECK(l.screen["kind"] == "question"); // REV.9: no instruction in a review
    CHECK(l.screen["task"]["kind"] == "review");
    CHECK(events(l, "started").back()["task"] == "review");
    CHECK(events(l, "started").back()["remedial"] == false);
    // SEL.22: the menu that offered the review is in the record, before it starts.
    const std::vector<json> menus = events(l, "menu");
    REQUIRE(!menus.empty());
    CHECK(menus.back()["tasks"].dump().find("\"review\"") != std::string::npos);

    // REV.9 (Q41): no "I don't know" in a review either.
    const size_t lines = l.record.size();
    l.answer({{"dontKnow", true}});
    CHECK(l.screen["kind"] == "question");
    CHECK(l.screen.contains("issue"));
    CHECK(l.record.size() == lines);

    l.questions = 0;
    l.finish();
    CHECK(l.screen["passed"] == true);
    CHECK(l.questions == 3); // REV.13, REV.16: three right in a row pass at the third
    CHECK(l.screen["xp"] == 6); // XP.6, XP.11: the bonus of a 4-XP review
    CHECK(events(l, "finished").back()["outcome"]["kind"] == "review");
    l.proceed();
    CHECK(l.topicStatus("primaries")["dueAt"].get<double>() > dueBefore);
    CHECK(l.rt.status(l.now)["due"] == 0);
}

TEST_CASE("runtime: replaying the record gives the same learner")
{
    Learner l;
    l.place();
    l.learn("primaries");
    l.begin(l.await("lesson", "secondaries"));
    l.finish({0, 1});
    l.proceed();
    l.now += 9;
    for (const json &t : l.rt.menu(l.now))
        if (t["kind"] == "review" || t["kind"] == "lesson") {
            l.begin(t);
            l.finish({1});
            l.proceed();
            break;
        }
    l.now += 2;
    const json live = l.rt.status(l.now);

    Runtime again(l.pack, {{"seed", 999}}); // the record's seed counts, not this one
    CHECK(again.replay(l.record, l.now) == live);
    CHECK(again.menu(l.now) == l.rt.menu(l.now));
    CHECK(again.takeEvents().empty());

    // Picks up where the record ends: no second header.
    const json next = again.menu(l.now)[0];
    again.begin(next, l.now);
    for (const std::string &line : again.takeEvents())
        CHECK(line.find("\"record\"") == std::string::npos);

    // Blank lines are skipped, also before the header.
    std::vector<std::string> blank = l.record;
    blank.insert(blank.begin(), "");
    blank.insert(blank.begin() + 3, "   ");
    Runtime third(l.pack);
    CHECK(third.replay(blank, l.now) == live);

    // A bad record is refused.
    std::vector<std::string> bad = l.record;
    bad[0] = R"({"record":"omalearn","version":99})";
    CHECK_THROWS(again.replay(bad, l.now));
    bad = l.record;
    bad.push_back("not json");
    CHECK_THROWS(again.replay(bad, l.now));
}

TEST_CASE("runtime: an unfinished lesson goes on from the record (LES.22)")
{
    Learner l;
    l.place();
    l.begin(l.task("lesson", "primaries"));
    l.proceed();
    l.proceed();
    l.answer(l.input(false));
    l.proceed();
    REQUIRE(l.screen["kind"] == "question");
    const json saved = l.rt.active();
    CHECK(saved["contentVersion"] == l.pack["contentVersion"]);

    // With the saved screen.
    Runtime again(l.pack);
    again.replay(l.record, l.now);
    CHECK(again.resume(saved, l.now) == l.screen);

    // Without it, or with one saved under other content, the record alone has the open question.
    json stale = saved;
    stale["contentVersion"] = "old";
    for (const json &s : {json(nullptr), stale}) {
        Runtime third(l.pack);
        third.replay(l.record, l.now);
        const json screen = third.resume(s, l.now);
        CHECK(screen["kind"] == "question");
        CHECK(screen["item"] == l.screen["item"]);
        CHECK(third.takeEvents().empty());
    }

    // The answer given before the restart still counts: W, then R, R passes in the full band.
    Learner m;
    m.rt.replay(l.record, l.now);
    m.record = l.record;
    m.now = l.now;
    m.screen = m.rt.resume(nullptr, m.now);
    m.finish();
    CHECK(m.screen["passed"] == true);
    CHECK(m.screen["xp"] == 4);
    CHECK(events(m, "started").size() == 1);
    CHECK(events(m, "answered").size() == 3);
}

TEST_CASE("runtime: a finished task's summary survives a restart")
{
    Learner l;
    l.place();
    l.begin(l.task("lesson", "primaries"));
    l.finish();
    const json saved = l.rt.active();
    Runtime again(l.pack);
    again.replay(l.record, l.now);
    CHECK(again.resume(saved, l.now) == l.screen);
    CHECK(again.proceed(l.now)["kind"] == "menu");
}

namespace {

/** A made-up course of `topics` independent topics, three knowledge points each: enough for quizzes. */
/** `unserved`: each point also has a self-rated item and a choice with two right options (CONT.38). */
/** `notes`: the wrong answer 999 has a note (CONT.41), and each point has a select question too (CONT.42). */
json quizCourse(int topics = 8, bool unserved = false, bool notes = false)
{
    std::string list;
    omalearn::PackageFiles files;
    for (int t = 0; t < topics; ++t) {
        const std::string id = "t" + std::to_string(t);
        list += (t ? ", " : "") + id;
        std::string yaml = "title: Topic " + id + "\nprerequisites: []\nknowledgePoints:\n";
        for (int k = 0; k < 3; ++k) {
            yaml += "  - id: k" + std::to_string(k) + "\n    title: Point " + std::to_string(k) +
                    "\n    explanation: Add.\n    items:\n";
            for (int i = 0; i < 4; ++i)
                yaml += "      - {id: " + id + "k" + std::to_string(k) + "i" + std::to_string(i) +
                        ", kind: number, prompt: What is " + std::to_string(i) + " + " + std::to_string(k) +
                        "?, value: " + std::to_string(i + k) + ", solution: Add." +
                        (notes ? ", misconceptions: [{match: 999, feedback: Far too big.}]" : "") + "}\n";
            if (notes)
                yaml += "      - {id: " + id + "k" + std::to_string(k) + "sel, kind: select, prompt: \"[[1]] + 1 = [[2]]\", solution: Add.,"
                        " blanks: [{options: [one, two], correct: 0, misconceptions: [{match: 1, feedback: Not two.}]},"
                        " {options: [two, three], correct: 0}]}\n";
            if (unserved)
                yaml += "      - {id: " + id + "k" + std::to_string(k) + "self, kind: selfrated, prompt: Explain., answer: A., solution: S.}\n" +
                        "      - {id: " + id + "k" + std::to_string(k) + "two, kind: choice, prompt: Pick., options: [a, b, c]," +
                        " correct: [0, 1], solution: S.}\n";
        }
        files["topics/" + id + ".yaml"] = yaml + "provenance: {draftedBy: human, sources: [], reviewedBy: [tests]}\n";
    }
    files["course.yaml"] = "id: test.quiz\nversion: 1.0.0\ntitle: Q\nlanguage: en\nauthors: [t]\nlicence: CC0-1.0\ntopics: [" +
                           list + "]\nmasteryFloor: []\n";
    return omalearn::buildPack(files);
}

/** Studies, the menu's first task each time and a day later when it is empty, until a quiz is offered. */
json studyUntilQuiz(Learner &l)
{
    for (int step = 0; step < 80; ++step) {
        if (const json quiz = l.task("quiz"); !quiz.is_null())
            return quiz;
        const json menu = l.rt.menu(l.now);
        if (menu.empty()) {
            l.now += 1;
            continue;
        }
        l.begin(menu[0]);
        l.finish();
        l.proceed();
    }
    return nullptr;
}

} // namespace

TEST_CASE("runtime: a quiz gives no feedback until it is over (QUIZ.6, QUIZ.19, QUIZ.22, XP.7)")
{
    Learner l({{"seed", 4}}, quizCourse());
    l.place();
    const json quiz = studyUntilQuiz(l);
    REQUIRE(!quiz.is_null());
    CHECK(l.rt.status(l.now)["xp"]["total"].get<int>() >= 100); // QUIZ.6
    const int questions = quiz["questions"];
    CHECK(questions >= 1);
    CHECK(quiz["minutes"].get<double>() > 0);
    const std::vector<std::string> before = l.record;
    const double startedAt = l.now;

    l.begin(quiz);
    REQUIRE(l.screen["kind"] == "quiz-question");
    CHECK(l.screen["task"]["questions"] == questions);
    CHECK(l.screen["task"]["deadline"].get<double>() > l.now);
    CHECK(events(l, "started").back()["task"] == "quiz");
    CHECK(events(l, "started").back().contains("seed")); // QUIZ.14: its topics follow from it
    CHECK(quiz["xp"] == int(std::floor(1.5 * questions + 0.5))); // XP.7: the menu shows the nominal XP

    // QUIZ.19 (Q41): a quiz has no "I don't know": an issue, the same question, nothing marked.
    const json first = l.screen["item"];
    const size_t lines = l.record.size();
    l.answer({{"dontKnow", true}});
    CHECK(l.screen["kind"] == "quiz-question");
    CHECK(l.screen.contains("issue"));
    CHECK(l.screen["item"] == first);
    CHECK(l.screen["task"]["question"] == 1);
    CHECK(l.record.size() == lines);
    // LES.27: no reference mode, look-back or flag during a quiz.
    CHECK_THROWS_AS(l.rt.answer({{"reference", "t0"}}, l.now), std::invalid_argument);
    CHECK_THROWS_AS(l.rt.answer({{"openLesson", true}}, l.now), std::invalid_argument);
    CHECK_THROWS_AS(l.rt.answer({{"lookBack", true}}, l.now), std::invalid_argument);
    CHECK(l.rt.screen(l.now)["kind"] == "quiz-question");

    l.questions = 0;
    l.finish({0});
    CHECK(l.questions == questions);
    // QUIZ.21, QUIZ.24: the score is the share right, and passes at 0.8.
    CHECK(l.screen["right"] == questions - 1);
    CHECK(l.screen["score"].get<double>() == doctest::Approx(double(questions - 1) / questions));
    CHECK(l.screen["passed"] == (double(questions - 1) / questions >= 0.8));
    CHECK(l.screen.contains("band")); // XP.10
    CHECK(l.screen["timeUp"] == false);
    REQUIRE(l.screen["questions"].size() == size_t(questions));
    CHECK(l.screen["questions"][0]["correct"] == false);
    CHECK(!l.screen["questions"][0]["solution"].get<std::string>().empty());
    const json finished = events(l, "finished").back();
    CHECK(finished["outcome"]["kind"] == "quiz");
    CHECK(finished["nominal"] == int(std::floor(1.5 * questions + 0.5))); // XP.7
    CHECK(l.screen["xp"] == finished["xp"]);
    l.proceed();
    CHECK(l.task("quiz").is_null()); // taken

    Runtime again(l.pack);
    CHECK(again.replay(l.record, l.now) == l.rt.status(l.now));

    SUBCASE("time runs out (QUIZ.23)")
    {
        Learner late({{"seed", 4}}, l.pack);
        late.rt.replay(before, startedAt);
        late.record = before;
        late.now = startedAt;
        late.begin(late.task("quiz"));
        REQUIRE(late.screen["kind"] == "quiz-question");
        const double deadline = late.screen["task"]["deadline"];
        late.answer(late.input(false));
        CHECK(late.screen["kind"] != "feedback"); // no feedback until the summary
        if (late.screen["kind"] == "quiz-question") {
            late.now = deadline + 0.01;
            late.keep(late.rt.answer(late.input(true), late.now));
        }
        REQUIRE(late.screen["kind"] == "summary");
        if (questions > 1) {
            CHECK(late.screen["timeUp"] == true);
            CHECK(late.screen["right"] == 0); // a wrong answer, then one past the deadline, which does not count
            CHECK(events(late, "finished").back()["outcome"]["timeUp"] == true);
        }
        Runtime replayed(l.pack);
        CHECK(replayed.replay(late.record, late.now) == late.rt.status(late.now));
    }

    SUBCASE("an open quiz goes on from the record (QUIZ.18)")
    {
        Learner open({{"seed", 4}}, l.pack);
        open.rt.replay(before, startedAt);
        open.record = before;
        open.now = startedAt;
        open.begin(open.task("quiz"));
        open.answer(open.input(true));
        if (open.screen["kind"] == "quiz-question") {
            Runtime back(l.pack);
            back.replay(open.record, open.now);
            const json screen = back.resume(nullptr, open.now);
            CHECK(screen["kind"] == "quiz-question");
            CHECK(screen["task"]["question"] == 2);
        }
    }
}

TEST_CASE("runtime: a wrong answer's note comes after grading, beside the solution, and is recorded (CONT.41, CONT.42)")
{
    const json pack = quizCourse(8, false, true);
    std::set<std::string> kinds;
    for (int seed = 1; seed <= 12; ++seed) {
        Learner l({{"seed", seed}}, pack);
        l.place();
        l.begin(l.rt.menu(l.now)[0]);
        while (l.screen["kind"] != "question")
            l.proceed();
        const json &shown = l.screen["item"];
        CHECK(!l.screen.contains("misconception")); // not before grading
        const std::string kind = shown["kind"];
        kinds.insert(kind);
        if (kind == "select") {
            // CONT.42: the blanks with their drop-downs, all at once.
            REQUIRE(shown["blanks"].size() == 2);
            CHECK(shown["blanks"][0]["options"].size() == 2);
            CHECK(shown["prompt"] == "[[1]] + 1 = [[2]]");
        }
        l.answer(l.input(false));
        REQUIRE(l.screen["kind"] == "feedback");
        CHECK(l.screen["correct"] == false);
        CHECK(l.screen["solution"] == "Add.");
        const std::string note = kind == "select" ? "Not two." : "Far too big.";
        CHECK(l.screen["misconception"] == note);
        CHECK(events(l, "answered").back()["misconception"] == note);
        if (kind == "select")
            CHECK(events(l, "answered").back()["response"] == "two; three");

        // After a restart, from the record alone or with the save, the same feedback.
        Runtime back(pack);
        back.replay(l.record, l.now);
        CHECK(back.resume(nullptr, l.now) == l.screen);
        json saved = l.rt.active();
        Runtime again(pack);
        again.replay(l.record, l.now);
        CHECK(again.resume(saved, l.now) == l.screen);
        // A save from before notes has none: it still loads.
        saved["pending"].erase("note");
        Runtime old(pack);
        old.replay(l.record, l.now);
        const json screen = old.resume(saved, l.now);
        CHECK(screen["kind"] == "feedback");
        CHECK(!screen.contains("misconception"));

        // A right answer has no note.
        l.proceed();
        while (l.screen["kind"] != "question" && l.screen["kind"] != "summary")
            l.proceed();
        if (l.screen["kind"] == "question") {
            l.answer(l.input(true));
            CHECK(!l.screen.contains("misconception"));
            CHECK(!events(l, "answered").back().contains("misconception"));
        }
    }
    CHECK(kinds == std::set<std::string>{"number", "select"});
}

TEST_CASE("runtime: a quiz gives its notes with the solutions at the end (CONT.41, QUIZ.20)")
{
    Learner l({{"seed", 4}}, quizCourse(8, false, true));
    l.place();
    const json quiz = studyUntilQuiz(l);
    REQUIRE(!quiz.is_null());
    l.begin(quiz);
    l.questions = 0;
    l.finish({0});
    REQUIRE(l.screen["kind"] == "summary");
    const json &rows = l.screen["questions"];
    CHECK(rows[0]["correct"] == false);
    CHECK((rows[0]["misconception"] == "Far too big." || rows[0]["misconception"] == "Not two."));
    for (size_t k = 1; k < rows.size(); ++k)
        CHECK(!rows[k].contains("misconception"));
    CHECK(events(l, "answered")[events(l, "answered").size() - rows.size()]["misconception"] == rows[0]["misconception"]);
}

TEST_CASE("runtime: over many seeds and tasks only served items are asked (CONT.38)")
{
    const json pack = quizCourse(8, true);
    std::set<std::string> asked, kinds;
    for (int seed = 1; seed <= 4; ++seed) {
        Learner l({{"seed", seed}}, pack);
        // The diagnostic, answered right on even seeds (so later reviews come sooner).
        l.begin({{"kind", "placement"}});
        for (int guard = 0; guard < 50 && l.screen["kind"] == "placement-question"; ++guard)
            l.answer(seed % 2 ? json{{"dontKnow", true}} : l.input(true));
        REQUIRE(l.screen["kind"] == "placed");
        l.proceed();
        // Lessons and reviews up to a quiz, the quiz, then lessons and reviews for a month.
        const json quiz = studyUntilQuiz(l);
        REQUIRE(!quiz.is_null());
        l.begin(quiz);
        l.finish({0});
        l.proceed();
        for (int day = 0; day < 30; ++day) {
            const json menu = l.rt.menu(l.now);
            if (menu.empty()) {
                l.now += 1;
                continue;
            }
            l.begin(menu[0]);
            l.finish();
            l.proceed();
        }
        for (const std::string &line : l.record) {
            const json e = json::parse(line);
            if (e.contains("item") && !e["item"].get<std::string>().empty())
                asked.insert(e["item"].get<std::string>());
        }
        for (const json &e : events(l, "finished"))
            kinds.insert(e["outcome"]["kind"].get<std::string>());
    }
    CHECK(kinds == std::set<std::string>{"lesson", "review", "quiz"});
    CHECK(asked.size() > 20);
    for (const std::string &id : asked) {
        CHECK(id.find("self") == std::string::npos);
        CHECK(id.find("two") == std::string::npos);
    }
}

TEST_CASE("runtime: graph")
{
    Learner l;
    const json g = l.rt.graph();
    CHECK(g["topics"].size() == 3);
    CHECK(g["links"].size() == 3);
    // A bare prerequisite has the default encompassing weight.
    CHECK(g["links"][0] == json{{"from", "primaries"}, {"to", "secondaries"}, {"weight", omalearn::DEFAULT_PREREQUISITE_WEIGHT}});
}

TEST_CASE("runtime: topic states (REP.8)")
{
    Learner l;
    const auto state = [&](const std::string &id) {
        std::string graphState, statusState;
        const json graph = l.rt.graph(), status = l.rt.status(l.now);
        for (const json &t : graph["topics"])
            if (t["id"] == id)
                graphState = t["state"];
        for (const json &t : status["topics"])
            if (t["id"] == id)
                statusState = t["state"];
        CHECK(graphState == statusState);
        return graphState;
    };
    l.place();
    CHECK(state("primaries") == "not-started");

    l.begin(l.task("lesson", "primaries"));
    CHECK(state("primaries") == "in-progress"); // begun
    l.finish();
    l.proceed();
    CHECK(state("primaries") == "learned");

    l.begin(l.await("lesson", "secondaries"));
    l.finish({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19});
    CHECK(l.screen["passed"] == false);
    l.proceed();
    CHECK(state("secondaries") == "in-progress"); // failed, not yet passed

    // Study a little every day, first task first, until primaries has lasted.
    const double start = l.now;
    for (int day = 1; day <= 400 && state("primaries") != "mastered"; ++day) {
        l.now = start + day;
        const json menu = l.rt.menu(l.now);
        if (menu.empty())
            continue;
        l.begin(menu[0]);
        l.finish();
        l.proceed();
    }
    CHECK(state("primaries") == "mastered");
}

TEST_CASE("runtime: questions do not repeat while others are left (LES.24, LES.26, REV.7)")
{
    for (int seed = 1; seed <= 10; ++seed) {
        INFO("seed ", seed);
        Learner l({{"seed", seed}});
        l.place();
        std::set<std::string> asked;
        for (const json &e : events(l, "placement-answered"))
            asked.insert(e["item"]);
        // A failed attempt, then a re-attempt: four questions, then the fifth item, then the oldest.
        l.begin(l.task("lesson", "primaries"));
        l.finish({0, 1, 2, 3, 4, 5, 6, 7});
        REQUIRE(l.screen["passed"] == false);
        l.proceed();
        const json again = l.task("lesson", "primaries");
        if (again.is_null())
            continue; // remediation chose something else first
        l.begin(again);
        l.finish();
        std::vector<std::string> order;
        for (const json &e : events(l, "asked"))
            order.push_back(e["item"]);
        // The bank of 4 items: each is asked once before any is asked twice.
        for (size_t k = 0; k < order.size(); ++k) {
            const bool fresh = asked.insert(order[k]).second;
            if (!fresh)
                CHECK(asked.size() == 4);
        }
    }
}

TEST_CASE("runtime: a version-1 record from the fixture course keeps replaying (Q32)")
{
    // tests/fixtures/records/v1-colours.jsonl, as the version-1 runtime wrote it.
    std::vector<std::string> lines;
    std::istringstream in(fixture::read(std::filesystem::path(FIXTURE_DIR).parent_path() / "records" / "v1-colours.jsonl"));
    for (std::string line; std::getline(in, line);)
        lines.push_back(line);
    REQUIRE(lines.front() == R"({"record":"omalearn","version":1})");
    Runtime rt(fixture::pack());
    const json status = rt.replay(lines, 130);
    CHECK(status["enrolled"] == true);
    CHECK(status["placing"] == false); // Q32: a learned topic clears the owed first diagnostic
    // XP.22: the record's awards (61), and XP.8 for the questions its diagnostic took, at most its 6.
    CHECK(status["xp"]["total"].get<int>() > 61);
    CHECK(status["xp"]["total"].get<int>() <= 67);
    // LES.7 (Q38): its confidences and predictions load and are never read or reported.
    CHECK(!status.contains("calibration"));
    CHECK(!status.contains("prediction"));

    // Going on, the runtime writes version 2 under a second header.
    const json menu = rt.menu(130);
    REQUIRE(!menu.empty());
    rt.begin(menu[0], 130);
    const std::vector<std::string> added = rt.takeEvents();
    REQUIRE(!added.empty());
    CHECK(added[0] == R"({"record":"omalearn","version":2})");
    std::vector<std::string> all = lines;
    all.insert(all.end(), added.begin(), added.end());
    Runtime again(fixture::pack());
    CHECK(again.replay(all, 130) == rt.status(130));
}

namespace {

/** A review of primaries, taken with every answer right; `look` opens the lesson for reference first. */
void review(Learner &l, bool look)
{
    l.place();
    l.learn("primaries");
    json task;
    for (int day = 1; day <= 120 && task.is_null(); ++day) {
        l.now = 100 + day;
        task = l.task("review", "primaries");
    }
    REQUIRE(!task.is_null());
    l.begin(task);
    REQUIRE(l.screen["kind"] == "question");
    if (look) {
        const json question = l.screen;
        l.keep(l.rt.answer({{"openLesson", true}}, l.now));
        CHECK(l.screen["kind"] == "reference");
        CHECK(l.screen["task"]["kind"] == "review");
        CHECK(l.screen["title"] == "Primary colours");
        CHECK(l.screen["intro"].get<std::string>().find("primary") != std::string::npos);
        REQUIRE(l.screen["points"].size() == 1);
        CHECK(l.screen["points"][0]["title"] == "Name the primaries");
        CHECK(l.screen["points"][0]["example"]["answer"] == "No.");
        CHECK(l.rt.active()["stage"] == "question"); // an aside is not saved (LES.27)
        l.proceed();
        CHECK(l.screen == question); // back to the same question
    }
    l.finish();
    l.proceed();
}

} // namespace

TEST_CASE("runtime: a review opens its lesson for reference, recording nothing (REV.10, LES.27)")
{
    Learner looked, plain;
    review(looked, true);
    review(plain, false);
    CHECK(looked.record == plain.record);
    CHECK(looked.rt.status(looked.now) == plain.rt.status(plain.now));

    // `openLesson` is a review's and a multistep's: a lesson lists its prerequisites (LES.27).
    Learner l;
    l.place();
    l.begin(l.task("lesson", "primaries"));
    while (l.screen["kind"] != "question")
        l.proceed();
    CHECK_THROWS_AS(l.rt.answer({{"openLesson", true}}, l.now), std::invalid_argument);
}

TEST_CASE("runtime: status shows the daily goal, pace, completion and progress (XP.22, XP.24-27)")
{
    Learner l;
    json s = l.rt.status(l.now);
    CHECK(s["xp"]["goal"] == 40);     // XP.24: 40 for a learner who never set one
    CHECK(s["pace"] == 0);            // XP.25: no finished task yet
    CHECK(s["completion"].is_null()); // XP.26: no estimate
    CHECK(s["progress"] == 0);        // XP.27

    l.place();
    // XP.22: a lesson finished at 23:30 UTC on day 100 is on local day 101 one hour east of UTC.
    l.now = 100 + 23.5 / 24;
    l.begin(l.task("lesson", "primaries"));
    l.finish();
    const int lessonXp = l.screen["xp"];
    REQUIRE(lessonXp > 0);
    l.proceed();
    const double later = 101.01;
    CHECK(l.rt.status(later)["xp"]["today"] == 0);
    CHECK(l.rt.status(later, 1.0 / 24)["xp"]["today"] == lessonXp);
    Runtime again(l.pack);
    CHECK(again.replay(l.record, later, 1.0 / 24)["xp"]["today"] == lessonXp);

    s = l.rt.status(l.now);
    const int total = s["xp"]["total"];
    CHECK(s["xp"]["goal"] == 40);
    // XP.25: the span is the first task's local day alone, a Saturday: its XP over at least 1 weekday.
    CHECK(s["pace"] == total);
    // XP.27: one of the course's three topics learned.
    CHECK(s["progress"].get<double>() == doctest::Approx(1.0 / 3));
    // XP.26: today plus the XP still needed over the XP per day, rounded up: a later local day.
    REQUIRE(s["completion"].is_number_integer());
    CHECK(s["completion"].get<long long>() > 100);
}

TEST_CASE("runtime: the learner sets the daily goal (XP.24)")
{
    Learner l;
    CHECK_THROWS_AS(l.rt.set({{"goal", 25}}, l.now), std::invalid_argument); // enrol first
    l.place();
    const json s = l.rt.status(l.now);
    const int today = s["xp"]["today"];
    REQUIRE(today > 0);
    REQUIRE(today < 15);
    CHECK(s["xp"]["goal"] == 40); // XP.24: 40 until set
    CHECK(s["xp"]["goalMet"] == false);
    const json menuBefore = l.rt.menu(l.now);

    // XP.24: a goal at or under today's XP shows as met, at once.
    json after = l.rt.set({{"goal", today}}, l.now);
    l.keep(l.rt.screen(l.now));
    CHECK(after["xp"]["goal"] == today);
    CHECK(after["xp"]["goalMet"] == true);
    CHECK(!after.contains("issue"));
    // XP.24: meeting the goal changes no teaching decision.
    CHECK(l.rt.menu(l.now) == menuBefore);

    // XP.24: a goal of 0 (or not a whole number) is refused; nothing is recorded.
    const size_t lines = l.record.size();
    for (const json &bad : {json(0), json(-5), json(2.5), json("ten")}) {
        after = l.rt.set({{"goal", bad}}, l.now);
        CHECK(after.contains("issue"));
        CHECK(after["xp"]["goal"] == today);
    }
    l.keep(l.rt.screen(l.now));
    CHECK(l.record.size() == lines);
    // XP.24: 15 and 200 are accepted, and the record keeps the last.
    CHECK(l.rt.set({{"goal", 15}}, l.now)["xp"]["goal"] == 15);
    CHECK(l.rt.set({{"goal", 200}}, l.now)["xp"]["goal"] == 200);
    l.keep(l.rt.screen(l.now));
    CHECK(events(l, "goal").size() == 3);
    Runtime again(l.pack);
    const json replayed = again.replay(l.record, l.now);
    CHECK(replayed["xp"]["goal"] == 200);
    CHECK(replayed["xp"]["goalMet"] == false);
    CHECK_THROWS_AS(l.rt.set({{"colour", "red"}}, l.now), std::invalid_argument);
}

TEST_CASE("runtime: opting out of leagues and back in keeps the tier (XP.29, XP.30, XP.31)")
{
    Learner l;
    l.place();
    // XP.29, XP.30: a new learner takes part, in tier 1, and leads a league of one.
    json s = l.rt.status(l.now);
    const int week = s["league"]["weekXp"];
    CHECK(week == s["xp"]["total"]); // XP.31: all of it earned this week
    CHECK(s["league"]["takingPart"] == true);
    CHECK(s["league"]["tier"] == 1);
    REQUIRE(s["league"]["leaderboard"].size() == 1);
    CHECK(s["league"]["leaderboard"][0] == json{{"you", true}, {"weekXp", week}, {"rank", 1}});

    // XP.31: other members, as the front end gives them, listed highest first with their rank.
    const json others = {{{"name", "Ada"}, {"weekXp", week + 10}}, {{"name", "Bo"}, {"weekXp", week}}};
    s = l.rt.status(l.now, 0, others);
    const json board = s["league"]["leaderboard"];
    REQUIRE(board.size() == 3);
    CHECK(board[0] == json{{"name", "Ada"}, {"weekXp", week + 10}, {"rank", 1}});
    CHECK(board[1]["you"] == true);
    CHECK(board[1]["rank"] == 2);
    CHECK(board[2] == json{{"name", "Bo"}, {"weekXp", week}, {"rank", 2}});

    // XP.29: opted out, the learner is on no leaderboard and keeps the tier.
    s = l.rt.set({{"leagues", false}}, l.now);
    CHECK(s["league"] == json{{"takingPart", false}, {"tier", 1}});
    CHECK(l.rt.status(l.now, 0, others)["league"] == json{{"takingPart", false}, {"tier", 1}});
    l.keep(l.rt.screen(l.now));
    Runtime again(l.pack);
    CHECK(again.replay(l.record, l.now)["league"]["takingPart"] == false);

    // XP.30: opting back in mid-week joins with the whole week XP.
    s = l.rt.set({{"leagues", true}}, l.now);
    CHECK(s["league"]["takingPart"] == true);
    CHECK(s["league"]["weekXp"] == week);
    l.keep(l.rt.screen(l.now));
    CHECK(events(l, "leagues").size() == 2);
    // Asking for what already holds records nothing.
    l.rt.set({{"leagues", true}}, l.now);
    l.keep(l.rt.screen(l.now));
    CHECK(events(l, "leagues").size() == 2);
}

TEST_CASE("runtime: last week's league settles from the members given (XP.30, XP.32, XP.33)")
{
    Learner l;
    l.place(); // day 100, a Saturday, in the week starting on Monday, day 95
    const int week = l.rt.status(l.now)["league"]["weekXp"];
    REQUIRE(week > 0);
    const json menuBefore = l.rt.menu(103);

    // XP.32: a league of one settles with no move, and nothing is recorded.
    l.now = 103;
    json s = l.rt.settle(json::array(), l.now);
    l.keep(l.rt.screen(l.now));
    CHECK(s["league"]["tier"] == 1);
    CHECK(events(l, "league-settled").empty());

    // XP.32: n = 4, k = 1: the learner alone near the top, with XP, moves up one tier.
    const json others = {{{"name", "A"}, {"weekXp", 0}}, {{"name", "B"}, {"weekXp", 0}}, {{"name", "C"}, {"weekXp", 0}}};
    s = l.rt.settle(others, l.now);
    l.keep(l.rt.screen(l.now));
    CHECK(s["league"]["tier"] == 2);
    const auto settled = events(l, "league-settled");
    REQUIRE(settled.size() == 1);
    CHECK(settled[0]["week"] == 95);
    CHECK(settled[0]["weekXp"] == week);
    CHECK(settled[0]["others"] == json{0, 0, 0});
    CHECK(settled[0]["tier"] == 2);
    // A week settles once.
    s = l.rt.settle(others, l.now);
    CHECK(s.contains("issue"));
    CHECK(s["league"]["tier"] == 2);
    // XP.33: leagues change no teaching decision.
    CHECK(l.rt.menu(l.now) == menuBefore);

    // The replayed learner is in the same tier.
    Runtime again(l.pack);
    CHECK(again.replay(l.record, l.now)["league"]["tier"] == 2);

    // XP.32: the next week, with no XP against three who earned some, the learner moves down.
    l.now = 110;
    const json busy = {{{"weekXp", 50}}, {{"weekXp", 40}}, {{"weekXp", 30}}};
    CHECK(l.rt.settle(busy, l.now)["league"]["tier"] == 1);
    l.keep(l.rt.screen(l.now));

    // XP.30: an opted-out learner is not settled and keeps the tier.
    l.rt.set({{"leagues", false}}, l.now);
    l.now = 117;
    s = l.rt.settle(others, l.now);
    CHECK(s.contains("issue"));
    CHECK(s["league"] == json{{"takingPart", false}, {"tier", 1}});
    CHECK_THROWS_AS(l.rt.settle(json{{"weekXp", 3}}, l.now), std::invalid_argument);
}

// --- Course sequences ------------------------------------------------------------------------

namespace {

/** tests/fixtures/sequence: test.sequence {zeros, ones} → .two {twos, threes} → .three {fours}, promotion-only. */
json sequencePack()
{
    return omalearn::buildPack(fixture::package(std::filesystem::path(FIXTURE_DIR).parent_path() / "sequence"));
}

json courseRow(const json &status, const std::string &id)
{
    for (const json &c : status["courses"])
        if (c["id"] == id)
            return c;
    throw std::runtime_error("no course " + id);
}

std::string enrolledIn(const json &status)
{
    for (const json &c : status["courses"])
        if (c["enrolled"] == true)
            return c["id"];
    return "";
}

} // namespace

TEST_CASE("runtime: the package's courses in status; a promotion-only one cannot be chosen (GRAPH.37, GRAPH.38, GRAPH.40)")
{
    Learner l({{"seed", 7}}, sequencePack());
    json s = l.rt.status(l.now);
    REQUIRE(s["courses"].size() == 3);
    CHECK(s["courses"][0] == json{{"id", "test.sequence"}, {"title", "Typing small numbers (test course)"}, {"enrolled", false},
                                  {"promotionOnly", false}, {"holisticAllowed", true}, {"holistic", false},
                                  {"complete", false}, {"topics", {"zeros", "ones"}}, {"gravity", json::array()},
                                  {"testPrep", false}, {"next", "test.sequence.two"},
                                  {"exams", {{"final", false}, {"midterms", json::array()}, {"window", nullptr},
                                             {"reviewPeriod", false}, {"finalPassed", false}}}}); // SEL.29, QUIZ.39: off for a new learner
    CHECK(courseRow(s, "test.sequence.three")["promotionOnly"] == true);
    CHECK(courseRow(s, "test.sequence.three")["holisticAllowed"] == false);
    // GRAPH.38: refused with an issue, and nothing recorded.
    s = l.keep(l.rt.set({{"course", "test.sequence.three"}}, l.now));
    CHECK(s.contains("issue"));
    CHECK(l.record.empty());
    CHECK_THROWS_AS(l.rt.set({{"course", "nowhere"}}, l.now), std::invalid_argument);
    // A one-course pack lists itself.
    Learner one;
    CHECK(one.rt.status(one.now)["courses"].size() == 1);
}

TEST_CASE("runtime: choosing a course enrols, owes its first diagnostic, and replays (GRAPH.38, PLACE.5)")
{
    Learner l({{"seed", 7}}, sequencePack());
    json s = l.keep(l.rt.set({{"course", "test.sequence.two"}}, l.now));
    CHECK(s["enrolled"] == true);
    CHECK(enrolledIn(s) == "test.sequence.two");
    CHECK(s["placing"] == true); // PLACE.5
    REQUIRE(events(l, "course").size() == 1);
    CHECK(events(l, "course")[0]["course"] == "test.sequence.two");
    l.place();
    CHECK(!l.task("lesson", "ones").is_null()); // a foundation of the course
    CHECK(l.task("lesson", "zeros").is_null()); // in the course below, and holistic mode is off
    Runtime again(l.pack, {{"seed", 7}});
    again.replay(l.record, l.now);
    CHECK(enrolledIn(again.status(l.now)) == "test.sequence.two");
    // A record naming a course the package does not have is refused.
    std::vector<std::string> wrong = l.record;
    for (std::string &line : wrong)
        if (json e = json::parse(line); e.value("type", "") == "course") {
            e["course"] = "nowhere";
            line = e.dump();
        }
    Runtime other(l.pack, {{"seed", 7}});
    CHECK_THROWS(other.replay(wrong, l.now));
}

TEST_CASE("runtime: finishing a course promotes at once, and the summary says so (GRAPH.37, PLACE.5)")
{
    Learner l({{"seed", 7}}, sequencePack());
    l.place();
    l.learn("zeros");
    CHECK(enrolledIn(l.rt.status(l.now)) == "test.sequence");
    const json t = l.await("lesson", "ones");
    REQUIRE(!t.is_null());
    l.begin(t);
    l.finish();
    CHECK(l.screen["promoted"] == json{{"id", "test.sequence.two"}, {"title", "Typing twos and threes (test course)"}});
    l.proceed();
    json s = l.rt.status(l.now);
    CHECK(enrolledIn(s) == "test.sequence.two");
    CHECK(courseRow(s, "test.sequence")["complete"] == true);
    CHECK(s["placing"] == false); // PLACE.5: promotion starts no diagnostic
    CHECK(s["taught"] == 2);      // the new course's topics
    CHECK(events(l, "course").empty()); // derived on replay, not recorded
    Runtime again(l.pack, {{"seed", 7}});
    again.replay(l.record, l.now);
    CHECK(enrolledIn(again.status(l.now)) == "test.sequence.two");
    // Choosing the complete first course again promotes straight back.
    s = l.keep(l.rt.set({{"course", "test.sequence"}}, l.now));
    CHECK(enrolledIn(s) == "test.sequence.two");
}

TEST_CASE("runtime: holistic mode on and off, recorded per course (GRAPH.40)")
{
    Learner l({{"seed", 7}}, sequencePack());
    l.keep(l.rt.set({{"course", "test.sequence.two"}}, l.now));
    l.place();
    json s = l.keep(l.rt.set({{"holistic", true}}, l.now));
    CHECK(courseRow(s, "test.sequence.two")["holistic"] == true);
    CHECK(!l.task("lesson", "zeros").is_null()); // SEL.5: a holistic topic is a lesson candidate
    REQUIRE(events(l, "holistic").size() == 1);
    CHECK(events(l, "holistic")[0]["course"] == "test.sequence.two");
    CHECK(events(l, "holistic")[0]["on"] == true);
    l.keep(l.rt.set({{"holistic", true}}, l.now)); // no change, nothing recorded
    CHECK(events(l, "holistic").size() == 1);
    Runtime again(l.pack, {{"seed", 7}});
    again.replay(l.record, l.now);
    CHECK(courseRow(again.status(l.now), "test.sequence.two")["holistic"] == true);
    s = l.keep(l.rt.set({{"holistic", false}}, l.now));
    CHECK(courseRow(s, "test.sequence.two")["holistic"] == false);
    CHECK(l.task("lesson", "zeros").is_null());
    CHECK_THROWS_AS(l.rt.set({{"holistic", "yes"}}, l.now), std::invalid_argument);
}

TEST_CASE("runtime: a course marked not holistic refuses the mode (GRAPH.40)")
{
    // Promoted along to the third course, which has no holistic mode.
    Learner l({{"seed", 7}}, sequencePack());
    l.place();
    // Each lesson as it comes; reviews that come due on the way are done first.
    for (int guard = 0; guard < 40 && enrolledIn(l.rt.status(l.now)) != "test.sequence.three"; ++guard) {
        json t = l.task("lesson");
        if (t.is_null())
            t = l.task("review");
        if (t.is_null()) {
            l.now += 1;
            continue;
        }
        l.begin(t);
        l.finish();
        l.proceed();
    }
    REQUIRE(enrolledIn(l.rt.status(l.now)) == "test.sequence.three");
    const json s = l.keep(l.rt.set({{"holistic", true}}, l.now));
    CHECK(s.contains("issue"));
    CHECK(events(l, "holistic").empty());
}

TEST_CASE("runtime: switching course pauses the diagnostic, and waits for an open lesson (PLACE.33)")
{
    Learner l({{"seed", 7}}, sequencePack());
    l.begin({{"kind", "placement"}});
    REQUIRE(l.screen["kind"] == "placement-question");
    l.answer({{"dontKnow", true}});
    json s = l.keep(l.rt.set({{"course", "test.sequence.two"}}, l.now));
    CHECK(enrolledIn(s) == "test.sequence.two");
    CHECK(l.rt.screen(l.now)["kind"] == "menu");
    l.place(); // the second course's own first diagnostic
    l.keep(l.rt.set({{"course", "test.sequence"}}, l.now));
    CHECK(!l.task("placement").is_null()); // the first one goes on where it stopped
    // An open lesson is finished first.
    Learner m({{"seed", 7}}, sequencePack());
    m.place();
    m.begin(m.await("lesson", "zeros"));
    s = m.keep(m.rt.set({{"course", "test.sequence.two"}}, m.now));
    CHECK(s.contains("issue"));
    CHECK(enrolledIn(s) == "test.sequence");
}
