// Conformance tests for quizzes, spec/method/quizzes.md (QUIZ.6-38 where the pure module decides
// them) and REV.27: the due rule and the quiz-only menu, eligible topics and the draw, the clock
// and expiry, the score, the time per question, the retake, and what the answers feed. Times are
// in days, quiz times per question in seconds. Each case names the statement it checks.
#include "doctest.h"
#include "method_support.h"

#include <omalearn/flow.h>
#include <omalearn/graph.h>
#include <omalearn/quiz.h>
#include <omalearn/rng.h>
#include <omalearn/schedule.h>
#include <omalearn/speed.h>
#include <omalearn/taskrun.h>

#include <algorithm>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

using namespace omalearn;
using namespace method;
using doctest::Approx;

namespace {

constexpr Day HOUR = 1.0 / 24;
constexpr Day SECOND = 1.0 / 86400;

/** `modules` modules named M0, M1, ... of `perModule` topics each, ids "M<i>t<j>", no links. */
std::vector<TopicDef> modular(int modules, int perModule)
{
    std::vector<TopicDef> defs;
    for (int m = 0; m < modules; m++)
        for (int j = 0; j < perModule; j++) {
            const std::string id = "M" + std::to_string(m) + "t" + std::to_string(j);
            const std::string module = "M" + std::to_string(m);
            TopicDef t = topic("x", {}, "");
            t.id = id;
            t.module = module;
            defs.push_back(t);
        }
    return defs;
}

/** Every topic of `graph` scheduled at `at`. */
QuizGraph allScheduled(const Graph &graph, Day at)
{
    return QuizGraph{&graph, std::vector<std::optional<Day>>(std::size_t(graph.size()), at), {}};
}

std::vector<QuizTopic> draw(const std::vector<QuizGraph> &graphs, Day start, std::uint32_t seed)
{
    Rng rng(seed);
    const std::vector<QuizTopic> eligible = eligibleTopics(graphs, start);
    return drawTopics(graphs, eligible, quizQuestionCount(int(eligible.size())), rng);
}

/** A waiting quiz started at `start` on the graphs given. */
QuizState started(const std::vector<QuizGraph> &graphs, Day start, std::uint32_t seed = 1)
{
    QuizState s;
    addQuiz(s);
    Rng rng(seed);
    REQUIRE(startQuiz(s, graphs, start, rng));
    return s;
}

/** Answers the open quiz: `pattern` R right and W wrong, one every 10 seconds from its start. */
void answer(QuizState &s, const std::string &pattern)
{
    Day at = s.open->start;
    for (char c : pattern) {
        at += 10 * SECOND;
        REQUIRE(answerQuiz(*s.open, c == 'R', at));
    }
}

/** Ends the open quiz once its answers are in or its limit is past, with no remedial reviews. */
QuizResult finish(QuizState &s, const std::vector<QuizTopic> &remedial = {})
{
    const std::optional<Day> end = quizEnd(*s.open, s.open->start + 1);
    REQUIRE(end);
    return finishQuiz(s, *end, remedial);
}

/** An open quiz on `topics` of graph 0, started at `start`, at 90 seconds a question. */
OpenQuiz openOn(const std::vector<int> &topics, Day start)
{
    OpenQuiz q;
    q.start = start;
    for (int t : topics)
        q.topics.push_back({0, t});
    return q;
}

/** One learner on one graph: schedules, conditional marks, speed, all speeds 1 unless read from `speed`. */
struct Learner : Weighted
{
    Schedules schedules;
    std::vector<bool> conditional;
    SpeedState speed;

    explicit Learner(const std::vector<TopicDef> &defs)
        : Weighted(defs), schedules(std::size_t(graph.size())), conditional(std::size_t(graph.size())),
          speed(newSpeedState(graph))
    {
    }
    std::optional<Schedule> &operator[](const char *id) { return schedules[std::size_t(at(id))]; }

    QuizEvents apply(const std::vector<GradedQuestion> &questions)
    {
        return applyQuizEvents(graph, weights, schedules, conditional, questions, 0, [](int) { return 1.0; });
    }
};

GradedQuestion q(int topic, bool correct, Day time) { return {{0, topic}, correct, time}; }

bool same(const std::optional<Schedule> &x, const std::optional<Schedule> &y)
{
    if (!x || !y)
        return !x && !y;
    return x->reps == y->reps && x->memory == y->memory && x->last == y->last;
}

} // namespace

// ---------------------------------------------------------------------------------------------
// When a quiz is offered (QUIZ.6-9)

TEST_CASE("QUIZ.6 a quiz is due after 100 XP outside assessments with at least 5 topics eligible")
{
    QuizState s;
    countQuizXp(s, TaskKind::Lesson, 99);
    CHECK_FALSE(isQuizDue(s, 12));
    countQuizXp(s, TaskKind::Review, 1);
    CHECK(isQuizDue(s, 12));

    QuizState few;
    countQuizXp(few, TaskKind::Lesson, 200);
    CHECK_FALSE(isQuizDue(few, 4));
    CHECK(isQuizDue(few, 5));
}

TEST_CASE("QUIZ.6 diagnostic XP counts toward the 100, assessment XP and penalties do not")
{
    QuizState s;
    countQuizXp(s, TaskKind::Diagnostic, 60);
    countQuizXp(s, TaskKind::Quiz, 30); // a retake
    countQuizXp(s, TaskKind::Exam, 21);
    countQuizXp(s, TaskKind::PracticeTest, 66);
    countQuizXp(s, TaskKind::Lesson, 39);
    countQuizXp(s, TaskKind::Review, -5); // XP.23: a penalty neither adds nor takes
    CHECK_FALSE(isQuizDue(s, 12));
    countQuizXp(s, TaskKind::Lesson, 1);
    CHECK(s.clockXp == 100);
    CHECK(isQuizDue(s, 12));
}

