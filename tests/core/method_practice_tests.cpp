// Conformance tests for practice tests (QUIZ.47 to QUIZ.51, XP.7, XP.10, XP.23; G-QUIZ.18). Whole sessions go
// through the learner reducer (profile.h) and, for the menu, the record and the screens, through
// the runtime's JSON boundary as a front end drives it. Times are in days.
#include "doctest.h"
#include "fixture.h"
#include "method_support.h"
#include "session.h"

#include <omalearn/course.h>
#include <omalearn/practice.h>
#include <omalearn/profile.h>
#include <omalearn/runtime.h>
#include <omalearn/xp.h>

#include <algorithm>
#include <filesystem>
#include <iterator>
#include <map>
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

/** A mark of `questions` in `minutes`; the score for k right is 100 + k. */
PracticeMark mark(int questions, double minutes)
{
    PracticeMark m{questions, minutes, {}};
    for (int k = 0; k <= questions; k++)
        m.scores.push_back(100 + k);
    return m;
}

/** Topic names u00..u29 (course 0), l00..l29 (course 1, below it) and x0..x4 (course 2, outside). */
std::vector<std::string> names(char prefix, int n)
{
    std::vector<std::string> out;
    for (int i = 0; i < n; i++)
        out.push_back(std::string(1, prefix) + (n > 10 && i < 10 ? "0" : "") + std::to_string(i));
    return out;
}
const std::vector<std::string> upper = names('u', 30), lower = names('l', 30), outside = names('x', 5);
/** The module of a topic: twelve modules of five over u and l, X for the outside course. */
std::map<std::string, std::string> topicModule;

std::vector<TopicDef> practiceDefs()
{
    std::vector<TopicDef> out;
    std::vector<std::string> all = upper;
    all.insert(all.end(), lower.begin(), lower.end());
    for (std::size_t i = 0; i < all.size(); i++)
        topicModule[all[i]] = "M" + std::to_string(i / 5);
    for (const std::string &x : outside)
        topicModule[x] = "X";
    for (const auto &[id, module] : topicModule)
        out.push_back(topic(id.c_str(), {}, module.c_str()));
    return out;
}

std::vector<int> indices(const Graph &g, const std::vector<std::string> &ids)
{
    std::vector<int> out;
    for (const std::string &id : ids)
        out.push_back(*g.find(id));
    return out;
}

/** Course 0 "upper", marked 44 in 70 minutes; course 1 "lower" leads to it; course 2 "outside" stands alone. */
std::vector<GraphCourse> markedCourses(const Graph &g)
{
    return {GraphCourse{"upper", indices(g, upper), {}, std::nullopt, false, true, mark(44, 70)},
            GraphCourse{"lower", indices(g, lower), {}, 0},
            GraphCourse{"outside", indices(g, outside), {}, std::nullopt}};
}

/** The same courses with no mark. */
std::vector<GraphCourse> unmarkedCourses(const Graph &g)
{
    std::vector<GraphCourse> out = markedCourses(g);
    out[0].practice.reset();
    return out;
}

/** One learner on a package of courses, driven through the reducer. */
struct Learner
{
    Profile s;

    explicit Learner(std::vector<GraphCourse> (*courses)(const Graph &))
    {
        Graph g = buildGraph(practiceDefs());
        std::vector<GraphCourse> c = courses(g);
        s = newProfile(profileCourses(std::move(g), std::move(c)));
    }

