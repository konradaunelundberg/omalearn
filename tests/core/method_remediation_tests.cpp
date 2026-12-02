// Conformance tests for remediation, spec/method/remediation.md (REM.1-23 where the pure module
// decides them): waiting lessons, pause and return, plateaus, remedial reviews and lessons, and
// credit taken back by a failed remedial review. Times are in days. Each case names the statement
// it checks.
#include "doctest.h"
#include "method_support.h"

#include <omalearn/flow.h>
#include <omalearn/graph.h>
#include <omalearn/placement.h>
#include <omalearn/remediation.h>
#include <omalearn/schedule.h>
#include <omalearn/taskrun.h>

#include <optional>
#include <string>
#include <vector>

using namespace omalearn;
using namespace method;

namespace {

/** A topic whose knowledge points have the key prerequisites `kps`, one list per KP. */
TopicDef lessonTopic(const char *id, std::vector<WeightedLink> prerequisites, std::vector<std::vector<TopicId>> kps)
{
    TopicDef t = topic(id, std::move(prerequisites));
    t.knowledgePoints.clear();
    for (std::size_t i = 0; i < kps.size(); i++)
        t.knowledgePoints.push_back({"k" + std::to_string(i + 1), kps[i]});
    return t;
}

/** Answers `s`, R right and W wrong. */
std::vector<TaskAnswer> seq(const std::string &s)
{
    std::vector<TaskAnswer> out;
    for (char c : s)
        out.push_back({c == 'R', 10});
    return out;
}

/** A finished attempt at a lesson of `kpCount` KPs failing at KP `reach` (from 1). */
LessonAttempt failing(int kpCount, int reach)
{
    std::string s;
    for (int i = 1; i < reach; i++)
        s += "RR";
    return replayLessonAttempt(kpCount, seq(s + "WWWW"));
}

LessonAttempt passing(int kpCount)
{
    return replayLessonAttempt(kpCount, seq(std::string(std::size_t(2 * kpCount), 'R')));
}

constexpr Day HOUR = 1.0 / 24;

/**
 * B → P → X, Q, F (on the mastery floor) and B → C, a lesson T on P, Q and F, and an unrelated U.
 * T's KPs have key prerequisites: KP1 {P}, KP2 {P, Q}, KP3 {Q}, KP4 {F}, KP5 {F, P}, KP6 none.
 * P's own KP1 has key prerequisite B. B, P, Q and X are learned with a schedule; C is not.
 * Topic order (the order of every list returned) is the graph's: Q comes before P.
 */
struct Learner
{
    Graph graph;
    std::vector<int> floor;
    Schedules schedules;
    std::vector<bool> credited;
    Remediation state;

    Learner()
        : graph(buildGraph({topic("B"), topic("P", {bare("B")}), topic("Q"), topic("F"), topic("X", {bare("P")}),
                            topic("C", {bare("B")}),
                            lessonTopic("T", {bare("P"), bare("Q"), bare("F")},
                                        {{"P"}, {"P", "Q"}, {"Q"}, {"F"}, {"F", "P"}, {}}),
                            topic("U")})),
          floor({at("F")}), schedules(std::size_t(graph.size())), credited(std::size_t(graph.size()), false)
    {
        for (const char *id : {"B", "P", "Q", "X"}) {
            schedules[std::size_t(at(id))] = Schedule{2, 1, 0};
            credited[std::size_t(at(id))] = true;
        }
    }

    int at(const char *id) const { return *graph.find(id); }
    std::vector<bool> learned() const { return learnedTopics(graph, credited, floor); }
    std::vector<int> fail(const char *id, int reach, Day end, int kpCount = 6)
    {
        return finishLesson(graph, state, at(id), failing(kpCount, reach), end, schedules, floor);
    }
    std::vector<int> pass(const char *id, Day end, int kpCount = 1)
    {
        return finishLesson(graph, state, at(id), passing(kpCount), end, schedules, floor);
    }
    std::vector<int> returned(Day now) const { return returnedLessons(graph, state, learned(), now); }
    std::vector<int> ids(const std::vector<const char *> &names) const
    {
        std::vector<int> out;
        for (const char *n : names)
            out.push_back(at(n));
        return out;
    }
};

} // namespace

TEST_CASE("REM.1 REM.8 a returned lesson is a new attempt by the same lesson rules")
{
    Learner l;
    l.fail("T", 2, 0);
    l.fail("T", 2, 1);
    REQUIRE(l.state.reviews.size() == 2);
    // Nothing about the lesson changes: the attempt replays from KP1 with the same pass rule.
    const LessonAttempt fresh = replayLessonAttempt(6, {});
    CHECK(fresh.kp == 0);
    CHECK(fresh.kpAsked == 0);
    CHECK(replayLessonAttempt(6, seq("WWWRR")).kp == 1); // KP1 passes at its 2nd right answer within 5
    CHECK(l.graph.topics[std::size_t(l.at("T"))].knowledgePoints.size() == 6);
}