TEST_CASE("QUIZ.6 no quiz is due while an original quiz waits or runs, and the clock restarts when it ends")
{
    const Weighted g(modular(6, 1));
    const std::vector<QuizGraph> graphs{allScheduled(g.graph, 0)};
    QuizState s;
    countQuizXp(s, TaskKind::Lesson, 100);
    REQUIRE(isQuizDue(s, 6));
    addQuiz(s);
    countQuizXp(s, TaskKind::Lesson, 300);
    CHECK_FALSE(isQuizDue(s, 6));
    Rng rng(1);
    REQUIRE(startQuiz(s, graphs, 10, rng));
    CHECK_FALSE(isQuizDue(s, 6));
    answer(s, "RRRRRR");
    finish(s);
    CHECK(s.clockXp == 0); // since the last original quiz ended
    CHECK_FALSE(isQuizDue(s, 6));
}

TEST_CASE("QUIZ.7 QUIZ.17 the menu shows a waiting quiz's length and limit, never its topics")
{
    QuizState s;
    CHECK_FALSE(quizOffer(s, 30));
    addQuiz(s);
    const std::optional<QuizOffer> offer = quizOffer(s, 30);
    REQUIRE(offer);
    CHECK(offer->questions == 10);
    CHECK(offer->limitSeconds == 900); // 15 minutes
    CHECK(quizOffer(s, 6)->limitSeconds == 540);
}

TEST_CASE("QUIZ.8 after 30 XP on other tasks the menu offers only the waiting quiz")
{
    QuizState s;
    countQuizXp(s, TaskKind::Lesson, 500); // before it was added: not in the window
    addQuiz(s);
    CHECK_FALSE(quizOnly(s));
    countQuizXp(s, TaskKind::Lesson, 25);
    countQuizXp(s, TaskKind::Review, -10); // XP.23
    countQuizXp(s, TaskKind::Review, 4);
    CHECK_FALSE(quizOnly(s)); // 29
    countQuizXp(s, TaskKind::Review, 1);
    CHECK(quizOnly(s)); // 30
}

TEST_CASE("QUIZ.8 the quiz-only menu ends when the quiz is started")
{
    const Weighted g(modular(6, 1));
    QuizState s;
    addQuiz(s);
    countQuizXp(s, TaskKind::Lesson, 40);
    REQUIRE(quizOnly(s));
    Rng rng(3);
    REQUIRE(startQuiz(s, {allScheduled(g.graph, 0)}, 5, rng));
    CHECK_FALSE(quizOnly(s));
}

TEST_CASE("QUIZ.9 a quiz is never started for the learner: a week waiting changes nothing")
{
    QuizState s;
    addQuiz(s);
    const QuizState before = s;
    countQuizXp(s, TaskKind::Lesson, 0);
    CHECK_FALSE(s.open);
    CHECK(s.waitingXp == before.waitingXp);
    CHECK_FALSE(s.retake);
    CHECK(quizOffer(s, 10)); // still waiting a week later: nothing ran, nothing to grade
}

// ---------------------------------------------------------------------------------------------
// Which topics (QUIZ.10-14)

TEST_CASE("QUIZ.10 a topic is eligible once its schedule is 24 hours old")
{
    const Weighted g(modular(2, 1));
    QuizGraph graph{&g.graph, {Day(10) - 2 * HOUR, Day(10) - 25 * HOUR}, {}};
    const std::vector<QuizTopic> eligible = eligibleTopics({graph}, 10);
    CHECK(eligible == std::vector<QuizTopic>{{0, g.at("M1t0")}});

    graph.scheduledAt = {std::nullopt, Day(10) - 24 * HOUR}; // no schedule; exactly 24 hours
    CHECK(eligibleTopics({graph}, 10) == std::vector<QuizTopic>{{0, g.at("M1t0")}});
}

TEST_CASE("QUIZ.10 GRAPH.33 a mastery-floor topic and its ancestors are never eligible")
{
    const Weighted g({topic("f0"), topic("f1", {w("f0", 1)}), topic("c", {w("f1", 1)}, "C")});
    QuizGraph graph = allScheduled(g.graph, 0);
    graph.masteryFloor = {g.at("f1")};
    CHECK(eligibleTopics({graph}, 10) == std::vector<QuizTopic>{{0, g.at("c")}});
}

TEST_CASE("QUIZ.10 G-QUIZ.6 topics of every graph learned in are eligible, but not of one whose pack is missing")
{
    const Weighted enrolled(modular(2, 1));
    const Weighted other(modular(1, 2));
    const QuizGraph missing{nullptr, {Day(0), Day(0)}, {}};
    const std::vector<QuizGraph> graphs{allScheduled(enrolled.graph, 0), missing, allScheduled(other.graph, 0)};
    const std::vector<QuizTopic> eligible = eligibleTopics(graphs, 10);
    CHECK(eligible == std::vector<QuizTopic>{{0, 0}, {0, 1}, {2, 0}, {2, 1}});
    for (std::uint32_t seed = 0; seed < 20; seed++)
        for (const QuizTopic &t : draw(graphs, 10, seed))
            CHECK(t.graph != 1);
}

TEST_CASE("QUIZ.11 a topic learned 3 days ago with no review yet can be drawn")
{
    const Weighted g(modular(1, 1));
    CHECK(draw({allScheduled(g.graph, 7)}, 10, 1) == std::vector<QuizTopic>{{0, 0}});
}

TEST_CASE("QUIZ.12 topics learned before the previous quiz are drawn as often as newer ones")
{
    const Weighted g(modular(20, 1));
    QuizGraph graph = allScheduled(g.graph, 0);
    for (int t = 15; t < 20; t++)
        graph.scheduledAt[std::size_t(t)] = 50; // the 5 after the previous quiz
    std::vector<int> drawn(20);
    const int runs = 2000;
    for (std::uint32_t seed = 0; seed < runs; seed++)
        for (const QuizTopic &t : draw({graph}, 60, seed))
            drawn[std::size_t(t.topic)]++;
    for (int n : drawn)
        CHECK(double(n) / runs == Approx(0.5).epsilon(0.1)); // 10 of 20, each half the time
}