    int at(const std::string &id) const { return *s.course->graph.find(id); }
    void operator()(const ProfileEvent &e) { s = apply(s, e); }
    void diagnoseNothing(Day t)
    {
        (*this)(DiagnosticStarted{t});
        while (const std::optional<int> next = nextDiagnosticQuestion(s))
            (*this)(DiagnosticAnswered{{*next, false, 30, true}, t});
    }
    void lessons(const std::vector<std::string> &ids, Day t)
    {
        for (const std::string &id : ids)
            (*this)(LessonFinished{at(id), answers({true, true}), t});
    }
    /** A review of a learned `topic` awarded exactly `xp` (as a version-1 record keeps it, XP.22). */
    void earn(int xp, Day t, const std::string &topic = "u00")
    {
        (*this)(ReviewFinished{at(topic), answers({true}), t, RecordedResult{true, 0, xp}});
    }
    const Menu &menu(Day t)
    {
        (*this)(MenuAsked{t});
        return s.menu;
    }
    bool offered(Day t)
    {
        const std::vector<MenuTask> &a = menu(t).added;
        return std::find(a.begin(), a.end(), MenuTask{Offer::PracticeTest, 0, s.enrolled}) != a.end();
    }
    std::vector<int> asked() const
    {
        std::vector<int> out;
        for (const QuizTopic &t : s.quiz.open->topics)
            out.push_back(t.topic);
        return out;
    }
    void sit(const std::vector<bool> &right, Day t)
    {
        for (bool r : right)
            (*this)(QuizAnswered{r, 30, t});
    }
    /** Learns `ids` at day 0, with the diagnostic first, and brings the practice-test clock to 0. */
    void start(const std::vector<std::string> &ids)
    {
        diagnoseNothing(0);
        lessons(ids, 0.01);
        s.practice.clockXp = 0;
        s.practice.waiting = false;
    }
};

std::vector<bool> right(std::size_t n, std::size_t wrong = 0)
{
    std::vector<bool> out(n, true);
    for (std::size_t i = 0; i < wrong; i++)
        out[i] = false;
    return out;
}

std::vector<std::string> join(std::vector<std::string> a, const std::vector<std::string> &b)
{
    a.insert(a.end(), b.begin(), b.end());
    return a;
}

std::vector<std::string> first(const std::vector<std::string> &ids, std::size_t n)
{
    return {ids.begin(), ids.begin() + std::ptrdiff_t(n)};
}

} // namespace

TEST_CASE("QUIZ.47: a course with no practice-test mark never offers a practice test")
{
    Learner l(unmarkedCourses);
    l.start(upper);
    l.earn(1000, 1);
    CHECK_FALSE(l.s.practice.waiting);
    CHECK_FALSE(l.offered(2));
    l(PracticeStarted{2, 1});
    CHECK_FALSE(l.s.quiz.open);
}

TEST_CASE("QUIZ.48, XP.23: 500 XP of other tasks since enrolment make a practice test due, never forced")
{
    Learner l(markedCourses);
    l.start(upper);
    l.earn(400, 1);
    l.earn(99, 1, "u01");
    CHECK(l.s.practice.clockXp == 499);
    CHECK_FALSE(l.s.practice.waiting);
    CHECK_FALSE(l.offered(2));
    l.earn(1, 2, "u02");
    CHECK(l.s.practice.waiting);
    CHECK(l.offered(2));

    // XP.23: only positive awards count; every kind but a practice test does.
    PracticeTests clock;
    for (TaskKind k : {TaskKind::Lesson, TaskKind::Review, TaskKind::Quiz, TaskKind::Multistep, TaskKind::FactDrill})
        countPracticeXp(clock, k, 10);
    countPracticeXp(clock, TaskKind::Review, -5);
    countPracticeXp(clock, TaskKind::PracticeTest, 50);
    CHECK(clock.clockXp == 50);

    // The menu with a practice test waiting still offers other tasks after 100 XP more, and the
    // practice test once.
    l.earn(100, 2.1, "u03");
    l.s.quiz.waitingXp.reset(); // no quiz due here (QUIZ.6 is not under test)
    l.s.quiz.clockXp = 0;
    const Menu &m = l.menu(3);
    CHECK_FALSE(m.quizOnly);
    CHECK(m.lessons.size() + m.reviews.size() > 0);
    CHECK(std::count(m.added.begin(), m.added.end(), MenuTask{Offer::PracticeTest, 0, 0}) == 1);

    // XP from the practice test does not count toward the next 500.
    l(PracticeStarted{3, 4});
    REQUIRE(l.s.quiz.open);
    l.sit(right(l.asked().size()), 3.001);
    CHECK_FALSE(l.s.quiz.open);
    CHECK(l.s.xp.back().award > 0);
    CHECK(l.s.practice.clockXp == 0);
    CHECK_FALSE(l.s.practice.waiting);
}

