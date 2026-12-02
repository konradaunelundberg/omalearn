// Conformance tests for reviews across graphs (REP.7, SEL.8, G-REP.11) and the knowledge
// profile's shading (REP.27). Whole sessions go through the runtime's JSON boundary: the learner
// studies the colours course (one graph) after learning in the rectangles course (another).
#include "doctest.h"
#include "fixture.h"
#include "session.h"

#include <omalearn/runtime.h>

#include <string>
#include <vector>

using nlohmann::json;
using omalearn::Runtime;
using namespace session;

namespace {

const std::string RECTANGLES = "test.rectangles";
const std::string COLOURS = "test.colours";

/** A learner in the rectangles course, starting at day 100. */
struct Rectangles : Learner
{
    /** Has learned `area`. */
    Rectangles() : Learner({{"seed", 3}}, fixture::contrastPack())
    {
        place();
        learn("area");
    }
};

json graphsOf(const Learner &b, const std::vector<std::string> &more = {})
{
    std::vector<std::string> record = b.record;
    record.insert(record.end(), more.begin(), more.end());
    return json::array({{{"course", RECTANGLES}, {"pack", b.pack}, {"record", record}}});
}

/** The colours learner, with the rectangles graph beside the course. */
struct Colours : Learner
{
    explicit Colours(const Learner &b)
    {
        otherPacks[RECTANGLES] = b.pack;
        rt.otherGraphs(graphsOf(b));
        screen = rt.screen(now);
    }
};

/** The menu's review of `topic` from the rectangles graph, or null. */
json otherReview(const Learner &a, const std::string &topic)
{
    for (const json &t : a.rt.menu(a.now))
        if (t["kind"] == "review" && t.value("course", "") == RECTANGLES && t["topic"] == topic)
            return t;
    return nullptr;
}

json topicIn(const json &status, const std::string &id)
{
    for (const json &t : status["topics"])
        if (t["id"] == id)
            return t;
    return nullptr;
}

std::vector<json> eventsIn(const std::vector<std::string> &lines, const std::string &type)
{
    std::vector<json> out;
    for (const std::string &line : lines) {
        const json e = json::parse(line);
        if (e.value("type", "") == type)
            out.push_back(e);
    }
    return out;
}

/** The rectangles learner as their own record (and what other courses added to it) leaves them. */
json rectanglesStatus(const Learner &b, const std::vector<std::string> &more, double now)
{
    Runtime rt(b.pack);
    std::vector<std::string> record = b.record;
    record.insert(record.end(), more.begin(), more.end());
    return rt.replay(record, now);
}

} // namespace

TEST_CASE("REP.7, SEL.8: a due topic of another graph is offered and reviewed in its own graph")
{
    const Rectangles b;
    Colours a(b);
    a.place();
    a.learn("primaries");
    CHECK(otherReview(a, "area").is_null()); // not due yet: nothing to knock out

    const double dueAt = topicIn(rectanglesStatus(b, {}, a.now), "area")["dueAt"];
    a.now = dueAt + 0.5;
    const json task = otherReview(a, "area");
    REQUIRE(!task.is_null()); // SEL.8: a scheduled topic of another graph, due
    CHECK(task["courseTitle"] == "Rectangles (test course)");
    CHECK(task["xp"] == 4); // XP.6: a review's nominal XP
    CHECK(a.rt.status(a.now)["graphs"] == json::array({{{"id", RECTANGLES}, {"title", "Rectangles (test course)"},
                                                       {"due", 1}, {"missing", false}}}));

    a.begin(task);
    CHECK(a.screen["kind"] == "question");
    CHECK(a.screen["task"]["kind"] == "review");
    CHECK(a.screen["task"]["topic"] == "area");
    CHECK(a.screen["task"]["course"] == RECTANGLES);
    CHECK_THROWS_AS(a.rt.begin(task, a.now), std::invalid_argument); // one task at a time
    a.finish();
    CHECK(a.screen["passed"] == true);
    CHECK(a.screen["task"]["course"] == RECTANGLES);

    // REP.7: the review is in its own graph's record, begun from the colours menu; the colours
    // record holds no question or result of it.
    const std::vector<std::string> &more = a.otherRecords[RECTANGLES];
    REQUIRE(!eventsIn(more, "started").empty());
    CHECK(eventsIn(more, "started")[0]["task"] == "review");
    CHECK(eventsIn(more, "started")[0]["from"] == COLOURS);
    CHECK(eventsIn(more, "finished").back()["outcome"]["kind"] == "review");
    for (const char *type : {"started", "asked", "answered", "finished"})
        for (const json &e : eventsIn(a.record, type))
            CHECK(e.value("topic", "") != "area");

    a.proceed();
    CHECK(a.screen["kind"] == "menu");
    CHECK(otherReview(a, "area").is_null()); // cleared by its own review
    // Its schedule moved on in its own graph.
    const json after = topicIn(rectanglesStatus(b, more, a.now), "area");
    CHECK(after["dueAt"].get<double>() > a.now);
    CHECK(a.rt.status(a.now)["graphs"][0]["due"] == 0);
}

