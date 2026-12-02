// Conformance tests for selection, spec/method/selection.md (SEL.1-26, SEL.28): candidates,
// predicted outcomes, knock-outs and gain, covering lessons, reviews, ranking, the review stretch
// and its counter, the sticky menu, added tasks and pulled lessons. Times are in days; speed 1 on
// every topic unless stated. Each case names the statement it checks.
#include "doctest.h"
#include "method_support.h"

#include <omalearn/flow.h>
#include <omalearn/graph.h>
#include <omalearn/menu.h>
#include <omalearn/quiz.h>
#include <omalearn/remediation.h>
#include <omalearn/schedule.h>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

using namespace omalearn;
using namespace method;

namespace {

/** A topic in a module, optionally core. */
TopicDef modTopic(const char *id, const char *module, std::vector<WeightedLink> prerequisites = {}, bool core = false)
{
    TopicDef t = topic(id, std::move(prerequisites), module);
    t.core = core;
    return t;
}

/**
 * One learner enrolled in a course on one graph: by default every topic is a course topic, none
 * learned, speed 1 everywhere.
 */
struct Learner
{
    Weighted w;
    MenuState s;
    Menu previous;

    explicit Learner(const std::vector<TopicDef> &defs, std::vector<const char *> course = {}) : w(defs)
    {
        const std::size_t n = std::size_t(w.graph.size());
        s.graphs.push_back(MenuGraph{&w.graph, &w.weights, Schedules(n), [](int) { return 1.0; }, {}});
        s.credited.assign(n, false);
        s.lessonPassedAt.assign(n, std::nullopt);
        if (course.empty())
            for (int i = 0; i < w.graph.size(); i++)
                s.course.push_back(i);
        else
            for (const char *id : course)
                s.course.push_back(at(id));
    }
    Learner(const Learner &) = delete;

    int at(const char *id) const { return w.at(id); }
    Schedules &schedules() { return s.graphs[0].schedules; }

    /** Learned with this schedule (placed: no passed lesson). */
    void learn(const char *id, double reps, double memory, Day last)
    {
        schedules()[std::size_t(at(id))] = Schedule{reps, memory, last};
        s.credited[std::size_t(at(id))] = true;
    }
    /** Learned by a lesson passed at `time`. */
    void passed(const char *id, Day time)
    {
        learn(id, 5, 1, time); // far from due
        s.lessonPassedAt[std::size_t(at(id))] = time;
    }
    /** Learned and due at `now` (memory 0.4). */
    void due(const char *id, Day now) { learn(id, 1, 0.4, now); }
    /** Learned and not due at `now` (memory 0.9). */
    void fresh(const char *id, Day now) { learn(id, 2, 0.9, now); }

    Menu menu(Day now, const std::vector<MenuTask> &added = {}, bool quizOnly = false)
    {
        return buildMenu(s, added, quizOnly, previous, now);
    }

    /** Finishes a passed task with every question right at `now`, as the learner state would. */
    void finish(const MenuTask &task, Day now)
    {
        const bool lesson = task.offer == Offer::Lesson || task.offer == Offer::ReturnedLesson ||
                            task.offer == Offer::RemedialLesson;
        const TaskKind kind = lesson ? TaskKind::Lesson : TaskKind::Review;
        MenuGraph &g = s.graphs[std::size_t(task.graph)];
        applySourceEvent(*g.weights, g.schedules, SourceEvent{task.topic, kind, {now, true, 1}}, g.speedOf);
        if (lesson) {
            s.credited[std::size_t(task.topic)] = true;
            s.lessonPassedAt[std::size_t(task.topic)] = now;
        }
        s.reviewsSinceLesson = reviewsSinceLesson(s.reviewsSinceLesson, kind);
        for (auto *list : {&previous.added, &previous.lessons, &previous.reviews})
            std::erase(*list, task);
    }

    MenuTask lesson(const char *id) const { return {Offer::Lesson, 0, at(id)}; }
    MenuTask review(const char *id) const { return {Offer::Review, 0, at(id)}; }
};

bool contains(const std::vector<int> &v, int x) { return std::find(v.begin(), v.end(), x) != v.end(); }
bool contains(const std::vector<MenuTask> &v, const MenuTask &x) { return std::find(v.begin(), v.end(), x) != v.end(); }

bool sameMenu(const Menu &a, const Menu &b)
{
    return a.added == b.added && a.lessons == b.lessons && a.reviews == b.reviews && a.quizOnly == b.quizOnly;
}

constexpr Day NOW = 10;

} // namespace

TEST_CASE("SEL.1, SEL.26: a quiz added by quizzes sits outside the places, beside up to 3 reviews")
{
    Learner l({topic("A"), topic("B"), topic("C")});
    for (const char *id : {"A", "B", "C"})
        l.due(id, NOW);
    QuizState quiz;
    addQuiz(quiz);
    const std::vector<MenuTask> added = addedTasks(l.s, quiz, {{0, l.at("A")}}, NOW);
    REQUIRE(added == std::vector<MenuTask>{{Offer::Quiz, 0, 0}});
    const Menu m = l.menu(NOW, added);
    CHECK(m.added == added);
    CHECK(m.reviews.size() == 3);
    CHECK(m.lessons.empty());
}

TEST_CASE("SEL.2: the menu is not a queue; starting the review first leaves the lesson on the menu")
{
    Learner l({topic("D"), topic("L")});
    l.due("D", NOW);
    l.s.reviewsSinceLesson = 3;
    l.previous = l.menu(NOW);
    REQUIRE(l.previous.lessons == std::vector<MenuTask>{l.lesson("L")});
    REQUIRE(l.previous.reviews == std::vector<MenuTask>{l.review("D")});
    l.finish(l.review("D"), NOW + 0.01);
    const Menu m = l.menu(NOW + 0.02);
    CHECK(m.lessons == std::vector<MenuTask>{l.lesson("L")});
    CHECK(m.reviews.empty());
}