TEST_CASE("QUIZ.48: the count starts again when the course becomes the enrolled course")
{
    Learner l(markedCourses);
    l.start(upper);
    l.earn(450, 1);
    l(CourseChosen{1});
    CHECK(l.s.practice.clockXp == 0);
    l.earn(100, 1.1);
    l(CourseChosen{0});
    CHECK(l.s.practice.clockXp == 0);
    l.earn(499, 1.2);
    CHECK_FALSE(l.s.practice.waiting);
    l.earn(1, 1.3);
    CHECK(l.s.practice.waiting);
    // A waiting practice test was the course's: it goes with a change of course.
    l(CourseChosen{1});
    CHECK_FALSE(l.s.practice.waiting);
    CHECK_FALSE(l.offered(2));
}

TEST_CASE("QUIZ.49, QUIZ.37, XP.7: 44 questions in 70 minutes from 60 eligible topics of the course and its lower course")
{
    Learner l(markedCourses);
    l.start(join(join(upper, lower), outside)); // the outside course's topics are eligible too
    l.earn(500, 1);
    const double perQuestion = l.s.quiz.secondsPerQuestion;
    l(PracticeStarted{2, 9});
    REQUIRE(l.s.quiz.open);
    CHECK(l.s.quiz.open->practice);
    const std::vector<int> asked = l.asked();
    CHECK(asked.size() == 44);
    std::map<std::string, int> perModule;
    for (int t : asked) {
        const std::string &id = l.s.course->graph.topics[std::size_t(t)].id;
        CHECK(id[0] != 'x'); // a topic of a course outside the sequence is never on it
        ++perModule[topicModule[id]];
    }
    // QUIZ.37: as many modules as possible, as evenly as the draw allows: 44 over 12 modules.
    CHECK(perModule.size() == 12);
    for (const auto &[module, n] : perModule)
        CHECK((n == 3 || n == 4));
    CHECK(quizEndsAt(*l.s.quiz.open) == doctest::Approx(2 + 70.0 * 60 / 86400));
    CHECK(quizNominalXp(44) == 66); // XP.7
    l.sit(right(44), 2.001);
    CHECK(l.s.quiz.secondsPerQuestion == perQuestion); // neither used nor changed
}

TEST_CASE("QUIZ.49: with 22 eligible topics it asks 22 questions in 35 minutes")
{
    Learner l(markedCourses);
    l.start(join(first(upper, 11), first(lower, 11)));
    l.earn(500, 1);
    l(PracticeStarted{2, 3});
    REQUIRE(l.s.quiz.open);
    CHECK(l.asked().size() == 22);
    CHECK(quizEndsAt(*l.s.quiz.open) == doctest::Approx(2 + 35.0 * 60 / 86400));
    CHECK(practiceLimitSeconds(mark(44, 70), 22) == doctest::Approx(35 * 60));
}

