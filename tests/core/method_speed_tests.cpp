// Conformance tests for the learning speed of spec/method/speed.md (SPEED.1-22, SPEED.27):
// accuracy records, propagation by the effective weights W, the starting prediction and speed.
// Graphs are built from topic definitions; each case names the statement it checks.
#include "doctest.h"

#include <omalearn/graph.h>
#include <omalearn/schedule.h>
#include <omalearn/speed.h>

#include <algorithm>
#include <optional>
#include <string>
#include <vector>

using namespace omalearn;
using doctest::Approx;

namespace {

/** A prerequisite with an explicit weight. */
WeightedLink w(const char *topic, double weight) { return {topic, weight, true}; }
/** A format-2 prerequisite written without a weight (GRAPH.26). */
WeightedLink bare(const char *topic) { return {topic, 0, false}; }

/**
 * A topic with one knowledge point. Its key prerequisites are `keys`, or its direct
 * prerequisites when `keys` is empty.
 */
TopicDef topic(const char *id, std::vector<WeightedLink> prerequisites = {}, const char *module = "",
               std::vector<WeightedLink> encompasses = {}, std::vector<TopicId> keys = {})
{
    if (keys.empty())
        for (const WeightedLink &l : prerequisites)
            keys.push_back(l.topic);
    TopicDef t;
    t.id = id;
    t.module = module;
    t.lessonMinutes = 10;
    t.prerequisites = std::move(prerequisites);
    t.encompasses = std::move(encompasses);
    t.knowledgePoints = {KnowledgePointDef{"k", keys}};
    return t;
}

/** A graph with its effective weights and a new learner on it. */
struct Fixture
{
    Graph graph;
    LinkRows weights;
    SpeedState state;

    explicit Fixture(const std::vector<TopicDef> &defs)
        : graph(buildGraph(defs)), weights(effectiveWeights(graph)), state(newSpeedState(graph))
    {
    }
    int at(const char *id) const { return *graph.find(id); }
    std::optional<Accuracy> &record(const char *id) { return state.topics[std::size_t(at(id))]; }
    void answer(const char *id, AnswerSource source, bool correct)
    {
        countAnswer(graph, weights, state, at(id), source, correct);
    }
    double speed(const char *id, std::optional<double> difficulty = std::nullopt)
    {
        return topicSpeed(graph, state, at(id), difficulty);
    }
};

/** Two unrelated topics in no module. */
std::vector<TopicDef> twoApart() { return {topic("x"), topic("y")}; }

} // namespace

TEST_CASE("SPEED.1 one speed per learner and topic")
{
    Fixture one(twoApart());
    for (int i = 0; i < 3; ++i) {
        one.answer("x", AnswerSource::Lesson, true);
        one.answer("y", AnswerSource::Lesson, false);
    }
    CHECK(one.speed("x") != one.speed("y"));

    Fixture two(twoApart());
    for (int i = 0; i < 3; ++i)
        two.answer("x", AnswerSource::Lesson, false);
    CHECK(one.speed("x") != two.speed("x"));
}

TEST_CASE("SPEED.2 speed is speedup over slowdown")
{
    CHECK(speedFrom(0.875, std::nullopt) == Approx(1.75));
    CHECK(speedFrom(0.875, 0.75) == Approx(7.0 * 3 / 16));
    CHECK(speedFrom(0.85, 0.75) > speedFrom(0.82, 0.75));  // more ability, more speed
    CHECK(speedFrom(0.82, 0.70) < speedFrom(0.82, 0.75));  // harder topic, less speed
}

TEST_CASE("SPEED.3 speed 1 is baseline; a pass at speed 2 counts as two repetitions")
{
    const double base = speedFrom(0.8, std::nullopt);
    CHECK(base == 1.0);
    CHECK_FALSE(base < 1); // FIRE.18 blocks only below 1

    const double fast = speedFrom(0.95, std::nullopt);
    CHECK(fast == 2.0);
    const Schedule due{1, 1, 0}; // memory 0.5 at day 1: full credit
    CHECK(applyEvent(due, {1, true, 1}, fast).reps - due.reps == Approx(2));
}