TEST_CASE("SEL.3, SEL.25: the menu depends on the learner's state and the time alone")
{
    Learner l({topic("A"), topic("B"), topic("C")});
    l.fresh("A", NOW);
    l.learn("B", 1, 1, NOW); // due one day later (REP.9: halves in an interval of 1)
    const Menu first = l.menu(NOW);
    CHECK(sameMenu(first, l.menu(NOW)));
    // SEL.25: the input holds no answer times, so two learners with the same results get the same menu.
    Learner twin({topic("A"), topic("B"), topic("C")});
    twin.fresh("A", NOW);
    twin.learn("B", 1, 1, NOW);
    CHECK(sameMenu(first, twin.menu(NOW)));
    CHECK(first.reviews.empty());
    const Menu later = l.menu(NOW + 1.5);
    CHECK(later.reviews == std::vector<MenuTask>{l.review("B")});
}

TEST_CASE("SEL.4: at most 3 lessons and 3 reviews")
{
    std::vector<TopicDef> defs;
    for (int i = 0; i < 10; i++) {
        defs.push_back(topic(("L" + std::to_string(i)).c_str()));
        defs.push_back(topic(("D" + std::to_string(i)).c_str()));
    }
    Learner l(defs);
    for (int i = 0; i < 10; i++)
        l.due(("D" + std::to_string(i)).c_str(), NOW);
    l.s.reviewsSinceLesson = 3;
    const Menu m = l.menu(NOW);
    CHECK(m.reviews.size() == MENU_REVIEWS);
    CHECK(m.lessons.size() <= std::size_t(MENU_LESSONS));
    CHECK(m.lessons.size() == 3);
}

TEST_CASE("SEL.5: lesson candidates are frontier topics of the course and its foundations")
{
    SUBCASE("a topic whose only prerequisite is not learned is never offered")
    {
        Learner l({topic("A"), topic("B", {bare("A")})});
        CHECK(!contains(lessonCandidates(l.s, NOW), l.at("B")));
        CHECK(contains(lessonCandidates(l.s, NOW), l.at("A")));
    }
    SUBCASE("a topic of another course is not offered, even to knock out a due topic")
    {
        Learner l({topic("P"), topic("X", {w("P", 1)})}, {"P"});
        l.due("P", NOW);
        CHECK(predictPass(l.s.graphs[0], l.at("X"), TaskKind::Lesson, NOW).knockedOut == std::vector<int>{l.at("P")});
        CHECK(lessonCandidates(l.s, NOW).empty());
        const Menu m = l.menu(NOW);
        CHECK(m.lessons.empty());
        CHECK(m.reviews == std::vector<MenuTask>{l.review("P")});
    }
    SUBCASE("a waiting lesson, paused or returned, and a remedial lesson's topic are not candidates")
    {
        Learner l({topic("P"), topic("T", {bare("P")}), topic("U")});
        l.passed("P", 0);
        l.s.remediation.waiting.push_back(WaitingLesson{l.at("T"), NOW - 0.1, 0, {}});
        CHECK(!contains(lessonCandidates(l.s, NOW), l.at("T"))); // paused
        CHECK(!contains(lessonCandidates(l.s, NOW + 2), l.at("T"))); // returned
        // P loses its credit: remediation offers it as a remedial lesson (REM.17), so selection does not.
        l.s.credited[std::size_t(l.at("P"))] = false;
        l.schedules()[std::size_t(l.at("P"))].reset();
        CHECK(!contains(lessonCandidates(l.s, NOW), l.at("P")));
        CHECK(contains(lessonCandidates(l.s, NOW), l.at("U")));
    }
    SUBCASE("a foundation topic on the frontier is; no course topic while the diagnostic is unfinished")
    {
        Learner l({topic("F"), topic("C", {bare("F")}), topic("K")}, {"C", "K"});
        CHECK(lessonCandidates(l.s, NOW) == std::vector<int>{l.at("F"), l.at("K")});
        l.s.diagnosticPending = true;
        CHECK(lessonCandidates(l.s, NOW) == std::vector<int>{l.at("F")});
    }
}

TEST_CASE("SEL.6: a topic on the mastery floor is offered neither as a lesson nor as a review")
{
    Learner l({topic("M"), topic("C", {bare("M")})}, {"C"});
    l.s.masteryFloor = {l.at("M")};
    l.due("M", NOW);
    CHECK(!isReviewCandidate(l.s, 0, l.at("M"), NOW));
    CHECK(lessonCandidates(l.s, NOW) == std::vector<int>{l.at("C")});
    const Menu m = l.menu(NOW);
    CHECK(m.reviews.empty());
    CHECK(m.lessons == std::vector<MenuTask>{l.lesson("C")});
}

TEST_CASE("SEL.7: a lesson passed on a direct prerequisite holds a topic back for 24 hours")
{
    Learner l({topic("A"), topic("B", {bare("A")})});
    l.passed("A", 10.0);
    CHECK(!contains(lessonCandidates(l.s, 10.5), l.at("B")));
    CHECK(contains(lessonCandidates(l.s, 11.0), l.at("B")));
    // A placed prerequisite never holds a topic back.
    Learner placed({topic("A"), topic("B", {bare("A")})});
    placed.learn("A", 1, 1, 10.0);
    CHECK(contains(lessonCandidates(placed.s, 10.0), placed.at("B")));
}

TEST_CASE("SEL.8: review candidates come from every course and graph the learner has schedules in")
{
    Learner l({topic("E"), topic("C"), topic("N")}, {"C"});
    l.due("E", NOW); // learned in an earlier course of the same graph
    CHECK(isReviewCandidate(l.s, 0, l.at("E"), NOW));
    CHECK(!isReviewCandidate(l.s, 0, l.at("N"), NOW)); // no schedule
    // A due topic of another graph.
    Weighted other({topic("G"), topic("H", {w("G", 1)})});
    MenuGraph g{&other.graph, &other.weights, Schedules(std::size_t(other.graph.size())), [](int) { return 1.0; }, {}};
    g.schedules[std::size_t(other.at("G"))] = Schedule{1, 0.4, NOW};
    l.s.graphs.push_back(g);
    CHECK(isReviewCandidate(l.s, 1, other.at("G"), NOW));
    const Menu m = l.menu(NOW);
    CHECK(contains(m.reviews, l.review("E")));
    CHECK(contains(m.reviews, MenuTask{Offer::Review, 1, other.at("G")}));
    // No lesson in the enrolled graph knocks it out, and H of the other graph is never a lesson.
    CHECK(m.lessons.empty());
}

