// Conformance tests for course exams and the review period (QUIZ.39 to QUIZ.46, QUIZ.51, SEL.1,
// SEL.31, REV.27, REP.13, SPEED.7, FIRE.10, XP.7, XP.10, XP.27, GRAPH.37; G-QUIZ.15 to G-QUIZ.17,
// G-SEL.14). Whole sessions go through the learner reducer (profile.h) and, for the record, the
// menu and the input, through the runtime's JSON boundary as a front end drives it. Times are in days.
#include "doctest.h"
#include "fixture.h"
#include "method_support.h"
#include "session.h"

#include <omalearn/course.h>
#include <omalearn/exam.h>
#include <omalearn/profile.h>
#include <omalearn/runtime.h>
#include <omalearn/schedule.h>
#include <omalearn/xp.h>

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
    /** Passes every remedial review on the menu's list at `t`. */
    void remedialReviews(Day t)
    {
        for (const RemedialReview &r : std::vector<RemedialReview>(s.remediation.reviews))
            (*this)(ReviewFinished{r.topic, answers({true, true, true}), t});
    }
    const Menu &menu(Day t)
    {
        (*this)(MenuAsked{t});
        return s.menu;
    }
    bool added(Offer offer, Day t)
    {
        const std::vector<MenuTask> &a = menu(t).added;
        return std::find(a.begin(), a.end(), MenuTask{offer, 0, s.enrolled}) != a.end();
    }
    const CourseExams &exams(int course = 0) const { return s.exams[std::size_t(course)]; }
    /** The open exam's topics, in the order asked. */
    std::vector<int> asked() const
    {
        std::vector<int> out;
        for (const QuizTopic &t : s.quiz.open->topics)
            out.push_back(t.topic);
        return out;
    }
    /** Answers every question of the open exam, right where `right` says, at `t`. */
    void sit(const std::vector<bool> &right, Day t)
    {
        for (bool r : right)
            (*this)(QuizAnswered{r, 30, t});
    }
    void setExams(int course, bool final, std::vector<double> midterms, std::optional<ExamWindow> window = std::nullopt,
                  Day t = 0)
    {
        (*this)(ExamsSet{course, ExamSettings{final, std::move(midterms), window}, t});
    }
};

std::vector<bool> all(std::size_t n, bool right) { return std::vector<bool>(n, right); }

/**
 * Course 0 "algebra" = {a1, a2 (module A), b1, b2 (module B; b2 needs b1 with weight 1), c}, next
 * course 1 "geometry" = {g}, which needs c. Every topic has one KP.
 */
std::vector<TopicDef> examDefs()
{
    return {topic("a1", {}, "A"), topic("a2", {}, "A"), topic("b1", {}, "B"), topic("b2", {w("b1", 1)}, "B"),
            topic("c"),           topic("g", {w("c", 1)})};
}

std::vector<GraphCourse> examCourses(const Graph &g)
{
    const auto at = [&](const char *id) { return *g.find(id); };
    return {GraphCourse{"algebra", {at("a1"), at("a2"), at("b1"), at("b2"), at("c")}, {}, 1},
            GraphCourse{"geometry", {at("g")}, {}, std::nullopt}};
}

/** Twelve topics: t00..t11, each in its own module, or in two modules (`twoModules`). */
const char *const twelve[] = {"t00", "t01", "t02", "t03", "t04", "t05", "t06", "t07", "t08", "t09", "t10", "t11"};

std::vector<TopicDef> twelveDefs(bool twoModules)
{
    std::vector<TopicDef> out;
    for (int i = 0; i < 12; i++)
        out.push_back(topic(twelve[i], {}, twoModules ? (i < 6 ? "M" : "N") : ""));
    return out;
}

std::vector<GraphCourse> twelveCourse(const Graph &g)
{
    std::vector<int> topics;
    for (const char *id : twelve)
        topics.push_back(*g.find(id));
    return {GraphCourse{"twelve", topics, {}, std::nullopt}};
}

std::vector<TopicDef> twelveOwn() { return twelveDefs(false); }
std::vector<TopicDef> twelvePaired() { return twelveDefs(true); }

} // namespace

