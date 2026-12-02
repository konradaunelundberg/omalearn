// Conformance tests for reference mode, looking back in a lesson and content flags, driven
// through the runtime: what can be opened where, what it shows, and that none of it changes the
// learner. Each case names the statements it checks.
#include "doctest.h"

#include <omalearn/course.h>
#include <omalearn/runtime.h>

#include <algorithm>
#include <string>
#include <vector>

using nlohmann::json;
using omalearn::Runtime;

namespace {

/** One knowledge point of a made-up topic: its example, and four questions that say their answers. */
std::string point(const std::string &topic, int k, const std::string &keys)
{
    const std::string id = topic + std::to_string(k);
    std::string y = "  - id: k" + std::to_string(k) + "\n    title: Point " + std::to_string(k + 1) + "\n";
    if (!keys.empty())
        y += "    keyPrerequisites: [" + keys + "]\n";
    y += "    explanation: How point " + std::to_string(k + 1) + " of " + topic + " goes.\n";
    y += "    example: {problem: Type " + std::to_string(k) + "., steps: [{text: Press it.}], answer: '" + std::to_string(k) + "'}\n";
    y += "    items:\n";
    for (int i = 0; i < 4; ++i) {
        const std::string n = std::to_string(100 * (k + 1) + i);
        y += "      - {id: " + id + "i" + std::to_string(i) + ", kind: number, prompt: Type " + n + "., value: " + n +
             ", solution: The answer is " + n + ".}\n";
    }
    return y;
}

std::string topic(const std::string &id, const std::string &prerequisites, const std::vector<std::string> &keys)
{
    std::string y = "title: Topic " + id + "\nprerequisites: [" + prerequisites + "]\nmodule: typing\n";
    y += "intro: The introduction to " + id + ".\nknowledgePoints:\n";
    for (size_t k = 0; k < keys.size(); ++k)
        y += point(id, int(k), keys[k]);
    return y + "provenance: {draftedBy: human, sources: [], reviewedBy: [tests]}\n";
}

/**
 * ones -> twos -> threes <- nines. The lesson on threes has three KPs keyed to twos, to ones (an
 * ancestor through twos) and to nines (GRAPH.15, GRAPH.17).
 */
json referencePack()
{
    omalearn::PackageFiles files;
    files["course.yaml"] = "format: 2\nid: test.reference\nversion: 1.0.0\ntitle: Reading back (test course)\n"
                           "language: en\nauthors: [OmaLearn tests]\nlicence: CC0-1.0\n"
                           "topics: [ones, twos, nines, threes]\n";
    files["topics/ones.yaml"] = topic("ones", "", {""});
    files["topics/nines.yaml"] = topic("nines", "", {""});
    files["topics/twos.yaml"] = topic("twos", "ones", {"ones"});
    files["topics/threes.yaml"] = topic("threes", "twos, nines", {"twos", "ones", "nines"});
    return omalearn::buildPack(files);
}

/** A learner at a front end: shows screens, answers, and keeps the record. */
struct Learner
{
    Runtime rt{referencePack(), {{"seed", 5}}};
    double now = 100;
    std::vector<std::string> record;
    json screen;

    Learner() { screen = rt.screen(now); }

    json keep(json s)
    {
        for (std::string &line : rt.takeEvents())
            record.push_back(line);
        screen = s;
        return s;
    }
    json begin(const json &task) { return keep(rt.begin(task, now)); }
    json answer(const json &input)
    {
        now += 20.0 / 86400;
        return keep(rt.answer(input, now));
    }
    json proceed() { return keep(rt.proceed(now)); }
    /** An aside or a flag: no time passes, so a learner who does it and one who does not answer alike. */
    json aside(const json &input) { return keep(rt.answer(input, now)); }

    /** The right answer to the question on screen, or a wrong one. */
    json input(bool right) const
    {
        const std::string prompt = screen["item"]["prompt"];
        const std::string n = prompt.substr(5, prompt.size() - 6); // "Type <n>."
        return {{"answer", right ? n : "1"}};
    }