TEST_CASE("SEL.9: a failed review leaves its topic due, but its own review waits 24 hours")
{
    Learner l({topic("X"), topic("L", {w("X", 1)})});
    l.learn("X", 1, 0.2, 5.0);
    l.s.graphs[0].reviewFailedAt.assign(std::size_t(l.w.graph.size()), std::nullopt);
    l.s.graphs[0].reviewFailedAt[std::size_t(l.at("X"))] = 5.0;
    CHECK(!isReviewCandidate(l.s, 0, l.at("X"), 5.5));
    const Menu m = l.menu(5.5);
    CHECK(m.reviews.empty());
    CHECK(m.lessons == std::vector<MenuTask>{l.lesson("L")}); // a lesson that knocks X out may be
    CHECK(isReviewCandidate(l.s, 0, l.at("X"), 6.0));
    Learner noLesson({topic("X")});
    noLesson.learn("X", 1, 0.2, 5.0);
    noLesson.s.graphs[0].reviewFailedAt = {5.0};
    CHECK(noLesson.menu(5.5).reviews.empty());
    CHECK(noLesson.menu(6.0).reviews == std::vector<MenuTask>{noLesson.review("X")});
}

TEST_CASE("SEL.10: the predicted outcome is a pass with every question right")
{
    Learner l({topic("P"), topic("A", {w("P", 1)})});
    l.learn("P", 1, 0.3, NOW);
    const Prediction p = predictPass(l.s.graphs[0], l.at("A"), TaskKind::Lesson, NOW);
    REQUIRE(p.schedules[std::size_t(l.at("A"))].has_value()); // the lesson's own schedule (REP.6)
    REQUIRE(p.schedules[std::size_t(l.at("P"))].has_value());
    CHECK(currentMemory(*p.schedules[std::size_t(l.at("P"))], NOW) == doctest::Approx(1));
    // The prediction changes nothing in the learner's state.
    CHECK(l.schedules()[std::size_t(l.at("P"))]->memory == doctest::Approx(0.3));
    CHECK(!l.schedules()[std::size_t(l.at("A"))].has_value());
}

TEST_CASE("SEL.11: a knock-out needs the topic to stop being due; implicit credit needs W = 1")
{
    Learner full({topic("P"), topic("A", {w("P", 1)})});
    full.learn("P", 1, 0.3, NOW);
    CHECK(predictPass(full.s.graphs[0], full.at("A"), TaskKind::Lesson, NOW).knockedOut ==
          std::vector<int>{full.at("P")});

    Learner partial({topic("P"), topic("A", {w("P", 0.6)})});
    partial.learn("P", 1, 0.3, NOW);
    const Prediction p = predictPass(partial.s.graphs[0], partial.at("A"), TaskKind::Lesson, NOW);
    CHECK(currentMemory(*p.schedules[std::size_t(partial.at("P"))], NOW) == doctest::Approx(0.5));
    CHECK(p.knockedOut.empty());

    Learner slow({topic("P"), topic("A", {w("P", 1)})});
    slow.learn("P", 1, 0.3, NOW);
    const int pIndex = slow.at("P");
    slow.s.graphs[0].speedOf = [pIndex](int t) { return t == pIndex ? 0.8 : 1.0; };
    const Prediction q = predictPass(slow.s.graphs[0], slow.at("A"), TaskKind::Lesson, NOW);
    CHECK(q.knockedOut.empty());
    CHECK(q.schedules[std::size_t(pIndex)]->reps == doctest::Approx(1));
}

TEST_CASE("SEL.12: gain is the total rise in reps across the profile")
{
    Learner l({topic("T")});
    l.learn("T", 2, 0.7, NOW);
    const Prediction p = predictPass(l.s.graphs[0], l.at("T"), TaskKind::Review, NOW);
    CHECK(p.gain == doctest::Approx(0.6));
    CHECK(p.knockedOut.empty());
}

TEST_CASE("SEL.13: a due topic with speed below 1 is never knocked out by a lesson; it gets a review")
{
    Learner l({topic("S"), topic("A", {w("S", 1)})});
    l.due("S", NOW);
    const int s = l.at("S");
    l.s.graphs[0].speedOf = [s](int t) { return t == s ? 0.5 : 1.0; };
    CHECK(predictPass(l.s.graphs[0], l.at("A"), TaskKind::Lesson, NOW).knockedOut.empty());
    const Menu m = l.menu(NOW);
    CHECK(m.lessons.empty()); // a review stretch, and A covers nothing
    CHECK(m.reviews == std::vector<MenuTask>{l.review("S")});
}

TEST_CASE("SEL.14: covering lessons are chosen greedily by new knock-outs")
{
    // E, due too and covered by no lesson, keeps a review stretch so that only covering lessons show.
    Learner l({topic("P"), topic("Q"), topic("R"), topic("E"), topic("L1", {w("P", 1), w("Q", 1)}),
               topic("L2", {w("Q", 1)}), topic("L3", {w("R", 1)})});
    for (const char *id : {"P", "Q", "R", "E"})
        l.due(id, NOW);
    const Menu m = l.menu(NOW);
    CHECK(m.lessons == std::vector<MenuTask>{l.lesson("L1"), l.lesson("L3")});
    CHECK(m.reviews == std::vector<MenuTask>{l.review("E")});
}

TEST_CASE("SEL.14: an added review counts as knocking out its topic; a kept review does not")
{
    const std::vector<TopicDef> defs{topic("P"),
                                     topic("Q"),
                                     topic("R"),
                                     topic("E"),
                                     topic("L1", {w("P", 1), w("Q", 1)}),
                                     topic("L2", {w("Q", 1)}),
                                     topic("L3", {w("R", 1)})};
    SUBCASE("a remedial review on R: L3 would spare no review, so only L1 covers")
    {
        Learner l(defs);
        for (const char *id : {"P", "Q", "R", "E"})
            l.due(id, NOW);
        addRemedialReview(l.s.remediation, l.at("R"), true);
        const Menu m = l.menu(NOW, addedTasks(l.s, QuizState{}, {}, NOW));
        CHECK(m.lessons == std::vector<MenuTask>{l.lesson("L1")});
        CHECK(m.reviews == std::vector<MenuTask>{l.review("E")});
    }
    SUBCASE("a review on R kept from the previous menu: L3 is still chosen and the kept review withdrawn")
    {
        Learner l(defs);
        for (const char *id : {"P", "Q", "R", "E"})
            l.due(id, NOW);
        l.previous.reviews = {l.review("R")};
        const Menu m = l.menu(NOW);
        CHECK(m.lessons == std::vector<MenuTask>{l.lesson("L1"), l.lesson("L3")});
        CHECK(m.reviews == std::vector<MenuTask>{l.review("E")});
    }
}

