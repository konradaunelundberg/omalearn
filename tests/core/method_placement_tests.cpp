// Conformance tests for the first diagnostic, spec/method/placement.md (PLACE.4, PLACE.6-12,
// PLACE.14-25, PLACE.28-30, PLACE.33-34): scope, pool, span, next question, stopping,
// balances, credit, and conditional credit taken back or made firm. Topics are single letters
// joined by prerequisites without weights unless a test sets W; times are in seconds for answers
// and days for schedules. Each case names the statement it checks.
#include "doctest.h"
#include "method_support.h"

#include <omalearn/flow.h>
#include <omalearn/graph.h>
#include <omalearn/placement.h>
#include <omalearn/schedule.h>

#include <optional>
#include <string>
#include <vector>

using namespace omalearn;
using namespace method;
using doctest::Approx;

namespace {

/** Topics `ids[0]` → `ids[1]` → …, each the bare prerequisite of the next. */
std::vector<TopicDef> chain(const std::vector<const char *> &ids)
{
    std::vector<TopicDef> defs;
    for (std::size_t i = 0; i < ids.size(); i++)
        defs.push_back(i == 0 ? topic(ids[i]) : topic(ids[i], {bare(ids[i - 1])}));
    return defs;
}

/** A diagnostic on a graph: its scope (every topic unless set) and the answers given so far. */
struct Diagnostic : Weighted
{
    std::vector<bool> scope;
    std::vector<DiagnosticAnswer> answers;

    explicit Diagnostic(const std::vector<TopicDef> &defs) : Weighted(defs), scope(std::size_t(graph.size()), true) {}

    void answer(const char *id, bool right, double seconds = 60, bool dontKnow = false)
    {
        answers.push_back({at(id), right, seconds, dontKnow});
    }
    /** The re-assessment's answer on `id`, replacing the earlier one (PLACE.35). */
    void reassessed(const char *id, bool right, bool dontKnow = false)
    {
        answers.push_back({at(id), right, 60, dontKnow, true});
    }
    void right(const char *id, double seconds = 60) { answer(id, true, seconds); }
    void wrong(const char *id, double seconds = 60) { answer(id, false, seconds); }

    std::vector<double> balances() const { return diagnosticBalances(graph, weights, scope, answers); }
    double balance(const char *id) const { return balances()[std::size_t(at(id))]; }
    std::vector<double> changes(const DiagnosticAnswer &a) const { return balanceChanges(graph, weights, scope, a); }

    std::vector<int> ids(const std::vector<const char *> &names) const
    {
        std::vector<int> out;
        for (const char *n : names)
            out.push_back(at(n));
        return out;
    }
    std::vector<bool> flags(const std::vector<const char *> &names) const
    {
        std::vector<bool> out(std::size_t(graph.size()), false);
        for (const char *n : names)
            out[std::size_t(at(n))] = true;
        return out;
    }
    std::optional<int> next(const std::vector<const char *> &pool, bool reassess = true) const
    {
        return nextDiagnosticTopic(graph, weights, scope, ids(pool), answers, reassess);
    }
    bool may(const char *id) const { return mayAsk(graph, weights, scope, answers, at(id)); }
};

} // namespace

TEST_CASE("PLACE.4: the floor and learned topics are outside a first diagnostic's scope")
{
    // E is the floor, F a foundation of the course {C}.
    Diagnostic d(chain({"e", "f", "c"}));
    const std::vector<int> course{d.at("c")}, floor{d.at("e")};
    const std::vector<bool> none(std::size_t(d.graph.size()), false);

    d.scope = diagnosticScope(d.graph, course, floor, none);
    CHECK(d.scope == d.flags({"f", "c"}));
    d.right("c");
    CHECK(d.balance("e") == 0);
    CHECK(!d.may("e"));
    for (const PlacementCredit &c : diagnosticCredits(d.scope, d.balances(), 0))
        CHECK(c.topic != d.at("e"));

    // F already learned: not in scope, never asked.
    d.answers.clear();
    d.scope = diagnosticScope(d.graph, course, floor, d.flags({"f"}));
    CHECK(d.scope == d.flags({"c"}));
    CHECK(!d.may("f"));
}

