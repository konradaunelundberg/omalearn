// Conformance tests for fractional implicit repetition, spec/method/fire.md (FIRE.1-28): one
// source event applied to its topic and sent through the effective weights W. Schedules are
// written (reps, memory, last), times in days, speed 1 and q 1 unless a test says otherwise.
// Each case names the statement it checks.
#include "doctest.h"

#include <omalearn/flow.h>
#include <omalearn/graph.h>
#include <omalearn/schedule.h>

#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

using namespace omalearn;
using doctest::Approx;

namespace {

/** An explicit encompassing weight. */
WeightedLink w(const char *topic, double weight) { return {topic, weight, true}; }
/** A format-2 prerequisite written without a weight (GRAPH.26). */
WeightedLink bare(const char *topic) { return {topic, 0, false}; }

/** A topic with one knowledge point keyed on its direct prerequisites. */
TopicDef topic(const char *id, std::vector<WeightedLink> prerequisites = {}, std::vector<WeightedLink> encompasses = {})
{
    TopicDef t;
    t.id = id;
    t.lessonMinutes = 10;
    std::vector<TopicId> keys;
    for (const WeightedLink &l : prerequisites)
        keys.push_back(l.topic);
    t.prerequisites = std::move(prerequisites);
    t.encompasses = std::move(encompasses);
    t.knowledgePoints = {KnowledgePointDef{"k", keys}};
    return t;
}

RepetitionEvent pass(Day time, double q = 1) { return {time, true, q}; }
RepetitionEvent fail(Day time, double q = 0) { return {time, false, q}; }

/** One learner on a graph: schedules, speeds by topic id (1 unless set), and the speeds asked. */
struct Learner
{
    Graph graph;
    LinkRows weights;
    Schedules schedules;
    std::map<std::string, double> speeds;
    std::vector<int> asked;

    explicit Learner(const std::vector<TopicDef> &defs)
        : graph(buildGraph(defs)), weights(effectiveWeights(graph)), schedules(std::size_t(graph.size()))
    {
    }
    int at(const char *id) const { return *graph.find(id); }
    std::optional<Schedule> &operator[](const char *id) { return schedules[std::size_t(at(id))]; }

    std::vector<ImplicitEvent> send(const char *id, EventSource source, RepetitionEvent event)
    {
        return applySourceEvent(weights, schedules, SourceEvent{at(id), source, event}, [this](int t) {
            asked.push_back(t);
            const auto it = speeds.find(graph.topics[std::size_t(t)].id);
            return it == speeds.end() ? 1.0 : it->second;
        });
    }
    std::vector<ImplicitEvent> review(const char *id, RepetitionEvent event)
    {
        return send(id, EventSource::Review, event);
    }
};

/** w(a, b) = `weight`. */
std::vector<TopicDef> pair(double weight) { return {topic("b"), topic("a", {w("b", weight)})}; }

/** w(a, b) = 1, w(b, c) = 1. */
std::vector<TopicDef> chain() { return {topic("c"), topic("b", {w("c", 1)}), topic("a", {w("b", 1)})}; }

bool same(const std::optional<Schedule> &x, const std::optional<Schedule> &y)
{
    if (!x || !y)
        return !x && !y;
    return x->reps == y->reps && x->memory == y->memory && x->last == y->last;
}

/** The implicit event on `topic`, if any. */
std::optional<ImplicitEvent> eventOn(const std::vector<ImplicitEvent> &events, int topic)
{
    for (const ImplicitEvent &e : events)
        if (e.topic == topic)
            return e;
    return std::nullopt;
}

} // namespace

TEST_CASE("FIRE.1 work on an advanced topic counts as repetitions of the simpler ones")
{
    Learner l(pair(1));
    l["a"] = Schedule{2, 1, 0};
    l["b"] = Schedule{2, 1, 0};
    l.review("a", pass(7));
    CHECK(l["b"]->reps == Approx(3));
    CHECK(l["b"]->last == 7);
}