TEST_CASE("REP.7: no lesson or review in the enrolled graph changes another graph's schedule")
{
    const Rectangles b;
    Colours a(b);
    a.place();
    const double dueAt = topicIn(rectanglesStatus(b, {}, a.now), "area")["dueAt"];
    a.learn("primaries");
    a.now = dueAt + 0.5;
    // Whatever the colours menu offers of its own. (The other graph's due topic is in the backlog
    // too, so the review stretch of SEL.18 holds lessons back until it is reviewed.)
    int done = 0;
    for (int day = 0; day < 10; ++day, a.now += 1) {
        for (const json &t : a.rt.menu(a.now)) {
            if (t.contains("course") || t["kind"] == "quiz")
                continue;
            a.begin(t);
            a.finish();
            a.proceed();
            ++done;
            break;
        }
    }
    CHECK(done >= 1);
    CHECK(a.otherRecords.empty()); // nothing was written to the other graph's record
    // SEL.8, REP.7: no work in the colours graph knocks it out: only its own review clears it.
    CHECK(!otherReview(a, "area").is_null());
    CHECK(topicIn(rectanglesStatus(b, {}, a.now), "area")["dueAt"] == dueAt);
}

TEST_CASE("PLACE.38, G-PLACE.20, PLACE.5: a clean slate wipes the course's graph only; the other graph's reviews stay")
{
    const Rectangles b;
    Colours a(b);
    a.place();
    a.learn("primaries");
    const json h = rectanglesStatus(b, {}, a.now);
    const int xp = a.rt.status(a.now)["xp"]["total"];
    REQUIRE(a.topicStatus("primaries")["state"] == "learned");

    const json wiped = a.rt.set({{"cleanSlate", true}}, a.now);
    a.keep(a.rt.screen(a.now));
    CHECK(!wiped.contains("issue"));
    CHECK(a.topicStatus("primaries")["state"] == "not-started"); // G: unlearned, no schedule
    for (const json &t : wiped["topics"])
        CHECK(!t.contains("dueAt"));
    CHECK(wiped["xp"]["total"] == xp);                               // XP unchanged
    CHECK(a.otherRecords[RECTANGLES].empty());                       // nothing written to H
    CHECK(rectanglesStatus(b, {}, a.now)["topics"] == h["topics"]);  // H unchanged
    CHECK(a.rt.menu(a.now)[0]["kind"] == "placement");               // PLACE.5: a first diagnostic next
    CHECK(!a.rt.menu(a.now)[0].contains("refresher"));

    // H's due review is still offered beside the owed diagnostic (REP.7, SEL.8).
    a.now = topicIn(h, "area")["dueAt"].get<double>() + 0.5;
    CHECK(!otherReview(a, "area").is_null());
}

TEST_CASE("SEL.8: a topic of another graph with no schedule is never a review candidate")
{
    const Rectangles b;
    Colours a(b);
    a.place();
    for (int day = 0; day < 30; ++day) {
        a.now += 1;
        CHECK(otherReview(a, "perimeter").is_null());
        CHECK(otherReview(a, "squares").is_null());
    }
}

TEST_CASE("REP.7 (G-REP.11): a graph whose pack is missing is skipped")
{
    const Rectangles b;
    Learner a;
    a.rt.otherGraphs(json::array({{{"course", RECTANGLES}, {"pack", nullptr}, {"record", b.record}}}));
    a.place();
    a.now += 5;
    for (const json &t : a.rt.menu(a.now))
        CHECK(!t.contains("course"));
    CHECK(a.rt.status(a.now)["graphs"] ==
          json::array({{{"id", RECTANGLES}, {"title", RECTANGLES}, {"due", 0}, {"missing", true}}}));

    // A record that does not load with its pack cannot be asked about either.
    Learner c;
    c.rt.otherGraphs(json::array({{{"course", RECTANGLES}, {"pack", fixture::pack()}, {"record", b.record}}}));
    c.place();
    c.now += 5;
    CHECK(c.rt.status(c.now)["graphs"][0]["missing"] == true);

    // The pack back: its due reviews come back.
    Colours d(b);
    d.place();
    d.now += 5;
    CHECK(!otherReview(d, "area").is_null());

    CHECK_THROWS_AS(a.rt.otherGraphs(json::object()), std::invalid_argument);
}