TEST_CASE("REM.2 identical answers and graphs give identical remedial work")
{
    Learner a, b;
    for (Learner *l : {&a, &b}) {
        l->fail("T", 2, 0);
        l->fail("T", 2, 1.5);
    }
    CHECK(remedialReviews(a.state) == remedialReviews(b.state));
    CHECK(a.returned(3) == b.returned(3));
    CHECK(remedialLessons(a.graph, a.state, a.learned()) == remedialLessons(b.graph, b.state, b.learned()));
}

TEST_CASE("REM.3 struggle inside an unfinished lesson brings no remediation")
{
    Learner l;
    const LessonAttempt running = replayLessonAttempt(6, seq("WWRR"));
    REQUIRE(running.verdict == RunVerdict::Continue);
    CHECK(finishLesson(l.graph, l.state, l.at("T"), running, 0, l.schedules, l.floor).empty());
    CHECK_FALSE(isWaiting(l.state, l.at("T")));
    CHECK(l.state.reviews.empty());
}

TEST_CASE("REM.4 a failed lesson waits; lessons on other paths do not")
{
    Learner l;
    l.fail("T", 1, 0);
    CHECK(isWaiting(l.state, l.at("T")));
    CHECK_FALSE(isWaiting(l.state, l.at("U")));
}

TEST_CASE("REM.5 the pause lasts 24 hours from the last answer")
{
    Learner l;
    const Day tenAm = 10 * HOUR;
    l.fail("T", 1, tenAm);
    CHECK(l.returned(1 + (10 * 60 - 1) / 1440.0).empty());
    CHECK(l.returned(tenAm + 1) == l.ids({"T"}));
    CHECK(l.returned(12 * HOUR).empty()); // even with nothing else to do
    CHECK(LESSON_PAUSE_DAYS == 1);
}

TEST_CASE("REM.6 a first failure brings no remedial review")
{
    Learner l;
    CHECK(l.fail("T", 2, 0).empty());
    CHECK(remedialReviews(l.state).empty());
}

TEST_CASE("REM.7 a returned lesson stays waiting until an attempt at it is finished")
{
    Learner l;
    l.fail("T", 1, 0);
    CHECK(l.returned(1) == l.ids({"T"}));
    CHECK(l.returned(5) == l.ids({"T"})); // offered once, and still there later
    CHECK(isWaiting(l.state, l.at("T")));  // so not an ordinary lesson candidate as well (SEL.5)
    l.pass("T", 5, 6);
    CHECK_FALSE(isWaiting(l.state, l.at("T")));
    CHECK(l.returned(6).empty());
}

TEST_CASE("REM.9 a plateau is a failure with no higher reach than the failed attempt before it")
{
    Learner l;
    const int t = l.at("T");
    CHECK_FALSE(isPlateau(l.state, t, failing(6, 2))); // no attempt before
    l.fail("T", 2, 0);
    CHECK(isPlateau(l.state, t, failing(6, 2)));       // KP2 then KP2
    CHECK(isPlateau(l.state, t, failing(6, 1)));       // lower reach
    CHECK_FALSE(isPlateau(l.state, t, failing(6, 3))); // KP2 then KP3: progress
    CHECK_FALSE(isPlateau(l.state, t, passing(6)));

    Learner m;
    m.fail("T", 3, 0);
    CHECK(isPlateau(m.state, t, failing(6, 1))); // KP3 then KP1

    Learner n;
    n.fail("T", 2, 0);
    n.pass("T", 2, 6);
    CHECK_FALSE(isPlateau(n.state, t, failing(6, 2))); // the attempt just before passed
}

TEST_CASE("REM.10 a failure that made progress is handled like a first failure")
{
    Learner l;
    l.fail("T", 2, 0);
    CHECK(l.fail("T", 3, 2).empty());
    CHECK(remedialReviews(l.state).empty());
    CHECK(l.returned(2.99).empty());
    CHECK(l.returned(3) == l.ids({"T"}));
}

TEST_CASE("REM.11 a plateau creates one remedial review on each key prerequisite of the failed KP")
{
    Learner l;
    l.fail("T", 2, 0);
    CHECK(l.fail("T", 2, 2) == l.ids({"Q", "P"}));
    CHECK(remedialReviews(l.state) == l.ids({"Q", "P"}));
    for (const RemedialReview &r : l.state.reviews)
        CHECK(r.fromPlateau);
}