TEST_CASE("SPEED.4 only right and wrong feed speed")
{
    // No input of countAnswer carries answer time or reference use: identical right/wrong
    // sequences give identical records and speeds.
    Fixture a(twoApart()), b(twoApart());
    for (bool right : {true, false, true, true}) {
        a.answer("x", AnswerSource::Lesson, right);
        b.answer("x", AnswerSource::Lesson, right);
    }
    CHECK(a.record("x")->practice == b.record("x")->practice);
    CHECK(a.record("x")->assessment == b.record("x")->assessment);
    CHECK(a.speed("x") == b.speed("x"));
}

TEST_CASE("SPEED.5 ability is accuracy, not tasks passed")
{
    // Both pass the same lesson of ten questions; one gets three wrong, the other one.
    Fixture few(twoApart()), many(twoApart());
    for (int i = 0; i < 10; ++i) {
        few.answer("x", AnswerSource::Lesson, i != 4);
        many.answer("x", AnswerSource::Lesson, i % 3 != 0 || i == 9);
    }
    CHECK(meanAccuracy(*many.record("x")) < meanAccuracy(*few.record("x")));
    CHECK(many.speed("x") < few.speed("x"));
}

TEST_CASE("SPEED.6 a topic's accuracy is the plain mean of assessment and practice")
{
    const Accuracy record{0.6, 1.0};
    CHECK(meanAccuracy(record) == Approx(0.8));
    CHECK(speedFrom(meanAccuracy(record), std::nullopt) == Approx(1));
}

TEST_CASE("SPEED.7 which answers count, and as which kind")
{
    CHECK(answerKind(AnswerSource::Lesson) == AnswerKind::Practice);
    CHECK(answerKind(AnswerSource::Review) == AnswerKind::Practice);
    CHECK(answerKind(AnswerSource::Multistep) == AnswerKind::Practice);
    CHECK(answerKind(AnswerSource::Quiz) == AnswerKind::Assessment);
    CHECK(answerKind(AnswerSource::Exam) == AnswerKind::Assessment);
    CHECK(answerKind(AnswerSource::PracticeTest) == AnswerKind::Assessment);
    CHECK_FALSE(answerKind(AnswerSource::Diagnostic));
    CHECK_FALSE(answerKind(AnswerSource::SkipCheck));
    CHECK_FALSE(answerKind(AnswerSource::FactDrill));

    Fixture f(twoApart());
    f.record("x") = Accuracy{0.8, 0.8};
    f.answer("x", AnswerSource::Diagnostic, false);
    f.answer("x", AnswerSource::SkipCheck, false);
    f.answer("x", AnswerSource::FactDrill, false);
    CHECK(f.record("x")->assessment == 0.8);
    CHECK(f.record("x")->practice == 0.8);
    CHECK_FALSE(f.record("y")); // a placement answer creates no record either
    f.answer("y", AnswerSource::Diagnostic, true);
    CHECK_FALSE(f.record("y"));

    // An unanswered quiz question is a wrong assessment answer; a retake answer is a quiz answer.
    f.answer("x", AnswerSource::Quiz, false);
    CHECK(f.record("x")->assessment == Approx(0.72));
    CHECK(f.record("x")->practice == 0.8);
    f.answer("x", AnswerSource::Quiz, false); // the retake
    CHECK(f.record("x")->assessment == Approx(0.648));
}

TEST_CASE("SPEED.8 recent answers weigh more: step 0.1 times the answer's weight")
{
    CHECK(moveAccuracy(0.8, 0, 1) == Approx(0.72));
    CHECK(moveAccuracy(0.8, 1, 1) == Approx(0.82));
    CHECK(moveAccuracy(0.8, 1, 0.5) == Approx(0.81));

    Fixture f(twoApart());
    f.record("x") = Accuracy{0.8, 0.8};
    f.answer("x", AnswerSource::Review, false);
    CHECK(f.record("x")->practice == Approx(0.72));
    f.answer("x", AnswerSource::Review, true);
    CHECK(f.record("x")->practice == Approx(0.72 + 0.1 * 0.28));
}