TEST_CASE("FIRE.2 credit flows only downward and only from a pass")
{
    Learner l(pair(1));
    l["a"] = Schedule{2, 1, 0};
    l["b"] = Schedule{2, 1, 0};
    const std::optional<Schedule> before = l["a"];
    CHECK(l.review("b", pass(7)).empty());
    CHECK(same(l["a"], before));
}

TEST_CASE("FIRE.3 penalties flow only upward and only from a fail")
{
    Learner l(pair(1));
    l["a"] = Schedule{3, 1, 0};
    l["b"] = Schedule{3, 1, 0};
    const std::optional<Schedule> b = l["b"];
    CHECK(l.review("a", fail(14)).empty());
    CHECK(same(l["b"], b));

    const double reps = l["a"]->reps;
    const std::vector<ImplicitEvent> sent = l.review("b", fail(28));
    REQUIRE(sent.size() == 1);
    CHECK(sent[0].topic == l.at("a"));
    CHECK(l["a"]->reps < reps);
}

TEST_CASE("FIRE.4 a prerequisite link without a weight carries no flow")
{
    Learner l({topic("a"), topic("b", {bare("a")})});
    l["a"] = Schedule{2, 1, 0};
    l["b"] = Schedule{2, 1, 0};
    const std::optional<Schedule> a = l["a"];
    CHECK(l.review("b", pass(7)).empty());
    CHECK(same(l["a"], a));
    CHECK(l.review("a", fail(7)).empty());
}

TEST_CASE("FIRE.5 flow reaches many layers, credit down and penalties up")
{
    Learner l(chain());
    l["a"] = Schedule{2, 1, 0};
    l["c"] = Schedule{2, 1, 0};
    REQUIRE(isDue(*l["c"], 7));
    l.review("a", pass(7));
    CHECK(l["c"]->reps == Approx(3)); // full credit two layers down

    const double reps = l["a"]->reps;
    const std::vector<ImplicitEvent> sent = l.review("c", fail(30));
    REQUIRE(eventOn(sent, l.at("a")).has_value());
    CHECK(eventOn(sent, l.at("a"))->rawCredit == Approx(-1));
    CHECK(l["a"]->reps < reps);
}

TEST_CASE("FIRE.6 FIRE.7 the flow uses W: strongest product, explicit weight first")
{
    // w(A, C) = 1, w(C, B) = 0.5, w(A, D) = 0.4, w(D, B) = 1, plus an optional explicit w(A, B).
    const auto graph = [](std::optional<double> ab) {
        std::vector<WeightedLink> extra;
        if (ab)
            extra.push_back(w("b", *ab));
        return std::vector<TopicDef>{topic("b"), topic("c", {w("b", 0.5)}), topic("d", {w("b", 1)}),
                                     topic("a", {w("c", 1), w("d", 0.4)}, extra)};
    };
    const auto rawToB = [&](std::optional<double> ab) -> std::optional<double> {
        Learner l(graph(ab));
        l["a"] = Schedule{2, 1, 0};
        l["b"] = Schedule{2, 1, 0};
        const std::optional<ImplicitEvent> e = eventOn(l.review("a", pass(7)), l.at("b"));
        return e ? std::optional<double>(e->rawCredit) : std::nullopt;
    };
    CHECK(rawToB(std::nullopt).value_or(-1) == Approx(0.5)); // 1 · 0.5 beats 0.4 · 1; never their sum
    CHECK(rawToB(0.2).value_or(-1) == Approx(0.2));
    CHECK_FALSE(rawToB(0.0).has_value()); // an explicit 0 blocks the derived value

    // Partial weights shrink credit along a chain: w(A, B) = 1, w(B, C) = 0.5, w(C, D) = 0.5.
    Learner l({topic("d"), topic("c", {w("d", 0.5)}), topic("b", {w("c", 0.5)}), topic("a", {w("b", 1)})});
    for (const char *id : {"a", "b", "c", "d"})
        l[id] = Schedule{2, 1, 0};
    const std::vector<ImplicitEvent> sent = l.review("a", pass(7));
    CHECK(eventOn(sent, l.at("b"))->rawCredit == Approx(1));
    CHECK(eventOn(sent, l.at("c"))->rawCredit == Approx(0.5));
    CHECK(eventOn(sent, l.at("d"))->rawCredit == Approx(0.25));
}

