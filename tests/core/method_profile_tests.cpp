// Whole-session conformance tests for the learner reducer (profile.h): every case drives one
// learner through `apply`, event by event, and checks what the method modules decide together.
// Times are in days. Each case names the statements it checks.
#include "doctest.h"
#include "method_support.h"

#include <omalearn/profile.h>

#include <algorithm>
#include <optional>
#include <string>
#include <vector>

using namespace omalearn;
using namespace method;

namespace {

/** `n` right answers, then `m` wrong ones, each taking 30 seconds (not rushed, XP.13). */
std::vector<TaskAnswer> answers(int right, int wrong = 0)
{
    std::vector<TaskAnswer> out(std::size_t(right), TaskAnswer{true, 30});
    out.insert(out.end(), std::size_t(wrong), TaskAnswer{false, 30});
    return out;
}

/** A topic with one KP per entry of `keys`, each naming its key prerequisites. */
TopicDef kpTopic(const char *id, std::vector<WeightedLink> prerequisites, std::vector<std::vector<TopicId>> keys)
{
    TopicDef t = topic(id, std::move(prerequisites));
    t.knowledgePoints.clear();
    for (std::size_t i = 0; i < keys.size(); i++)
        t.knowledgePoints.push_back({"k" + std::to_string(i + 1), keys[i]});
    return t;
}

/** One learner on a course of one graph; by default every topic is a course topic in graph order. */
struct Session
{
    Profile s;

    explicit Session(const std::vector<TopicDef> &defs, std::vector<const char *> course = {})
    {
        Graph graph = buildGraph(defs);
        std::vector<int> topics;
        if (course.empty())
            for (int i = 0; i < graph.size(); i++)
                topics.push_back(i);
        else
            for (const char *id : course)
                topics.push_back(*graph.find(id));
        s = newProfile(profileCourse(std::move(graph), topics, {}));
    }

    int at(const char *id) const { return *s.course->graph.find(id); }
    void operator()(const ProfileEvent &e) { s = apply(s, e); }

    /** The owed diagnostic, answered "I don't know" throughout, so it credits nothing (PLACE.14, PLACE.21). */
    void diagnoseNothing(Day t)
    {
        (*this)(DiagnosticStarted{t});
        while (const std::optional<int> next = nextDiagnosticQuestion(s))
            (*this)(DiagnosticAnswered{{*next, false, 30, true}, t});
    }

    void lesson(const char *id, std::vector<TaskAnswer> a, Day t) { (*this)(LessonFinished{at(id), std::move(a), t}); }
    void review(const char *id, std::vector<TaskAnswer> a, Day t) { (*this)(ReviewFinished{at(id), std::move(a), t}); }
    const Menu &menu(Day t)
    {
        (*this)(MenuAsked{t});
        return s.menu;
    }
    bool learned(const char *id) const { return s.schedules[std::size_t(at(id))].has_value(); }
    bool due(const char *id, Day t) const { return isDue(*s.schedules[std::size_t(at(id))], t); }
    Day dueTime(const char *id) const { return dueAt(*s.schedules[std::size_t(at(id))]); }
};

bool has(const std::vector<MenuTask> &list, Offer offer, int topic = 0)
{
    return std::find(list.begin(), list.end(), MenuTask{offer, 0, topic}) != list.end();
}

int reviewsOn(const Menu &m, int topic)
{
    int n = 0;
    for (const auto *list : {&m.added, &m.reviews})
        for (const MenuTask &t : *list)
            n += (t.offer == Offer::Review || t.offer == Offer::RemedialReview) && t.topic == topic ? 1 : 0;
    return n;
}

} // namespace

TEST_CASE("PLACE.5, SEL.5: no course lesson is offered until the owed diagnostic is finished")
{
    Session l({topic("A"), topic("B", {w("A", 1)})});
    CHECK(l.menu(0).lessons.empty());
    l.diagnoseNothing(0);
    CHECK_FALSE(l.s.diagnosticDue);
    CHECK(has(l.menu(0).lessons, Offer::Lesson, l.at("A")));
}

/**
 * A → D and A → Z → Y, the course listing Y, D, A, Z: the pool is {Y, D, A} (Z is covered by A
 * and Y, PLACE.8) and its questions come in that order while they tie (PLACE.11). With Y wrong
 * and D right, A is asked while Z is still at 0 (PLACE.10), so a wrong answer on it conflicts
 * with D's right one (PLACE.35).
 */
Session conflict()
{
    return Session({topic("A"), topic("D", {bare("A")}), topic("Z", {bare("A")}), topic("Y", {bare("Z")})},
                   {"Y", "D", "A", "Z"});
}