TEST_CASE("REM.12 only scheduled key prerequisites off the floor get remedial reviews")
{
    Learner l;
    l.fail("T", 5, 0);
    CHECK(l.fail("T", 5, 2) == l.ids({"P"})); // F is on the floor

    Learner m;
    m.schedules[std::size_t(m.at("F"))] = Schedule{3, 1, 0}; // kept from an earlier course
    m.fail("T", 4, 0);
    CHECK(m.fail("T", 4, 2).empty()); // KP4's only key prerequisite is F
    CHECK(m.returned(3) == m.ids({"T"}));

    Learner n; // P not learned: no review, and it holds the lesson back
    n.schedules[std::size_t(n.at("P"))].reset();
    n.credited[std::size_t(n.at("P"))] = false;
    n.fail("T", 1, 0);
    CHECK(n.fail("T", 1, 2).empty());
    CHECK(n.returned(10).empty());
}

TEST_CASE("REM.13 G-REM.8 REV.23 a remedial review is on the menu at once, one per topic")
{
    Learner l;
    // P's own review failed 10 hours before the plateau: the remedial review is not held.
    CHECK_FALSE(finishReview(l.state, l.at("P"), false));
    l.fail("T", 1, 0);
    l.fail("T", 1, 10 * HOUR);
    CHECK(remedialReviews(l.state) == l.ids({"P"}));

    // A remedial review already open serves again: still one review on P.
    addRemedialReview(l.state, l.at("P"), false);
    CHECK(remedialReviews(l.state) == l.ids({"P"}));
    CHECK(l.state.reviews[0].fromPlateau);

    // A quiz review taken over by a plateau becomes the plateau's remedial review.
    Learner m;
    addRemedialReview(m.state, m.at("P"), false);
    m.fail("T", 1, 0);
    m.fail("T", 1, 1);
    REQUIRE(m.state.reviews.size() == 1);
    CHECK(m.state.reviews[0].fromPlateau);
    CHECK(m.state.waiting[0].pendingReviews == m.ids({"P"}));
}

TEST_CASE("REM.14 a remedial review is an ordinary review event")
{
    Learner l;
    l.fail("T", 1, 0);
    l.fail("T", 1, 1);
    // Finishing it changes no schedule here; the review's event is applied as any other, so an
    // early pass earns as an early event (REP.15).
    const Schedule before = *l.schedules[std::size_t(l.at("P"))];
    CHECK_FALSE(finishReview(l.state, l.at("P"), true));
    CHECK(l.schedules[std::size_t(l.at("P"))]->reps == before.reps);
    CHECK(l.schedules[std::size_t(l.at("P"))]->last == before.last);
    CHECK(applyEvent(before, {1, true, 1}, 1).reps < applyEvent(before, {dueAt(before), true, 1}, 1).reps);
}

TEST_CASE("REM.15 the lesson returns after the pause, its remedial reviews and its key prerequisites")
{
    Learner l;
    l.fail("T", 2, 0);
    l.fail("T", 2, 1);
    finishReview(l.state, l.at("P"), true); // after 2 hours
    CHECK(l.returned(2).empty());           // 24 hours, but Q's review is open
    finishReview(l.state, l.at("Q"), true); // after 30 hours
    CHECK(l.returned(1 + 30 * HOUR) == l.ids({"T"}));

    Learner m; // a KP with no key prerequisites returns after the pause if the topic is ready
    m.fail("T", 6, 0);
    m.fail("T", 6, 1);
    CHECK(m.returned(2) == m.ids({"T"}));
    m.schedules[std::size_t(m.at("Q"))].reset();
    m.credited[std::size_t(m.at("Q"))] = false;
    CHECK(m.returned(3).empty()); // T is no longer ready
}

TEST_CASE("REM.16 G-REM.6 a failed remedial review from a plateau takes that topic's credit alone")
{
    Learner l;
    l.fail("T", 1, 0);
    l.fail("T", 1, 1);
    const int p = l.at("P");
    REQUIRE(finishReview(l.state, p, false));
    removeCredit(l.schedules, l.credited, p);
    CHECK_FALSE(l.schedules[std::size_t(p)].has_value());
    CHECK_FALSE(l.learned()[std::size_t(p)]);
    CHECK(l.schedules[std::size_t(l.at("X"))].has_value());
    CHECK(l.learned()[std::size_t(l.at("X"))]);
    CHECK(remedialReviews(l.state).empty());
}