TEST_CASE("REP.7: a restart keeps the menu and an open review from another graph")
{
    const Rectangles b;
    Colours a(b);
    a.place();
    a.learn("primaries");
    a.now = topicIn(rectanglesStatus(b, {}, a.now), "area")["dueAt"].get<double>() + 0.5;
    const double began = a.now;
    const json menu = a.rt.menu(a.now);
    a.begin(otherReview(a, "area"));
    a.answer(a.input(true));
    a.proceed();
    REQUIRE(a.screen["kind"] == "question");
    const json saved = a.rt.active();
    const json shown = a.screen;

    // The front end starts again: the other graph with what was written to it, then the record.
    Runtime again(a.pack, {{"seed", 7}});
    again.otherGraphs(graphsOf(b, a.otherRecords[RECTANGLES]));
    again.replay(a.record, a.now);
    CHECK(again.resume(saved, a.now) == shown);
    CHECK(again.takeOtherEvents() == json::object());

    // Without the save the record alone puts the review back.
    Runtime bare(a.pack, {{"seed", 7}});
    bare.otherGraphs(graphsOf(b, a.otherRecords[RECTANGLES]));
    bare.replay(a.record, a.now);
    CHECK(bare.screen(a.now)["task"]["course"] == RECTANGLES);

    // Before the review began, replay offers the same menu as the live session did (the review
    // wrote nothing to the colours record).
    Runtime before(a.pack, {{"seed", 7}});
    before.otherGraphs(graphsOf(b));
    before.replay(a.record, began);
    CHECK(before.menu(began) == menu);
}

TEST_CASE("REP.7, REV.10, LES.27: a review from another graph opens that graph's lesson beside it")
{
    const Rectangles b;
    Colours a(b);
    a.place();
    a.learn("primaries");
    a.now = topicIn(rectanglesStatus(b, {}, a.now), "area")["dueAt"].get<double>() + 0.5;
    a.begin(otherReview(a, "area"));
    REQUIRE(a.screen["kind"] == "question");
    const json question = a.screen;
    const size_t mine = a.record.size();
    const size_t theirs = a.otherRecords[RECTANGLES].size();

    // REV.10: the review's own topic, read in the graph it belongs to.
    a.answer({{"openLesson", true}});
    CHECK(a.screen["kind"] == "reference");
    CHECK(a.screen["topic"] == "area");
    CHECK(a.screen["task"]["course"] == RECTANGLES);
    CHECK(!a.screen.contains("flags")); // LES.28: flags are sent from a lesson only
    a.proceed();
    CHECK(a.screen == question);
    // LES.27: a learned topic of that graph, named by its id there.
    a.answer({{"reference", "area"}});
    CHECK(a.screen["kind"] == "reference");
    CHECK(a.screen["task"]["course"] == RECTANGLES);
    a.proceed();
    CHECK(a.screen == question);
    // LES.28: a review takes no flag, so nothing reaches either record.
    CHECK_THROWS_AS(a.rt.answer({{"flag", {{"item", "area:intro"}, {"text", "unclear"}}}}, a.now),
                    std::invalid_argument);
    a.keep(a.rt.screen(a.now));
    CHECK(a.screen == question);
    CHECK(a.record.size() == mine); // an aside is not recorded (LES.27)
    CHECK(a.otherRecords[RECTANGLES].size() == theirs);

    a.finish();
    CHECK(a.screen["passed"] == true);
}

TEST_CASE("REP.27: the knowledge profile shades each learned topic by its progress")
{
    omalearn::PackageFiles files = fixture::package();
    const std::string yaml = files["course.yaml"];
    files["course.yaml"] = yaml.substr(0, yaml.find("masteryFloor: []")) + "masteryFloor: [primaries]" +
                           yaml.substr(yaml.find("masteryFloor: []") + std::string("masteryFloor: []").size());
    Learner a({{"seed", 7}}, omalearn::buildPack(files));
    CHECK(!topicIn(a.rt.status(a.now), "secondaries").contains("progress"));
    a.place();
    a.learn("secondaries");
    const json status = a.rt.status(a.now);
    // GRAPH.33: a floor topic is shown at full mastery, with or without a schedule.
    CHECK(topicIn(status, "primaries")["progress"] == 1);
    const double progress = topicIn(status, "secondaries")["progress"];
    CHECK(progress >= 0);
    CHECK(progress < 1);
    CHECK(!topicIn(status, "mixing").contains("progress")); // not learned: no shading
    // graph() gives the same shading.
    for (const json &t : a.rt.graph()["topics"])
        CHECK(t.value("progress", json()) == topicIn(status, t["id"]).value("progress", json()));

    // It follows `reps`: passed reviews darken it.
    for (int day = 0; day < 200; ++day) {
        a.now += 1;
        if (json review = a.task("review", "secondaries"); !review.is_null()) {
            a.begin(review);
            a.finish();
            a.proceed();
        }
    }
    CHECK(topicIn(a.rt.status(a.now), "secondaries")["progress"].get<double>() > progress);
}