TEST_CASE("PLACE.35, PLACE.12, PLACE.21, XP.8: a suspect answer is re-asked before the end, and the new one stands")
{
    Session l = conflict();
    l(DiagnosticStarted{0});
    REQUIRE(l.s.diagnostic);
    CHECK(l.s.diagnostic->kind == DiagnosticKind::First);
    CHECK(l.s.diagnostic->pool == std::vector<int>{l.at("Y"), l.at("D"), l.at("A")});
    REQUIRE(nextDiagnosticQuestion(l.s) == l.at("Y"));
    l(DiagnosticAnswered{{l.at("Y"), false, 30}, 0.01});
    REQUIRE(nextDiagnosticQuestion(l.s) == l.at("D"));
    l(DiagnosticAnswered{{l.at("D"), true, 30}, 0.02});
    REQUIRE(nextDiagnosticQuestion(l.s) == l.at("A"));
    CHECK_FALSE(pendingReassessment(l.s));
    l(DiagnosticAnswered{{l.at("A"), false, 30}, 0.03});
    // Every pool topic is asked, yet the diagnostic waits for A's re-assessment (PLACE.12).
    REQUIRE(l.s.diagnostic);
    CHECK(pendingReassessment(l.s) == l.at("A"));
    CHECK(nextDiagnosticQuestion(l.s) == l.at("A"));
    CHECK_FALSE(l.s.diagnostic->answers.back().replaces);
    l(DiagnosticAnswered{{l.at("A"), true, 30}, 0.04});
    // The new answer replaces the old: A has D's +1 and its own +1, D has +1 (PLACE.17, PLACE.21).
    CHECK_FALSE(l.s.diagnostic);
    CHECK(l.s.schedules[std::size_t(l.at("A"))]->reps == doctest::Approx(2));
    CHECK(l.s.schedules[std::size_t(l.at("D"))]->reps == doctest::Approx(1));
    CHECK_FALSE(l.learned("Z"));
    CHECK_FALSE(l.learned("Y"));
    CHECK(l.s.xp.back().award == 4); // XP.8: every answer given counts, the re-assessment's too
    // PLACE.31: what stands is kept for later checks, the replaced answer not.
    REQUIRE(l.s.diagnosticAnswers.size() == 3);
    CHECK(l.s.diagnosticAnswers.back().topic == l.at("A"));
    CHECK(l.s.diagnosticAnswers.back().right);
}

TEST_CASE("PLACE.35: I don't know is not re-asked, and a diagnostic recorded without re-assessment ends as it did")
{
    for (const bool dontKnow : {true, false}) {
        Session l = conflict();
        l(DiagnosticStarted{0, DiagnosticKind::First, dontKnow}); // the second run without re-assessment
        l(DiagnosticAnswered{{l.at("Y"), false, 30}, 0.01});
        l(DiagnosticAnswered{{l.at("D"), true, 30}, 0.02});
        l(DiagnosticAnswered{{l.at("A"), false, 30, dontKnow}, 0.03});
        CHECK_FALSE(l.s.diagnostic); // ended at once (PLACE.12)
        CHECK_FALSE(l.learned("A")); // D's +1 and A's -1 cancel
        CHECK_FALSE(l.learned("D"));
    }
}

TEST_CASE("PLACE.5, PLACE.36: while the first diagnostic is owed a refresher start changes nothing; a supplemental one is not run yet")
{
    Session l({topic("A"), topic("B", {w("A", 1)})});
    l(DiagnosticStarted{0, DiagnosticKind::Refresher});
    CHECK_FALSE(l.s.diagnostic);
    l(DiagnosticStarted{0, DiagnosticKind::Supplemental});
    CHECK_FALSE(l.s.diagnostic);
    CHECK(l.s.diagnosticDue);
    l(DiagnosticStarted{0});
    REQUIRE(l.s.diagnostic);
    CHECK(l.s.diagnostic->kind == DiagnosticKind::First);
}

namespace {

/** F (mastery floor) → A → B → C, the course listing A, B, C; F counts as learned (GRAPH.33). */
Session refresherLearner()
{
    Session l({topic("F")});
    Graph graph = buildGraph({topic("F"), topic("A", {bare("F")}), topic("B", {bare("A")}), topic("C", {bare("B")})});
    const auto at = [&](const char *id) { return *graph.find(id); };
    const std::vector<int> topics{at("A"), at("B"), at("C")};
    const std::vector<int> floor{at("F")};
    l.s = newProfile(profileCourse(std::move(graph), topics, floor));
    return l;
}

} // namespace