    void place()
    {
        begin({{"kind", "placement"}});
        for (int guard = 0; guard < 100 && screen["kind"] == "placement-question"; ++guard)
            answer({{"dontKnow", true}});
        REQUIRE(screen["kind"] == "placed");
        proceed();
    }

    json task(const std::string &kind, const std::string &topic) const
    {
        for (const json &t : rt.menu(now))
            if (t["kind"] == kind && t.value("topic", "") == topic)
                return t;
        return nullptr;
    }

    /** The task on the menu, doing what the menu offers first, a day later when it is empty, until it is there. */
    json await(const std::string &kind, const std::string &topic)
    {
        for (int step = 0; step < 40; ++step) {
            if (json t = task(kind, topic); !t.is_null())
                return t;
            const json menu = rt.menu(now);
            if (menu.empty()) {
                now += 1;
                continue;
            }
            begin(menu[0]);
            finish();
            proceed();
        }
        return nullptr;
    }

    void finish()
    {
        for (int guard = 0; guard < 100 && screen["kind"] != "summary"; ++guard) {
            if (screen["kind"] == "question")
                answer(input(true));
            else
                proceed();
        }
        REQUIRE(screen["kind"] == "summary");
    }

    void learn(const std::string &topic)
    {
        const json t = await("lesson", topic);
        REQUIRE(!t.is_null());
        begin(t);
        finish();
        REQUIRE(screen["passed"] == true);
        proceed();
    }

    /** Placed with nothing known, then the lessons up to the one on threes. */
    void ready()
    {
        place();
        learn("ones");
        learn("nines");
        learn("twos");
    }

    std::string state(const std::string &id) const
    {
        const json status = rt.status(now);
        for (const json &t : status["topics"])
            if (t["id"] == id)
                return t["state"];
        return "";
    }
};

std::vector<std::string> listed(const json &screen)
{
    std::vector<std::string> out;
    for (const json &p : screen["task"]["prerequisites"])
        out.push_back(p["topic"]);
    return out;
}

bool flaggable(const json &screen, const std::string &id)
{
    for (const json &f : screen.value("flags", json::array()))
        if (f["id"] == id)
            return true;
    return false;
}

/** The record without its flag events. */
std::vector<std::string> withoutFlags(const std::vector<std::string> &record)
{
    std::vector<std::string> out;
    for (const std::string &line : record)
        if (json::parse(line).value("type", "") != "flag")
            out.push_back(line);
    return out;
}

enum class Extra { None, LookBack, Reference, Flag };

/**
 * The lesson on threes answered the same way each time: KP1 right, right; KP2 wrong, right,
 * right; KP3 right, right. `extra` adds looking back, reference mode or a flag along the way.
 */
void threes(Learner &l, Extra extra)
{
    l.begin(l.await("lesson", "threes"));
    REQUIRE(l.screen["kind"] == "lesson-intro");
    int answers = 0;
    bool done = extra == Extra::None;
    for (int guard = 0; guard < 60 && l.screen["kind"] != "summary"; ++guard) {
        const std::string kind = l.screen["kind"];
        const int kp = l.screen["task"]["point"];
        if (kind == "example" && kp == 1 && extra == Extra::Flag) {
            // LES.28: a flag on KP2's worked example, with the learner's words; the same screen.
            REQUIRE(flaggable(l.screen, "threes:example:k1"));
            const json before = l.screen;
            l.aside({{"flag", {{"item", "threes:example:k1"}, {"text", "Step one skips a step."}}}});
            CHECK(l.screen == before);
            done = true;
        }
        if (kind == "question" && kp == 2 && answers == 6 && extra == Extra::LookBack) {
            // LES.9: in KP3 after an answer in it, everything earlier in the attempt.
            const json question = l.screen;
            l.aside({{"lookBack", true}});
            REQUIRE(l.screen["kind"] == "look-back");
            CHECK(l.screen["task"] == question["task"]);
            CHECK(l.screen["intro"] == "The introduction to threes.");
            REQUIRE(l.screen["points"].size() == 3);
            CHECK(l.screen["points"][1]["title"] == "Point 2");
            CHECK(l.screen["points"][1]["example"]["answer"] == "1");
            REQUIRE(l.screen["answered"].size() == 6);
            CHECK(l.screen["answered"][2]["correct"] == false);
            CHECK(l.screen["answered"][2]["response"] == "1");
            CHECK(l.screen["answered"][0]["solution"].get<std::string>().rfind("The answer is ", 0) == 0);
            CHECK_FALSE(l.screen.contains("item"));
            CHECK(flaggable(l.screen, "threes:intro"));
            CHECK(flaggable(l.screen, "threes:example:k2"));
            l.aside({{"showExample", true}}); // another aside in its place
            CHECK(l.screen["kind"] == "example");
            CHECK(l.screen["title"] == "Point 3");
            l.proceed();
            CHECK(l.screen == question); // back to the same question, still open
            done = true;
        }
        if (kind == "feedback" && kp == 1 && extra == Extra::Reference) {
            // LES.27: KP2's key prerequisite opened from the lesson, read, and closed.
            const json feedback = l.screen;
            l.aside({{"reference", "ones"}});
            REQUIRE(l.screen["kind"] == "reference");
            CHECK(l.screen["topic"] == "ones");
            CHECK(l.screen["intro"] == "The introduction to ones.");
            l.proceed();
            CHECK(l.screen == feedback);
            done = true;
        }
        if (kind == "question") {
            const bool miss = answers == 2;
            ++answers;
            l.answer(l.input(!miss));
        } else {
            l.proceed();
        }
    }
    REQUIRE(l.screen["kind"] == "summary");
    CHECK(l.screen["passed"] == true);
    CHECK(done);
    l.proceed();
}

} // namespace