TEST_CASE("QUIZ.39: per course, the final is off and there are no markers until set; N even markers are k/(N+1)")
{
    Learner l(examDefs(), examCourses);
    REQUIRE(l.s.exams.size() == 2);
    for (const CourseExams &x : l.s.exams) {
        CHECK_FALSE(x.settings.finalOn);
        CHECK(x.settings.midterms.empty());
        CHECK_FALSE(x.settings.window);
    }
    CHECK(evenMarkers(3) == std::vector<double>{0.25, 0.5, 0.75});
    CHECK(evenMarkers(1) == std::vector<double>{0.5});
    CHECK(evenMarkers(0).empty());
    // QUIZ.39: markers are course progress values above 0 and below 1.
    CHECK(validMarkers({0.1, 0.9}));
    CHECK_FALSE(validMarkers({0}));
    CHECK_FALSE(validMarkers({1}));
    l.setExams(0, false, {0.5, 1.0});
    CHECK(l.exams().settings.midterms.empty()); // refused, nothing changes
    l.setExams(1, true, {0.5, 0.25});
    CHECK(l.exams(1).settings.finalOn);
    CHECK(l.exams(1).settings.midterms == std::vector<double>{0.25, 0.5});
    CHECK_THROWS_AS(l.setExams(2, true, {}), std::invalid_argument);
}

TEST_CASE("QUIZ.40, QUIZ.42, QUIZ.43, QUIZ.44, SEL.1, XP.7, XP.27: a midterm comes when progress first reaches a marker")
{
    Learner l(examDefs(), examCourses);
    l.setExams(0, false, {0.2, 0.4, 0.8});
    l.diagnoseNothing(0);
    l.lesson("a1", 0.01);
    CHECK(courseProgressOf(l.s, 0) == doctest::Approx(0.2)); // XP.27
    CHECK(l.exams().midtermWaiting);
    l.lesson("a2", 0.02);
    // QUIZ.40: no second midterm while one waits; the marker reached meanwhile is spent.
    l.lesson("b1", 0.03);
    l.lesson("b2", 0.04);
    CHECK(l.exams().spent == std::vector<bool>{true, true, true});
    CHECK(l.exams().midtermWaiting);

    // QUIZ.40, SEL.1: added to the menu by this area, once; QUIZ.43: the menu is not reduced to it.
    const Menu &m = l.menu(2);
    CHECK(std::count(m.added.begin(), m.added.end(), MenuTask{Offer::Midterm, 0, 0}) == 1);
    CHECK_FALSE(m.quizOnly);
    CHECK(m.lessons.size() + m.reviews.size() > 0);

    const double perQuestion = l.s.quiz.secondsPerQuestion;
    l(ExamStarted{ExamKind::Midterm, false, 2, 5});
    REQUIRE(l.s.quiz.open);
    CHECK(l.s.quiz.open->exam == ExamKind::Midterm);
    // QUIZ.42: modules A and B hold the eligible topics, but a quiz would ask all four.
    std::vector<int> asked = l.asked();
    std::sort(asked.begin(), asked.end());
    CHECK(asked == std::vector<int>{l.at("a1"), l.at("a2"), l.at("b1"), l.at("b2")});
    // QUIZ.42, QUIZ.43: its time limit is the time per question times its questions.
    CHECK(quizEndsAt(*l.s.quiz.open) == doctest::Approx(2 + 4 * perQuestion / 86400));
    CHECK_FALSE(l.exams().midtermWaiting);
    CHECK_FALSE(l.added(Offer::Midterm, 2));

    const double before = currentMemory(*l.s.schedules[std::size_t(l.at("a1"))], 2.01);
    const std::size_t xpBefore = l.s.xp.size();
    l.sit(all(4, true), 2.001);
    CHECK_FALSE(l.s.quiz.open);
    // QUIZ.51, REP.13, FIRE.10: each answer is a repetition event on its topic.
    CHECK(currentMemory(*l.s.schedules[std::size_t(l.at("a1"))], 2.01) > before);
    // QUIZ.44: no recalibration; QUIZ.45: a pass earns no retake.
    CHECK(l.s.quiz.secondsPerQuestion == perQuestion);
    CHECK_FALSE(l.exams().midtermRetake);
    // XP.7: 1.5 per question, banded as a passed task with no wrong answer (XP.10).
    REQUIRE(l.s.xp.size() == xpBefore + 1);
    PenaltyState fresh;
    CHECK(l.s.xp.back().award == settleTaskXp(fresh, {TaskKind::Exam, 6, true, answers(all(4, true)), 0}).award);
    // QUIZ.40: every marker spent, so learning on brings no midterm.
    l.lesson("c", 2.1);
    CHECK_FALSE(l.exams().midtermWaiting);
}