TEST_CASE("PLACE.36, PLACE.4, PLACE.5, SEL.5: a refresher's scope holds learned topics but never the floor, and blocks no lesson")
{
    Session l = refresherLearner();
    l.diagnoseNothing(0);
    l.lesson("A", answers(2), 1);
    REQUIRE(l.learned("A"));
    l(DiagnosticStarted{2, DiagnosticKind::Refresher});
    REQUIRE(l.s.diagnostic);
    CHECK(l.s.diagnostic->kind == DiagnosticKind::Refresher);
    CHECK(l.s.diagnostic->reassess);      // PLACE.36: it runs like a first diagnostic (PLACE.35)
    CHECK(l.s.diagnostic->answers.empty()); // PLACE.36: from balance 0
    const std::vector<bool> &scope = l.s.diagnostic->scope;
    CHECK(scope[std::size_t(l.at("A"))]); // learned, and in scope
    CHECK(scope[std::size_t(l.at("B"))]);
    CHECK(scope[std::size_t(l.at("C"))]);
    CHECK_FALSE(scope[std::size_t(l.at("F"))]); // PLACE.4: never the floor
    const std::vector<int> &pool = l.s.diagnostic->pool;
    CHECK(std::find(pool.begin(), pool.end(), l.at("F")) == pool.end());
    CHECK(std::find(pool.begin(), pool.end(), l.at("A")) != pool.end()); // A may be asked
    // PLACE.5: a refresher is asked for, not owed; SEL.5: it holds back no lesson.
    CHECK_FALSE(l.s.diagnosticDue);
    CHECK(has(l.menu(2).lessons, Offer::Lesson, l.at("B")));
    // One diagnostic at a time: asking again while it is open changes nothing.
    l(DiagnosticAnswered{{*nextDiagnosticQuestion(l.s), true, 30}, 2.1});
    l(DiagnosticStarted{2.5, DiagnosticKind::Refresher});
    REQUIRE(l.s.diagnostic);
    CHECK(l.s.diagnostic->answers.size() == 1);
}

namespace {

/**
 * Runs a refresher from `t`, answering right exactly on the topics in `right`, and checks its end
 * against PLACE.37 from the balances its answers give (PLACE.15). Returns the end time.
 */
Day refresh(Session &l, Day t, const std::vector<const char *> &right)
{
    const Schedules before = l.s.schedules;
    const std::size_t awards = l.s.xp.size();
    l(DiagnosticStarted{t, DiagnosticKind::Refresher});
    REQUIRE(l.s.diagnostic);
    const std::vector<bool> scope = l.s.diagnostic->scope;
    std::vector<DiagnosticAnswer> given;
    while (const std::optional<int> next = nextDiagnosticQuestion(l.s)) {
        const bool r = std::any_of(right.begin(), right.end(), [&](const char *id) { return l.at(id) == *next; });
        given.push_back({*next, r, 30});
        t += 0.001;
        l(DiagnosticAnswered{given.back(), t});
    }
    CHECK_FALSE(l.s.diagnostic);
    CHECK_FALSE(l.s.diagnosticDue);
    const std::vector<double> balances = diagnosticBalances(l.s.course->graph, l.s.course->weights, scope, given);
    for (int i = 0; i < l.s.course->graph.size(); i++) {
        const std::size_t x = std::size_t(i);
        if (!scope[x]) {
            CHECK_FALSE(l.s.schedules[x]); // PLACE.24: the floor topic keeps having no schedule
            continue;
        }
        const double v = ((before[x] ? before[x]->reps : 0) + balances[x]) / 2;
        if (v > 0) {
            REQUIRE(l.s.schedules[x]);
            CHECK(l.s.schedules[x]->reps == doctest::Approx(v)); // replacing the schedule before
            CHECK(l.s.schedules[x]->memory == 1);
            CHECK(l.s.schedules[x]->last == t);
            CHECK(l.s.conditional[x] == (v < 1));
        } else {
            CHECK_FALSE(l.s.schedules[x]); // REP.5: the credit is removed, or never given
            CHECK_FALSE(l.s.conditional[x]);
        }
    }
    REQUIRE(l.s.xp.size() == awards + 1);
    CHECK(l.s.xp.back().award == int(given.size())); // XP.8: 1 per question
    return t;
}

} // namespace

TEST_CASE("PLACE.37, PLACE.24, PLACE.22, G-PLACE.19, REP.5, GRAPH.11, XP.8: a refresher averages each scope topic's reps with its balance")
{
    Session l = refresherLearner();
    l.diagnoseNothing(0);
    l.lesson("A", answers(2), 1);
    l.lesson("B", answers(2), 2);
    const double a = l.s.schedules[std::size_t(l.at("A"))]->reps;
    const double b = l.s.schedules[std::size_t(l.at("B"))]->reps;
    REQUIRE(a > 1);
    REQUIRE(b > 1);
    REQUIRE(b < 2);

    // A right and C wrong; B is covered and never asked, so its balance stays 0 (PLACE.8).
    Day t = refresh(l, 10, {"A"});
    CHECK(l.s.schedules[std::size_t(l.at("A"))]->reps == doctest::Approx((a + 1) / 2)); // placed
    CHECK_FALSE(l.s.conditional[std::size_t(l.at("A"))]);
    CHECK(l.s.schedules[std::size_t(l.at("B"))]->reps == doctest::Approx(b / 2)); // halved: conditionally placed
    CHECK(l.s.conditional[std::size_t(l.at("B"))]);
    CHECK_FALSE(l.learned("C")); // unlearned, and wrong: stays unlearned

    // A second refresher, every answer wrong, peels the frontier back: B's credit is removed and
    // its lesson is offered again (GRAPH.11); A keeps a little.
    t = refresh(l, t + 30, {});
    CHECK(l.learned("A"));
    CHECK(l.s.conditional[std::size_t(l.at("A"))]);
    CHECK_FALSE(l.learned("B"));
    CHECK(has(l.menu(t).lessons, Offer::Lesson, l.at("B")));
}

