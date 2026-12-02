// Conformance tests for course sequences: next-course links, promotion, lower courses and holistic
// mode (GRAPH.37-40), and the check that switching holistic mode on runs (PLACE.31). Whole
// sessions go through the learner reducer (profile.h). Times are in days.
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

/**
 * The graph zeros, ones → twos → threes → fours, as three courses:
 *   0: {zeros, ones} → 1: {twos, threes} → 2: {fours}, the last promotion-only and not holistic.
 * Course 1's foundation is ones; its holistic topic is zeros, in the course below it.
 */
std::vector<TopicDef> defs()
{
    return {topic("zeros"), topic("ones"), topic("twos", {w("ones", 1)}), topic("threes", {w("twos", 1)}),
            topic("fours", {w("threes", 1)})};
}

std::vector<GraphCourse> sequence(const Graph &g)
{
    const auto at = [&](const char *id) { return *g.find(id); };
    GraphCourse first{"first", {at("zeros"), at("ones")}, {}, 1};
    GraphCourse second{"second", {at("twos"), at("threes")}, {}, 2};
    GraphCourse third{"third", {at("fours")}, {}, std::nullopt, true, false};
    return {first, second, third};
}

std::vector<TaskAnswer> pass() { return {TaskAnswer{true, 30}, TaskAnswer{true, 30}}; }

bool has(const std::vector<MenuTask> &list, Offer offer, int topic)
{
    return std::find(list.begin(), list.end(), MenuTask{offer, 0, topic}) != list.end();
}

/** One learner on the package of three courses. */
struct Learner
{
    Profile s;

    Learner()
    {
        Graph g = buildGraph(defs());
        std::vector<GraphCourse> courses = sequence(g);
        s = newProfile(profileCourses(std::move(g), std::move(courses)));
    }

    int at(const char *id) const { return *s.course->graph.find(id); }
    void operator()(const ProfileEvent &e) { s = apply(s, e); }
    void diagnoseNothing(Day t)
    {
        (*this)(DiagnosticStarted{t});
        while (const std::optional<int> next = nextDiagnosticQuestion(s))
            (*this)(DiagnosticAnswered{{*next, false, 30, true}, t});
    }
    void lesson(const char *id, Day t) { (*this)(LessonFinished{at(id), pass(), t}); }
    const Menu &menu(Day t)
    {
        (*this)(MenuAsked{t});
        return s.menu;
    }
    bool learned(const char *id) const { return s.schedules[std::size_t(at(id))].has_value(); }
    bool offered(const char *id, Day t) { return has(menu(t).lessons, Offer::Lesson, at(id)); }
};

std::vector<bool> only(const Graph &g, std::vector<const char *> ids)
{
    std::vector<bool> out(g.topics.size(), false);
    for (const char *id : ids)
        out[std::size_t(*g.find(id))] = true;
    return out;
}

} // namespace

// --- The graph ----------------------------------------------------------------------------

TEST_CASE("GRAPH.37: next-course links form no cycle")
{
    std::vector<GraphCourse> c(3);
    c[0].next = 1;
    c[1].next = 2;
    CHECK(courseCycle(c).empty());
    c[2].next = 1;
    CHECK(courseCycle(c) == std::vector<int>{1, 2});
    c[2].next = 2; // a course that names itself
    CHECK(courseCycle(c) == std::vector<int>{2});
}

TEST_CASE("GRAPH.39: the lower courses lead to a course through next-course links, transitively")
{
    const Graph g = buildGraph(defs());
    const std::vector<GraphCourse> c = sequence(g);
    CHECK(lowerCourses(c, 0).empty());
    CHECK(lowerCourses(c, 1) == std::vector<int>{0});
    CHECK(lowerCourses(c, 2) == std::vector<int>{0, 1});
}

TEST_CASE("GRAPH.40: the holistic topics are the lower courses' topics and ancestors, minus the course, its foundations and floor")
{
    const Graph g = buildGraph(defs());
    std::vector<GraphCourse> c = sequence(g);
    // Course 1: the lower course's {zeros, ones}; ones is a foundation of twos.
    CHECK(holisticTopics(g, c, 1) == only(g, {"zeros"}));
    // Course 2: {zeros, ones, twos, threes}; ones, twos and threes are its foundations.
    CHECK(holisticTopics(g, c, 2) == only(g, {"zeros"}));
    // The first course has no lower course.
    CHECK(holisticTopics(g, c, 0) == only(g, {}));
    // A topic on the mastery floor is no holistic topic.
    c[1].masteryFloor = {*g.find("zeros")};
    CHECK(holisticTopics(g, c, 1) == only(g, {}));
}