TEST_CASE("QUIZ.50, REV.27: no pass or retake, misses get remedial reviews, the scaled estimate is the latest")
{
    Learner l(markedCourses);
    l.start(join(first(upper, 11), first(lower, 11)));
    REQUIRE(l.s.practice.estimate.size() == 3);
    CHECK_FALSE(l.s.practice.estimate[0]); // no estimate yet
    l.earn(500, 1);
    l(PracticeStarted{2, 3});
    REQUIRE(l.s.quiz.open);
    const std::vector<int> asked = l.asked();
    l.sit(right(22, 2), 2.001);
    CHECK_FALSE(l.s.quiz.open);
    // 20 of 22 scale to 40 of 44: the table's value for 40.
    REQUIRE(l.s.practice.estimate[0]);
    CHECK(*l.s.practice.estimate[0] == 140);
    CHECK_FALSE(l.s.quiz.retake);
    CHECK_FALSE(l.s.practice.waiting);
    CHECK_FALSE(l.offered(2.1));
    for (int t : {asked[0], asked[1]})
        CHECK(std::any_of(l.s.remediation.reviews.begin(), l.s.remediation.reviews.end(),
                          [&](const RemedialReview &r) { return r.topic == t; }));
    CHECK(l.s.xp.back().award == bandAward(XpBand::Most, quizNominalXp(22))); // XP.10: 20 of 22 passed, 2 wrong

    // Rounding to the nearest whole number, halves up.
    CHECK(estimatedScore(mark(44, 70), 3, 8) == 100 + 17); // 16.5
    CHECK(estimatedScore(mark(44, 70), 1, 3) == 100 + 15); // 14.67
    CHECK(estimatedScore(mark(44, 70), 36, 44) == 100 + 36);
}

TEST_CASE("XP.10: a 44-question practice test with 36 right is banded most; with 30 right, a little")
{
    Learner l(markedCourses);
    l.start(join(upper, lower));
    l.earn(500, 1);
    l(PracticeStarted{2, 1});
    REQUIRE(l.s.quiz.open);
    l.sit(right(44, 8), 2.001);
    CHECK(l.s.xp.back().award == bandAward(XpBand::Most, 66));
    l.earn(500, 3, "l00");
    l(PracticeStarted{4, 2});
    REQUIRE(l.s.quiz.open);
    l.sit(right(44, 14), 4.001);
    CHECK(l.s.xp.back().award == bandAward(XpBand::Little, 66));
    CHECK(*l.s.practice.estimate[0] == 100 + 30);
}

TEST_CASE("QUIZ.51: while a practice test is in progress no quiz or exam can be started")
{
    Learner l(markedCourses);
    l.start(join(upper, lower));
    l.earn(500, 1);
    l(PracticeStarted{2, 1});
    REQUIRE(l.s.quiz.open);
    l.s.quiz.waitingXp = 0; // a quiz due meanwhile
    l(QuizStarted{false, 2.001, 5});
    l(ExamStarted{ExamKind::Midterm, false, 2.001, 5});
    REQUIRE(l.s.quiz.open);
    CHECK(l.s.quiz.open->practice);
    CHECK(l.s.quiz.open->exam == std::nullopt);
}

TEST_CASE("QUIZ.47: course.yaml's practiceTest mark is checked and loaded")
{
    PackageFiles files = fixture::package(std::filesystem::path(FIXTURE_DIR).parent_path() / "sequence");
    const json plain = buildPack(files);
    CHECK_FALSE(plain.contains("practiceTest"));
    CHECK(loadPack(plain).course.practice == std::nullopt);

    PackageFiles marked = files;
    marked["course.yaml"] += "practiceTest:\n  questions: 2\n  minutes: 5\n  scores: [10, 20, 30]\n";
    const auto errors = [](const std::vector<Issue> &issues) {
        std::vector<Issue> out;
        std::copy_if(issues.begin(), issues.end(), std::back_inserter(out), [](const Issue &i) { return i.error; });
        return out;
    };
    CHECK(errors(validate(files)).empty());
    CHECK(errors(validate(marked)).empty());
    const LoadedCourse loaded = loadPack(buildPack(marked));
    REQUIRE(loaded.course.practice);
    CHECK(*loaded.course.practice == PracticeMark{2, 5, {10, 20, 30}});
    CHECK(loaded.courses[1].practice == std::nullopt);

    PackageFiles bad = files;
    bad["course.yaml"] += "practiceTest:\n  questions: 2\n  minutes: 5\n  scores: [10, 20]\n";
    const std::vector<Issue> issues = errors(validate(bad));
    REQUIRE(!issues.empty());
    CHECK(issues[0].message.find("QUIZ.47") != std::string::npos);
    json broken = buildPack(files);
    broken["practiceTest"] = {{"questions", 0}, {"minutes", 5}, {"scores", {1}}};
    CHECK_THROWS_AS(loadPack(broken), CourseError);
}