TEST_CASE("SPEED.9 a right answer travels down to every encompassed topic, weighted by W")
{
    Fixture f({topic("b"), topic("c"), topic("a", {w("b", 0.5), w("c", 0)})});
    REQUIRE(effectiveWeight(f.weights, f.at("a"), f.at("b")) == 0.5);
    REQUIRE(effectiveWeight(f.weights, f.at("a"), f.at("c")) == 0);
    f.record("b") = Accuracy{0.8, 0.8};
    f.record("c") = Accuracy{0.8, 0.8};
    f.answer("a", AnswerSource::Lesson, true);
    CHECK(f.record("b")->practice == Approx(0.81));
    CHECK(f.record("b")->assessment == 0.8); // same kind only
    CHECK(f.record("c")->practice == 0.8);

    // A wrong answer on a does not travel down.
    f.answer("a", AnswerSource::Lesson, false);
    CHECK(f.record("b")->practice == Approx(0.81));
}

TEST_CASE("SPEED.10 a wrong answer travels up to every encompassing topic, weighted by W")
{
    Fixture f({topic("b"), topic("a", {w("b", 1)})});
    f.record("a") = Accuracy{0.8, 0.8};
    f.answer("b", AnswerSource::Quiz, false);
    CHECK(f.record("a")->assessment == Approx(0.72));
    CHECK(f.record("a")->practice == 0.8);

    // A right answer on b does not travel up.
    f.answer("b", AnswerSource::Quiz, true);
    CHECK(f.record("a")->assessment == Approx(0.72));
}

TEST_CASE("SPEED.11 propagated answers reach every W > 0 topic once, whatever its speed")
{
    Fixture f({topic("c"), topic("b", {w("c", 1)}), topic("a", {w("b", 1)})});
    REQUIRE(effectiveWeight(f.weights, f.at("a"), f.at("c")) == 1); // FIRE.6
    f.record("b") = Accuracy{0.8, 0.8};
    f.record("c") = Accuracy{0.8, 0.8};
    f.answer("a", AnswerSource::Lesson, true);
    CHECK(f.record("b")->practice == Approx(0.82)); // once
    CHECK(f.record("c")->practice == Approx(0.82)); // once, not again through b

    // b below speed 1 (and not learned: no schedule exists here) still measures accuracy.
    f.record("b") = Accuracy{0.6, 0.6};
    REQUIRE(f.speed("b") < 1);
    f.answer("a", AnswerSource::Lesson, true);
    CHECK(f.record("b")->practice == Approx(0.64));

    // Wrong on c: a and b each move once.
    f.record("a") = Accuracy{0.8, 0.8};
    f.answer("c", AnswerSource::Lesson, false);
    CHECK(f.record("a")->practice == Approx(0.72));
    CHECK(f.record("b")->practice == Approx(0.64 - 0.064));
}

TEST_CASE("SPEED.12 a record starts at the prediction, then moves only by answers")
{
    Fixture f({topic("p"), topic("t", {w("p", 0)})});
    f.record("p") = Accuracy{0.6, 0.6};
    REQUIRE_FALSE(f.record("t"));
    f.answer("t", AnswerSource::Lesson, true);
    REQUIRE(f.record("t"));
    CHECK(f.record("t")->assessment == Approx(0.6));
    CHECK(f.record("t")->practice == Approx(0.64));

    f.record("p") = Accuracy{1.0, 1.0}; // a later change to a neighbour does not reset it
    f.speed("t");
    CHECK(f.record("t")->assessment == Approx(0.6));
    CHECK(f.record("t")->practice == Approx(0.64));
}

TEST_CASE("SPEED.12 a record is created the first time speed is needed")
{
    Fixture f({topic("p"), topic("t", {w("p", 0)})});
    f.record("p") = Accuracy{0.75, 0.75};
    CHECK(f.speed("t") == Approx(0.75));
    REQUIRE(f.record("t"));
    CHECK(f.record("t")->practice == Approx(0.75));
    f.record("p") = Accuracy{0.9, 0.9};
    CHECK(f.speed("t") == Approx(0.75));
}

TEST_CASE("SPEED.12 records created by one answer all start from the state before it")
{
    // A right answer on a lands on a and on b, neither with a record; b's prediction does not
    // see a's record made by the same answer, and the overall accuracy is read before it moves.
    Fixture f({topic("b"), topic("a", {w("b", 1)})});
    f.answer("a", AnswerSource::Lesson, true);
    CHECK(f.record("a")->practice == Approx(0.82));
    CHECK(f.record("b")->practice == Approx(0.82));
    CHECK(f.record("b")->assessment == Approx(0.8));
}