TEST_CASE("PLACE.38, G-PLACE.20, PLACE.5, REM.31, REP.5, SEL.5, XP.22, LES.26: a clean slate wipes the graph's profile, then a first diagnostic")
{
    // As in REM.31: a plateau on T leaves T waiting on Q's remedial review, P unlearned again.
    Session l({topic("P"), topic("Q"), kpTopic("T", {w("P", 0.5), w("Q", 0.5)}, {{"Q"}, {"P", "Q"}, {"Q"}})});
    const int P = l.at("P"), Q = l.at("Q"), T = l.at("T");
    l(DiagnosticStarted{0});
    while (const std::optional<int> next = nextDiagnosticQuestion(l.s))
        l(DiagnosticAnswered{{*next, *next == P, 360, *next != P}, 0});
    l.lesson("Q", answers(2), 0.1);
    l.lesson("T", [] { auto a = answers(4); auto w = answers(0, 4); a.insert(a.end(), w.begin(), w.end()); return a; }(), 1.2);
    l.lesson("T", [] { auto a = answers(2); auto w = answers(0, 4); a.insert(a.end(), w.begin(), w.end()); return a; }(), 2.3);
    REQUIRE(l.learned("Q"));
    REQUIRE(has(l.menu(2.31).added, Offer::RemedialReview, Q));
    REQUIRE(l.s.remediation.waiting.size() == 1);
    REQUIRE_FALSE(l.s.diagnosticAnswers.empty());

    // Another graph H, with a learned topic not yet due, beside it (REP.7).
    Session h({topic("H")});
    h.diagnoseNothing(0);
    h.lesson("H", answers(2), 2.4);
    REQUIRE_FALSE(h.due("H", 3.1));
    l(OtherGraphsSeen{{otherGraph(h.s)}});
    l(QuestionAsked{"q-1"});
    l(TaskStarted{TaskKind::Lesson, P, 2.4}); // an unfinished task on the graph
    REQUIRE(l.s.task);

    const std::size_t awards = l.s.xp.size();
    const int xp = totalXp(l.s);
    const QuestionHistory history = l.s.history;
    l(CleanSlate{2.5});
    // PLACE.38: every topic of the graph is unlearned, with no schedule and no mark (REP.5).
    for (int t = 0; t < l.s.course->graph.size(); t++) {
        CHECK_FALSE(l.s.schedules[std::size_t(t)]);
        CHECK_FALSE(l.s.scheduledAt[std::size_t(t)]);
        CHECK_FALSE(l.s.conditional[std::size_t(t)]);
        CHECK_FALSE(l.s.lessonPassedAt[std::size_t(t)]);
    }
    // G-PLACE.20: what remediation keeps for them goes too (REM.31), and the unfinished task.
    CHECK(l.s.remediation.waiting.empty());
    CHECK(l.s.remediation.reviews.empty());
    CHECK_FALSE(l.s.task);
    // G-PLACE.20: the stored diagnostic answers go; the clean slate's time is kept (PLACE.31).
    CHECK(l.s.diagnosticAnswers.empty());
    CHECK_FALSE(l.s.diagnosedFrom[0]);
    CHECK(l.s.cleanSlateAt == 2.5);
    // XP.22, LES.26: XP and the question history stay; H is another graph's profile (GRAPH.3).
    CHECK(l.s.xp.size() == awards);
    CHECK(totalXp(l.s) == xp);
    CHECK(xp > 0);
    CHECK(l.s.history == history);
    REQUIRE(l.s.others.size() == 1);
    REQUIRE(l.s.others[0].schedules[0]);
    CHECK(l.s.others[0].schedules[0]->reps == h.s.schedules[0]->reps);
    // PLACE.5: a first diagnostic is owed; no lesson and no remedial task is offered until it ends.
    CHECK(l.s.diagnosticDue);
    CHECK_FALSE(l.s.diagnostic);
    const Menu m = l.menu(2.6);
    CHECK(m.lessons.empty());
    CHECK(reviewsOn(m, Q) == 0);
    CHECK_FALSE(has(m.added, Offer::RemedialLesson, P));
    CHECK_FALSE(has(m.added, Offer::ReturnedLesson, T));

    // The first diagnostic places them afresh: only its own answers are stored (PLACE.31).
    l(DiagnosticStarted{3});
    REQUIRE(l.s.diagnostic);
    CHECK(l.s.diagnostic->kind == DiagnosticKind::First);
    CHECK(l.s.diagnostic->scope == std::vector<bool>{true, true, true}); // nothing learned
    std::size_t given = 0;
    while (const std::optional<int> next = nextDiagnosticQuestion(l.s)) {
        l(DiagnosticAnswered{{*next, false, 30, true}, 3});
        given++;
    }
    CHECK_FALSE(l.s.diagnosticDue);
    CHECK(l.s.diagnosticAnswers.size() == given);
    CHECK(l.s.diagnosedFrom[0] == std::size_t(0));
    const Menu after = l.menu(3.1);
    CHECK(has(after.lessons, Offer::Lesson, P));
    CHECK(has(after.lessons, Offer::Lesson, Q));
    CHECK_FALSE(has(after.added, Offer::ReturnedLesson, T)); // its wait went with the slate
}