TEST_CASE("QUIZ.40: a marker already reached when set gives no midterm")
{
    Learner l(examDefs(), examCourses);
    l.diagnoseNothing(0);
    l.lesson("a1", 0.01);
    l.lesson("a2", 0.02);
    l.setExams(0, false, {0.2, 0.6});
    CHECK(l.exams().spent == std::vector<bool>{true, false});
    CHECK_FALSE(l.exams().midtermWaiting);
    l.lesson("b1", 0.03);
    CHECK(l.exams().midtermWaiting);
}

TEST_CASE("QUIZ.42: one question per module holding an eligible topic, never fewer than a quiz")
{
    for (const bool paired : {false, true}) {
        CAPTURE(paired);
        Learner l(paired ? twelvePaired() : twelveOwn(), twelveCourse);
        l.setExams(0, false, {0.95});
        l.diagnoseNothing(0);
        for (int i = 0; i < 12; i++)
            l.lesson(twelve[i], 0.01 * (i + 1));
        REQUIRE(l.exams().midtermWaiting);
        l(ExamStarted{ExamKind::Midterm, false, 2, 3});
        REQUIRE(l.s.quiz.open);
        // Twelve modules: twelve questions; two modules: the ten of a quiz (QUIZ.14).
        CHECK(l.s.quiz.open->topics.size() == (paired ? 10u : 12u));
        const std::vector<int> asked = l.asked();
        std::vector<int> distinct = asked;
        std::sort(distinct.begin(), distinct.end());
        CHECK(std::unique(distinct.begin(), distinct.end()) == distinct.end()); // QUIZ.13
    }
}

TEST_CASE("QUIZ.43: outside its start window a due exam is shown but cannot be started")
{
    Learner l(examDefs(), examCourses);
    l.setExams(0, false, {0.2}, ExamWindow{5, 6});
    l.diagnoseNothing(0);
    l.lesson("a1", 0.01);
    CHECK(l.added(Offer::Midterm, 2));
    l(ExamStarted{ExamKind::Midterm, false, 2, 5});
    CHECK_FALSE(l.s.quiz.open);
    CHECK(l.exams().midtermWaiting);
    l(ExamStarted{ExamKind::Midterm, false, 6.5, 5});
    CHECK_FALSE(l.s.quiz.open);
    l(ExamStarted{ExamKind::Midterm, false, 5.5, 5});
    REQUIRE(l.s.quiz.open);
    // QUIZ.51: one assessment at a time.
    l(QuizStarted{false, 5.5, 1});
    CHECK(l.s.quiz.open->exam == ExamKind::Midterm);
    CHECK_FALSE(l.added(Offer::Midterm, 5.5));
    // QUIZ.23 by QUIZ.43: time runs out; the unanswered question is missed.
    l.menu(7);
    CHECK_FALSE(l.s.quiz.open);
    CHECK(l.exams().midtermRetake); // QUIZ.45
}

TEST_CASE("QUIZ.44, QUIZ.45, REV.27, XP.10: a failed midterm earns one optional retake, removed by the next midterm")
{
    Learner l(examDefs(), examCourses);
    l.setExams(0, false, {0.2, 0.4});
    l.diagnoseNothing(0);
    l.lesson("a1", 0.01);
    l(ExamStarted{ExamKind::Midterm, false, 2, 5});
    REQUIRE(l.asked() == std::vector<int>{l.at("a1")});
    const std::size_t xpBefore = l.s.xp.size();
    l.sit({false}, 2.001);
    // XP.7, XP.10: 2 XP nominal, banded as failed on the exam's own line.
    REQUIRE(l.s.xp.size() == xpBefore + 1);
    PenaltyState fresh;
    CHECK(l.s.xp.back().award == settleTaskXp(fresh, {TaskKind::Exam, 2, false, answers({false}), 0}).award);
    // REV.27: the miss gets a remedial review; QUIZ.45: one retake, after it and 24 hours (QUIZ.28).
    REQUIRE(l.s.remediation.reviews.size() == 1);
    CHECK(l.s.remediation.reviews[0].topic == l.at("a1"));
    REQUIRE(l.exams().midtermRetake);
    CHECK_FALSE(l.added(Offer::MidtermRetake, 3.1));
    l.remedialReviews(3.2);
    CHECK(l.added(Offer::MidtermRetake, 3.3));
    // QUIZ.45: the next midterm removes it.
    l.lesson("a2", 3.4);
    CHECK(l.exams().midtermWaiting);
    CHECK_FALSE(l.exams().midtermRetake);
    CHECK_FALSE(l.added(Offer::MidtermRetake, 4.5));

    // QUIZ.44: 0.9 is the line; QUIZ.45, QUIZ.30: a failed retake earns none.
    l(ExamStarted{ExamKind::Midterm, false, 4.5, 6});
    REQUIRE(l.s.quiz.open);
    l.sit({true, false}, 4.501);
    REQUIRE(l.exams().midtermRetake);
    l.remedialReviews(5);
    CHECK(l.added(Offer::MidtermRetake, 5.6));
    l(ExamStarted{ExamKind::Midterm, true, 5.6, 7});
    REQUIRE(l.s.quiz.open);
    CHECK(l.s.quiz.open->retake);
    CHECK_FALSE(l.exams().midtermRetake);
    l.sit(all(l.s.quiz.open->topics.size(), false), 5.601);
    CHECK_FALSE(l.exams().midtermRetake);
}