TEST_CASE("LES.27, GRAPH.15: a lesson lists its direct prerequisites and the current KP's key prerequisites")
{
    Learner l;
    l.ready();
    l.begin(l.await("lesson", "threes"));
    REQUIRE(l.screen["kind"] == "lesson-intro");
    CHECK(listed(l.screen) == std::vector<std::string>{"twos", "nines"}); // KP1's key is twos, listed already
    CHECK(l.screen["task"]["prerequisites"][1]["title"] == "Topic nines");
    l.proceed();
    REQUIRE(l.screen["kind"] == "example");
    l.proceed();
    for (int i = 0; i < 2; ++i) {
        REQUIRE(l.screen["kind"] == "question");
        l.answer(l.input(true));
        l.proceed();
    }
    // KP2 is keyed to ones, an ancestor through twos.
    REQUIRE(l.screen["task"]["point"] == 1);
    CHECK(listed(l.screen) == std::vector<std::string>{"twos", "nines", "ones"});

    // Opening one shows its introduction and every KP's worked example, and no question.
    const json under = l.screen;
    const size_t lines = l.record.size();
    l.aside({{"reference", "ones"}});
    REQUIRE(l.screen["kind"] == "reference");
    CHECK(l.screen["title"] == "Topic ones");
    CHECK(l.screen["intro"] == "The introduction to ones.");
    REQUIRE(l.screen["points"].size() == 1);
    CHECK(l.screen["points"][0]["explanation"] == "How point 1 of ones goes.");
    CHECK(l.screen["points"][0]["example"]["answer"] == "0");
    CHECK_FALSE(l.screen.contains("item"));
    CHECK(l.screen["task"]["kind"] == "lesson");
    CHECK(l.rt.active()["stage"] == "example"); // starts no attempt, and is not saved
    l.proceed();
    CHECK(l.screen == under);
    CHECK(l.record.size() == lines); // nothing recorded

    // A topic neither listed nor learned does not open: here, the lesson's own topic.
    l.aside({{"reference", "threes"}});
    CHECK(l.screen.contains("issue"));
    CHECK(l.screen["kind"] == "example");
    l.aside({{"reference", "no-such-topic"}});
    CHECK(l.screen.contains("issue"));
    CHECK(l.record.size() == lines);
}

