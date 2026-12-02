// Conformance tests for test-prep mode and early reviews (SEL.29, SEL.30, SEL.23, GRAPH.37,
// G-SEL.13; REV.3, REV.4, REV.21, REV.23, REV.24, XP.6). Whole sessions go through the learner
// reducer (profile.h) and, for the record, the menu and the input, through the runtime's JSON
// boundary as a front end drives it. Times are in days.
#include "doctest.h"
#include "fixture.h"
#include "method_support.h"
#include "session.h"

#include <omalearn/course.h>
#include <omalearn/profile.h>
#include <omalearn/runtime.h>
#include <omalearn/schedule.h>

#include <algorithm>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

using namespace omalearn;
using namespace method;
using nlohmann::json;

namespace {

std::vector<TaskAnswer> answers(std::vector<bool> right)
{
    std::vector<TaskAnswer> out;
    for (bool r : right)
        out.push_back({r, 30});
    return out;
}

/** One learner on a package of courses, driven through the reducer. */
struct Learner
{
    Profile s;

    Learner(std::vector<TopicDef> defs, std::vector<GraphCourse> (*courses)(const Graph &))
    {
        Graph g = buildGraph(std::move(defs));
        std::vector<GraphCourse> c = courses(g);
        s = newProfile(profileCourses(std::move(g), std::move(c)));
    }

    int at(const char *id) const { return *s.course->graph.find(id); }
    void operator()(const ProfileEvent &e) { s = apply(s, e); }
    void diagnoseNothing(Day t)
    {
        (*this)(DiagnosticStarted{t});
        while (const std::optional<int> next = nextDiagnosticQuestion(s))
            (*this)(DiagnosticAnswered{{*next, false, 30, true}, t});
    }
    void lesson(const char *id, Day t) { (*this)(LessonFinished{at(id), answers({true, true}), t}); }
    void review(const char *id, std::vector<bool> right, Day t) { (*this)(ReviewFinished{at(id), answers(right), t}); }
    const Menu &menu(Day t)
    {
        (*this)(MenuAsked{t});
        return s.menu;
    }
    double memory(const char *id, Day t) const { return currentMemory(*s.schedules[std::size_t(at(id))], t); }
    bool due(const char *id, Day t) const { return isDue(*s.schedules[std::size_t(at(id))], t); }
    MenuTask early(const char *id) const { return {Offer::EarlyReview, 0, at(id)}; }
    MenuTask scheduled(const char *id) const { return {Offer::Review, 0, at(id)}; }
};

// --- A sequence of courses (GRAPH.37) ------------------------------------------------------

/** zeros, ones → twos → threes → fours, as 0: {zeros, ones} → 1: {twos, threes} → 2: {fours}, promotion-only. */
std::vector<TopicDef> sequenceDefs()
{
    return {topic("zeros"), topic("ones"), topic("twos", {w("ones", 1)}), topic("threes", {w("twos", 1)}),
            topic("fours", {w("threes", 1)})};
}

std::vector<GraphCourse> sequence(const Graph &g)
{
    const auto at = [&](const char *id) { return *g.find(id); };
    return {GraphCourse{"first", {at("zeros"), at("ones")}, {}, 1},
            GraphCourse{"second", {at("twos"), at("threes")}, {}, 2},
            GraphCourse{"third", {at("fours")}, {}, std::nullopt, true, false}};
}

// --- One course with learned topics (SEL.30) ---------------------------------------------

/**
 * Course 0 "prep" = {a, b, c, d}, with foundation f (b's prerequisite) and no next course;
 * course 1 "other" = {x}. Every topic has one KP.
 */
std::vector<TopicDef> prepDefs()
{
    return {topic("f"), topic("a"), topic("b", {w("f", 1)}), topic("c"), topic("d"), topic("x")};
}

std::vector<GraphCourse> prep(const Graph &g)
{
    const auto at = [&](const char *id) { return *g.find(id); };
    return {GraphCourse{"prep", {at("a"), at("b"), at("c"), at("d")}, {}, std::nullopt},
            GraphCourse{"other", {at("x")}, {}, std::nullopt}};
}

/** Every topic learned, at different times, so that memories differ (REP.9). */
Learner prepared()
{
    Learner l(prepDefs(), prep);
    l.diagnoseNothing(0);
    l.lesson("a", 0.05);
    l.lesson("c", 0.2);
    l.lesson("f", 0.3);
    l.lesson("x", 0.35);
    l.lesson("b", 0.4);
    l.lesson("d", 0.7);
    return l;
}

} // namespace