TEST_CASE("SEL.15: a due topic that a lesson on the menu knocks out gets no review")
{
    Learner l({topic("P"), topic("O"), topic("L", {w("P", 1)})});
    l.due("P", NOW);
    l.due("O", NOW);
    const Menu m = l.menu(NOW);
    CHECK(m.lessons == std::vector<MenuTask>{l.lesson("L")});
    CHECK(m.reviews == std::vector<MenuTask>{l.review("O")});
}

TEST_CASE("SEL.16: reviews knock out the most backlog topics, then gain most")
{
    SUBCASE("a review on a topic not yet due wins when it knocks out the due topic and gains more")
    {
        Learner l({topic("O"), topic("N", {w("O", 1)})});
        l.learn("O", 1, 0.4, NOW);
        l.learn("N", 2, 0.7, NOW);
        CHECK(predictPass(l.s.graphs[0], l.at("N"), TaskKind::Review, NOW).gain == doctest::Approx(1.6));
        CHECK(predictPass(l.s.graphs[0], l.at("O"), TaskKind::Review, NOW).gain == doctest::Approx(1));
        CHECK(l.menu(NOW).reviews == std::vector<MenuTask>{l.review("N")});
    }
    SUBCASE("two reviews each knocking out one due topic: both, the larger gain first")
    {
        // D2's review also sends credit to E (W = 1), not due, so it gains more.
        Learner l({topic("D1"), topic("E"), topic("D2", {w("E", 1)})});
        l.learn("D1", 1, 0.4, NOW);
        l.learn("D2", 1, 0.4, NOW);
        l.fresh("E", NOW);
        const double g1 = predictPass(l.s.graphs[0], l.at("D1"), TaskKind::Review, NOW).gain;
        const double g2 = predictPass(l.s.graphs[0], l.at("D2"), TaskKind::Review, NOW).gain;
        REQUIRE(g2 > g1);
        CHECK(l.menu(NOW).reviews == std::vector<MenuTask>{l.review("D2"), l.review("D1")});
    }
}

TEST_CASE("SEL.17: lessons are ranked by tier, knock-outs, course descendants, gain, then id")
{
    std::vector<TopicDef> defs = {modTopic("K2", "", {}, true), modTopic("K1", "", {}, true), topic("S"),
                                  topic("F"), topic("Y", {bare("F")})};
    std::vector<const char *> course = {"K1", "K2", "S", "Y"};
    static const char *const d[] = {"d1", "d2", "d3", "d4", "d5"};
    for (const char *id : d) {
        defs.push_back(topic(id, {bare("S")}));
        course.push_back(id);
    }
    Learner l(defs, course);
    CHECK(l.menu(NOW).lessons == std::vector<MenuTask>{l.lesson("K1"), l.lesson("K2"), l.lesson("S")});
    Learner fewer({modTopic("K1", "", {}, true), topic("S"), topic("F"), topic("Y", {bare("F")}),
                   topic("d1", {bare("S")})},
                  {"K1", "S", "Y", "d1"});
    CHECK(fewer.menu(NOW).lessons == std::vector<MenuTask>{fewer.lesson("K1"), fewer.lesson("S"), fewer.lesson("F")});
}

TEST_CASE("SEL.18: during a review stretch only covering lessons are offered")
{
    Learner l({topic("D"), topic("L1"), topic("L2"), topic("L3"), topic("L4")});
    l.due("D", NOW);
    l.s.reviewsSinceLesson = 1;
    Menu m = l.menu(NOW);
    CHECK(m.lessons.empty());
    CHECK(m.reviews == std::vector<MenuTask>{l.review("D")});
    l.s.reviewsSinceLesson = 3;
    m = l.menu(NOW);
    CHECK(m.lessons.size() == 3);
    // No backlog: lessons fill the 3 places whatever the count.
    l.s.reviewsSinceLesson = 0;
    l.fresh("D", NOW);
    m = l.menu(NOW);
    CHECK(m.lessons == std::vector<MenuTask>{l.lesson("L1"), l.lesson("L2"), l.lesson("L3")});
    CHECK(m.reviews.empty());
}

TEST_CASE("SEL.18: covering lessons that end the stretch free the places: kept, then pulled, then SEL.17")
{
    // A ranks above Gp and K by SEL.17 (ids); K is kept, Gp pulled; neither knocks out P.
    Learner l({topic("P"), topic("L", {w("P", 1)}), topic("A"), topic("Gp"), topic("K")});
    l.due("P", NOW);
    l.s.reviewsSinceLesson = 0;
    l.s.gravity = {l.at("Gp")};
    l.previous.lessons = {l.lesson("K")};
    const Menu m = l.menu(NOW);
    CHECK(m.lessons == std::vector<MenuTask>{l.lesson("L"), l.lesson("K"), l.lesson("Gp")});
    CHECK(m.reviews.empty());
}

TEST_CASE("SEL.19: the count of reviews since the last lesson")
{
    int c = 0;
    c = reviewsSinceLesson(c, TaskKind::Review);
    c = reviewsSinceLesson(c, TaskKind::Review);
    c = reviewsSinceLesson(c, TaskKind::Quiz);
    c = reviewsSinceLesson(c, TaskKind::Review); // a remedial review is a review task
    CHECK(c == 3);
    CHECK(reviewsSinceLesson(c, TaskKind::Lesson) == 0); // passed, failed, returned or remedial alike
    CHECK(reviewsSinceLesson(c, TaskKind::Diagnostic) == 3);
    CHECK(reviewsSinceLesson(c, TaskKind::SkipCheck) == 3);
    CHECK(reviewsSinceLesson(c, TaskKind::Exam) == 3);
}