TEST_CASE("QUIZ.44, XP.10: the exam passes at 0.9 and is banded on that line")
{
    CHECK(examPassed(9, 10));
    CHECK_FALSE(examPassed(8, 10));
    CHECK(examPassed(14, 15)); // 0.933
    CHECK_FALSE(examPassed(13, 15));
}

TEST_CASE("SEL.31, QUIZ.41, QUIZ.45, QUIZ.46, GRAPH.37, REP.13, G-QUIZ.16: the review period, the final and its retakes")
{
    Learner l(examDefs(), examCourses);
    l.setExams(0, true, {});
    l.diagnoseNothing(0);
    l.lesson("a1", 0.01);
    l.lesson("a2", 0.02);
    l.lesson("b1", 0.03);
    l.lesson("b2", 0.04);
    CHECK_FALSE(inReviewPeriod(l.s, 0));
    l.lesson("c", 0.05);
    // SEL.31: completion starts the review period; the learner stays enrolled (GRAPH.37).
    CHECK(inReviewPeriod(l.s, 0));
    CHECK(l.s.enrolled == 0);
    CHECK_FALSE(l.exams().finalWaiting); // QUIZ.41: nothing passed since it began

    // SEL.31: no lessons, reviews by SEL.30 (early ones while nothing is due).
    const Menu &m = l.menu(1.2);
    CHECK(m.lessons.empty());
    CHECK_FALSE(m.reviews.empty());
    CHECK(std::all_of(m.reviews.begin(), m.reviews.end(), [](const MenuTask &t) {
        return t.offer == Offer::EarlyReview || t.offer == Offer::Review;
    }));

    // QUIZ.41, REP.13: b1 has its passed event implicitly from b2 (FIRE.14).
    l.review("a1", {true, true, true}, 1.3);
    l.review("a2", {true, true, true}, 1.31);
    l.review("c", {true, true, true}, 1.32);
    CHECK_FALSE(l.exams().finalWaiting);
    l.review("b2", {true, true, true}, 1.33);
    CHECK(l.exams().finalWaiting);
    CHECK(l.added(Offer::Final, 1.4));
    CHECK(l.menu(1.4).lessons.empty());

    l(ExamStarted{ExamKind::Final, false, 2, 9});
    REQUIRE(l.s.quiz.open);
    const std::vector<int> asked = l.asked();
    REQUIRE(asked.size() == 5); // QUIZ.42: three modules, five for a quiz
    std::vector<bool> right = all(5, true);
    right[0] = false; // 0.8: failed (QUIZ.44)
    l.sit(right, 2.001);
    CHECK_FALSE(l.exams().finalPassed);
    REQUIRE(l.exams().finalRetake);
    CHECK(inReviewPeriod(l.s, 0));
    CHECK(l.s.enrolled == 0);
    REQUIRE(l.s.remediation.reviews.size() == 1); // REV.27
    CHECK(l.s.remediation.reviews[0].topic == asked[0]);

    // QUIZ.45: the retake after the remedial review and 24 hours; failed, it earns another.
    l.remedialReviews(3.1);
    CHECK(l.added(Offer::FinalRetake, 3.2));
    l(ExamStarted{ExamKind::Final, true, 3.2, 10});
    REQUIRE(l.s.quiz.open);
    l.sit(all(l.s.quiz.open->topics.size(), false), 3.201);
    REQUIRE(l.exams().finalRetake);
    l.remedialReviews(4.3);
    // QUIZ.45: it stays on the menu until taken.
    CHECK(l.added(Offer::FinalRetake, 4.4));
    CHECK(l.added(Offer::FinalRetake, 9));
    l(ExamStarted{ExamKind::Final, true, 9, 11});
    REQUIRE(l.s.quiz.open);
    l.sit(all(l.s.quiz.open->topics.size(), true), 9.001);
    // QUIZ.46: passed, the period ends, the course is complete and promotion follows (GRAPH.37).
    CHECK(l.exams().finalPassed);
    CHECK_FALSE(inReviewPeriod(l.s, 0));
    CHECK(l.s.enrolled == 1);
}