TEST_CASE("PLACE.6: the candidates are the course and its foundations, and the pool is the graph's alone")
{
    Diagnostic d(chain({"e", "f", "g", "c"}));
    const std::vector<bool> candidates = diagnosticCandidates(d.graph, {d.at("c")}, {d.at("e")});
    CHECK(candidates == d.flags({"f", "g", "c"}));
    const std::vector<int> order = d.ids({"f", "g", "c"});
    CHECK(diagnosticPool(d.graph, order) == diagnosticPool(d.graph, order));
}

TEST_CASE("PLACE.7: covered by an ancestor and a descendant within 3 links")
{
    Diagnostic d(chain({"a", "b", "c", "d", "e", "f", "g", "h"}));
    const std::vector<bool> all(std::size_t(d.graph.size()), true);
    CHECK(isCovered(d.graph, all, d.flags({"a", "e"}), d.at("c")));
    CHECK(!isCovered(d.graph, all, d.flags({"a", "h"}), d.at("d"))); // h is 4 links away
    CHECK(isCovered(d.graph, all, d.flags({"a", "g"}), d.at("d")));
    // A has no ancestor: covered only by being in the set.
    CHECK(!isCovered(d.graph, all, d.flags({"b", "c", "d"}), d.at("a")));
    CHECK(isCovered(d.graph, all, d.flags({"a"}), d.at("a")));
    // Both ends must be candidates.
    CHECK(!isCovered(d.graph, d.flags({"b", "c", "d", "e"}), d.flags({"a", "e"}), d.at("c")));
}

TEST_CASE("PLACE.8: the pool is a minimal cover found by one pass in course order")
{
    Diagnostic d(chain({"a", "b", "c"}));
    const std::vector<int> candidates = d.ids({"a", "b", "c"});
    CHECK(diagnosticPool(d.graph, candidates) == d.ids({"a", "c"}));
    const std::vector<bool> all(3, true);
    CHECK(!isCovered(d.graph, all, d.flags({"c"}), d.at("a")));
    CHECK(!isCovered(d.graph, all, d.flags({"a"}), d.at("c")));
}

TEST_CASE("PLACE.8: a longer chain's pool covers every candidate and loses that without any member")
{
    Diagnostic d(chain({"a", "b", "c", "d", "e", "f", "g", "h"}));
    const std::vector<int> candidates = d.ids({"a", "b", "c", "d", "e", "f", "g", "h"});
    const std::vector<int> pool = diagnosticPool(d.graph, candidates);
    CHECK(pool == d.ids({"a", "e", "h"}));
    const std::vector<bool> all(std::size_t(d.graph.size()), true);
    std::vector<bool> set(all.size(), false);
    for (int p : pool)
        set[std::size_t(p)] = true;
    for (int t : candidates)
        CHECK(isCovered(d.graph, all, set, t));
    for (int p : pool) {
        std::vector<bool> less = set;
        less[std::size_t(p)] = false;
        bool coversAll = true;
        for (int t : candidates)
            coversAll = coversAll && isCovered(d.graph, all, less, t);
        CHECK(!coversAll);
    }
}

TEST_CASE("PLACE.9: the span is ancestors, descendants, module leaves and W either way")
{
    Diagnostic d({topic("a"), topic("x"), topic("z"), topic("l", {}, "m"),
                  topic("p", {bare("a")}, "m", {w("x", 0.5)}), topic("d", {bare("p")})});
    CHECK(answerSpan(d.graph, d.weights, d.scope, d.at("p")) == d.flags({"a", "p", "d", "l", "x"}));
    // Only scope topics are in a span.
    d.scope = d.flags({"p", "d"});
    CHECK(answerSpan(d.graph, d.weights, d.scope, d.at("p")) == d.flags({"p", "d"}));
}

TEST_CASE("PLACE.10: a topic is asked once, and only while its span holds a topic at 0")
{
    Diagnostic d(chain({"a", "b", "c"}));
    CHECK(d.may("b"));
    d.right("b");
    CHECK(!d.may("b"));
    CHECK(d.next({"a", "b", "c"}) != d.at("b"));

    Diagnostic e(chain({"a", "b", "c"}));
    e.wrong("a"); // a, b and c at -1: c's span is all nonzero
    CHECK(!e.may("c"));
    e.scope = e.flags({"a", "b"}); // out of scope: never asked
    CHECK(!e.may("c"));
}