TEST_CASE("SEL.20: with a standing backlog, a learner who takes every lesson does one in every 4 tasks")
{
    std::vector<TopicDef> defs;
    std::vector<std::string> ids;
    for (int i = 0; i < 60; i++) {
        ids.push_back("D" + std::to_string(100 + i));
        ids.push_back("L" + std::to_string(100 + i));
    }
    for (const std::string &id : ids)
        defs.push_back(topic(id.c_str()));
    Learner l(defs);
    for (int i = 0; i < 60; i++)
        l.due(("D" + std::to_string(100 + i)).c_str(), 0);
    int lessons = 0;
    for (int task = 0; task < 40; task++) {
        const Day now = 0.01 * task;
        l.previous = l.menu(now);
        REQUIRE(!l.previous.reviews.empty()); // the backlog stands
        if (!l.previous.lessons.empty()) {
            l.finish(l.previous.lessons.front(), now);
            lessons++;
        } else
            l.finish(l.previous.reviews.front(), now);
    }
    CHECK(lessons >= 10);
}

TEST_CASE("SEL.21: a due topic no lesson can knock out is reviewed straight away")
{
    Learner l({topic("D"), topic("L")});
    l.due("D", NOW);
    l.s.reviewsSinceLesson = 5;
    CHECK(l.menu(NOW).reviews == std::vector<MenuTask>{l.review("D")});
}

TEST_CASE("SEL.22: tasks stay on the menu while valid")
{
    SUBCASE("a lesson knocking out a review's topic withdraws it; the other lesson is kept first")
    {
        Learner l({topic("O"), topic("L1", {w("O", 1)}), topic("L2"), topic("L3")});
        l.due("O", NOW);
        l.s.reviewsSinceLesson = 3;
        l.previous.lessons = {l.lesson("L1"), l.lesson("L2")};
        l.previous.reviews = {l.review("O")};
        l.finish(l.lesson("L1"), NOW + 0.01);
        const Menu m = l.menu(NOW + 0.02);
        CHECK(m.reviews.empty());
        CHECK(m.lessons == std::vector<MenuTask>{l.lesson("L2"), l.lesson("L3")});
    }
    SUBCASE("a kept task comes first, even when a new choice would rank higher")
    {
        Learner l({topic("A"), topic("B"), topic("C"), topic("Z")});
        l.previous.lessons = {l.lesson("Z")};
        CHECK(l.menu(NOW).lessons == std::vector<MenuTask>{l.lesson("Z"), l.lesson("A"), l.lesson("B")});
    }
    SUBCASE("during a review stretch a kept lesson that knocks out nothing steps aside")
    {
        Learner l({topic("D"), topic("L")});
        l.due("D", NOW);
        l.previous.lessons = {l.lesson("L")};
        CHECK(l.menu(NOW).lessons.empty());
        l.s.reviewsSinceLesson = 3;
        CHECK(l.menu(NOW).lessons == std::vector<MenuTask>{l.lesson("L")});
    }
    SUBCASE("a kept lesson withdrawn for the stretch is kept after all when covering lessons end it")
    {
        // A ranks above K by SEL.17, so K comes back by SEL.22, not by the fill.
        Learner l({topic("P"), topic("L", {w("P", 1)}), topic("A"), topic("K")});
        l.due("P", NOW);
        l.s.reviewsSinceLesson = 0;
        l.previous.lessons = {l.lesson("K")};
        const Menu m = l.menu(NOW);
        CHECK(m.lessons == std::vector<MenuTask>{l.lesson("L"), l.lesson("K"), l.lesson("A")});
        CHECK(m.reviews.empty());
    }
    SUBCASE("with a due topic no lesson knocks out, the stretch holds and the kept lesson stays withdrawn")
    {
        Learner l({topic("P"), topic("Q"), topic("L", {w("P", 1)}), topic("A"), topic("K")});
        l.due("P", NOW);
        l.due("Q", NOW);
        l.s.reviewsSinceLesson = 0;
        l.previous.lessons = {l.lesson("K")};
        const Menu m = l.menu(NOW);
        CHECK(m.lessons == std::vector<MenuTask>{l.lesson("L")});
        CHECK(m.reviews == std::vector<MenuTask>{l.review("Q")});
    }
    SUBCASE("two kept reviews never stand for one due topic: the earlier is kept")
    {
        // N, not due, knocks out P by its credit (W = 1).
        Learner l({topic("P"), topic("N", {w("P", 1)})});
        l.due("P", NOW);
        l.fresh("N", NOW);
        l.s.reviewsSinceLesson = 3;
        l.previous.reviews = {l.review("P"), l.review("N")};
        const Menu m = l.menu(NOW);
        CHECK(m.reviews == std::vector<MenuTask>{l.review("P")});
    }
    SUBCASE("while QUIZ.8 holds the menu, kept tasks are hidden, not dropped")
    {
        Learner l({topic("L")});
        l.previous.lessons = {l.lesson("L")};
        const MenuTask quiz{Offer::Quiz, 0, 0};
        const Menu held = l.menu(NOW, {quiz}, true);
        CHECK(held.quizOnly);
        CHECK(shownTasks(held) == std::vector<MenuTask>{quiz});
        CHECK(held.lessons == std::vector<MenuTask>{l.lesson("L")});
        l.previous = held;
        const Menu after = l.menu(NOW, {}, true); // the quiz started: no longer added
        CHECK(!after.quizOnly);
        CHECK(shownTasks(after) == std::vector<MenuTask>{l.lesson("L")});
    }
}

TEST_CASE("SEL.23: nothing due and no lesson candidate gives an empty menu")
{
    Learner l({topic("A"), topic("B", {bare("A")})});
    l.fresh("A", NOW);
    l.fresh("B", NOW);
    const Menu m = l.menu(NOW);
    CHECK(m.lessons.empty());
    CHECK(m.reviews.empty());
    CHECK(shownTasks(m).empty());
}