TEST_CASE("QUIZ.13 QUIZ.14 a quiz has 10 distinct topics, or one per eligible topic, the same for the same seed")
{
    CHECK(quizQuestionCount(30) == 10);
    CHECK(quizQuestionCount(7) == 7);

    const Weighted big(modular(6, 5));
    const std::vector<QuizGraph> graphs{allScheduled(big.graph, 0)};
    for (std::uint32_t seed = 0; seed < 50; seed++) {
        const std::vector<QuizTopic> topics = draw(graphs, 10, seed);
        CHECK(topics.size() == 10);
        std::set<int> distinct;
        for (const QuizTopic &t : topics)
            distinct.insert(t.topic);
        CHECK(distinct.size() == 10);
    }
    CHECK(draw(graphs, 10, 7) == draw(graphs, 10, 7));

    const Weighted seven(modular(7, 1));
    QuizState s = started({allScheduled(seven.graph, 0)}, 10);
    CHECK(s.open->topics.size() == 7);
}

TEST_CASE("QUIZ.14 the topics are drawn when the quiz is started, from what is eligible then")
{
    const Weighted g(modular(6, 1));
    QuizGraph graph = allScheduled(g.graph, 0);
    graph.scheduledAt[5] = 9.5; // eligible from 10.5
    QuizState early = started({graph}, 10);
    QuizState later = started({graph}, 11);
    CHECK(early.open->topics.size() == 5);
    CHECK(later.open->topics.size() == 6);
}

TEST_CASE("QUIZ.14 a quiz due with 5 eligible topics, 2 of which lose their schedule, starts with 3")
{
    const Weighted g(modular(5, 1));
    QuizGraph graph = allScheduled(g.graph, 0);
    QuizState s;
    s.clockXp = QUIZ_DUE_XP;
    REQUIRE(isQuizDue(s, int(eligibleTopics({graph}, 10).size())));
    addQuiz(s);
    graph.scheduledAt[1].reset(); // PLACE.29: lost their schedule before the quiz is started
    graph.scheduledAt[3].reset();
    Rng rng(1);
    REQUIRE(startQuiz(s, {graph}, 10, rng));
    CHECK(s.open->topics.size() == 3);
    CHECK((quizEndsAt(*s.open) - 10) * 86400 == Approx(3 * START_SECONDS_PER_QUESTION));
}

TEST_CASE("QUIZ.9 QUIZ.14 a quiz starts only when one waits and none runs")
{
    const Weighted g(modular(6, 1));
    const std::vector<QuizGraph> graphs{allScheduled(g.graph, 0)};
    QuizState s;
    Rng rng(1);
    CHECK_FALSE(startQuiz(s, graphs, 10, rng));
    addQuiz(s);
    // QUIZ.52: with nothing eligible the waiting quiz is removed, unrun, instead of starting.
    CHECK_FALSE(startQuiz(s, {QuizGraph{&g.graph, std::vector<std::optional<Day>>(6), {}}}, 10, rng));
    CHECK_FALSE(s.open);
    CHECK_FALSE(s.waitingXp);
    CHECK_FALSE(startQuiz(s, graphs, 10, rng));
    addQuiz(s);
    CHECK(startQuiz(s, graphs, 10, rng));
    CHECK_FALSE(s.waitingXp);
    CHECK_FALSE(startQuiz(s, graphs, 10, rng));
}

// ---------------------------------------------------------------------------------------------
// Clock, answers and expiry (QUIZ.17-23)

TEST_CASE("QUIZ.17 the limit is the time per question times the questions")
{
    CHECK(quizLimitSeconds(10, 90) == 900);
    CHECK(quizLimitSeconds(6, 90) == 540);
    const Weighted g(modular(10, 1));
    QuizState s = started({allScheduled(g.graph, 0)}, 10);
    CHECK(s.open->secondsPerQuestion == 90);
    CHECK(quizEndsAt(*s.open) == Approx(10 + 900 * SECOND));
}

TEST_CASE("QUIZ.18 a quiz started at t and left alone ends at t plus its limit")
{
    const OpenQuiz quiz = openOn({0, 1, 2, 3, 4, 5, 6, 7, 8, 9}, 10);
    CHECK_FALSE(quizEnd(quiz, 10 + 899 * SECOND));
    REQUIRE(quizEnd(quiz, 10 + 900 * SECOND));
    CHECK(*quizEnd(quiz, 12) == Approx(10 + 900 * SECOND));
}

TEST_CASE("QUIZ.19 answers come one at a time in order and are final")
{
    OpenQuiz quiz = openOn({0, 1, 2}, 10);
    CHECK(answerQuiz(quiz, true, 10 + 20 * SECOND));
    CHECK_FALSE(answerQuiz(quiz, false, 10 + 10 * SECOND)); // before the earlier answer
    CHECK(answerQuiz(quiz, false, 10 + 30 * SECOND));
    CHECK(answerQuiz(quiz, true, 10 + 40 * SECOND));
    CHECK_FALSE(answerQuiz(quiz, true, 10 + 50 * SECOND)); // nothing left to answer
    REQUIRE(quiz.answers.size() == 3);
    CHECK(quiz.answers[0].correct);
    CHECK_FALSE(quiz.answers[1].correct);
    CHECK(*quizEnd(quiz, 10 + 40 * SECOND) == Approx(10 + 40 * SECOND)); // ends at its last answer
}