TEST_CASE("PLACE.11: the first question on a chain of 7 is the middle one")
{
    Diagnostic d(chain({"t1", "t2", "t3", "t4", "t5", "t6", "t7"}));
    CHECK(d.next({"t1", "t2", "t3", "t4", "t5", "t6", "t7"}) == d.at("t4"));
}

TEST_CASE("PLACE.11: the smallest absolute balance is asked first")
{
    // L at 0.5 through P's module spread, its descendant M still at 0; Q at -2 from two wrong
    // ancestors, its other ancestor G3 still at 0.
    Diagnostic d({topic("p", {}, "m"), topic("l", {}, "m"), topic("mm", {bare("l")}), topic("g1"), topic("g2"),
                  topic("g3"), topic("q", {bare("g1"), bare("g2"), bare("g3")})});
    d.right("p");
    d.wrong("g1");
    d.wrong("g2");
    CHECK(d.balance("l") == Approx(0.5));
    CHECK(d.balance("q") == Approx(-2));
    CHECK(d.next({"q", "l", "p", "g1", "g2"}) == d.at("l"));
}

TEST_CASE("PLACE.11: equal balances and worst cases go to course order")
{
    Diagnostic d({topic("a"), topic("b")});
    CHECK(d.next({"b", "a"}) == d.at("b"));
    CHECK(d.next({"a", "b"}) == d.at("a"));
}

TEST_CASE("PLACE.12: the diagnostic ends when no pool topic may be asked")
{
    Diagnostic d(chain({"a", "b", "c"}));
    CHECK(d.next({"a", "b", "c"}) == d.at("b"));
    d.right("b");
    CHECK(d.next({"a", "b", "c"}).has_value());
    d.wrong("c");
    CHECK(!d.next({"a", "b", "c"}).has_value());
}

TEST_CASE("PLACE.14: I don't know moves balances exactly as a wrong answer")
{
    Diagnostic d(chain({"a", "p", "d"}));
    const DiagnosticAnswer dontKnow{d.at("p"), true, 600, true};
    const DiagnosticAnswer wrong{d.at("p"), false, 30, false};
    CHECK(answerWeight(dontKnow) == 1);
    CHECK(d.changes(dontKnow) == d.changes(wrong));
}

TEST_CASE("PLACE.15: balances start at 0 and only add up")
{
    Diagnostic d(chain({"a", "b"}));
    CHECK(d.balance("a") == 0);
    CHECK(d.balance("b") == 0);
    d.right("b");
    d.wrong("a");
    CHECK(d.balance("a") == 0);
    CHECK(d.balance("b") == 0);
}

TEST_CASE("PLACE.16: answer weights")
{
    CHECK(answerWeight({0, true, 120}) == 1);
    CHECK(answerWeight({0, true, 180}) == 1);
    CHECK(answerWeight({0, true, 360}) == Approx(0.5));
    CHECK(answerWeight({0, false, 600}) == 1);
}

TEST_CASE("PLACE.17: right answers raise ancestors, wrong ones lower descendants, at full size")
{
    Diagnostic d(chain({"a", "b", "c", "d"}));
    d.right("c", 60);
    CHECK(d.balance("a") == 1);
    CHECK(d.balance("b") == 1);
    CHECK(d.balance("c") == 1);
    CHECK(d.balance("d") == 0);
    d.wrong("b");
    CHECK(d.balance("a") == 1);
    CHECK(d.balance("b") == 0);
    CHECK(d.balance("c") == 0);
    CHECK(d.balance("d") == -1);
}

TEST_CASE("PLACE.18: a right answer on a leaf gives half to the module's other leaves only")
{
    Diagnostic d({topic("k"), topic("p", {}, "m"), topic("l1", {bare("k")}, "m"), topic("l2", {}, "m")});
    const std::vector<double> right = d.changes({d.at("p"), true, 60});
    CHECK(right[std::size_t(d.at("l1"))] == Approx(0.5));
    CHECK(right[std::size_t(d.at("l2"))] == Approx(0.5));
    CHECK(right[std::size_t(d.at("k"))] == 0);
    const std::vector<double> wrong = d.changes({d.at("p"), false, 60});
    CHECK(wrong[std::size_t(d.at("l1"))] == 0);
    CHECK(wrong[std::size_t(d.at("l2"))] == 0);
}