TEST_CASE("SEL.24: related lessons are kept apart")
{
    const std::vector<TopicDef> defs = {modTopic("A1", "a"), modTopic("A2", "a"), modTopic("A3", "a"),
                                        modTopic("B1", "b"), modTopic("B0", "b")};
    SUBCASE("a module mate goes after every other candidate")
    {
        Learner l(defs);
        l.learn("B0", 5, 1, NOW - 10); // placed, not due
        CHECK(l.menu(NOW).lessons == std::vector<MenuTask>{l.lesson("A1"), l.lesson("B1"), l.lesson("A2")});
    }
    SUBCASE("a lesson passed 2 days ago makes its module mates close; 4 days ago it does not")
    {
        Learner l(defs);
        l.passed("B0", NOW - 2);
        CHECK(l.menu(NOW).lessons == std::vector<MenuTask>{l.lesson("A1"), l.lesson("A2"), l.lesson("A3")});
        l.s.lessonPassedAt[std::size_t(l.at("B0"))] = NOW - 4;
        CHECK(l.menu(NOW).lessons == std::vector<MenuTask>{l.lesson("A1"), l.lesson("B1"), l.lesson("A2")});
    }
    SUBCASE("a confusion mark makes either side close")
    {
        TopicDef x = modTopic("C2", "x");
        x.interferesWith = {"C1"};
        Learner l({modTopic("C1", "y"), x, modTopic("C3", "z")});
        CHECK(l.menu(NOW).lessons == std::vector<MenuTask>{l.lesson("C1"), l.lesson("C3"), l.lesson("C2")});
    }
    SUBCASE("a covering lesson is chosen though close")
    {
        Learner l({topic("P"), modTopic("A1", "a"), modTopic("A2", "a", {w("P", 1)}), modTopic("Z", "z")});
        l.due("P", NOW);
        l.previous.lessons = {l.lesson("A1")};
        l.s.reviewsSinceLesson = 3;
        const Menu m = l.menu(NOW);
        CHECK(m.lessons == std::vector<MenuTask>{l.lesson("A1"), l.lesson("A2"), l.lesson("Z")});
        CHECK(m.reviews.empty());
    }
    SUBCASE("a returned lesson added by remediation counts for closeness")
    {
        Learner l({modTopic("A0", "a"), modTopic("A1", "a"), modTopic("B1", "b")});
        l.s.remediation.waiting.push_back(WaitingLesson{l.at("A0"), NOW - 2, 0, {}});
        const std::vector<MenuTask> added = addedTasks(l.s, QuizState{}, {}, NOW);
        REQUIRE(added == std::vector<MenuTask>{{Offer::ReturnedLesson, 0, l.at("A0")}});
        CHECK(l.menu(NOW, added).lessons == std::vector<MenuTask>{l.lesson("B1"), l.lesson("A1")});
    }
}

TEST_CASE("SEL.24, G-SEL.10: closeness orders lessons, never bars them")
{
    const std::vector<TopicDef> defs = {modTopic("A1", "a"), modTopic("A2", "a"), modTopic("A3", "a"),
                                        modTopic("B1", "b"), modTopic("B0", "b")};
    SUBCASE("G-SEL.10: close lessons are still offered when no other candidate is left")
    {
        Learner l({modTopic("A1", "a"), modTopic("A2", "a"), modTopic("A3", "a")});
        CHECK(l.menu(NOW).lessons == std::vector<MenuTask>{l.lesson("A1"), l.lesson("A2"), l.lesson("A3")});
    }
    SUBCASE("SEL.24: less than 3 days; a lesson passed exactly 3 days ago no longer makes mates close")
    {
        Learner l(defs);
        l.passed("B0", NOW - 2.99);
        CHECK(l.menu(NOW).lessons == std::vector<MenuTask>{l.lesson("A1"), l.lesson("A2"), l.lesson("A3")});
        l.s.lessonPassedAt[std::size_t(l.at("B0"))] = NOW - 3;
        CHECK(l.menu(NOW).lessons == std::vector<MenuTask>{l.lesson("A1"), l.lesson("B1"), l.lesson("A2")});
    }
    SUBCASE("SEL.24: a topic learned without a passed lesson (placed) does not make mates close")
    {
        Learner l(defs);
        l.learn("B0", 5, 1, NOW - 1);
        CHECK(l.menu(NOW).lessons == std::vector<MenuTask>{l.lesson("A1"), l.lesson("B1"), l.lesson("A2")});
    }
    SUBCASE("SEL.24: a lesson passed in the session spaces its mates on later menus, for 3 days")
    {
        Learner l(defs);
        l.learn("B0", 5, 1, NOW - 10);
        REQUIRE(l.menu(NOW).lessons == std::vector<MenuTask>{l.lesson("A1"), l.lesson("B1"), l.lesson("A2")});
        l.finish(l.lesson("A1"), NOW);
        l.s.reviewsSinceLesson = REVIEW_STRETCH; // a due A1 must not start a review stretch here
        CHECK(l.menu(NOW + 1).lessons == std::vector<MenuTask>{l.lesson("B1"), l.lesson("A2"), l.lesson("A3")});
        CHECK(l.menu(NOW + 3).lessons == std::vector<MenuTask>{l.lesson("A2"), l.lesson("B1"), l.lesson("A3")});
    }
    SUBCASE("SEL.24: topics without a module are each a module of their own, so not close to each other")
    {
        Learner l({modTopic("A1", "a"), modTopic("A2", "a"), topic("N1"), topic("N2")});
        CHECK(l.menu(NOW).lessons == std::vector<MenuTask>{l.lesson("A1"), l.lesson("N1"), l.lesson("N2")});
    }
    SUBCASE("SEL.24: a confusion mark with a lesson passed within 3 days makes the candidate close")
    {
        TopicDef x = modTopic("C1", "x");
        x.interferesWith = {"Y"};
        Learner l({x, modTopic("C2", "z"), modTopic("C3", "w"), modTopic("C4", "v"), modTopic("Y", "y")});
        l.passed("Y", NOW - 1);
        CHECK(l.menu(NOW).lessons == std::vector<MenuTask>{l.lesson("C2"), l.lesson("C3"), l.lesson("C4")});
    }
    SUBCASE("SEL.24: a review on the menu does not make a lesson close; reviews are chosen without the rule")
    {
        Learner l(defs);
        l.due("B0", NOW);
        l.s.reviewsSinceLesson = REVIEW_STRETCH; // no review stretch
        const Menu m = l.menu(NOW);
        CHECK(m.reviews == std::vector<MenuTask>{l.review("B0")});
        CHECK(m.lessons == std::vector<MenuTask>{l.lesson("A1"), l.lesson("B1"), l.lesson("A2")});
    }
    SUBCASE("SEL.24: a kept lesson counts for the closeness of the fill")
    {
        Learner l({modTopic("A1", "a"), modTopic("A2", "a"), modTopic("B1", "b")});
        l.previous.lessons = {l.lesson("A2")};
        CHECK(l.menu(NOW).lessons == std::vector<MenuTask>{l.lesson("A2"), l.lesson("B1"), l.lesson("A1")});
    }
    SUBCASE("SEL.24, SEL.28: pulled lessons take close ones last")
    {
        Learner l({modTopic("p1", "a"), modTopic("p2", "a"), modTopic("q1", "b"),
                   modTopic("T", "t", {bare("p1"), bare("p2"), bare("q1")})});
        l.s.gravity = {l.at("T")};
        CHECK(l.menu(NOW).lessons == std::vector<MenuTask>{l.lesson("p1"), l.lesson("q1"), l.lesson("p2")});
    }
    SUBCASE("SEL.24, SEL.28: in a review stretch, the pulled lessons that knock out a due topic, close last")
    {
        Learner l({topic("D"), modTopic("p1", "a", {w("D", 1)}), modTopic("p2", "a", {w("D", 1)}),
                   modTopic("q1", "b", {w("D", 1)}), modTopic("T", "t", {bare("p1"), bare("p2"), bare("q1")})});
        l.due("D", NOW);
        l.s.reviewsSinceLesson = 0;
        l.s.gravity = {l.at("T")};
        CHECK(l.menu(NOW).lessons == std::vector<MenuTask>{l.lesson("p1"), l.lesson("q1"), l.lesson("p2")});
    }
    SUBCASE("SEL.24, SEL.28: pulled lessons skipped for the stretch come back after the covering lesson, close last")
    {
        Learner l({topic("D"), modTopic("L", "c", {w("D", 1)}), modTopic("p1", "a"), modTopic("p2", "a"),
                   modTopic("q1", "b"), modTopic("T", "t", {bare("p1"), bare("p2"), bare("q1")})});
        l.due("D", NOW);
        l.s.reviewsSinceLesson = 0;
        l.s.gravity = {l.at("T")};
        CHECK(l.menu(NOW).lessons == std::vector<MenuTask>{l.lesson("L"), l.lesson("p1"), l.lesson("q1")});
    }
    SUBCASE("SEL.24: a remedial lesson added by remediation counts for closeness")
    {
        Learner l({modTopic("A0", "a"), modTopic("A1", "a"), modTopic("B1", "b")});
        l.learn("A0", 5, 1, NOW - 10); // placed long ago: only the remedial lesson makes A1 close
        const std::vector<MenuTask> added = {{Offer::RemedialLesson, 0, l.at("A0")}};
        CHECK(l.menu(NOW, added).lessons == std::vector<MenuTask>{l.lesson("B1"), l.lesson("A1")});
    }
}