TEST_CASE("LES.27, G-LES.10: from the menu a learned topic opens in reference mode, one not learned does not")
{
    Learner l;
    l.place();
    REQUIRE(l.screen["kind"] == "menu");
    const size_t lines = l.record.size();
    l.aside({{"reference", "ones"}}); // not learned
    CHECK(l.screen["kind"] == "menu");
    CHECK(l.screen.contains("issue"));
    l.learn("ones");
    REQUIRE(l.state("ones") == "learned");
    const json menu = l.rt.screen(l.now);
    const size_t after = l.record.size();
    l.aside({{"reference", "ones"}});
    REQUIRE(l.screen["kind"] == "reference");
    CHECK(l.screen["title"] == "Topic ones");
    CHECK_FALSE(l.screen.contains("task"));
    CHECK_FALSE(l.screen.contains("flags")); // LES.28: flags are sent from lessons
    CHECK(l.rt.screen(l.now) == l.screen);
    CHECK_THROWS_AS(l.rt.begin(menu["tasks"][0], l.now), std::invalid_argument); // close it first
    CHECK_THROWS_AS(l.rt.answer({{"flag", {{"item", "ones:intro"}, {"text", "x"}}}}, l.now), std::invalid_argument);
    l.proceed();
    CHECK(l.screen == menu);
    CHECK(l.record.size() == after);
    CHECK(lines < after);
}

TEST_CASE("LES.27: reference mode does not open during a diagnostic")
{
    Learner l;
    l.begin({{"kind", "placement"}});
    REQUIRE(l.screen["kind"] == "placement-question");
    CHECK_THROWS_AS(l.rt.answer({{"reference", "ones"}}, l.now), std::invalid_argument);
    CHECK_THROWS_AS(l.rt.answer({{"lookBack", true}}, l.now), std::invalid_argument);
    CHECK_THROWS_AS(l.rt.answer({{"flag", {{"item", "ones:intro"}, {"text", "x"}}}}, l.now), std::invalid_argument);
    CHECK(l.rt.screen(l.now)["kind"] == "placement-question");
}

TEST_CASE("LES.9, LES.7: looking back in a lesson shows everything earlier in the attempt and changes nothing")
{
    Learner looked, plain;
    looked.ready();
    plain.ready();
    threes(looked, Extra::LookBack);
    threes(plain, Extra::None);
    CHECK(looked.record == plain.record);
    CHECK(looked.rt.status(looked.now) == plain.rt.status(plain.now));
}

TEST_CASE("LES.27: opening a prerequisite in reference mode changes no outcome, credit, schedule or XP")
{
    Learner looked, plain;
    looked.ready();
    plain.ready();
    threes(looked, Extra::Reference);
    threes(plain, Extra::None);
    CHECK(looked.record == plain.record);
    CHECK(looked.rt.status(looked.now) == plain.rt.status(plain.now));
}

TEST_CASE("LES.28, G-LES.11, CONT.20: a flag is kept naming the content and the learner's words, and changes nothing else")
{
    Learner flagged, plain;
    flagged.ready();
    plain.ready();
    threes(flagged, Extra::Flag);
    threes(plain, Extra::None);

    std::vector<json> flags;
    for (const std::string &line : flagged.record)
        if (const json e = json::parse(line); e.value("type", "") == "flag")
            flags.push_back(e);
    REQUIRE(flags.size() == 1);
    CHECK(flags[0]["item"] == "threes:example:k1");
    CHECK(flags[0]["text"] == "Step one skips a step.");
    CHECK(flags[0].contains("at"));

    // The attempt's outcome, the topic's credit and schedule, and XP are the same.
    CHECK(withoutFlags(flagged.record) == plain.record);
    CHECK(flagged.rt.status(flagged.now) == plain.rt.status(plain.now));
    // The record replays to the same learner, the flag included.
    Runtime again(referencePack());
    CHECK(again.replay(flagged.record, flagged.now) == plain.rt.status(plain.now));
}