TEST_CASE("PLACE.18: foundations spread through their module too; a module of one spreads nothing")
{
    Diagnostic d({topic("f", {}, "fm"), topic("g", {}, "fm"), topic("e"),
                  topic("c", {bare("f"), bare("g"), bare("e")}, "cm")});
    d.scope = diagnosticScope(d.graph, {d.at("c")}, {}, std::vector<bool>(4, false));
    CHECK(d.scope == d.flags({"f", "g", "e", "c"}));
    const std::vector<double> onF = d.changes({d.at("f"), true, 60});
    CHECK(onF[std::size_t(d.at("g"))] == Approx(0.5));
    const std::vector<double> onE = d.changes({d.at("e"), true, 60});
    CHECK(onE[std::size_t(d.at("e"))] == 1);
    for (const char *other : {"f", "g", "c"})
        CHECK(onE[std::size_t(d.at(other))] == 0);
}

TEST_CASE("PLACE.19: encompassing weights carry evidence outside the prerequisite links")
{
    Diagnostic d({topic("b"), topic("p", {}, "", {w("b", 0.4)}), topic("a", {}, "", {w("p", 0.5)})});
    CHECK(d.changes({d.at("p"), true, 60})[std::size_t(d.at("b"))] == Approx(0.4));
    CHECK(d.changes({d.at("p"), false, 60})[std::size_t(d.at("a"))] == Approx(-0.5));
    // Scaled by the answer's weight.
    CHECK(d.changes({d.at("p"), true, 360})[std::size_t(d.at("b"))] == Approx(0.2));
}

TEST_CASE("PLACE.19: ancestors and descendants take the prerequisite amount, not W")
{
    Diagnostic d({topic("a"), topic("p", {w("a", 0.3)}), topic("d", {w("p", 0.6)})});
    CHECK(d.changes({d.at("p"), true, 60})[std::size_t(d.at("a"))] == 1);
    CHECK(d.changes({d.at("p"), false, 60})[std::size_t(d.at("d"))] == -1);
}

TEST_CASE("PLACE.20: a topic reached by the module spread and by W gets the larger amount")
{
    Diagnostic d({topic("b", {}, "m"), topic("p", {}, "m", {w("b", 0.8)})});
    CHECK(d.changes({d.at("p"), true, 60})[std::size_t(d.at("b"))] == Approx(0.8));
}

TEST_CASE("PLACE.21: placed at 1 or more, conditionally placed above 0, nothing at 0 or below")
{
    const std::vector<bool> scope(5, true);
    const std::vector<PlacementCredit> credits = diagnosticCredits(scope, {2, 1, 0.6, 0, -1}, 3);
    REQUIRE(credits.size() == 3);
    CHECK(credits[0].topic == 0);
    CHECK(!credits[0].conditional);
    CHECK(credits[1].topic == 1);
    CHECK(!credits[1].conditional);
    CHECK(credits[2].topic == 2);
    CHECK(credits[2].conditional);
    // Outside scope nothing is credited.
    CHECK(diagnosticCredits({false, true, true, true, true}, {2, 1, 0.6, 0, -1}, 3).size() == 2);
}

TEST_CASE("PLACE.22: a credited topic gets reps = balance, memory 1, last = the end")
{
    const std::vector<PlacementCredit> credits = diagnosticCredits({true}, {2.5}, 0);
    REQUIRE(credits.size() == 1);
    CHECK(credits[0].balance == 2.5);
    CHECK(credits[0].schedule.reps == 2.5);
    CHECK(credits[0].schedule.memory == 1);
    CHECK(credits[0].schedule.last == 0);
    const Schedule later = diagnosticCredits({true}, {0.3}, 12.25)[0].schedule;
    CHECK(later.reps == 0.3);
    CHECK(later.memory == 1);
    CHECK(later.last == 12.25);
}

TEST_CASE("PLACE.23: a conditionally placed topic counts as learned")
{
    Diagnostic d(chain({"a", "b"}));
    std::vector<double> balances(2, 0);
    balances[std::size_t(d.at("a"))] = 0.5;
    std::vector<bool> credited(2, false);
    for (const PlacementCredit &c : diagnosticCredits(d.scope, balances, 0)) {
        CHECK(c.conditional);
        credited[std::size_t(c.topic)] = true;
    }
    const std::vector<bool> frontier = knowledgeFrontier(d.graph, learnedTopics(d.graph, credited, {}));
    CHECK(frontier[std::size_t(d.at("b"))]);
    CHECK(!frontier[std::size_t(d.at("a"))]);
}