TEST_CASE("SEL.26: added tasks come first, keep their order and count as on the menu")
{
    SUBCASE("a remedial review on P, and 3 other backlog topics")
    {
        Learner l({topic("P"), topic("A"), topic("B"), topic("C")});
        for (const char *id : {"P", "A", "B", "C"})
            l.due(id, NOW);
        addRemedialReview(l.s.remediation, l.at("P"), true);
        const std::vector<MenuTask> added = addedTasks(l.s, QuizState{}, {}, NOW);
        REQUIRE(added == std::vector<MenuTask>{{Offer::RemedialReview, 0, l.at("P")}});
        const Menu m = l.menu(NOW, added);
        CHECK(m.reviews == std::vector<MenuTask>{l.review("A"), l.review("B"), l.review("C")});
        const std::vector<MenuTask> shown = shownTasks(m);
        CHECK(shown.front() == added.front());
        CHECK(shown.size() == 4);
    }
    SUBCASE("added tasks keep the order in which they were added")
    {
        Learner l({topic("P"), topic("Q")});
        l.fresh("P", NOW);
        l.fresh("Q", NOW);
        const MenuTask p{Offer::RemedialReview, 0, l.at("P")}, q{Offer::RemedialReview, 0, l.at("Q")};
        l.previous.added = {q};
        CHECK(l.menu(NOW, {p, q}).added == std::vector<MenuTask>{q, p});
    }
    SUBCASE("a lesson whose only knock-out is P under an added review on P is no covering lesson, and P is no backlog")
    {
        // M, core, ranks above L by SEL.17: L comes by the fill (after M), not as a covering lesson.
        Learner l({topic("P"), topic("L", {w("P", 1)}), modTopic("M", "", {}, true)});
        l.due("P", NOW);
        l.s.reviewsSinceLesson = 0;
        addRemedialReview(l.s.remediation, l.at("P"), true);
        const Menu m = l.menu(NOW, addedTasks(l.s, QuizState{}, {}, NOW));
        CHECK(m.lessons == std::vector<MenuTask>{l.lesson("M"), l.lesson("L")}); // no review stretch
        CHECK(m.reviews.empty());
    }
}