TEST_CASE("SEL.29, GRAPH.37: test-prep mode is off at first, and while on the complete course is not left")
{
    Learner l(sequenceDefs(), sequence);
    CHECK(l.s.testPrep == std::vector<bool>{false, false, false}); // SEL.29: off for a new learner
    l.diagnoseNothing(0);
    l(TestPrepSet{0, true});
    CHECK(l.s.testPrep[0]);
    // SEL.29: lessons are offered as usual.
    const std::vector<MenuTask> lessons = l.menu(0).lessons;
    CHECK(std::find(lessons.begin(), lessons.end(), MenuTask{Offer::Lesson, 0, l.at("zeros")}) != lessons.end());
    l.lesson("zeros", 0.1);
    l.lesson("ones", 0.2);
    l.menu(1);
    CHECK(l.s.enrolled == 0); // GRAPH.37: complete and naming a next course, but held
    // Switched off by the learner, promotion follows at once.
    l(TestPrepSet{0, false});
    CHECK(l.s.enrolled == 1);
    CHECK_FALSE(l.s.diagnosticDue); // PLACE.5: promotion, so no diagnostic
}

TEST_CASE("SEL.29, GRAPH.37: switched on for a course before choosing it, the learner stays there")
{
    Learner l(sequenceDefs(), sequence);
    l.diagnoseNothing(0);
    l.lesson("zeros", 0.1);
    l.lesson("ones", 0.2);
    REQUIRE(l.s.enrolled == 1);
    // Without test-prep mode, choosing the complete first course promotes at once.
    l(CourseChosen{0});
    CHECK(l.s.enrolled == 1);
    // Switched on for that course (not the enrolled one) first, it holds.
    l(TestPrepSet{0, true});
    CHECK(l.s.enrolled == 1);
    CHECK(l.s.testPrep[0]);
    l(CourseChosen{0});
    CHECK(l.s.enrolled == 0);
    l.menu(2);
    CHECK(l.s.enrolled == 0);
}

TEST_CASE("SEL.29, GRAPH.38: a promotion-only course is switchable only once the learner is in it")
{
    Learner l(sequenceDefs(), sequence);
    l.diagnoseNothing(0);
    CHECK_FALSE(testPrepSwitchable(l.s, 2));
    l(TestPrepSet{2, true}); // refused: the learner could not choose it
    CHECK_FALSE(l.s.testPrep[2]);
    CHECK(testPrepSwitchable(l.s, 1));
    CHECK_THROWS(l(TestPrepSet{7, true}));
    // Held along the way: on for the second course, promotion from the first stops there.
    l(TestPrepSet{1, true});
    l.lesson("zeros", 0.1);
    l.lesson("ones", 0.2);
    REQUIRE(l.s.enrolled == 1);
    l.lesson("twos", 1.2);
    l.lesson("threes", 2.2);
    l.menu(3);
    CHECK(l.s.enrolled == 1);
    l(TestPrepSet{1, false});
    CHECK(l.s.enrolled == 2);
    CHECK(testPrepSwitchable(l.s, 2)); // the learner is in it now
    l(TestPrepSet{2, true});
    CHECK(l.s.testPrep[2]);
}