TEST_CASE("QUIZ.21 the score is the share right, whatever the answer times")
{
    OpenQuiz fast = openOn({0, 1, 2, 3, 4, 5, 6, 7, 8, 9}, 10);
    OpenQuiz slow = fast;
    const std::string pattern = "RRWRRWRRWR";
    for (std::size_t i = 0; i < pattern.size(); i++) {
        REQUIRE(answerQuiz(fast, pattern[i] == 'R', 10 + double(i + 1) * SECOND));
        REQUIRE(answerQuiz(slow, pattern[i] == 'R', 10 + double(i + 1) * 89 * SECOND));
    }
    CHECK(quizScore(gradeQuiz(fast)) == Approx(0.7));
    CHECK(quizScore(gradeQuiz(slow)) == Approx(0.7));
}

TEST_CASE("QUIZ.22 unanswered questions are wrong and an answer at or after the limit is refused")
{
    OpenQuiz quiz = openOn({0, 1, 2, 3, 4, 5, 6, 7, 8, 9}, 10);
    for (char c : std::string("RRWRRR"))
        REQUIRE(answerQuiz(quiz, c == 'R', quiz.answers.size() * SECOND + 10 + SECOND));
    CHECK_FALSE(answerQuiz(quiz, true, quizEndsAt(quiz) + SECOND));
    CHECK_FALSE(answerQuiz(quiz, true, quizEndsAt(quiz)));
    CHECK(quiz.answers.size() == 6);
    const std::vector<GradedQuestion> graded = gradeQuiz(quiz);
    REQUIRE(graded.size() == 10);
    CHECK(quizScore(graded) == Approx(0.5));
}

TEST_CASE("QUIZ.23 a quiz left after 3 answers is ended at its limit a day later, and a retake follows")
{
    const Weighted g(modular(10, 1));
    QuizState s = started({allScheduled(g.graph, 0)}, 10);
    answer(s, "RRR");
    const std::optional<Day> end = quizEnd(*s.open, 11);
    REQUIRE(end);
    CHECK(*end == Approx(10 + 900 * SECOND));
    const std::vector<GradedQuestion> graded = gradeQuiz(*s.open);
    for (std::size_t i = 3; i < 10; i++) {
        CHECK_FALSE(graded[i].correct);
        CHECK(graded[i].time == Approx(*end));
    }
    const QuizResult r = finishQuiz(s, *end, {});
    CHECK(r.score == Approx(0.3));
    CHECK(r.retakeEarned);
    CHECK(s.retake);
    CHECK_FALSE(s.waitingXp); // no fresh quiz
    CHECK_FALSE(s.open);
}

// ---------------------------------------------------------------------------------------------
// Scoring and calibration (QUIZ.24, QUIZ.25, QUIZ.4)

TEST_CASE("QUIZ.24 a score of 0.8 passes with no retake; 0.7 earns a retake")
{
    CHECK(quizPassed(8, 10));
    CHECK(quizPassed(4, 5));
    CHECK_FALSE(quizPassed(7, 10));

    const Weighted g(modular(10, 1));
    QuizState pass = started({allScheduled(g.graph, 0)}, 10);
    answer(pass, "RRRRRRRRWW");
    const QuizResult p = finish(pass);
    CHECK(p.passed);
    CHECK_FALSE(p.retakeEarned);
    CHECK_FALSE(pass.retake);

    QuizState fail = started({allScheduled(g.graph, 0)}, 10);
    answer(fail, "RRRRRRRWWW");
    const QuizResult f = finish(fail);
    CHECK_FALSE(f.passed);
    CHECK(f.retakeEarned);
}

TEST_CASE("QUIZ.25 the time per question moves 10 seconds outside the 0.8-0.85 band, within 60 to 120")
{
    double spq = 90;
    spq = recalibrate(spq, 9, 10);
    CHECK(spq == 80);
    spq = recalibrate(spq, 7, 10);
    CHECK(spq == 90);
    spq = recalibrate(spq, 41, 50); // 0.82
    CHECK(spq == 90);
    CHECK(recalibrate(60, 10, 10) == 60);
    CHECK(recalibrate(120, 0, 10) == 120);
}

TEST_CASE("QUIZ.4 QUIZ.25 scores of 0.8 and 0.85 pass and leave the time per question alone")
{
    CHECK(quizPassed(17, 20));
    CHECK(recalibrate(90, 8, 10) == 90);
    CHECK(recalibrate(90, 17, 20) == 90);
}

TEST_CASE("QUIZ.25 an original quiz recalibrates; a retake scoring 1.0 changes nothing")
{
    const Weighted g(modular(10, 1));
    const std::vector<QuizGraph> graphs{allScheduled(g.graph, 0)};
    QuizState s = started(graphs, 10);
    answer(s, "RRRRRWWWWW");
    finish(s);
    CHECK(s.secondsPerQuestion == 100);
    remedialReviewDone(s, {0, 0}); // none were pending
    Rng rng(2);
    REQUIRE(startRetake(s, graphs, 12, rng));
    answer(s, "RRRRRRRRRR");
    finish(s);
    CHECK(s.secondsPerQuestion == 100);
}

// ---------------------------------------------------------------------------------------------
// After the quiz (QUIZ.26-30, REV.27)

TEST_CASE("QUIZ.26 REV.27 each missed topic still scheduled gets a remedial review, due or not")
{
    Learner l(modular(4, 1));
    for (int t = 0; t < 4; t++)
        l.schedules[std::size_t(t)] = Schedule{3, 1, 9.9}; // none is due
    const QuizEvents e = l.apply({q(0, false, 10), q(1, true, 10.001), q(2, false, 10.002), q(3, true, 10.003)});
    CHECK(e.remedial == std::vector<int>{0, 2});
}