TEST_CASE("SEL.28: pulled lessons take places before every other new choice")
{
    SUBCASE("with no backlog, the gravity topic's ancestors on the frontier come first")
    {
        // k1-k3 are core and rank above p1 and p2 by SEL.17; T needs p1 and p2.
        Learner l({modTopic("k1", "", {}, true), modTopic("k2", "", {}, true), modTopic("k3", "", {}, true),
                   topic("p1"), topic("p2"), topic("T", {bare("p1"), bare("p2")})});
        CHECK(l.menu(NOW).lessons == std::vector<MenuTask>{l.lesson("k1"), l.lesson("k2"), l.lesson("k3")});
        l.s.gravity = {l.at("T")};
        CHECK(l.menu(NOW).lessons == std::vector<MenuTask>{l.lesson("p1"), l.lesson("p2"), l.lesson("k1")});
    }
    SUBCASE("one layer a day: the next ancestor waits 24 hours after its prerequisite's lesson (SEL.7)")
    {
        Learner l({topic("P1"), topic("Q", {bare("P1")}), topic("T", {bare("Q")}), modTopic("k", "", {}, true)});
        l.s.gravity = {l.at("T")};
        l.passed("P1", 10.0);
        CHECK_FALSE(contains(l.menu(10.5).lessons, l.lesson("Q")));
        CHECK(l.menu(11.0).lessons.front() == l.lesson("Q"));
    }
    SUBCASE("during a review stretch a pulled lesson is offered only if it knocks out a due topic")
    {
        Learner l({topic("D"), topic("P1"), topic("T", {bare("P1")})});
        l.due("D", NOW);
        l.s.reviewsSinceLesson = 0;
        l.s.gravity = {l.at("T")};
        CHECK(l.menu(NOW).lessons.empty());
        Learner k({topic("D"), topic("P1", {w("D", 1)}), topic("T", {bare("P1")})});
        k.due("D", NOW);
        k.s.reviewsSinceLesson = 0;
        k.s.gravity = {k.at("T")};
        CHECK(k.menu(NOW).lessons == std::vector<MenuTask>{k.lesson("P1")});
    }
    SUBCASE("a gravity topic beyond the frontier is never offered; its ancestor on the frontier is")
    {
        Learner l({topic("X"), topic("T", {bare("X")})});
        l.s.gravity = {l.at("T")};
        const Menu m = l.menu(NOW);
        CHECK(m.lessons == std::vector<MenuTask>{l.lesson("X")});
    }
    SUBCASE("a mark on a learned topic pulls nothing")
    {
        Learner l({modTopic("k", "", {}, true), topic("P1"), topic("T", {bare("P1")})});
        l.passed("P1", NOW - 5);
        l.passed("T", NOW - 4);
        l.s.gravity = {l.at("T")};
        CHECK(l.menu(NOW).lessons == std::vector<MenuTask>{l.lesson("k")});
    }
    SUBCASE("pulled lessons skipped for the stretch come back once covering lessons end it")
    {
        // C ranks above P1 by SEL.17 (id); P1 carries the gravity mark and knocks out nothing.
        Learner l({topic("D"), topic("L", {w("D", 1)}), topic("C"), topic("P1")});
        l.due("D", NOW);
        l.s.reviewsSinceLesson = 0;
        l.s.gravity = {l.at("P1")};
        CHECK(l.menu(NOW).lessons == std::vector<MenuTask>{l.lesson("L"), l.lesson("P1"), l.lesson("C")});
    }
    SUBCASE("a kept lesson withdrawn for the stretch comes back before the skipped pulled lesson")
    {
        Learner l({topic("D"), topic("L", {w("D", 1)}), topic("C"), topic("K"), topic("P1")});
        l.due("D", NOW);
        l.s.reviewsSinceLesson = 0;
        l.s.gravity = {l.at("P1")};
        l.previous.lessons = {l.lesson("K")};
        CHECK(l.menu(NOW).lessons == std::vector<MenuTask>{l.lesson("L"), l.lesson("K"), l.lesson("P1")});
    }
    SUBCASE("with a due topic no lesson knocks out, the pulled lesson stays skipped")
    {
        Learner l({topic("D"), topic("E"), topic("L", {w("D", 1)}), topic("C"), topic("P1")});
        l.due("D", NOW);
        l.due("E", NOW);
        l.s.reviewsSinceLesson = 0;
        l.s.gravity = {l.at("P1")};
        const Menu m = l.menu(NOW);
        CHECK(m.lessons == std::vector<MenuTask>{l.lesson("L")});
        CHECK(m.reviews == std::vector<MenuTask>{l.review("E")});
    }
}

TEST_CASE("SEL.1, REM.7, REM.15, REM.31: remediation's tasks are worked out afresh each time")
{
    Learner l({topic("P"), topic("T", {bare("P")})});
    l.passed("P", 0);
    l.s.remediation.waiting.push_back(WaitingLesson{l.at("T"), NOW, 0, {}});
    CHECK(addedTasks(l.s, QuizState{}, {}, NOW + 0.5).empty()); // paused (REM.5)
    const MenuTask returned{Offer::ReturnedLesson, 0, l.at("T")};
    CHECK(addedTasks(l.s, QuizState{}, {}, NOW + 1) == std::vector<MenuTask>{returned});
    // P loses its credit: the returned lesson leaves the menu, and P comes as a remedial lesson.
    l.s.credited[std::size_t(l.at("P"))] = false;
    l.schedules()[std::size_t(l.at("P"))].reset();
    CHECK(addedTasks(l.s, QuizState{}, {}, NOW + 1) == std::vector<MenuTask>{{Offer::RemedialLesson, 0, l.at("P")}});
    // A remedial review on a topic without a schedule is not offered (REM.31).
    addRemedialReview(l.s.remediation, l.at("P"), true);
    CHECK(addedTasks(l.s, QuizState{}, {}, NOW + 1) == std::vector<MenuTask>{{Offer::RemedialLesson, 0, l.at("P")}});
}

TEST_CASE("SEL.1, QUIZ.52: a quiz or retake with nothing eligible is not offered")
{
    Learner l({topic("A"), topic("B")});
    QuizState quiz;
    addQuiz(quiz);
    const QuizTopic a{0, l.at("A")}, b{0, l.at("B")};
    CHECK(addedTasks(l.s, quiz, {a}, NOW) == std::vector<MenuTask>{{Offer::Quiz, 0, 0}});
    CHECK(addedTasks(l.s, quiz, {}, NOW).empty());
    // The quiz on the menu holds it only while it is there.
    CHECK(!l.menu(NOW, {}, true).quizOnly);

    QuizState retake;
    retake.retake = PendingRetake{{a}, START_SECONDS_PER_QUESTION, NOW - 2, {}};
    CHECK(addedTasks(l.s, retake, {a, b}, NOW) == std::vector<MenuTask>{{Offer::Retake, 0, 0}});
    CHECK(addedTasks(l.s, retake, {b}, NOW).empty());
}