TEST_CASE("PLACE.24: a first diagnostic leaves topics learned before it as they were")
{
    Diagnostic d(chain({"t", "u"}));
    d.scope = diagnosticScope(d.graph, {d.at("u")}, {}, d.flags({"t"}));
    d.wrong("u");
    CHECK(d.balance("t") == 0);
    CHECK(diagnosticCredits(d.scope, d.balances(), 1).empty());
    // A right answer on u gives no credit to t either: t keeps its own state.
    d.answers.clear();
    d.right("u");
    const std::vector<PlacementCredit> credits = diagnosticCredits(d.scope, d.balances(), 1);
    REQUIRE(credits.size() == 1);
    CHECK(credits[0].topic == d.at("u"));
}

TEST_CASE("PLACE.25: a wrong answer cancels a right one built on it, so placement errs low")
{
    Diagnostic d(chain({"a", "b"}));
    d.right("b");
    d.wrong("a");
    CHECK(diagnosticCredits(d.scope, d.balances(), 0).empty());
    const std::vector<bool> frontier = knowledgeFrontier(d.graph, learnedTopics(d.graph, {false, false}, {}));
    CHECK(frontier[std::size_t(d.at("a"))]);
}

namespace {

/** A learner after a diagnostic: schedules and conditional marks by topic. */
struct Placed : Weighted
{
    Schedules schedules;
    std::vector<bool> conditional;

    explicit Placed(const std::vector<TopicDef> &defs)
        : Weighted(defs), schedules(std::size_t(graph.size())), conditional(std::size_t(graph.size()), false)
    {
    }
    void place(const char *id, double balance)
    {
        std::vector<bool> scope(std::size_t(graph.size()), false);
        std::vector<double> balances(std::size_t(graph.size()), 0);
        scope[std::size_t(at(id))] = true;
        balances[std::size_t(at(id))] = balance;
        for (const PlacementCredit &c : diagnosticCredits(scope, balances, 0)) {
            schedules[std::size_t(c.topic)] = c.schedule;
            conditional[std::size_t(c.topic)] = c.conditional;
        }
    }
    bool has(const char *id) const { return schedules[std::size_t(at(id))].has_value(); }
    bool mark(const char *id) const { return conditional[std::size_t(at(id))]; }
    std::vector<int> outcome(const char *id, bool passed)
    {
        return conditionalOutcome(graph, schedules, conditional, at(id), passed);
    }
};

std::vector<TopicDef> axy() { return chain({"a", "x", "y"}); }

} // namespace

TEST_CASE("PLACE.28: a failure on a topic or its ancestors takes conditional credit back")
{
    { // a failed review on A, X's ancestor
        Placed p(axy());
        p.place("a", 2);
        p.place("x", 0.5);
        CHECK(p.outcome("a", false) == std::vector<int>{p.at("x")});
        CHECK(!p.has("x"));
        CHECK(!p.mark("x"));
        CHECK(p.has("a"));
    }
    { // a wrong quiz answer on X itself, whatever the quiz's result
        Placed p(axy());
        p.place("a", 2);
        p.place("x", 0.5);
        CHECK(p.outcome("x", false) == std::vector<int>{p.at("x")});
        CHECK(!p.has("x"));
    }
    { // a lesson on Y failing at a knowledge point keyed to X
        Placed p(axy());
        p.place("a", 2);
        p.place("x", 0.5);
        const std::vector<int> failures = lessonFailureTopics(p.graph, p.at("y"), 0);
        CHECK(failures == std::vector<int>{p.at("x")});
        for (int z : failures)
            conditionalOutcome(p.graph, p.schedules, p.conditional, z, false);
        CHECK(!p.has("x"));
    }
    { // a passed review on X removes nothing
        Placed p(axy());
        p.place("a", 2);
        p.place("x", 0.5);
        CHECK(p.outcome("x", true).empty());
        CHECK(p.has("x"));
        CHECK(p.has("a"));
    }
}