TEST_CASE("REV.27 a missed topic that has lost its credit by the end gets no remedial review")
{
    Learner l({topic("z"), topic("d", {w("z", 1)}), topic("x")});
    for (const char *id : {"z", "d", "x"})
        l[id] = Schedule{2, 1, 5};
    l.conditional[std::size_t(l.at("d"))] = true;
    // d, conditionally placed, is missed and loses its credit (PLACE.28); x and z keep theirs.
    const QuizEvents e = l.apply({q(l.at("d"), false, 10), q(l.at("x"), false, 10.001), q(l.at("z"), false, 10.002)});
    CHECK(e.lostCredit == std::vector<int>{l.at("d")});
    CHECK(e.remedial == std::vector<int>{l.at("x"), l.at("z")});
}

TEST_CASE("QUIZ.27 a failed quiz's retake asks the same topics in a new order at the original time per question")
{
    const Weighted g(modular(10, 1));
    const std::vector<QuizGraph> graphs{allScheduled(g.graph, 0)};
    QuizState s = started(graphs, 10);
    const std::vector<QuizTopic> original = s.open->topics;
    answer(s, "RRRRRRWWWW");
    finish(s);
    REQUIRE(s.retake);
    s.secondsPerQuestion = 70; // whatever happened since
    Rng rng(9);
    REQUIRE(startRetake(s, graphs, 12, rng));
    CHECK(s.open->retake);
    CHECK(s.open->secondsPerQuestion == 90);
    CHECK(s.open->topics != original);
    std::vector<QuizTopic> a = original, b = s.open->topics;
    auto less = [](const QuizTopic &x, const QuizTopic &y) { return x.topic < y.topic; };
    std::sort(a.begin(), a.end(), less);
    std::sort(b.begin(), b.end(), less);
    CHECK(a == b);
}

TEST_CASE("QUIZ.27 a retake asks only the original's topics still eligible when it is started")
{
    const Weighted g(modular(10, 1));
    std::vector<QuizGraph> graphs{allScheduled(g.graph, 0)};
    QuizState s = started(graphs, 10);
    const std::vector<QuizTopic> original = s.open->topics;
    answer(s, "RRRRRRWWWW"); // 0.6
    finish(s);
    REQUIRE(s.retake);
    const QuizTopic t3 = original[2];
    graphs[0].scheduledAt[std::size_t(t3.topic)].reset(); // PLACE.29: T3 lost its schedule
    Rng rng(3);
    REQUIRE(startRetake(s, graphs, 12, rng));
    CHECK(s.open->topics.size() == 9);
    CHECK(std::find(s.open->topics.begin(), s.open->topics.end(), t3) == s.open->topics.end());
    for (const QuizTopic &t : original)
        if (!(t == t3))
            CHECK(std::find(s.open->topics.begin(), s.open->topics.end(), t) != s.open->topics.end());
    CHECK((quizEndsAt(*s.open) - 12) * 86400 == Approx(9 * START_SECONDS_PER_QUESTION));
    answer(s, "RRRRRRRRR");
    const QuizResult r = finish(s);
    CHECK(r.questions == 9);
    CHECK(r.score == Approx(1.0));
}

TEST_CASE("QUIZ.27 QUIZ.15 a retake question is none asked in the original while the bank has another")
{
    const std::vector<QuestionId> bank{"q1", "q2", "q3"};
    for (std::uint32_t seed = 0; seed < 20; seed++) {
        Rng rng(seed);
        QuestionHistory history{"q1", "q2"}; // the lesson, then the original quiz
        CHECK(pickQuestion(bank, history, rng) == "q3");
    }
}

TEST_CASE("QUIZ.28 REM.31 the retake waits for every remedial review, finished or dropped, and 24 hours")
{
    const Weighted g(modular(10, 1));
    const std::vector<QuizGraph> graphs{allScheduled(g.graph, 0)};
    QuizState s = started(graphs, 10);
    const QuizTopic a = s.open->topics[8], b = s.open->topics[9];
    answer(s, "RRRRRRRRWW");
    s.open->answers[0].correct = false; // 0.7
    const QuizTopic c = s.open->topics[0];
    const QuizResult r = finish(s, {c, a, b});
    REQUIRE(r.retakeEarned);
    const Day ended = s.retake->endedAt;
    CHECK_FALSE(retakeOffered(s, ended + 2));
    remedialReviewDone(s, a); // passed or failed
    remedialReviewDone(s, c);
    CHECK_FALSE(retakeOffered(s, ended + 2));
    remedialReviewDone(s, b); // dropped: b lost its schedule first (REM.31)
    CHECK_FALSE(retakeOffered(s, ended + 23 * HOUR));
    CHECK(retakeOffered(s, ended + 24 * HOUR));
    Rng rng(1);
    CHECK_FALSE(startRetake(s, graphs, ended + 23 * HOUR, rng));
}

TEST_CASE("QUIZ.29 a retake is never the only task and is removed when the next quiz becomes due")
{
    const Weighted g(modular(10, 1));
    QuizState s = started({allScheduled(g.graph, 0)}, 10);
    answer(s, "RRRRRWWWWW");
    finish(s);
    REQUIRE(retakeOffered(s, 12));
    countQuizXp(s, TaskKind::Lesson, 500);
    CHECK_FALSE(quizOnly(s));
    CHECK(retakeOffered(s, 30)); // stays until taken
    REQUIRE(isQuizDue(s, 10));
    addQuiz(s);
    CHECK_FALSE(s.retake);
    CHECK_FALSE(retakeOffered(s, 30));
}

TEST_CASE("QUIZ.29 an earned retake still waiting on its remedial reviews is removed when the next quiz becomes due")
{
    const Weighted g(modular(10, 1));
    QuizState s = started({allScheduled(g.graph, 0)}, 10);
    const QuizTopic missed = s.open->topics[9];
    answer(s, "RRRRRRRWWW"); // 0.7
    finish(s, {missed});
    REQUIRE(s.retake);
    CHECK_FALSE(retakeOffered(s, 12)); // its remedial review is unfinished
    countQuizXp(s, TaskKind::Lesson, QUIZ_DUE_XP);
    REQUIRE(isQuizDue(s, 10));
    addQuiz(s);
    CHECK_FALSE(s.retake);
    remedialReviewDone(s, missed);
    CHECK_FALSE(retakeOffered(s, 20)); // never appears
}