TEST_CASE("FIRE.8 every learner on a graph gets the same weights")
{
    Learner one(chain());
    Learner two(chain());
    for (const char *id : {"a", "b", "c"}) {
        one[id] = Schedule{2, 1, 0};
        two[id] = Schedule{5, 0.9, 3};
    }
    two.speeds["c"] = 2;
    const std::vector<ImplicitEvent> x = one.review("a", pass(7, 0.75));
    const std::vector<ImplicitEvent> y = two.review("a", pass(7, 0.75));
    REQUIRE(x.size() == y.size());
    for (std::size_t i = 0; i < x.size(); ++i) {
        CHECK(x[i].topic == y[i].topic);
        CHECK(x[i].weight == y[i].weight);
        CHECK(x[i].rawCredit == y[i].rawCredit);
    }
}

TEST_CASE("FIRE.9 a fail penalises each encompassing topic in proportion to W")
{
    Learner l(pair(0.5));
    l["a"] = Schedule{3, 1, 0};
    l["b"] = Schedule{3, 1, 0};
    const std::vector<ImplicitEvent> sent = l.review("b", fail(14)); // a due: memory 0.5
    REQUIRE(sent.size() == 1);
    CHECK(sent[0].weight == Approx(0.5));
    CHECK(sent[0].rawCredit == Approx(-0.5));
    CHECK(l["a"]->reps == Approx(2.5));
    CHECK(l["a"]->memory == Approx(0));
    CHECK(isDue(*l["a"], 14));
    // The spec's day-7 example (a not yet due) awaits Q13: REP.16 and FIRE.22 discount an early
    // fail, the example does not. Only the size of the raw credit is checked there.
    Learner early(pair(0.5));
    early["a"] = Schedule{3, 1, 0};
    early["b"] = Schedule{3, 1, 0};
    const std::vector<ImplicitEvent> e = early.review("b", fail(7));
    REQUIRE(e.size() == 1);
    CHECK(e[0].rawCredit == Approx(-0.5));
    CHECK(early["a"]->reps < 3);
}

TEST_CASE("FIRE.10 every explicit repetition event sends flow")
{
    for (const EventSource source :
         {EventSource::Lesson, EventSource::Review, EventSource::Assessment, EventSource::Multistep}) {
        Learner l(pair(1));
        if (source != EventSource::Lesson)
            l["a"] = Schedule{2, 1, 0};
        l["b"] = Schedule{2, 1, 0};
        const std::vector<ImplicitEvent> sent = l.send("a", source, pass(7));
        CHECK(sent.size() == 1);
        CHECK(l["b"]->reps == Approx(3));
        REQUIRE(l["a"].has_value());
    }
    // A passed lesson creates its topic's schedule (REP.6) and knocks out a fully encompassed
    // due review.
    Learner l(pair(1));
    l["b"] = Schedule{2, 1, 0};
    const std::vector<ImplicitEvent> sent = l.send("a", EventSource::Lesson, pass(7));
    CHECK(same(l["a"], Schedule{1, 1, 7}));
    CHECK(sent[0].knockedOut);
}

TEST_CASE("FIRE.11 a failed lesson sends nothing")
{
    Learner l(pair(1));
    l["b"] = Schedule{2, 1, 0};
    const std::optional<Schedule> b = l["b"];
    CHECK(l.send("a", EventSource::Lesson, fail(7, 0.4)).empty());
    CHECK_FALSE(l["a"].has_value());
    CHECK(same(l["b"], b));
    CHECK(l.asked.empty());
}

TEST_CASE("FIRE.12 one implicit event per receiver, sized by the source event's q")
{
    // A review answered R, W, R, R and passed: q 0.75.
    Learner l(pair(0.4));
    l["a"] = Schedule{2, 1, 0};
    l["b"] = Schedule{2, 1, 0};
    const std::vector<ImplicitEvent> sent = l.review("a", pass(7, 0.75));
    REQUIRE(sent.size() == 1);
    CHECK(sent[0].rawCredit == Approx(0.4 * 0.75));
}