TEST_CASE("PLACE.29: the failed event is applied first, then only conditional marks lose credit")
{
    // y encompasses x with W 0.5, so a failure on x sends a penalty to y.
    Placed p({topic("x"), topic("y", {w("x", 0.5)}), topic("z", {bare("y")})});
    p.place("x", 0.5);
    p.place("y", 3);
    p.place("z", 0.5);
    applySourceEvent(p.weights, p.schedules, SourceEvent{p.at("x"), TaskKind::Review, {2, false, 0}},
                     [](int) { return 1.0; });
    CHECK(p.schedules[std::size_t(p.at("y"))]->reps < 3); // the event's flow reached y
    CHECK(p.outcome("x", false) == std::vector<int>{p.at("x"), p.at("z")});
    CHECK(!p.has("x"));
    CHECK(!p.has("z"));
    CHECK(p.has("y"));

    // Learned by lesson, no mark: never removed.
    Placed q(chain({"x", "y"}));
    q.schedules[std::size_t(q.at("x"))] = Schedule{1, 1, 0};
    q.place("y", 0.5);
    CHECK(q.outcome("x", false) == std::vector<int>{q.at("y")});
    CHECK(q.has("x"));
}

TEST_CASE("PLACE.30: a passed explicit event makes conditional credit firm")
{
    Placed p(chain({"x", "y"}));
    p.place("x", 0.5);
    p.place("y", 0.5);
    CHECK(p.outcome("x", true).empty());
    CHECK(!p.mark("x"));
    CHECK(p.mark("y")); // only the topic's own pass confirms it
    CHECK(p.outcome("x", false) == std::vector<int>{p.at("y")});
    CHECK(p.has("x"));
}

TEST_CASE("PLACE.33: a resumed diagnostic picks its next question from the kept answers")
{
    std::vector<TopicDef> defs;
    for (const char *id : {"a", "b", "c", "d", "e", "f", "g", "h"})
        defs.push_back(topic(id));
    Diagnostic d(defs);
    const std::vector<const char *> pool{"a", "b", "c", "d", "e", "f", "g", "h"};
    for (int i = 0; i < 5; i++) {
        const std::optional<int> t = d.next(pool);
        REQUIRE(t.has_value());
        d.answers.push_back({*t, i % 2 == 0, 60});
    }
    const std::optional<int> before = d.next(pool);
    Diagnostic resumed(defs);
    resumed.scope = d.scope;
    resumed.answers = d.answers;
    CHECK(resumed.next(pool) == before);
    CHECK(before == d.at("f"));
}

TEST_CASE("PLACE.34: an answer is final and its topic is never asked again")
{
    Diagnostic d(chain({"a", "b", "c"}));
    d.right("b");
    d.wrong("a"); // b is back at 0, its span still has topics at 0
    CHECK(d.balance("b") == 0);
    CHECK(!d.may("b"));
    // PLACE.35: the one exception, a's wrong answer re-assessed; then a is final too.
    CHECK(d.next({"a", "b", "c"}) == d.at("a"));
    d.reassessed("a", false);
    CHECK(!d.may("a"));
    CHECK(!d.may("b"));
    CHECK(d.next({"a", "b", "c"}) == d.at("c"));
}

TEST_CASE("PLACE.35: a wrong answer under a right descendant is re-asked once, first, and replaced")
{
    // A → D, with a third topic E beside them so the diagnostic has more to ask.
    Diagnostic d({topic("A"), topic("D", {bare("A")}), topic("E")});
    const std::vector<const char *> pool{"A", "D", "E"};
    d.wrong("A");
    CHECK(suspectTopic(d.graph, d.answers) == std::nullopt); // nothing right below A yet
    d.right("D");
    CHECK(suspectTopic(d.graph, d.answers) == d.at("A"));
    CHECK(d.next(pool) == d.at("A")); // before E, which may still be asked
    CHECK(d.may("E"));
    // PLACE.35: the new answer replaces the old; the balances are D right and A right alone.
    d.reassessed("A", true);
    CHECK(standingAnswers(d.answers).size() == 2);
    CHECK(d.balance("A") == Approx(2));
    CHECK(d.balance("D") == Approx(1));
    CHECK(suspectTopic(d.graph, d.answers) == std::nullopt);
    CHECK(d.next(pool) == d.at("E")); // A is never asked a third time
}