TEST_CASE("QUIZ.30 a retake earns no retake, and its misses still get remedial reviews")
{
    const Weighted g(modular(10, 1));
    const std::vector<QuizGraph> graphs{allScheduled(g.graph, 0)};
    QuizState s = started(graphs, 10);
    answer(s, "RRRRRWWWWW");
    finish(s);
    Rng rng(4);
    REQUIRE(startRetake(s, graphs, 12, rng));
    CHECK_FALSE(s.retake);
    answer(s, "RRRWWWWWWW");
    const QuizResult r = finish(s, {s.open->topics[3]});
    CHECK(r.score == Approx(0.3));
    CHECK_FALSE(r.retakeEarned);
    CHECK_FALSE(s.retake);

    Learner l(modular(2, 1));
    l.schedules = {Schedule{2, 1, 5}, Schedule{2, 1, 5}};
    CHECK(l.apply({q(0, false, 12), q(1, true, 12.01)}).remedial == std::vector<int>{0}); // a retake's answers too
}

TEST_CASE("QUIZ.52 a waiting quiz whose every eligible topic loses its schedule leaves the menu unrun")
{
    const Weighted g(modular(6, 1));
    QuizGraph graph = allScheduled(g.graph, 0);
    QuizState s;
    s.clockXp = QUIZ_DUE_XP;
    s.secondsPerQuestion = 80;
    addQuiz(s);
    countQuizXp(s, TaskKind::Lesson, QUIZ_ONLY_XP);
    REQUIRE(quizOnly(s)); // QUIZ.8 holds the menu
    CHECK_FALSE(withdrawUnaskable(s, {graph}, 10)); // something is eligible: it stays
    REQUIRE(s.waitingXp);
    for (std::optional<Day> &at : graph.scheduledAt)
        at.reset();
    CHECK(withdrawUnaskable(s, {graph}, 10));
    CHECK_FALSE(s.waitingXp);
    CHECK_FALSE(quizOnly(s)); // lessons and reviews are offered again
    CHECK_FALSE(s.open);      // no events, no remedial reviews
    CHECK_FALSE(s.retake);
    CHECK(s.secondsPerQuestion == 80);
    // The QUIZ.6 count still runs from the last original quiz: due again once 5 topics are eligible.
    CHECK(s.clockXp >= QUIZ_DUE_XP);
    CHECK_FALSE(isQuizDue(s, 4));
    CHECK(isQuizDue(s, 5));
}

TEST_CASE("QUIZ.52 a waiting quiz started with nothing eligible is removed instead")
{
    const Weighted g(modular(6, 1));
    QuizState s;
    addQuiz(s);
    Rng rng(1);
    CHECK_FALSE(startQuiz(s, {QuizGraph{&g.graph, std::vector<std::optional<Day>>(6), {}}}, 10, rng));
    CHECK_FALSE(s.waitingXp);
    CHECK_FALSE(s.open);
}

TEST_CASE("QUIZ.52 a retake whose topics have all lost their schedule leaves the menu")
{
    const Weighted g(modular(10, 1));
    std::vector<QuizGraph> graphs{allScheduled(g.graph, 0)};
    QuizState s = started(graphs, 10);
    const std::vector<QuizTopic> original = s.open->topics;
    answer(s, "RRRRRWWWWW");
    finish(s);
    REQUIRE(retakeOffered(s, 12));
    CHECK_FALSE(withdrawUnaskable(s, graphs, 12));
    for (const QuizTopic &t : original)
        graphs[0].scheduledAt[std::size_t(t.topic)].reset();
    const double spq = s.secondsPerQuestion;
    CHECK(withdrawUnaskable(s, graphs, 12));
    CHECK_FALSE(s.retake);
    CHECK_FALSE(s.open);
    CHECK(s.secondsPerQuestion == spq);

    // Started with nothing eligible, it is removed the same way.
    QuizState t = started({allScheduled(g.graph, 0)}, 10);
    answer(t, "RRRRRWWWWW");
    finish(t);
    Rng rng(1);
    CHECK_FALSE(startRetake(t, graphs, 12, rng));
    CHECK_FALSE(t.retake);
    CHECK_FALSE(t.open);
}

// ---------------------------------------------------------------------------------------------
// What quiz answers feed (QUIZ.31-35)

TEST_CASE("QUIZ.31 a right answer gives a passed event of quality 1 at its time, an unanswered one a failed event at the limit")
{
    Learner l({topic("a"), topic("b")});
    l["a"] = Schedule{2, 1, 5};
    l["b"] = Schedule{2, 1, 5};
    Learner expected({topic("a"), topic("b")});
    expected.schedules = l.schedules;

    OpenQuiz quiz = openOn({l.at("a"), l.at("b")}, 10);
    REQUIRE(answerQuiz(quiz, true, 10.0005));
    const std::vector<GradedQuestion> graded = gradeQuiz(quiz);
    CHECK(graded[1].time == Approx(quizEndsAt(quiz)));
    const QuizEvents e = l.apply(graded);
    CHECK(e.applied == std::vector<int>{l.at("a"), l.at("b")});

    auto speed1 = [](int) { return 1.0; };
    applySourceEvent(expected.weights, expected.schedules, {expected.at("a"), TaskKind::Quiz, {10.0005, true, 1}}, speed1);
    applySourceEvent(expected.weights, expected.schedules, {expected.at("b"), TaskKind::Quiz, {quizEndsAt(quiz), false, 0}}, speed1);
    CHECK(same(l["a"], expected["a"]));
    CHECK(same(l["b"], expected["b"]));
    CHECK(l["a"]->last == Approx(10.0005));
}