TEST_CASE("SEL.30, G-SEL.13: early reviews of the course's own topics fill free review places, lowest memory first")
{
    Learner l = prepared();
    const Day now = 0.9;
    // Nothing is due; memories differ, and f and x (not the course's own) are lower than b.
    for (const char *id : {"a", "b", "c", "d", "f", "x"})
        REQUIRE_FALSE(l.due(id, now));
    REQUIRE(l.memory("a", now) < l.memory("c", now));
    REQUIRE(l.memory("c", now) < l.memory("b", now));
    REQUIRE(l.memory("b", now) < l.memory("d", now));
    REQUIRE(l.memory("x", now) < l.memory("b", now));
    REQUIRE(l.memory("f", now) < l.memory("b", now));

    // SEL.23, G-SEL.9: mode off, course finished, nothing due: nothing is offered.
    CHECK(l.menu(now).reviews.empty());
    CHECK(l.menu(now).lessons.empty());

    l(TestPrepSet{0, true});
    // SEL.30: A, C, B in that order; a foundation (f) or another course's topic (x) never.
    CHECK(l.menu(now).reviews == std::vector<MenuTask>{l.early("a"), l.early("c"), l.early("b")});
    CHECK(l.menu(now).lessons.empty());

    // SEL.22, SEL.30: once a topic is due it is no early review: it becomes the backlog's review,
    // taking the first place, and two early reviews follow.
    const Day later = dueAt(*l.s.schedules[std::size_t(l.at("a"))]) + 0.01;
    REQUIRE(l.due("a", later));
    for (const char *id : {"b", "c", "d", "f", "x"})
        REQUIRE_FALSE(l.due(id, later));
    REQUIRE(l.memory("c", later) < l.memory("b", later));
    REQUIRE(l.memory("b", later) < l.memory("d", later));
    CHECK(l.menu(later).reviews == std::vector<MenuTask>{l.scheduled("a"), l.early("c"), l.early("b")});

    // Mode off: the early reviews go; the backlog's review stays.
    l(TestPrepSet{0, false});
    CHECK(l.menu(later).reviews == std::vector<MenuTask>{l.scheduled("a")});
}

TEST_CASE("SEL.30, SEL.22: early reviews stay on the menu while they are candidates, and one taken leaves it")
{
    Learner l = prepared();
    l(TestPrepSet{0, true});
    REQUIRE(l.menu(0.9).reviews == std::vector<MenuTask>{l.early("a"), l.early("c"), l.early("b")});
    // REV.4, SEL.19: an early review is an ordinary review: it counts among the reviews since the last lesson.
    l.review("c", {true, true, true}, 0.91);
    CHECK(l.s.reviewsSinceLesson == 1);
    // C, just reviewed, is now fresher than D: A and B are kept, D takes the free place.
    REQUIRE(l.memory("d", 0.92) < l.memory("c", 0.92));
    CHECK(l.menu(0.92).reviews == std::vector<MenuTask>{l.early("a"), l.early("b"), l.early("d")});
}

TEST_CASE("REV.21, REP.15: an early review is priced as an early event")
{
    Learner early = prepared(), onTime = prepared();
    early(TestPrepSet{0, true});
    const Schedule before = *early.s.schedules[std::size_t(early.at("d"))];
    REQUIRE(early.menu(0.9).reviews.size() == 3);
    REQUIRE_FALSE(early.due("d", 1.0));
    early.review("d", {true, true, true}, 1.0);
    onTime.review("d", {true, true, true}, dueAt(before));
    const double earlyRise = early.s.schedules[std::size_t(early.at("d"))]->reps - before.reps;
    const double onTimeRise = onTime.s.schedules[std::size_t(onTime.at("d"))]->reps - before.reps;
    CHECK(earlyRise > 0);          // partial credit, not zero
    CHECK(earlyRise < onTimeRise); // but less than in full
}

TEST_CASE("REV.24, REV.23: a failed early review never brings back the lesson, and holds the topic 24 hours")
{
    Learner l = prepared();
    l(TestPrepSet{0, true});
    REQUIRE(l.menu(0.9).reviews == std::vector<MenuTask>{l.early("a"), l.early("c"), l.early("b")});
    l.review("c", {false, false, false}, 0.91);
    CHECK(l.s.schedules[std::size_t(l.at("c"))].has_value()); // still learned
    CHECK(l.s.reviewsSinceLesson == 1);
    const Menu &m = l.menu(0.92);
    CHECK(m.lessons.empty()); // no lesson on C comes back
    CHECK(std::none_of(m.added.begin(), m.added.end(), [&](const MenuTask &t) { return t.topic == l.at("c"); }));
    // REV.23: no new early review on C until 24 hours after its last answer.
    CHECK(std::none_of(m.reviews.begin(), m.reviews.end(), [&](const MenuTask &t) { return t.topic == l.at("c"); }));
}

// --- Through the runtime ---------------------------------------------------------------------

namespace {

json courseRow(const json &status, const std::string &id)
{
    for (const json &c : status["courses"])
        if (c["id"] == id)
            return c;
    FAIL("no course " << id);
    return nullptr;
}

/** tests/fixtures/sequence: test.sequence {zeros, ones} → .two {twos, threes} → .three {fours}, promotion-only. */
json sequencePack()
{
    return buildPack(fixture::package(std::filesystem::path(FIXTURE_DIR).parent_path() / "sequence"));
}

json testPrep(const std::string &course, bool on) { return {{"testPrep", {{"course", course}, {"on", on}}}}; }

} // namespace