TEST_CASE("QUIZ.46, SEL.31: switching the final off ends the period at once; on, for a complete course, starts one")
{
    Learner l(examDefs(), examCourses);
    l.setExams(1, true, {}); // held at the next course, not here
    l.diagnoseNothing(0);
    // Course 0 is complete and the final is off: promotion as usual.
    l.setExams(0, false, {});
    for (const char *id : {"a1", "a2", "b1", "b2"})
        l.lesson(id, 0.01);
    l.setExams(0, true, {}, std::nullopt, 0.02);
    l.lesson("c", 0.03);
    REQUIRE(inReviewPeriod(l.s, 0));
    l.setExams(0, false, {}, std::nullopt, 0.5);
    CHECK_FALSE(inReviewPeriod(l.s, 0));
    CHECK(l.s.enrolled == 1); // GRAPH.37
    // Course 1 is not complete: switching its final on starts nothing yet.
    CHECK_FALSE(inReviewPeriod(l.s, 1));

    Learner k(examDefs(), examCourses);
    k.setExams(0, false, {});
    k.diagnoseNothing(0);
    k(TestPrepSet{0, true}); // stays in the complete course
    for (const char *id : {"a1", "a2", "b1", "b2", "c"})
        k.lesson(id, 0.01);
    REQUIRE(k.s.enrolled == 0);
    k.setExams(0, true, {}, std::nullopt, 0.5);
    CHECK(inReviewPeriod(k.s, 0));
    CHECK(k.exams().reviewStart == 0.5);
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

json examsInput(json settings)
{
    settings["course"] = "test.sequence";
    return {{"exams", settings}};
}

/** The exam on the menu of `kind` (`midterm` or `final`), an original or a retake; null when none. */
json examTask(const session::Learner &l, const std::string &kind, bool retake = false)
{
    for (const json &t : l.rt.menu(l.now))
        if (t["kind"] == "exam" && t["exam"] == kind && t.value("retake", false) == retake)
            return t;
    return nullptr;
}

} // namespace