TEST_CASE("GRAPH.37: a course is complete when every course topic is learned, and promotion goes on along the sequence")
{
    const Graph g = buildGraph(defs());
    const std::vector<GraphCourse> c = sequence(g);
    CHECK_FALSE(isCourseComplete(c[0], only(g, {"zeros"})));
    CHECK(isCourseComplete(c[0], only(g, {"zeros", "ones"})));
    // Promotion goes on while the next course is complete too.
    CHECK(promotedCourse(c, 0, only(g, {"zeros"})) == 0);
    CHECK(promotedCourse(c, 0, only(g, {"zeros", "ones"})) == 1);
    CHECK(promotedCourse(c, 0, only(g, {"zeros", "ones", "twos", "threes"})) == 2);
    // With no next course the learner stays.
    CHECK(promotedCourse(c, 2, only(g, {"zeros", "ones", "twos", "threes", "fours"})) == 2);
    // SEL.29, SEL.31: a course held (test-prep mode, a review period) is not left.
    CHECK(promotedCourse(c, 0, only(g, {"zeros", "ones"}), {true, false, false}) == 0);
    CHECK(promotedCourse(c, 0, only(g, {"zeros", "ones", "twos", "threes"}), {false, true, false}) == 1);
}

// --- Sessions -----------------------------------------------------------------------------

TEST_CASE("GRAPH.37, PLACE.5: finishing a course promotes the learner at once, keeping the profile and owing no diagnostic")
{
    Learner l;
    CHECK(l.s.enrolled == 0);
    l.diagnoseNothing(0);
    l.lesson("zeros", 0.1);
    l.lesson("ones", 0.2);
    CHECK(l.s.enrolled == 1);
    CHECK_FALSE(l.s.diagnosticDue); // PLACE.5: promotion starts no diagnostic
    CHECK(l.learned("zeros"));     // the whole profile is kept
    CHECK(l.learned("ones"));
    CHECK(l.offered("twos", 2)); // SEL.5: the lessons are the new course's
    l.lesson("twos", 2.1);
    l.lesson("threes", 3.1);
    CHECK(l.s.enrolled == 2); // GRAPH.38: a promotion-only course is reached by promotion
    l.lesson("fours", 4.1);
    l.menu(5);
    CHECK(l.s.enrolled == 2); // no next course: the learner stays
}

TEST_CASE("GRAPH.38, PLACE.5: a promotion-only course cannot be chosen; another can, and owes its first diagnostic")
{
    Learner l;
    l(CourseChosen{2});
    CHECK(l.s.enrolled == 0);
    l(CourseChosen{1});
    CHECK(l.s.enrolled == 1);
    CHECK(l.s.diagnosticDue); // PLACE.5: no topic of the course itself learned
    l.diagnoseNothing(0);
    CHECK(l.offered("ones", 0)); // a foundation of the course (SEL.5)
    // The first course owed its diagnostic; with a topic of its own learned it owes none.
    l.lesson("ones", 0.1);
    l.lesson("twos", 1.1);
    l(CourseChosen{0});
    CHECK(l.s.enrolled == 0);
    CHECK_FALSE(l.s.diagnosticDue);
    CHECK_THROWS(l(CourseChosen{7}));
}

TEST_CASE("GRAPH.37: choosing a complete course with a next course promotes at once")
{
    Learner l;
    l.diagnoseNothing(0);
    l.lesson("zeros", 0.1);
    l.lesson("ones", 0.2);
    REQUIRE(l.s.enrolled == 1);
    l(CourseChosen{0});
    CHECK(l.s.enrolled == 1);
}