// --- Through the runtime ---------------------------------------------------------------------

namespace {

/** tests/fixtures/sequence with a practice test of 4 questions in 8 minutes on test.sequence. */
json markedSequencePack()
{
    PackageFiles files = fixture::package(std::filesystem::path(FIXTURE_DIR).parent_path() / "sequence");
    files["course.yaml"] += "practiceTest:\n  questions: 4\n  minutes: 8\n  scores: [200, 400, 600, 700, 800]\n";
    return buildPack(files);
}

std::string line(json e, Day at)
{
    e["at"] = at;
    return e.dump();
}

json practiceTask(const session::Learner &l)
{
    for (const json &t : l.rt.menu(l.now))
        if (t["kind"] == "practice")
            return t;
    return nullptr;
}

} // namespace

TEST_CASE("QUIZ.47-50, XP.7: a practice test is offered, taken, recorded and replayed")
{
    session::Learner l({{"seed", 7}}, markedSequencePack());
    // A version-1 record whose lesson on zeros kept an award of 500 (XP.22): the clock is full.
    l.record = {R"({"record":"omalearn","version":1})",
                line({{"type", "enrolled"}, {"course", "test.sequence"}, {"contentVersion", "x"}, {"seed", 1}, {"placement", false}}, 90)};
    for (const char *item : {"1", "2"})
        l.record.push_back(line({{"type", "answered"}, {"task", "lesson"}, {"topic", "zeros"}, {"item", item},
                                 {"correct", true}, {"seconds", 30}, {"response", "r"}},
                                90));
    l.record.push_back(line({{"type", "finished"}, {"outcome", {{"kind", "lesson"}, {"topic", "zeros"}, {"passed", true}}}, {"xp", 500}}, 90));
    json s = l.rt.replay(l.record, l.now);
    CHECK(s.contains("estimate"));
    CHECK(s["estimate"].is_null()); // QUIZ.50: no estimate yet
    l.keep(l.rt.screen(l.now));

    // QUIZ.48, QUIZ.49: waiting, with one topic to ask; its time scaled to one question of four.
    const json task = practiceTask(l);
    REQUIRE(!task.is_null());
    CHECK(task["questions"] == 1);
    CHECK(task["minutes"] == doctest::Approx(2));
    CHECK(task["xp"] == 2); // XP.7: 1.5 rounded
    CHECK(l.rt.menu(l.now).size() > 1); // never forced
    l.begin(task);
    CHECK(l.screen["task"]["kind"] == "quiz");
    CHECK(l.screen["task"]["practice"] == true);
    l.finish();
    CHECK(l.screen["practice"] == true);
    CHECK(l.screen["passed"] == true); // no pass or fail
    CHECK(l.screen["estimate"] == 800); // 1 of 1 is 4 of 4
    const json started = session::events(l, "started").back();
    CHECK(started["task"] == "quiz");
    CHECK(started["practice"] == true);
    CHECK(session::events(l, "finished").back()["outcome"]["practice"] == true);
    l.proceed();
    CHECK(practiceTask(l).is_null()); // no retake
    s = l.rt.status(l.now);
    CHECK(s["estimate"] == 800);

    Runtime again(l.pack, {{"seed", 7}});
    CHECK(again.replay(l.record, l.now) == s);
    CHECK(again.menu(l.now) == l.rt.menu(l.now));

    // Without a mark the status has no estimate.
    Runtime plain(buildPack(fixture::package(std::filesystem::path(FIXTURE_DIR).parent_path() / "sequence")), {{"seed", 7}});
    CHECK_FALSE(plain.replay(l.record, l.now).contains("estimate"));
}