TEST_CASE("FIRE.13 implicit events are not relayed")
{
    Learner l(chain());
    l["a"] = Schedule{2, 1, 0};
    l["b"] = Schedule{2, 1, 0};
    l["c"] = Schedule{2, 1, 0};
    const std::vector<ImplicitEvent> sent = l.review("a", pass(7));
    CHECK(sent.size() == 2);
    CHECK(l["c"]->reps == Approx(3)); // one event, not a second through b
}

TEST_CASE("FIRE.14 receivers are the scheduled topics with W above 0; never the source")
{
    Learner l({topic("b"), topic("c"), topic("a", {w("b", 0.5), w("c", 0.3)})});
    l["a"] = Schedule{2, 1, 0};
    l["b"] = Schedule{2, 1, 0};
    l["c"] = Schedule{2, 1, 0};
    const std::vector<ImplicitEvent> sent = l.review("a", pass(7));
    REQUIRE(sent.size() == 2);
    CHECK(sent[0].topic == l.at("b"));
    CHECK(sent[1].topic == l.at("c"));
    CHECK(sent[0].rawCredit == Approx(0.5));
    CHECK(sent[1].rawCredit == Approx(0.3));
    CHECK_FALSE(eventOn(sent, l.at("a")).has_value());
    CHECK(l["a"]->reps == Approx(3)); // only its own explicit update
}

TEST_CASE("FIRE.15 an unlearned topic receives nothing but lets flow pass through")
{
    Learner l(chain());
    l["a"] = Schedule{2, 1, 0};
    l["c"] = Schedule{2, 1, 0};
    const std::vector<ImplicitEvent> sent = l.review("a", pass(7));
    CHECK_FALSE(l["b"].has_value());
    CHECK_FALSE(eventOn(sent, l.at("b")).has_value());
    CHECK(l["c"]->reps == Approx(3));
    // Nor is its speed asked for.
    CHECK(l.asked == std::vector<int>{l.at("a"), l.at("c")});
}

TEST_CASE("FIRE.16 W = 0 sends nothing; any W above 0 is applied")
{
    Learner none(pair(0));
    none["a"] = Schedule{2, 1, 0};
    none["b"] = Schedule{2, 1, 0};
    CHECK(none.review("a", pass(7)).empty());
    CHECK(none["b"]->last == 0);

    Learner small(pair(0.05));
    small["a"] = Schedule{2, 1, 0};
    small["b"] = Schedule{2, 1, 0};
    small.review("a", pass(7));
    CHECK(small["b"]->reps == Approx(2.05));
    CHECK(small["b"]->last == 7);
    CHECK(isDue(*small["b"], 7)); // FIRE.28
}

TEST_CASE("FIRE.17 an equivalent topic of another course in the graph receives")
{
    // s from an earlier course, s2 in the current one, joined only by w(s2, s) = 1.
    Learner l({topic("s"), topic("s2", {}, {w("s", 1)})});
    l["s"] = Schedule{2, 1, 0};
    REQUIRE_FALSE(topicDistance(l.graph, l.at("s"), l.at("s2")).has_value());
    l.send("s2", EventSource::Lesson, pass(7));
    CHECK(l["s"]->reps == Approx(3));
}

TEST_CASE("FIRE.18 a receiver with speed below 1 gets no implicit credit")
{
    Learner slow(pair(1));
    slow.speeds["b"] = 0.8;
    slow["a"] = Schedule{2, 1, 0};
    slow["b"] = Schedule{2, 1, 0};
    const std::optional<Schedule> b = slow["b"];
    CHECK(slow.review("a", pass(7)).empty());
    CHECK(same(slow["b"], b));
    CHECK(isDue(*slow["b"], 7));

    Learner exact(pair(1));
    exact.speeds["b"] = 1;
    exact["a"] = Schedule{2, 1, 0};
    exact["b"] = Schedule{2, 1, 0};
    exact.review("a", pass(7));
    CHECK(exact["b"]->reps == Approx(3));
}