TEST_CASE("SPEED.13 the prediction is the mean over the neighbourhood's records")
{
    Fixture f({topic("p"), topic("q"), topic("mate", {}, "m"), topic("t", {w("p", 0), w("q", 0)}, "m")});
    f.record("p") = Accuracy{0.6, 0.6};
    f.record("q") = Accuracy{1.0, 1.0};
    CHECK(startingPrediction(f.graph, f.state, f.at("t")) == Approx(0.8)); // mate has no record

    Fixture g({topic("p"), topic("t", {w("p", 0)}, "m")});
    CHECK(startingPrediction(g.graph, g.state, g.at("t")) == 0.8); // no counted answer at all
    g.state.overall = Accuracy{0.6, 0.8};
    CHECK(startingPrediction(g.graph, g.state, g.at("t")) == Approx(0.7));
}

TEST_CASE("SPEED.13 a topic in no module has no module mates")
{
    Fixture f({topic("o1"), topic("o2"), topic("t")});
    f.record("o1") = Accuracy{0.5, 0.5};
    f.record("o2") = Accuracy{0.5, 0.5};
    CHECK(speedNeighbourhood(f.graph, f.at("t")).empty());
    CHECK(startingPrediction(f.graph, f.state, f.at("t")) == 0.8);
}

TEST_CASE("SPEED.13 the neighbourhood: prerequisites, key prerequisites, explicit encompassings, module")
{
    Fixture f({topic("root"),
               topic("key"),
               topic("mid", {w("key", 0)}),
               topic("mate", {}, "m"),
               topic("other", {}, "n"),
               topic("down"),
               topic("t", {w("mid", 0), w("root", 0)}, "m", {w("down", 0.3)}, {"mid", "key"}),
               topic("up", {w("t", 0.5)}),
               topic("upBare", {bare("t")}),
               topic("upZero", {w("t", 0)}),
               topic("over", {w("root", 0)}, "", {w("t", 1)})});
    std::vector<int> expected = {f.at("root"), f.at("key"), f.at("mid"), f.at("mate"),
                                 f.at("down"), f.at("up"),  f.at("over")};
    std::sort(expected.begin(), expected.end());
    CHECK(speedNeighbourhood(f.graph, f.at("t")) == expected);
}

TEST_CASE("SPEED.14 speedup = odds(a) / odds(0.8)")
{
    CHECK(speedup(0.8) == Approx(1));
    CHECK(speedup(0.75) == Approx(0.75));
    CHECK(speedup(2.0 / 3) == Approx(0.5));
    CHECK(speedup(0.875) == Approx(1.75));
    CHECK(speedup(8.0 / 9) == Approx(2));
    CHECK(speedup(0.99) > 20); // no limit before SPEED.16's bounds
}

TEST_CASE("SPEED.15 slowdown = 4 / odds(d); 1 with no figure; the figure is never changed")
{
    CHECK(slowdown(0.75) == Approx(4.0 / 3));
    CHECK(slowdown(0.875) == Approx(4.0 / 7));
    CHECK(slowdown(0.8) == Approx(1));
    CHECK(slowdown(std::nullopt) == 1);

    // The figure is an argument: answers move the learner's record only.
    Fixture f(twoApart());
    const std::optional<double> figure = 0.75;
    CHECK(f.speed("x", figure) == Approx(0.75));
    f.answer("x", AnswerSource::Quiz, true);
    CHECK(f.speed("x", figure) == Approx(speedFrom(meanAccuracy(*f.record("x")), 0.75)));
}

TEST_CASE("SPEED.16 speed within 0.5..2")
{
    CHECK(speedFrom(0.2, std::nullopt) == 0.5);
    CHECK(speedFrom(0.75, std::nullopt) == Approx(0.75));
    CHECK(speedFrom(0.95, std::nullopt) == 2);
    CHECK(speedFrom(0.99, std::nullopt) == 2);
    CHECK(speedFrom(0.5, 0.9) == Approx(0.5625));
    CHECK(speedFrom(2.0 / 3, std::nullopt) == Approx(0.5));
    CHECK(speedFrom(8.0 / 9, std::nullopt) == Approx(2));
    CHECK(speedFrom(1.0, std::nullopt) == 2); // a stated record of 1: no division by zero
    CHECK(speedFrom(0.0, std::nullopt) == 0.5);
}