TEST_CASE("PLACE.33: switching course pauses an open diagnostic, which resumes on coming back")
{
    Learner l;
    l(DiagnosticStarted{0});
    const std::optional<int> first = nextDiagnosticQuestion(l.s);
    REQUIRE(first);
    l(DiagnosticAnswered{{*first, false, 30, true}, 0});
    l(CourseChosen{1});
    CHECK_FALSE(l.s.diagnostic);
    CHECK(l.s.diagnosticDue); // course 1's own first diagnostic
    l(CourseChosen{0});
    REQUIRE(l.s.diagnostic);
    CHECK(l.s.diagnostic->answers.size() == 1);
}

TEST_CASE("GRAPH.40: holistic mode widens the lesson candidates, and switching it off keeps what was learned")
{
    Learner l;
    l(CourseChosen{1});
    l.diagnoseNothing(0);
    CHECK_FALSE(l.s.holistic[1]); // off until switched on
    CHECK_FALSE(l.offered("zeros", 0));
    l(HolisticSet{1, true});
    CHECK(l.s.holistic[1]);
    CHECK(l.offered("zeros", 0)); // SEL.5: a holistic topic is a lesson candidate
    l.lesson("zeros", 0.1);
    l(HolisticSet{1, false});
    CHECK_FALSE(l.s.holistic[1]);
    CHECK(l.learned("zeros")); // REP.7: what was learned there stays learned
    // A course marked not holistic never has the mode on.
    l(HolisticSet{2, true});
    CHECK_FALSE(l.s.holistic[2]);
}

TEST_CASE("GRAPH.40, PLACE.4: with holistic mode on, the holistic topics are in the diagnostic scope")
{
    Learner l;
    l(CourseChosen{1});
    l(HolisticSet{1, true});
    l(DiagnosticStarted{0});
    REQUIRE(l.s.diagnostic);
    CHECK(l.s.diagnostic->scope[std::size_t(l.at("zeros"))]);
    CHECK(std::count(l.s.diagnostic->pool.begin(), l.s.diagnostic->pool.end(), l.at("zeros")) == 1);
    Learner off;
    off(CourseChosen{1});
    off(DiagnosticStarted{0});
    REQUIRE(off.s.diagnostic);
    CHECK_FALSE(off.s.diagnostic->scope[std::size_t(off.at("zeros"))]);
}

TEST_CASE("PLACE.31, GRAPH.40: switching holistic mode on checks whether a supplemental diagnostic is needed")
{
    // The diagnostic asked nothing about zeros, which is left at 0 and can be asked.
    Learner l;
    l(CourseChosen{1});
    l.diagnoseNothing(0);
    l(HolisticSet{1, true});
    CHECK(l.s.supplementalDue[1]);
    // Off takes the holistic topics out of the scope again.
    l(HolisticSet{1, false});
    CHECK_FALSE(l.s.supplementalDue[1]);
    // Zeros already learned is outside the scope: nothing to target.
    Learner learned;
    learned.diagnoseNothing(0);
    learned.lesson("zeros", 0.1);
    learned(CourseChosen{1});
    learned.diagnoseNothing(1);
    learned(HolisticSet{1, true});
    CHECK_FALSE(learned.s.supplementalDue[1]);
    // Before the course's first diagnostic there is nothing to replay: the first one covers it.
    Learner fresh;
    fresh(CourseChosen{1});
    fresh(HolisticSet{1, true});
    CHECK_FALSE(fresh.s.supplementalDue[1]);
}

TEST_CASE("GRAPH.37, CONT.49: the first course with a required multistep is complete, and promotes, once it is passed")
{
    Learner l;
    Graph g = buildGraph(defs());
    std::vector<GraphCourse> courses = sequence(g);
    const std::vector<MultistepDef> required{{{*g.find("zeros"), *g.find("ones")}, true}};
    l.s = newProfile(profileCourses(std::move(g), std::move(courses), required));
    l.diagnoseNothing(0);
    l.lesson("zeros", 0.1);
    l.lesson("ones", 0.2);
    CHECK(l.s.enrolled == 0); // every topic learned, the required multistep not yet passed
    l.menu(1);
    REQUIRE(l.s.multisteps.current); // CONT.51: it comes when nothing else waits
    l(MultistepStarted{1});
    l(MultistepAnswered{true, 30, 1.01});
    l(MultistepAnswered{true, 30, 1.02});
    CHECK(l.s.enrolled == 1);
    CHECK(l.learned("ones"));
}