TEST_CASE("LES.28: a flag names content on the screen and carries the learner's words")
{
    Learner l;
    l.ready();
    l.begin(l.await("lesson", "threes"));
    REQUIRE(l.screen["kind"] == "lesson-intro");
    REQUIRE(l.screen["flags"].size() == 1);
    CHECK(l.screen["flags"][0]["about"] == "intro");
    const size_t lines = l.record.size();
    l.aside({{"flag", {{"item", "threes:example:k0"}, {"text", "Unclear."}}}}); // not on this screen
    CHECK(l.screen.contains("issue"));
    l.aside({{"flag", {{"item", "threes:intro"}, {"text", "  "}}}}); // no words
    CHECK(l.screen.contains("issue"));
    CHECK(l.record.size() == lines);
    l.proceed();
    l.proceed();
    REQUIRE(l.screen["kind"] == "question");
    const std::string item = l.screen["item"]["id"];
    CHECK(flaggable(l.screen, "threes:question:" + item));
    l.answer(l.input(true));
    REQUIRE(l.screen["kind"] == "feedback");
    CHECK(flaggable(l.screen, "threes:question:" + item));
    CHECK(flaggable(l.screen, "threes:solution:" + item));
    const size_t answered = l.record.size();
    l.aside({{"flag", {{"item", "threes:solution:" + item}, {"text", "Say why."}}}});
    CHECK(l.screen["kind"] == "feedback");
    CHECK_FALSE(l.screen.contains("issue"));
    REQUIRE(l.record.size() == answered + 1);
    CHECK(json::parse(l.record.back())["type"] == "flag");

    // A prerequisite opened in reference mode inside the lesson can be flagged too.
    l.aside({{"reference", "twos"}});
    CHECK(flaggable(l.screen, "twos:intro"));
    CHECK(flaggable(l.screen, "twos:example:k0"));
}

TEST_CASE("LES.8: the solution stays on screen until the learner goes on")
{
    Learner l;
    l.ready();
    l.begin(l.await("lesson", "threes"));
    l.proceed();
    l.proceed();
    REQUIRE(l.screen["kind"] == "question");
    l.answer(l.input(false));
    REQUIRE(l.screen["kind"] == "feedback");
    const json feedback = l.screen;
    CHECK_FALSE(feedback["solution"].get<std::string>().empty());
    CHECK(l.rt.screen(l.now + 2) == feedback); // however long it takes
    CHECK_THROWS_AS(l.rt.answer(l.input(true), l.now + 2), std::invalid_argument);
    l.now += 2;
    l.proceed();
    CHECK(l.screen["kind"] == "question");
}

TEST_CASE("REV.10, LES.27: a review opens learned topics in reference mode, not lessons ahead")
{
    Learner l;
    l.ready();
    json review;
    for (int day = 0; day < 60 && review.is_null(); ++day) {
        l.now += 1;
        review = l.task("review", "ones");
    }
    REQUIRE(!review.is_null());
    l.begin(review);
    REQUIRE(l.screen["kind"] == "question");
    const json question = l.screen;
    l.aside({{"reference", "twos"}}); // learned
    CHECK(l.screen["kind"] == "reference");
    l.aside({{"openLesson", true}}); // the review's own topic, in its place
    CHECK(l.screen["topic"] == "ones");
    l.proceed();
    CHECK(l.screen == question);
    l.aside({{"reference", "threes"}}); // not learned, and not listed: a review lists none
    CHECK(l.screen.contains("issue"));
    CHECK_THROWS_AS(l.rt.answer({{"lookBack", true}}, l.now), std::invalid_argument); // lessons only
    CHECK_THROWS_AS(l.rt.answer({{"flag", {{"item", "ones:intro"}, {"text", "x"}}}}, l.now), std::invalid_argument);
}