TEST_CASE("PLACE.38, G-PLACE.20, PLACE.5: a clean slate drops a diagnostic under way and an owed one stays owed")
{
    Session l({topic("A"), topic("B", {w("A", 1)})});
    l(DiagnosticStarted{0});
    l(DiagnosticAnswered{{*nextDiagnosticQuestion(l.s), true, 30}, 0.1}); // paused part way (PLACE.33)
    REQUIRE(l.s.diagnostic);
    l(CleanSlate{1});
    CHECK_FALSE(l.s.diagnostic); // an unfinished task on the graph
    CHECK(l.s.diagnosticDue);
    CHECK(l.s.xp.empty()); // XP.8: the dropped diagnostic earned nothing
    l(DiagnosticStarted{2});
    REQUIRE(l.s.diagnostic);
    CHECK(l.s.diagnostic->answers.empty());
}

TEST_CASE("PLACE.6, PLACE.8, PLACE.11: the pool follows the diagnostic order, course as listed then foundations by id")
{
    // Foundations zeta and alpha; the course lists C2 before C1. No topic covers another, so the
    // pool keeps every candidate, in the diagnostic order.
    Session l({topic("zeta"), topic("alpha"), topic("C1", {w("zeta", 1)}), topic("C2", {w("alpha", 1)})}, {"C2", "C1"});
    l(DiagnosticStarted{0});
    REQUIRE(l.s.diagnostic);
    CHECK(l.s.diagnostic->pool == std::vector<int>{l.at("C2"), l.at("C1"), l.at("alpha"), l.at("zeta")});
    // PLACE.11: with every tie left, the first in that order is asked first.
    CHECK(nextDiagnosticQuestion(l.s) == l.at("C2"));
}

TEST_CASE("REP.6, FIRE.25, SEL.7, SEL.14, SEL.16, SEL.22: a lesson pass, then its due review is knocked out by a later lesson")
{
    // B practises A in full (W(B, A) = 1); B also needs C, which practises nothing.
    Session l({topic("A"), topic("C"), topic("B", {w("A", 1), bare("C")})});
    l.diagnoseNothing(0);
    l.lesson("A", answers(2), 0.1);
    REQUIRE(l.learned("A")); // REP.6: the passed lesson creates the schedule
    CHECK(l.s.scheduledAt[std::size_t(l.at("A"))] == 0.1);
    CHECK(l.s.xp.back().award == 6); // XP.5, XP.11: 4 per KP, bonus 1.5 times

    // C passes shortly before A falls due, so B is held back for a day (SEL.7) and the menu
    // offers a review of A (SEL.16).
    const Day t1 = l.dueTime("A") + 0.01;
    l.lesson("C", answers(2), t1 - 0.5);
    REQUIRE(l.due("A", t1));
    Menu m = l.menu(t1);
    CHECK_FALSE(has(m.lessons, Offer::Lesson, l.at("B")));
    CHECK(has(m.reviews, Offer::Review, l.at("A")));

    // Once B is a candidate it covers A, so the kept review of A goes (SEL.14, SEL.22).
    const Day t2 = t1 + 0.6;
    REQUIRE(l.due("A", t2));
    m = l.menu(t2);
    CHECK(has(m.lessons, Offer::Lesson, l.at("B")));
    CHECK_FALSE(has(m.reviews, Offer::Review, l.at("A")));

    // B passes: its implicit credit knocks A out (FIRE.25).
    l.lesson("B", answers(2), t2);
    CHECK(l.s.schedules[std::size_t(l.at("A"))]->last == t2);
    CHECK_FALSE(l.due("A", t2));
    m = l.menu(t2 + 0.01);
    CHECK_FALSE(has(m.reviews, Offer::Review, l.at("A")));
    CHECK_FALSE(has(m.lessons, Offer::Lesson, l.at("B")));
    CHECK(l.s.reviewsSinceLesson == 0); // SEL.19
}