TEST_CASE("FIRE.19 a receiver with speed below 1 still gets penalties")
{
    Learner l(pair(1));
    l.speeds["a"] = 0.5;
    l["a"] = Schedule{3, 1, 0};
    l["b"] = Schedule{3, 1, 0};
    l.review("b", fail(14));
    CHECK(l["a"]->reps == Approx(2.5));
}

TEST_CASE("FIRE.20 a blocked receiver does not stop credit beyond it")
{
    Learner l(chain());
    l.speeds["b"] = 0.5;
    l["a"] = Schedule{2, 1, 0};
    l["b"] = Schedule{2, 1, 0};
    l["c"] = Schedule{2, 1, 0};
    const std::optional<Schedule> b = l["b"];
    l.review("a", pass(7));
    CHECK(same(l["b"], b));
    CHECK(l["c"]->reps == Approx(3));
}

TEST_CASE("FIRE.21 raw credit is W times the source's raw credit")
{
    // w(x, a) = 0.4, w(a, b) = 0.4.
    Learner l({topic("b"), topic("a", {w("b", 0.4)}), topic("x", {w("a", 0.4)})});
    for (const char *id : {"a", "b", "x"})
        l[id] = Schedule{2, 1, 0};
    const std::optional<ImplicitEvent> down = eventOn(l.review("a", pass(7, 0.75)), l.at("b"));
    REQUIRE(down.has_value());
    CHECK(down->rawCredit == Approx(0.3));
    const std::vector<ImplicitEvent> up = l.review("a", fail(7, 0.25));
    REQUIRE(up.size() == 1);
    CHECK(up[0].topic == l.at("x"));
    CHECK(up[0].rawCredit == Approx(-0.3));
}

TEST_CASE("FIRE.22 the receiver updates with its own timing and speed")
{
    Learner l(pair(0.5));
    l["a"] = Schedule{9, 1, 6}; // the source's timing plays no part
    l["b"] = Schedule{2, 1, 0};
    l.review("a", pass(3));
    CHECK(currentMemory(Schedule{2, 1, 0}, 3) == Approx(0.743).epsilon(0.001));
    CHECK(earlyDiscount(currentMemory(Schedule{2, 1, 0}, 3)) == Approx(0.514).epsilon(0.001));
    CHECK(l["b"]->reps == Approx(2.257).epsilon(0.001));
    CHECK(l["b"]->last == 3);

    Learner f(pair(0.5));
    f["a"] = Schedule{2, 1, 0};
    f["b"] = Schedule{2, 1, 0};
    f.review("b", fail(21)); // a three intervals late: decay 3
    CHECK(f["a"]->reps == Approx(0.5));
    CHECK(f["a"]->last == 21);

    // Its own speed: a fast receiver gains more.
    Learner fast(pair(0.5));
    fast.speeds["b"] = 2;
    fast["a"] = Schedule{2, 1, 0};
    fast["b"] = Schedule{2, 1, 0};
    fast.review("a", pass(7));
    CHECK(fast["b"]->reps == Approx(3));
}

TEST_CASE("FIRE.23 early implicit credit is discounted")
{
    for (const auto &[day, gain] : {std::pair{3.0, 0.514}, std::pair{7.0, 1.0}}) {
        Learner l(pair(1));
        l["a"] = Schedule{2, 1, 0};
        l["b"] = Schedule{2, 1, 0};
        l.review("a", pass(day));
        CHECK(l["b"]->reps - 2 == Approx(gain).epsilon(0.001));
    }
}