TEST_CASE("SEL.29, SEL.30, REV.3, XP.6: the switch is recorded and replayed; early reviews are marked on the menu and in the record")
{
    session::Learner l({{"seed", 7}}, sequencePack());
    CHECK_THROWS_AS(l.rt.set(testPrep("test.sequence", true), l.now), std::invalid_argument); // before enrolling
    l.place();
    json s = l.rt.status(l.now);
    CHECK(courseRow(s, "test.sequence")["testPrep"] == false); // SEL.29: off at first
    // GRAPH.38: a promotion-only course the learner is not in is refused, and nothing is recorded.
    s = l.keep(l.rt.set(testPrep("test.sequence.three", true), l.now));
    CHECK(s.contains("issue"));
    CHECK(session::events(l, "test-prep").empty());
    CHECK_THROWS_AS(l.rt.set(testPrep("no.such.course", true), l.now), std::invalid_argument);
    CHECK_THROWS_AS(l.rt.set({{"testPrep", true}}, l.now), std::invalid_argument);
    // Any course the learner could choose, not only the enrolled one.
    s = l.keep(l.rt.set(testPrep("test.sequence.two", true), l.now));
    CHECK_FALSE(s.contains("issue"));
    CHECK(courseRow(s, "test.sequence.two")["testPrep"] == true);
    l.keep(l.rt.set(testPrep("test.sequence.two", true), l.now)); // what holds records nothing
    s = l.keep(l.rt.set(testPrep("test.sequence", true), l.now));
    CHECK(courseRow(s, "test.sequence")["testPrep"] == true);
    REQUIRE(session::events(l, "test-prep").size() == 2);
    CHECK(session::events(l, "test-prep")[1] ==
          json{{"type", "test-prep"}, {"course", "test.sequence"}, {"on", true}, {"at", l.now}});

    // GRAPH.37: the first course, complete, is not left while the mode is on.
    l.learn("zeros");
    l.learn("ones");
    s = l.rt.status(l.now);
    CHECK(courseRow(s, "test.sequence")["enrolled"] == true);
    CHECK(courseRow(s, "test.sequence")["complete"] == true);

    // SEL.30: with nothing due, the learned topics come as early reviews, marked early, worth 4 XP.
    std::vector<json> early;
    for (const json &t : l.rt.menu(l.now))
        if (t["kind"] == "review")
            early.push_back(t);
    REQUIRE(early.size() == 2);
    for (const json &t : early) {
        CHECK(t.value("early", false) == true);
        CHECK(t["xp"] == 4); // XP.6
    }
    // REV.4: it runs as any review; REV.3: the record marks it early.
    l.begin(early[0]);
    CHECK(l.screen["kind"] == "question");
    l.finish({l.questions, l.questions + 1, l.questions + 2});
    CHECK(l.screen["passed"] == false);
    const std::vector<json> started = session::events(l, "started");
    CHECK(started.back()["task"] == "review");
    CHECK(started.back().value("early", false) == true);
    const json finished = session::events(l, "finished").back();
    CHECK(finished["outcome"].value("early", false) == true);
    CHECK(finished["nominal"] == 4); // XP.6
    l.proceed();
    // REV.24: the failed early review brings back no lesson; the topic stays learned.
    CHECK(l.task("lesson").is_null());
    CHECK(l.topicStatus(early[0]["topic"])["state"] != "new");

    // Replay rebuilds the mode, the stay and the early reviews.
    Runtime again(l.pack, {{"seed", 7}});
    again.replay(l.record, l.now);
    s = again.status(l.now);
    CHECK(courseRow(s, "test.sequence")["testPrep"] == true);
    CHECK(courseRow(s, "test.sequence.two")["testPrep"] == true);
    CHECK(courseRow(s, "test.sequence")["enrolled"] == true);
    CHECK(again.menu(l.now) == l.rt.menu(l.now));

    // GRAPH.37: switched off, promotion follows at once; the second course is not complete, so its
    // own mode holds nothing yet.
    s = l.keep(l.rt.set(testPrep("test.sequence", false), l.now));
    CHECK(courseRow(s, "test.sequence.two")["enrolled"] == true);
    CHECK(courseRow(s, "test.sequence")["testPrep"] == false);
}