TEST_CASE("PLACE.35: a re-assessed wrong answer stays and is never suspect again")
{
    Diagnostic d(chain({"A", "D"}));
    d.wrong("A");
    d.right("D");
    d.reassessed("A", false);
    CHECK(d.balance("A") == Approx(0)); // D right +1, A wrong -1 on A: the old wrong answer is gone
    CHECK(d.balance("D") == Approx(0));
    CHECK(suspectTopic(d.graph, d.answers) == std::nullopt);
    CHECK(d.next({"A", "D"}) == std::nullopt); // PLACE.12: nothing pending and nothing to ask
}

TEST_CASE("PLACE.35: I don't know is never suspect")
{
    Diagnostic d(chain({"A", "D"}));
    d.answer("A", false, 60, true);
    d.right("D");
    CHECK(suspectTopic(d.graph, d.answers) == std::nullopt);
    CHECK(d.next({"A", "D"}) == std::nullopt);
}

TEST_CASE("PLACE.35: of several suspect answers the one answered first goes first; any distance below counts")
{
    // A → B → C and X → Y: C right conflicts with A two links up; Y right with X.
    Diagnostic d({topic("A"), topic("B", {bare("A")}), topic("C", {bare("B")}), topic("X"), topic("Y", {bare("X")})});
    d.wrong("X");
    d.wrong("A");
    d.right("C");
    CHECK(suspectTopic(d.graph, d.answers) == d.at("A")); // X has nothing right below it yet
    d.right("Y");
    CHECK(suspectTopic(d.graph, d.answers) == d.at("X")); // answered before A
    d.reassessed("X", true);
    CHECK(suspectTopic(d.graph, d.answers) == d.at("A"));
}

TEST_CASE("PLACE.12, PLACE.35: the stop rule waits for a pending re-assessment")
{
    // PLACE.12's own example: B right and C wrong end it. With A answered wrong and B right
    // instead, nothing may be asked by PLACE.10, yet A is re-asked first.
    Diagnostic d(chain({"A", "B", "C"}));
    d.right("B");
    d.wrong("C");
    CHECK(d.next({"A", "B", "C"}) == std::nullopt);
    Diagnostic e(chain({"A", "B"}));
    e.wrong("A");
    e.right("B");
    CHECK(!e.may("A"));
    CHECK(!e.may("B"));
    CHECK(e.next({"A", "B"}) == e.at("A"));
    CHECK(e.next({"A", "B"}, false) == std::nullopt); // a diagnostic recorded without re-assessment
}

TEST_CASE("PLACE.37, G-PLACE.19: a refresher's end averages the reps before with the final balance")
{
    // Topics 0-4: reps 3 and balance 1; unlearned and balance 2; reps 1 and balance −1; reps 0.5
    // and balance 1 (conditionally placed before); unlearned and balance −1. Topic 5 is out of scope.
    Schedules before(6);
    before[0] = Schedule{3, 0.4, 1};
    before[2] = Schedule{1, 0.9, 2};
    before[3] = Schedule{0.5, 1, 3};
    before[5] = Schedule{2, 0.5, 4};
    const std::vector<bool> scope{true, true, true, true, true, false};
    const std::vector<RefresherResult> results = refresherResults(scope, {1, 2, -1, 1, -1, 3}, before, 30);
    REQUIRE(results.size() == 5); // one per scope topic, in topic order; nothing outside the scope
    for (int i = 0; i < 5; i++)
        CHECK(results[std::size_t(i)].topic == i);

    CHECK(results[0].value == 2); // (3 + 1) / 2, placed
    CHECK(results[0].credited);
    CHECK_FALSE(results[0].conditional);
    CHECK(results[1].value == 1); // (0 + 2) / 2, placed
    CHECK(results[1].credited);
    CHECK_FALSE(results[1].conditional);
    CHECK(results[2].value == 0); // (1 − 1) / 2: the credit is removed
    CHECK_FALSE(results[2].credited);
    CHECK(results[3].value == 0.75); // (0.5 + 1) / 2, conditionally placed
    CHECK(results[3].credited);
    CHECK(results[3].conditional);
    CHECK(results[4].value == -0.5); // stays unlearned
    CHECK_FALSE(results[4].credited);

    // PLACE.37, PLACE.22: every credited case gets reps = v, memory 1, last = the refresher's end.
    for (const RefresherResult &r : results)
        if (r.credited) {
            CHECK(r.schedule.reps == r.value);
            CHECK(r.schedule.memory == 1);
            CHECK(r.schedule.last == 30);
        }
}