namespace {

using CourseList = std::vector<std::pair<std::vector<const char *>, std::optional<int>>>;

/** A learner on the graph of `defs`, with courses given as their topic ids and next course. */
Learner on(const std::vector<TopicDef> &defs, const CourseList &courses)
{
    Learner l;
    Graph g = buildGraph(defs);
    std::vector<GraphCourse> list;
    for (std::size_t c = 0; c < courses.size(); c++) {
        GraphCourse course{"c" + std::to_string(c), {}, {}, courses[c].second};
        for (const char *id : courses[c].first)
            course.topics.push_back(*g.find(id));
        list.push_back(course);
    }
    l.s = newProfile(profileCourses(std::move(g), std::move(list)));
    return l;
}

} // namespace

TEST_CASE("PLACE.5, GRAPH.37, GRAPH.2: a promoted learner owes no diagnostic and carries the shared topics in")
{
    // X = {A, B} names Y = {A, B, C}, with C after B.
    Learner l = on({topic("A"), topic("B", {w("A", 1)}), topic("C", {w("B", 1)})}, {{{"A", "B"}, 1}, {{"A", "B", "C"}, {}}});
    l.diagnoseNothing(0);
    l.lesson("A", 0.1);
    l.lesson("B", 0.2);
    const Schedule a = *l.s.schedules[std::size_t(l.at("A"))];
    REQUIRE(l.s.enrolled == 1);
    CHECK_FALSE(l.s.diagnosticDue);
    CHECK_FALSE(l.s.diagnostic);
    CHECK(l.learned("A")); // learned in Y, with their schedules
    CHECK(l.learned("B"));
    CHECK(l.s.schedules[std::size_t(l.at("A"))]->reps == a.reps);
    const Menu &m = l.menu(2); // SEL.7: a day after B
    REQUIRE(m.lessons.size() == 1);
    CHECK(m.lessons[0] == MenuTask{Offer::Lesson, 0, l.at("C")});
}

TEST_CASE("PLACE.5: promotion into a course whose unstarted diagnostic was owed starts none")
{
    Learner l;
    l(CourseChosen{1});
    REQUIRE(l.s.diagnosticDue); // owed on the second course, not started
    l(CourseChosen{0});
    l.diagnoseNothing(0);
    l.lesson("zeros", 0.1);
    l.lesson("ones", 0.2);
    REQUIRE(l.s.enrolled == 1);
    CHECK_FALSE(l.s.diagnosticDue);
    CHECK_FALSE(l.s.diagnostic);
    CHECK(l.offered("twos", 2));
}

TEST_CASE("PLACE.5, PLACE.33: owing is judged on each entry; a started diagnostic resumes, T learned or not")
{
    // X = {U} with foundation T; Y = {T, V}. T is learned in X as its foundation.
    const std::vector<TopicDef> defs{topic("T"), topic("U", {w("T", 1)}), topic("V")};
    const CourseList courses{{{"U"}, {}}, {{"T", "V"}, {}}};
    for (const bool learnT : {true, false}) {
        Learner l = on(defs, courses);
        l(CourseChosen{1}); // enrols in Y and leaves before starting its diagnostic
        REQUIRE(l.s.diagnosticDue);
        l(CourseChosen{0});
        l.diagnoseNothing(0);
        if (learnT)
            l.lesson("T", 0.1);
        l(CourseChosen{1});
        CHECK(l.s.diagnosticDue == !learnT); // no topic of Y learned: owed again
        CHECK_FALSE(l.s.diagnostic);
    }
    for (const bool learnT : {true, false}) {
        Learner l = on(defs, courses);
        l(CourseChosen{1});
        l(DiagnosticStarted{0});
        const std::optional<int> first = nextDiagnosticQuestion(l.s);
        REQUIRE(first);
        l(DiagnosticAnswered{{*first, false, 30, true}, 0});
        REQUIRE(l.s.diagnostic); // one answer given; the diagnostic goes on
        l(CourseChosen{0});
        l.diagnoseNothing(0.1);
        if (learnT)
            l.lesson("T", 0.2);
        l(CourseChosen{1});
        CHECK(l.s.diagnosticDue);
        REQUIRE(l.s.diagnostic); // PLACE.33: it resumes where it stopped
        CHECK(l.s.diagnostic->answers.size() == 1);
    }
}