TEST_CASE("QUIZ.31 SPEED.18 the events are applied in answer order, with the speed read after every answer is counted")
{
    Learner l({topic("a"), topic("b")});
    l["a"] = Schedule{2, 1, 5};
    l["b"] = Schedule{2, 1, 5};
    const std::vector<GradedQuestion> graded{q(0, true, 10.001), q(1, true, 10.002)};
    countQuizAnswers(l.graph, l.weights, l.speed, graded, 0);
    std::vector<int> read;
    applyQuizEvents(l.graph, l.weights, l.schedules, l.conditional, graded, 0, [&](int t) {
        read.push_back(t);
        CHECK(l.speed.topics[0]); // both answers already counted
        CHECK(l.speed.topics[1]);
        return topicSpeed(l.graph, l.speed, t, std::nullopt);
    });
    CHECK(read == std::vector<int>{0, 1});
    CHECK(l["a"]->last == Approx(10.001));
    CHECK(l["b"]->last == Approx(10.002));
}

TEST_CASE("QUIZ.32 each answer's event flows through the graph before the next one is applied")
{
    // a encompasses b fully: a right answer on a credits b (FIRE.14) before b's own event.
    const std::vector<TopicDef> defs{topic("b"), topic("a", {w("b", 1)})};
    Learner l(defs);
    l["a"] = Schedule{2, 0.6, 0};
    l["b"] = Schedule{2, 0.6, 0};
    Learner expected(defs);
    expected.schedules = l.schedules;
    l.apply({q(l.at("a"), true, 10), q(l.at("b"), false, 10.01)});

    auto speed1 = [](int) { return 1.0; };
    applySourceEvent(expected.weights, expected.schedules, {expected.at("a"), TaskKind::Quiz, {10, true, 1}}, speed1);
    const Schedule credited = *expected["b"];
    CHECK(credited.last == 10); // b was credited by a
    applySourceEvent(expected.weights, expected.schedules, {expected.at("b"), TaskKind::Quiz, {10.01, false, 0}}, speed1);
    CHECK(same(l["a"], expected["a"]));
    CHECK(same(l["b"], expected["b"]));
}

TEST_CASE("QUIZ.33 PLACE.29 a wrong answer on a conditionally placed topic sends its failed event and penalty, then loses the credit")
{
    // z conditionally placed; y learned by lesson with W(y, z) > 0, not asked; d a conditionally
    // placed descendant of z.
    std::vector<TopicDef> defs{topic("z"), topic("d", {w("z", 1)}), topic("y", {w("z", 0.5)})};
    for (int i = 0; i < 8; i++) {
        TopicDef t = topic("x");
        t.id = "x" + std::to_string(i);
        defs.push_back(t);
    }
    Learner l(defs);
    for (std::size_t t = 0; t < l.schedules.size(); t++)
        l.schedules[t] = Schedule{2, 1, 5};
    l.conditional[std::size_t(l.at("z"))] = true;
    l.conditional[std::size_t(l.at("d"))] = true;
    Learner expected(defs);
    expected.schedules = l.schedules;
    const std::optional<Schedule> yBefore = l["y"];

    std::vector<int> others;
    for (int i = 0; i < 8; i++)
        others.push_back(l.at(("x" + std::to_string(i)).c_str()));
    std::vector<int> order{l.at("z"), l.at("d")};
    order.insert(order.end(), others.begin(), others.end());
    OpenQuiz quiz = openOn(order, 10);
    REQUIRE(answerQuiz(quiz, false, 10.001)); // z: conditional, wrong
    for (int i = 0; i < 9; i++)
        REQUIRE(answerQuiz(quiz, true, 10.002 + i * 0.0001)); // d right, but d has lost its credit by then
    const QuizEvents e = l.apply(gradeQuiz(quiz));

    // z's failed event comes first, and its penalty reaches y (FIRE.14) ...
    applySourceEvent(expected.weights, expected.schedules, {expected.at("z"), TaskKind::Quiz, {10.001, false, 0}},
                     [](int) { return 1.0; });
    REQUIRE_FALSE(same(expected["y"], yBefore));
    CHECK(same(l["y"], expected["y"]));
    // ... then z and its conditional descendant d lose credit and schedule (PLACE.28); y keeps its schedule.
    CHECK(e.lostCredit == std::vector<int>{l.at("z"), l.at("d")});
    CHECK_FALSE(l["z"]);
    CHECK_FALSE(l["d"]);
    CHECK_FALSE(l.conditional[std::size_t(l.at("d"))]);
    CHECK(l["y"]);
    // d's later right answer gives no event.
    std::vector<int> applied{l.at("z")};
    applied.insert(applied.end(), others.begin(), others.end());
    CHECK(e.applied == applied);
    CHECK(e.remedial.empty()); // REV.27: z has no schedule left
    CHECK(quizScore(gradeQuiz(quiz)) == Approx(0.9));
    CHECK(quizPassed(9, 10));
}

TEST_CASE("QUIZ.33 PLACE.28 a wrong answer on a firm topic applies its event and takes conditional descendants' credit")
{
    Learner l({topic("f"), topic("d", {w("f", 1)})});
    l["f"] = Schedule{2, 1, 5};
    l["d"] = Schedule{2, 1, 5};
    l.conditional[std::size_t(l.at("d"))] = true;
    const QuizEvents e = l.apply({q(l.at("f"), false, 10)});
    CHECK(e.applied == std::vector<int>{l.at("f")});
    CHECK(e.lostCredit == std::vector<int>{l.at("d")});
    CHECK(l["f"]);
    CHECK_FALSE(l["d"]);
    CHECK(e.remedial == std::vector<int>{l.at("f")});
}