TEST_CASE("REM.4, REM.5, REM.7, REM.9, REM.11, REM.13, REM.15: a plateau, then its remedial review, then the return")
{
    Session l({topic("P"), topic("L", {w("P", 0.5)})});
    l.diagnoseNothing(0);
    l.lesson("P", answers(2), 0.1);
    const int L = l.at("L"), P = l.at("P");

    l.lesson("L", answers(0, 4), 1.2); // REM.4: a first failure waits
    CHECK_FALSE(has(l.menu(1.3).lessons, Offer::Lesson, L));
    CHECK_FALSE(has(l.s.menu.added, Offer::ReturnedLesson, L));
    CHECK(has(l.menu(2.3).added, Offer::ReturnedLesson, L)); // REM.5, REM.7: back after 24 hours

    l.lesson("L", answers(0, 4), 2.3); // REM.9: failed again at the same KP, a plateau
    REQUIRE(l.s.remediation.reviews.size() == 1);
    CHECK(l.s.remediation.reviews[0].topic == P);
    CHECK(l.s.remediation.reviews[0].fromPlateau);
    Menu m = l.menu(2.31);
    CHECK(has(m.added, Offer::RemedialReview, P)); // REM.13: on the menu at once
    CHECK_FALSE(has(m.added, Offer::ReturnedLesson, L));

    l.review("P", answers(3), 2.4);
    CHECK(l.s.remediation.reviews.empty());
    CHECK_FALSE(has(l.menu(3.2).added, Offer::ReturnedLesson, L)); // REM.15: 24 hours from the plateau
    CHECK(has(l.menu(3.31).added, Offer::ReturnedLesson, L));      // REM.15: every condition holds

    l.lesson("L", answers(2), 3.31);
    CHECK(l.learned("L"));
    CHECK(l.s.remediation.waiting.empty());
    CHECK_FALSE(has(l.menu(3.32).added, Offer::ReturnedLesson, L));
}

TEST_CASE("REM.13, REM.16, REM.17: a scheduled review on the menu serves the plateau, and its failure takes the credit")
{
    // L needs K but practises none of it, so L's lessons never knock K out.
    Session l({topic("K"), topic("L", {bare("K")}), topic("X", {bare("K")})});
    l.diagnoseNothing(0);
    l.lesson("K", answers(2), 0);
    l.lesson("X", answers(2), 0.05);
    l.lesson("L", answers(0, 4), 0.1);
    const int K = l.at("K"), L = l.at("L");

    const Day t = std::max(l.dueTime("K"), 1.1) + 0.01;
    Menu m = l.menu(t);
    REQUIRE(has(m.added, Offer::ReturnedLesson, L));
    REQUIRE(has(m.reviews, Offer::Review, K)); // the scheduled review

    l.lesson("L", answers(0, 4), t); // the plateau targets K
    m = l.menu(t + 0.001);
    CHECK(reviewsOn(m, K) == 1); // REM.13: one review on K, now serving the plateau
    CHECK(has(m.added, Offer::RemedialReview, K));

    l.review("K", answers(0, 3), t + 0.002); // REM.16: failed, so K loses its credit
    CHECK_FALSE(l.learned("K"));
    CHECK(l.s.scheduledAt[std::size_t(K)] == std::nullopt);
    CHECK(l.learned("X")); // REM.16: only K
    m = l.menu(t + 0.003);
    CHECK(has(m.added, Offer::RemedialLesson, K)); // REM.17
    CHECK_FALSE(has(m.added, Offer::ReturnedLesson, L));
    CHECK(reviewsOn(m, K) == 0);
}

TEST_CASE("QUIZ.6, QUIZ.7, QUIZ.24, QUIZ.26, QUIZ.27, QUIZ.28, QUIZ.30, REV.27: a quiz, its remedial reviews, then the retake")
{
    // Five unrelated topics of 4 KPs: a perfect lesson is worth 24 XP (XP.5, XP.11).
    std::vector<TopicDef> defs;
    for (const char *id : {"T1", "T2", "T3", "T4", "T5"})
        defs.push_back(kpTopic(id, {}, {{}, {}, {}, {}}));
    Session l(defs);
    l.diagnoseNothing(0);
    for (const char *id : {"T1", "T2", "T3", "T4", "T5"})
        l.lesson(id, answers(8), 0.5);
    CHECK(l.s.quiz.clockXp >= QUIZ_DUE_XP);
    CHECK_FALSE(has(l.menu(1.0).added, Offer::Quiz)); // QUIZ.10: no topic has had its schedule 24 hours
    CHECK(has(l.menu(1.6).added, Offer::Quiz));       // QUIZ.6, QUIZ.7

    l(QuizStarted{false, 1.6, 7});
    REQUIRE(l.s.quiz.open);
    const std::vector<QuizTopic> asked = l.s.quiz.open->topics;
    REQUIRE(asked.size() == 5); // QUIZ.14: one per eligible topic
    CHECK_FALSE(has(l.s.menu.added, Offer::Quiz));
    const double secondsBefore = l.s.quiz.secondsPerQuestion;
    const Day s = 1.0 / 86400 * 30;
    for (int i = 0; i < 5; i++)
        l(QuizAnswered{i >= 2, 30, 1.6 + s * (i + 1)}); // the first two wrong: a score of 0.6
    const Day end = 1.6 + s * 5;
    CHECK_FALSE(l.s.quiz.open); // QUIZ.22: every question answered
    REQUIRE(l.s.quiz.retake);   // QUIZ.24, QUIZ.27
    CHECK(l.s.quiz.secondsPerQuestion == secondsBefore + SECONDS_PER_QUESTION_STEP); // QUIZ.25

    // QUIZ.26, REV.27: a remedial review on each missed topic, not from a plateau.
    const int m1 = asked[0].topic, m2 = asked[1].topic;
    Menu m = l.menu(end + 1.1);
    CHECK(has(m.added, Offer::RemedialReview, m1));
    CHECK(has(m.added, Offer::RemedialReview, m2));
    CHECK_FALSE(has(m.added, Offer::Retake)); // QUIZ.28: reviews unfinished

    l((ReviewFinished{m1, answers(3), end + 1.1}));
    CHECK_FALSE(has(l.menu(end + 1.2).added, Offer::Retake));
    l((ReviewFinished{m2, answers(0, 3), end + 1.2})); // QUIZ.28: failed counts as finished
    CHECK(l.s.schedules[std::size_t(m2)].has_value()); // REM.23: a quiz's review takes no credit
    m = l.menu(end + 1.3);
    CHECK(has(m.added, Offer::Retake)); // QUIZ.28
    CHECK_FALSE(m.quizOnly);            // QUIZ.29

    l(QuizStarted{true, end + 1.3, 9});
    REQUIRE(l.s.quiz.open);
    CHECK(l.s.quiz.open->retake);
    CHECK(l.s.quiz.open->topics.size() == 5); // QUIZ.27: the same topics
    for (int i = 0; i < 5; i++)
        l(QuizAnswered{false, 30, end + 1.3 + s * (i + 1)});
    CHECK_FALSE(l.s.quiz.open);
    CHECK_FALSE(l.s.quiz.retake);                                                  // QUIZ.30
    CHECK(l.s.quiz.secondsPerQuestion == secondsBefore + SECONDS_PER_QUESTION_STEP); // QUIZ.25
    CHECK(l.s.remediation.reviews.size() == 5); // QUIZ.30: missed questions still get reviews
}