TEST_CASE("SPEED.17 a new learner: speed 1, or 1 / slowdown with a figure")
{
    Fixture f({topic("b"), topic("a", {w("b", 1)}, "m"), topic("c", {}, "m")});
    CHECK(f.state.overall.assessment == 0.8);
    CHECK(f.state.overall.practice == 0.8);
    CHECK(f.speed("a") == 1);
    CHECK(f.speed("b") == 1);
    CHECK(f.speed("c", 0.75) == Approx(0.75));
}

TEST_CASE("SPEED.18 speed is read after the task's answers are counted")
{
    Fixture f(twoApart());
    f.record("x") = Accuracy{0.8, 0.8};
    f.answer("x", AnswerSource::Review, false);
    CHECK(meanAccuracy(*f.record("x")) == Approx(0.76));
    CHECK(f.speed("x") == Approx(19.0 / 24));
}

TEST_CASE("SPEED.19 speed scales the repetition gain only, not memory")
{
    const Schedule s{2, 1, 0};
    const RepetitionEvent pass{7, true, 1};
    const Schedule fast = applyEvent(s, pass, 1.25);
    const Schedule slow = applyEvent(s, pass, 0.75);
    CHECK(fast.reps != slow.reps);
    CHECK(fast.memory == slow.memory);
    CHECK_FALSE(1.25 < 1); // FIRE.18: only the slow topic refuses implicit credit
    CHECK(0.75 < 1);
}

TEST_CASE("SPEED.20 high accuracy spreads reviews further apart")
{
    const Schedule s{2, 1, 0};
    const RepetitionEvent pass{7, true, 1};
    const double strong = speedFrom(0.875, std::nullopt);
    const double baseline = speedFrom(0.8, std::nullopt);
    CHECK(dueAt(applyEvent(s, pass, strong)) > dueAt(applyEvent(s, pass, baseline)));
}

TEST_CASE("SPEED.21 a hard neighbourhood or a hard topic starts slow")
{
    Fixture f({topic("p"), topic("q"), topic("t", {w("p", 0), w("q", 0)})});
    f.record("p") = Accuracy{0.75, 0.75};
    f.record("q") = Accuracy{0.75, 0.75};
    CHECK(startingPrediction(f.graph, f.state, f.at("t")) == Approx(0.75));
    CHECK(f.speed("t") == Approx(0.75));
    CHECK(f.speed("t") < 1); // so FIRE.18 gives it no implicit credit

    Fixture g({topic("p"), topic("t", {w("p", 0)})});
    g.record("p") = Accuracy{0.8, 0.8};
    CHECK(g.speed("t", 0.75) == Approx(0.75));
}

TEST_CASE("SPEED.22 a fall in quiz accuracy slows the topic")
{
    Fixture f(twoApart());
    f.record("x") = Accuracy{0.4 / 0.81, 1.0};
    f.answer("x", AnswerSource::Quiz, false);
    f.answer("x", AnswerSource::Quiz, false);
    CHECK(f.record("x")->assessment == Approx(0.4));
    CHECK(f.record("x")->practice == 1.0);
    CHECK(meanAccuracy(*f.record("x")) == Approx(0.7));
    CHECK(f.speed("x") == Approx(7.0 / 12));
}

TEST_CASE("SPEED.27 the overall accuracy: direct counted answers only")
{
    Fixture f({topic("b"), topic("a", {w("b", 1)})});
    CHECK(meanAccuracy(f.state.overall) == 0.8);
    f.answer("b", AnswerSource::Lesson, false); // also lands on a by propagation
    CHECK(f.state.overall.practice == Approx(0.72));
    CHECK(f.state.overall.assessment == 0.8);
    CHECK(meanAccuracy(f.state.overall) == Approx(0.76));
    f.answer("b", AnswerSource::Diagnostic, false);
    CHECK(meanAccuracy(f.state.overall) == Approx(0.76));
}