TEST_CASE("QUIZ.33 PLACE.30 a right answer on a conditionally placed topic applies its event and makes it firm")
{
    Learner l({topic("c")});
    l["c"] = Schedule{2, 1, 5};
    l.conditional[0] = true;
    const QuizEvents e = l.apply({q(0, true, 10)});
    CHECK(e.applied == std::vector<int>{0});
    CHECK_FALSE(l.conditional[0]);
    CHECK(l["c"]->last == 10);
}

TEST_CASE("QUIZ.34 SPEED.7 quiz answers reach speed as assessment answers")
{
    Learner l({topic("a"), topic("b")});
    countQuizAnswers(l.graph, l.weights, l.speed, {q(0, true, 10), q(1, false, 10.01), {{1, 0}, false, 10}}, 0);
    REQUIRE(l.speed.topics[0]);
    REQUIRE(l.speed.topics[1]);
    // Each record starts at its prediction (SPEED.12); only the assessment accuracy moves.
    CHECK(l.speed.topics[0]->assessment > l.speed.topics[0]->practice);
    CHECK(l.speed.topics[1]->assessment < l.speed.topics[1]->practice);
    CHECK(l.speed.overall.practice == BASELINE_ACCURACY);
    CHECK(l.speed.overall.assessment != BASELINE_ACCURACY);
}

TEST_CASE("QUIZ.35 two learners in the same state get the same quiz and the same schedules")
{
    const Weighted g(modular(5, 3));
    const std::vector<QuizGraph> graphs{allScheduled(g.graph, 0)};
    QuizState one = started(graphs, 10, 42);
    QuizState two = started(graphs, 10, 42);
    CHECK(one.open->topics == two.open->topics);
    Learner a(modular(5, 3)), b(modular(5, 3));
    for (std::size_t t = 0; t < a.schedules.size(); t++)
        a.schedules[t] = b.schedules[t] = Schedule{2, 0.7, 5};
    answer(one, "RWRWRRRRRR");
    a.apply(gradeQuiz(*one.open));
    b.apply(gradeQuiz(*one.open));
    for (std::size_t t = 0; t < a.schedules.size(); t++)
        CHECK(same(a.schedules[t], b.schedules[t]));
}

// ---------------------------------------------------------------------------------------------
// Spreading the topics (QUIZ.37, QUIZ.38)

TEST_CASE("QUIZ.37 with 30 topics in 12 modules a 10-question quiz uses 10 different modules")
{
    std::vector<TopicDef> defs = modular(6, 3); // 18 topics in M0..M5
    const std::vector<TopicDef> more = modular(12, 2);
    for (std::size_t i = 6 * 2; i < more.size(); i++) // 12 more in M6..M11
        defs.push_back(more[i]);
    const Weighted g(defs);
    REQUIRE(g.graph.size() == 30);
    for (std::uint32_t seed = 0; seed < 50; seed++) {
        std::set<std::string> modules;
        for (const QuizTopic &t : draw({allScheduled(g.graph, 0)}, 10, seed))
            modules.insert(g.graph.topics[std::size_t(t.topic)].module);
        CHECK(modules.size() == 10);
    }
}

TEST_CASE("QUIZ.37 with 25 topics in 4 modules a 10-question quiz takes 3, 3, 2 and 2 from them")
{
    std::vector<TopicDef> defs = modular(4, 7);
    defs.resize(25); // M3 has 4
    const Weighted g(defs);
    for (std::uint32_t seed = 0; seed < 50; seed++) {
        std::map<std::string, int> perModule;
        for (const QuizTopic &t : draw({allScheduled(g.graph, 0)}, 10, seed))
            perModule[g.graph.topics[std::size_t(t.topic)].module]++;
        std::vector<int> counts;
        for (const auto &[m, n] : perModule)
            counts.push_back(n);
        std::sort(counts.begin(), counts.end());
        CHECK(counts == std::vector<int>{2, 2, 3, 3});
    }
}

TEST_CASE("QUIZ.37 GRAPH.32 modules of different graphs are different, and a topic in no module is its own")
{
    // Graph 0: one module M0 of 4 topics. Graph 1: a module also named M0, and a topic in none.
    const Weighted g0(modular(1, 4));
    std::vector<TopicDef> defs1 = modular(1, 2);
    defs1.push_back(topic("loose"));
    const Weighted g1(defs1);
    const std::vector<QuizGraph> graphs{allScheduled(g0.graph, 0), allScheduled(g1.graph, 0)};
    for (std::uint32_t seed = 0; seed < 50; seed++) {
        Rng rng(seed);
        const std::vector<QuizTopic> topics = drawTopics(graphs, eligibleTopics(graphs, 10), 3, rng);
        int inG0 = 0;
        bool loose = false;
        for (const QuizTopic &t : topics) {
            inG0 += t.graph == 0;
            loose = loose || (t.graph == 1 && t.topic == g1.at("loose"));
        }
        CHECK(inG0 == 1);
        CHECK(loose);
    }
}

TEST_CASE("QUIZ.38 confusion marks play no part in the draw")
{
    std::vector<TopicDef> defs = modular(12, 1);
    const Weighted plain(defs);
    defs[0].interferesWith = {defs[1].id};
    defs[1].interferesWith = {defs[0].id};
    const Weighted marked(defs);
    bool together = false;
    for (std::uint32_t seed = 0; seed < 50; seed++) {
        const std::vector<QuizTopic> a = draw({allScheduled(plain.graph, 0)}, 10, seed);
        const std::vector<QuizTopic> b = draw({allScheduled(marked.graph, 0)}, 10, seed);
        CHECK(a == b);
        const auto has = [&](int t) { return std::find(b.begin(), b.end(), QuizTopic{0, t}) != b.end(); };
        together = together || (has(0) && has(1));
    }
    CHECK(together);
}