TEST_CASE("QUIZ.23, QUIZ.22: a quiz past its limit ends as of the limit when the engine is next asked")
{
    std::vector<TopicDef> defs;
    for (const char *id : {"T1", "T2", "T3", "T4", "T5"})
        defs.push_back(kpTopic(id, {}, {{}, {}, {}, {}}));
    Session l(defs);
    l.diagnoseNothing(0);
    for (const char *id : {"T1", "T2", "T3", "T4", "T5"})
        l.lesson(id, answers(8), 0.5);
    l(QuizStarted{false, 1.6, 3});
    REQUIRE(l.s.quiz.open);
    const Day limit = quizEndsAt(*l.s.quiz.open);
    l(QuizAnswered{true, 30, 1.6 + 0.0001});
    l(MenuAsked{2.0});
    CHECK_FALSE(l.s.quiz.open);
    REQUIRE(l.s.quiz.retake); // 1 of 5
    CHECK(l.s.quiz.retake->endedAt == limit);
    CHECK(l.s.xp.back().at == limit);
}

TEST_CASE("PLACE.8, PLACE.11, PLACE.21, PLACE.22, PLACE.28, PLACE.29, GRAPH.11, XP.8: a diagnostic, then conditional loss")
{
    // A chain X -> Y -> Z. Every answer right but slow (360 s weighs 0.5, PLACE.16).
    Session l({topic("X"), topic("Y", {w("X", 0.5)}), topic("Z", {w("Y", 0.5)})});
    l(DiagnosticStarted{0});
    int asked = 0;
    while (const std::optional<int> next = nextDiagnosticQuestion(l.s)) {
        l(DiagnosticAnswered{{*next, true, 360, false}, 0.01});
        asked++;
    }
    CHECK_FALSE(l.s.diagnostic);
    CHECK(l.s.xp.back().award == asked); // XP.8: 1 per question
    for (const char *id : {"X", "Y", "Z"}) {
        REQUIRE(l.learned(id)); // PLACE.21: every balance above 0 credits
        CHECK(l.s.schedules[std::size_t(l.at(id))]->last == 0.01); // PLACE.22
        CHECK(l.s.scheduledAt[std::size_t(l.at(id))] == 0.01);
    }
    // PLACE.8: Y is covered by X and Z, so the pool is X, Z; PLACE.11 asks X (first in order at
    // equal worst case), then Z. X ends at 1 and is placed; Y and Z at 0.5, conditionally placed
    // (PLACE.17, PLACE.21).
    CHECK(l.s.diagnostic == std::nullopt);
    CHECK(asked == 2);
    const int x = l.at("X"), y = l.at("Y"), z = l.at("Z");
    CHECK_FALSE(l.s.conditional[std::size_t(x)]);
    REQUIRE(l.s.conditional[std::size_t(y)]);
    REQUIRE(l.s.conditional[std::size_t(z)]);

    // A failed review on X: every conditionally placed topic that is X or below it loses its credit.
    l.review("X", answers(0, 3), 2);
    CHECK(l.learned("X")); // PLACE.29: a placed topic keeps its credit
    CHECK_FALSE(l.learned("Y"));
    CHECK_FALSE(l.learned("Z"));
    CHECK_FALSE(l.s.conditional[std::size_t(y)]);
    CHECK_FALSE(l.s.conditional[std::size_t(z)]);
    CHECK(l.s.scheduledAt[std::size_t(z)] == std::nullopt);
    // PLACE.29, GRAPH.11: unlearned again; Y, being ready, is back on the frontier, Z is not.
    const Graph &g = l.s.course->graph;
    const std::vector<bool> frontier = knowledgeFrontier(g, learnedTopics(g, creditedTopics(l.s), {}));
    CHECK(frontier[std::size_t(y)]);
    CHECK_FALSE(frontier[std::size_t(z)]);
    CHECK_FALSE(frontier[std::size_t(x)]);
}