TEST_CASE("REM.17 a key prerequisite that is not learned gets a remedial lesson before the return")
{
    Learner l;
    l.fail("T", 1, 0);
    l.fail("T", 1, 1);
    const int p = l.at("P");
    finishReview(l.state, p, false);
    removeCredit(l.schedules, l.credited, p);
    CHECK(remedialLessons(l.graph, l.state, l.learned()) == l.ids({"P"}));
    CHECK(l.returned(5).empty());

    // P's lesson fails: it is paused, so no longer a remedial lesson; it waits by its own rules.
    l.fail("P", 1, 5, 1);
    CHECK(remedialLessons(l.graph, l.state, l.learned()).empty());
    CHECK(l.returned(6) == l.ids({"P"}));

    // Passed: P is learned again and T returns.
    l.pass("P", 6);
    l.schedules[std::size_t(p)] = lessonSchedule({6, true, 1}, 1);
    l.credited[std::size_t(p)] = true;
    CHECK(remedialLessons(l.graph, l.state, l.learned()).empty());
    CHECK(l.returned(6) == l.ids({"T"}));

    // A key prerequisite that is not ready gets no remedial lesson.
    Learner m;
    for (const char *id : {"B", "P"}) {
        m.schedules[std::size_t(m.at(id))].reset();
        m.credited[std::size_t(m.at(id))] = false;
    }
    m.fail("T", 1, 0);
    CHECK(remedialLessons(m.graph, m.state, m.learned()).empty());
}

TEST_CASE("REM.18 a remedial lesson's plateau brings reviews on its own KP's key prerequisites")
{
    Learner l;
    l.schedules[std::size_t(l.at("P"))].reset();
    l.credited[std::size_t(l.at("P"))] = false;
    l.fail("T", 1, 0);
    REQUIRE(remedialLessons(l.graph, l.state, l.learned()) == l.ids({"P"}));
    l.fail("P", 1, 1, 1);
    CHECK(l.fail("P", 1, 2, 1) == l.ids({"B"}));
}

TEST_CASE("REM.19 G-REM.6 a lesson passed again ends the wait and starts afresh")
{
    Learner l;
    l.fail("T", 2, 0);
    l.fail("T", 2, 1);
    l.pass("T", 3, 6);
    CHECK_FALSE(isWaiting(l.state, l.at("T")));
    CHECK_FALSE(isPlateau(l.state, l.at("T"), failing(6, 2))); // the attempt before passed
    // The fresh schedule is the one REP.6 gives a first pass.
    const Schedule s = *lessonSchedule({3, true, 1}, 1);
    CHECK(s.reps == doctest::Approx(1));
}

TEST_CASE("REM.20 G-REM.7 every later plateau brings remedial reviews again, never a lesson")
{
    Learner l;
    l.fail("T", 2, 0);
    l.fail("T", 2, 1);
    finishReview(l.state, l.at("P"), true);
    finishReview(l.state, l.at("Q"), true);
    CHECK(l.fail("T", 2, 3) == l.ids({"Q", "P"}));
    CHECK(remedialLessons(l.graph, l.state, l.learned()).empty());
}

TEST_CASE("REM.21 credit by lesson goes only through a failed remedial review; conditional at once")
{
    // P learned by lesson and P2 conditionally placed, both key prerequisites of T's KP1.
    Graph graph = buildGraph({topic("P"), topic("P2"), lessonTopic("T", {bare("P"), bare("P2")}, {{"P", "P2"}})});
    const int p = *graph.find("P"), p2 = *graph.find("P2"), t = *graph.find("T");
    Schedules schedules(3);
    schedules[std::size_t(p)] = Schedule{2, 1, 0};
    schedules[std::size_t(p2)] = Schedule{2, 1, 0};
    std::vector<bool> credited{true, true, false};
    std::vector<bool> conditional{false, true, false};
    Remediation state;

    auto failT = [&](Day end) {
        const std::vector<int> created = finishLesson(graph, state, t, failing(1, 1), end, schedules, {});
        for (int k : lessonFailureTopics(graph, t, 0))
            for (int lost : conditionalOutcome(graph, schedules, conditional, k, false))
                credited[std::size_t(lost)] = false;
        return created;
    };
    CHECK(failT(0).empty());
    CHECK_FALSE(credited[std::size_t(p2)]);
    CHECK(credited[std::size_t(p)]);

    CHECK(failT(1) == std::vector<int>{p}); // P2 has no schedule now
    REQUIRE(finishReview(state, p, false));
    removeCredit(schedules, credited, p);
    CHECK_FALSE(credited[std::size_t(p)]);
}

TEST_CASE("REM.22 a failed scheduled review brings nothing")
{
    Learner l;
    for (int day = 0; day < 3; day++)
        CHECK_FALSE(finishReview(l.state, l.at("B"), false));
    CHECK(l.state.waiting.empty());
    CHECK(l.state.reviews.empty());
    CHECK(remedialLessons(l.graph, l.state, l.learned()).empty());
}

TEST_CASE("REM.23 a failed remedial review from a quiz keeps the topic's credit")
{
    Learner l;
    addRemedialReview(l.state, l.at("B"), false);
    CHECK(remedialReviews(l.state) == l.ids({"B"}));
    CHECK_FALSE(finishReview(l.state, l.at("B"), false));
    CHECK(remedialReviews(l.state).empty());
}