TEST_CASE("QUIZ.39-46, SEL.31, GRAPH.37, XP.7: course exams are set, offered, taken, recorded and replayed")
{
    session::Learner l({{"seed", 7}}, sequencePack());
    CHECK_THROWS_AS(l.rt.set(examsInput({{"final", true}}), l.now), std::invalid_argument); // before enrolling
    l.place();
    json s = l.rt.status(l.now);
    // QUIZ.39: off, and no markers, until set.
    CHECK(courseRow(s, "test.sequence")["exams"] == json{{"final", false},
                                                         {"midterms", json::array()},
                                                         {"window", nullptr},
                                                         {"reviewPeriod", false},
                                                         {"finalPassed", false}});
    CHECK_THROWS_AS(l.rt.set({{"exams", {{"course", "no.such.course"}}}}, l.now), std::invalid_argument);
    CHECK_THROWS_AS(l.rt.set(examsInput({{"final", "yes"}}), l.now), std::invalid_argument);
    s = l.keep(l.rt.set(examsInput({{"midterms", {0.5, 1}}}), l.now));
    CHECK(s.contains("issue"));
    s = l.keep(l.rt.set(examsInput({{"window", {{"from", 3}, {"until", 2}}}}), l.now));
    CHECK(s.contains("issue"));
    CHECK(session::events(l, "exams").empty());
    // QUIZ.39: one evenly spaced midterm is the marker 1/2.
    s = l.keep(l.rt.set(examsInput({{"midterms", 1}}), l.now));
    CHECK(courseRow(s, "test.sequence")["exams"]["midterms"] == json{0.5});
    l.keep(l.rt.set(examsInput({{"midterms", {0.5}}}), l.now)); // what holds records nothing
    REQUIRE(session::events(l, "exams").size() == 1);
    CHECK(session::events(l, "exams")[0] == json{{"type", "exams"},
                                                 {"course", "test.sequence"},
                                                 {"final", false},
                                                 {"midterms", {0.5}},
                                                 {"window", nullptr},
                                                 {"at", l.now}});

    // QUIZ.40: half the course learned, a midterm comes; QUIZ.42: its length, time and XP, never its topics.
    l.learn("zeros");
    l.now += 1.1;
    json midterm = examTask(l, "midterm");
    REQUIRE(!midterm.is_null());
    CHECK(midterm["questions"] == 1);
    CHECK(midterm["xp"] == 2); // XP.7: 1.5 rounded
    CHECK(midterm["startable"] == true);
    CHECK(midterm["window"].is_null());
    CHECK_FALSE(midterm.contains("topic"));
    CHECK_FALSE(midterm.contains("retake"));

    // QUIZ.43: outside its window it is shown and cannot be started.
    l.keep(l.rt.set(examsInput({{"window", {{"from", l.now + 5}, {"until", l.now + 6}}}}), l.now));
    midterm = examTask(l, "midterm");
    REQUIRE(!midterm.is_null());
    CHECK(midterm["startable"] == false);
    CHECK(midterm["window"] == json{{"from", l.now + 5}, {"until", l.now + 6}});
    CHECK_THROWS_AS(l.begin(midterm), std::invalid_argument);
    l.keep(l.rt.set(examsInput({{"window", nullptr}}), l.now));

    // QUIZ.43: run as a quiz; QUIZ.44: missed, so failed, with a remedial review (REV.27).
    l.begin(examTask(l, "midterm"));
    CHECK(l.screen["task"]["kind"] == "quiz");
    CHECK(l.screen["task"]["exam"] == "midterm");
    l.finish({l.questions});
    CHECK(l.screen["passed"] == false);
    const json started = session::events(l, "started").back();
    CHECK(started["task"] == "quiz");
    CHECK(started["exam"] == "midterm");
    const json finished = session::events(l, "finished").back();
    CHECK(finished["outcome"]["exam"] == "midterm");
    CHECK(finished["nominal"] == 2); // XP.7
    l.proceed();
    CHECK(!l.task("review", "zeros").is_null());
    CHECK(examTask(l, "midterm").is_null());

    // SEL.31: the final switched on, the complete course goes into its review period.
    l.keep(l.rt.set(examsInput({{"final", true}}), l.now));
    l.learn("ones");
    s = l.rt.status(l.now);
    CHECK(courseRow(s, "test.sequence")["enrolled"] == true); // GRAPH.37: held
    CHECK(courseRow(s, "test.sequence")["exams"]["reviewPeriod"] == true);
    CHECK(l.task("lesson").is_null());

    // QUIZ.41: once every topic has had a passed event since, the final comes.
    for (int guard = 0; guard < 20 && examTask(l, "final").is_null(); ++guard) {
        const json review = l.task("review");
        if (review.is_null()) {
            l.now += 0.5;
            continue;
        }
        CHECK(l.task("lesson").is_null()); // SEL.31
        l.begin(review);
        l.finish();
        l.proceed();
    }
    REQUIRE(!examTask(l, "final").is_null());
    // QUIZ.42 by QUIZ.10: drawn when started, from the topics eligible then.
    l.now += 1;
    const json final = examTask(l, "final");
    REQUIRE(final["questions"] == 2);
    l.begin(final);
    l.answer(l.input(true));
    // A restart in the middle of the exam goes on with it.
    {
        Runtime again(l.pack, {{"seed", 7}});
        again.replay(l.record, l.now);
        const json screen = again.screen(l.now);
        CHECK(screen["task"]["exam"] == "final");
        CHECK(screen["task"]["question"] == 2);
    }
    l.finish();
    CHECK(l.screen["passed"] == true);
    // QUIZ.46: passed, the period ends and promotion follows (GRAPH.37).
    CHECK(l.screen["promoted"]["id"] == "test.sequence.two");
    l.proceed();
    s = l.rt.status(l.now);
    CHECK(courseRow(s, "test.sequence")["exams"]["finalPassed"] == true);
    CHECK(courseRow(s, "test.sequence")["exams"]["reviewPeriod"] == false);
    CHECK(courseRow(s, "test.sequence.two")["enrolled"] == true);

    // Replay rebuilds the settings, the exams and the promotion.
    Runtime again(l.pack, {{"seed", 7}});
    again.replay(l.record, l.now);
    CHECK(again.status(l.now)["courses"] == s["courses"]);
    CHECK(again.menu(l.now) == l.rt.menu(l.now));
}