TEST_CASE("PLACE.30: a passed review makes a conditional credit firm")
{
    Session l({topic("X"), topic("Y", {w("X", 0.5)})});
    l(DiagnosticStarted{0});
    while (const std::optional<int> next = nextDiagnosticQuestion(l.s))
        l(DiagnosticAnswered{{*next, true, 360, false}, 0});
    const int y = l.at("Y");
    REQUIRE(l.s.conditional[std::size_t(y)]);
    l.review("Y", answers(3), 2);
    CHECK_FALSE(l.s.conditional[std::size_t(y)]);
    CHECK(l.learned("Y"));
}

TEST_CASE("REM.31, REM.15, REM.17, PLACE.28: a plateau's review on a conditional key prerequisite is dropped unrun")
{
    // T's KP3 rests on Q only; its KP2 on P and Q. P is placed conditionally, Q learned by lesson.
    Session l({topic("P"), topic("Q"), kpTopic("T", {w("P", 0.5), w("Q", 0.5)}, {{"Q"}, {"P", "Q"}, {"Q"}})});
    const int P = l.at("P"), Q = l.at("Q"), T = l.at("T");
    l(DiagnosticStarted{0});
    while (const std::optional<int> next = nextDiagnosticQuestion(l.s))
        l(DiagnosticAnswered{{*next, *next == P, 360, *next != P}, 0});
    REQUIRE(l.s.conditional[std::size_t(P)]);
    REQUIRE_FALSE(l.learned("Q"));
    l.lesson("Q", answers(2), 0.1);

    // Attempt 1 fails at KP3 (reach 3), attempt 2 at KP2 (reach 2): a plateau on KP2.
    l.lesson("T", [] { auto a = answers(4); auto w = answers(0, 4); a.insert(a.end(), w.begin(), w.end()); return a; }(), 1.2);
    REQUIRE(l.learned("P")); // KP3 does not name P
    l.lesson("T", [] { auto a = answers(2); auto w = answers(0, 4); a.insert(a.end(), w.begin(), w.end()); return a; }(), 2.3);
    CHECK_FALSE(l.learned("P")); // PLACE.28: the failed KP names P
    Menu m = l.menu(2.31);
    CHECK(reviewsOn(m, P) == 0);                   // REM.31: no review on P
    CHECK(has(m.added, Offer::RemedialReview, Q)); // REM.11
    CHECK(has(m.added, Offer::RemedialLesson, P)); // REM.17
    REQUIRE(l.s.remediation.waiting.size() == 1);
    CHECK(l.s.remediation.waiting[0].pendingReviews == std::vector<int>{Q});

    CHECK_FALSE(has(l.menu(3.4).added, Offer::ReturnedLesson, T)); // Q's review unfinished
    l.review("Q", answers(3), 3.4);
    CHECK_FALSE(has(l.menu(3.5).added, Offer::ReturnedLesson, T)); // REM.15: P not learned
    l.lesson("P", answers(2), 3.5);
    CHECK(has(l.menu(3.6).added, Offer::ReturnedLesson, T));
}

TEST_CASE("LES.26, SPEED.7, SPEED.18, XP.22: the reducer keeps the question history, speed records and XP total")
{
    Session l({topic("A")});
    l(QuestionAsked{"a-1"});
    l(QuestionAsked{"a-2"});
    CHECK(l.s.history == QuestionHistory{"a-1", "a-2"});
    l.diagnoseNothing(0);
    CHECK_FALSE(l.s.speed.topics[std::size_t(l.at("A"))]); // SPEED.7: diagnostic answers do not count
    const int before = totalXp(l.s);
    l.lesson("A", {{false, 30}, {true, 30}, {true, 30}}, 0.1);
    REQUIRE(l.s.speed.topics[std::size_t(l.at("A"))]);
    CHECK(l.s.speed.topics[std::size_t(l.at("A"))]->practice != BASELINE_ACCURACY);
    CHECK(totalXp(l.s) == before + 4); // XP.11: full band, 1 wrong
}

TEST_CASE("REV.1, LES.22: a review needs a schedule and a task's run must have ended")
{
    Session l({topic("A")});
    CHECK_THROWS_AS(l.review("A", answers(3), 0), std::invalid_argument);
    CHECK_THROWS_AS(l.lesson("A", answers(1), 0), std::invalid_argument);
    CHECK_THROWS_AS(l((LessonFinished{7, answers(2), 0})), std::invalid_argument);
}