TEST_CASE("FIRE.24 the source first, then its flow; events in the order they occur")
{
    Learner l(pair(1));
    l["a"] = Schedule{2, 1, 0};
    l["b"] = Schedule{2, 1, 0};
    l.review("a", pass(7));
    CHECK(l["a"]->reps == Approx(3));
    CHECK(same(l["b"], Schedule{3, 1, 7}));
    // b's own review starts from the state a's implicit event left.
    l.review("b", pass(14));
    CHECK(l["b"]->reps == Approx(3 + earlyDiscount(currentMemory(Schedule{3, 1, 7}, 14))));
    CHECK(l["b"]->reps != Approx(applyEvent(Schedule{2, 1, 0}, pass(14), 1).reps));
    // Speeds are asked for the source first, then each receiver.
    CHECK(l.asked == std::vector<int>{l.at("a"), l.at("b"), l.at("b")});
}

TEST_CASE("FIRE.25 only credit through W = 1 knocks out a due topic")
{
    Learner full(pair(1));
    full["a"] = Schedule{2, 1, 0};
    full["b"] = Schedule{2, 1, 0};
    const std::vector<ImplicitEvent> sent = full.review("a", pass(7));
    CHECK(sent[0].knockedOut);
    CHECK(full["b"]->reps == Approx(3));
    CHECK(full["b"]->memory == 1);
    CHECK_FALSE(isDue(*full["b"], 7));
    CHECK(dueAt(*full["b"]) == Approx(21));

    Learner part(pair(0.4));
    part["a"] = Schedule{2, 1, 0};
    part["b"] = Schedule{2, 1, 0};
    CHECK_FALSE(part.review("a", pass(7))[0].knockedOut);
    CHECK(part["b"]->reps == Approx(2.4));
    CHECK(part["b"]->memory == Approx(0.5));
    CHECK(isDue(*part["b"], 7));

    // Not yet due: no knock-out, but the coming review moves later.
    Learner early(pair(0.4));
    early["a"] = Schedule{2, 1, 0};
    early["b"] = Schedule{2, 1, 0};
    CHECK_FALSE(early.review("a", pass(3))[0].knockedOut);
    CHECK(early["b"]->memory == Approx(0.949).epsilon(0.001));
    CHECK(early["b"]->reps == Approx(2.206).epsilon(0.001));
    CHECK(dueAt(*early["b"]) == Approx(10.46).epsilon(0.001));
}

TEST_CASE("FIRE.26 a due topic stays due until something clears it")
{
    Learner l({topic("b"), topic("x"), topic("a", {w("b", 0.4)})});
    l["a"] = Schedule{2, 1, 0};
    l["b"] = Schedule{2, 1, 0};
    l["x"] = Schedule{2, 1, 0};
    l.review("x", pass(7));
    l.review("a", pass(8));
    for (const Day t : {8.0, 30.0, 365.0})
        CHECK(isDue(*l["b"], t));
}

TEST_CASE("FIRE.28 partial credit on a due topic caps memory at 0.5")
{
    Learner l(pair(0.5));
    l["a"] = Schedule{2, 1, 0};
    l["b"] = Schedule{2, 1, 0};
    REQUIRE(currentMemory(*l["b"], 14) == Approx(0.25));
    l.review("a", pass(14));
    CHECK(same(l["b"], Schedule{2.5, 0.5, 14}));
    CHECK(isDue(*l["b"], 14));
    l.review("a", pass(14)); // several partial credits never add up to a knock-out
    CHECK(l["b"]->reps == Approx(3));
    CHECK(isDue(*l["b"], 14));

    Learner full(pair(1));
    full["a"] = Schedule{2, 1, 0};
    full["b"] = Schedule{2, 1, 0};
    full.review("a", pass(14));
    CHECK(full["b"]->memory == 1);
    CHECK_FALSE(isDue(*full["b"], 14));

    // Penalties are not capped.
    Learner pen(pair(0.5));
    pen["a"] = Schedule{3, 1, 0};
    pen["b"] = Schedule{3, 1, 0};
    pen.review("b", fail(14));
    CHECK(pen["a"]->memory == 0);
    CHECK(pen["a"]->reps == Approx(2.5));
}

TEST_CASE("REP.5 FIRE.14 an event other than a lesson needs a schedule on its topic")
{
    Learner l(pair(1));
    CHECK_THROWS_AS(l.review("a", pass(7)), std::invalid_argument);
}
