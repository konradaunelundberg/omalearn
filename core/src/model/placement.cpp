#include "omalearn/placement.h"

#include <algorithm>
#include <cmath>
#include <set>

namespace omalearn {
namespace {

/** The candidates in `candidates` that are ancestors (`up`) or descendants of `topic` within 3 links (PLACE.7). */
std::vector<int> nearCandidates(const Graph &graph, const std::vector<bool> &candidates, int topic, bool up)
{
    const std::vector<int> distance = linkDistances(graph, topic, up);
    std::vector<int> out;
    for (int i = 0; i < graph.size(); i++)
        if (distance[std::size_t(i)] >= 1 && distance[std::size_t(i)] <= POOL_COVER_LINKS && candidates[std::size_t(i)])
            out.push_back(i);
    return out;
}

bool anyIn(const std::vector<int> &topics, const std::vector<bool> &set)
{
    return std::any_of(topics.begin(), topics.end(), [&](int t) { return set[std::size_t(t)]; });
}

/** PLACE.7 on lists already worked out by `nearCandidates`. */
bool covered(const std::vector<bool> &set, int topic, const std::vector<int> &up, const std::vector<int> &down)
{
    return set[std::size_t(topic)] || (anyIn(up, set) && anyIn(down, set));
}

bool answered(const std::vector<DiagnosticAnswer> &answers, int topic)
{
    return std::any_of(answers.begin(), answers.end(), [&](const DiagnosticAnswer &a) { return a.topic == topic; });
}

/** The topics at balance exactly 0 that an answer's changes move (PLACE.10, PLACE.11). */
int movedAtZero(const std::vector<double> &changes, const std::vector<double> &balances)
{
    int count = 0;
    for (std::size_t i = 0; i < changes.size(); i++)
        if (changes[i] != 0 && balances[i] == 0)
            count++;
    return count;
}

DiagnosticAnswer hypothetical(int topic, bool right) { return {topic, right, 0, false}; }

/** PLACE.10 with the balances already worked out. */
bool mayAskAt(const Graph &graph, const LinkRows &weights, const std::vector<bool> &scope,
              const std::vector<DiagnosticAnswer> &answers, const std::vector<double> &balances, int topic)
{
    if (!scope[std::size_t(topic)] || answered(answers, topic)) // PLACE.10, PLACE.34: each topic once
        return false;
    const std::vector<bool> span = answerSpan(graph, weights, scope, topic);
    for (std::size_t i = 0; i < span.size(); i++)
        if (span[i] && balances[i] == 0)
            return true;
    return false;
}

} // namespace

std::vector<bool> diagnosticCandidates(const Graph &graph, const std::vector<int> &course, const std::vector<int> &masteryFloor,
                                       const std::vector<bool> &holistic)
{
    // PLACE.6: the course and its foundations (GRAPH.34; widened by holistic mode, GRAPH.40),
    // minus the floor (GRAPH.33).
    std::vector<bool> out = widenedFoundations(graph, course, masteryFloor, holistic);
    const std::vector<bool> floor = withFoundations(graph, masteryFloor);
    for (const int t : course)
        out[std::size_t(t)] = !floor[std::size_t(t)];
    return out;
}

std::vector<bool> diagnosticScope(const Graph &graph, const std::vector<int> &course, const std::vector<int> &masteryFloor,
                                  const std::vector<bool> &credited, const std::vector<bool> &holistic)
{
    // PLACE.4: the candidates not yet learned (GRAPH.12); the floor is never a candidate.
    std::vector<bool> scope = diagnosticCandidates(graph, course, masteryFloor, holistic);
    for (std::size_t i = 0; i < scope.size() && i < credited.size(); i++)
        scope[i] = scope[i] && !credited[i];
    return scope;
}

bool isCovered(const Graph &graph, const std::vector<bool> &candidates, const std::vector<bool> &set, int topic)
{
    return covered(set, topic, nearCandidates(graph, candidates, topic, true), nearCandidates(graph, candidates, topic, false));
}

std::vector<int> diagnosticPool(const Graph &graph, const std::vector<int> &candidates)
{
    std::vector<bool> isCandidate(graph.topics.size(), false);
    for (const int t : candidates)
        isCandidate[std::size_t(t)] = true;
    std::vector<std::vector<int>> up(graph.topics.size()), down(graph.topics.size());
    for (const int t : candidates) {
        up[std::size_t(t)] = nearCandidates(graph, isCandidate, t, true);
        down[std::size_t(t)] = nearCandidates(graph, isCandidate, t, false);
    }

    // PLACE.8: one pass in course order from every candidate. Dropping x can only uncover x and
    // the candidates it is a near ancestor or descendant of, which are x's own near lists.
    std::vector<bool> set = isCandidate;
    for (const int x : candidates) {
        set[std::size_t(x)] = false;
        std::vector<int> affected{x};
        affected.insert(affected.end(), up[std::size_t(x)].begin(), up[std::size_t(x)].end());
        affected.insert(affected.end(), down[std::size_t(x)].begin(), down[std::size_t(x)].end());
        const bool stillCovered = std::all_of(affected.begin(), affected.end(), [&](int t) {
            return covered(set, t, up[std::size_t(t)], down[std::size_t(t)]);
        });
        if (!stillCovered)
            set[std::size_t(x)] = true;
    }
    std::vector<int> pool;
    for (const int t : candidates)
        if (set[std::size_t(t)])
            pool.push_back(t);
    return pool;
}

double answerWeight(const DiagnosticAnswer &answer)
{
    // PLACE.14, PLACE.16: wrong answers and "I don't know" weigh 1 whatever their time.
    if (!answer.right || answer.dontKnow || answer.seconds <= DIAGNOSTIC_FULL_WEIGHT_SECONDS)
        return 1;
    return DIAGNOSTIC_FULL_WEIGHT_SECONDS / answer.seconds;
}

std::vector<double> balanceChanges(const Graph &graph, const LinkRows &weights, const std::vector<bool> &scope,
                                   const DiagnosticAnswer &answer)
{
    const int p = answer.topic;
    const double w = answerWeight(answer);
    std::vector<double> out(graph.topics.size(), 0);

    if (answer.right && !answer.dontKnow) {
        // PLACE.17: P and every ancestor, at full size however far back.
        const std::vector<bool> ancestors = withFoundations(graph, {p});
        std::vector<double> other(graph.topics.size(), 0);
        // PLACE.18: half to the module's other leaf topics, when P is a leaf of a real module.
        if (isLeaf(graph, p))
            for (const int leaf : moduleOf(graph, p))
                if (leaf != p && isLeaf(graph, leaf))
                    other[std::size_t(leaf)] = w / 2;
        // PLACE.19, PLACE.20: w · W(P, B) to non-ancestors, the larger of this and the spread.
        for (const Link &link : reachedTopics(weights, p, true))
            other[std::size_t(link.topic)] = std::max(other[std::size_t(link.topic)], w * link.weight);
        for (std::size_t i = 0; i < out.size(); i++)
            if (scope[i]) // PLACE.24: nothing outside scope
                out[i] = ancestors[i] ? w : other[i];
        return out;
    }

    // PLACE.17: P and every descendant, at full size however far ahead.
    const std::vector<int> below = linkDistances(graph, p, false);
    for (std::size_t i = 0; i < out.size(); i++)
        if (scope[i] && below[i] >= 0)
            out[i] = -w;
    // PLACE.19: w · W(A, P) from non-descendants; wrong answers spread nothing through modules.
    for (const Link &link : reachedTopics(weights, p, false))
        if (scope[std::size_t(link.topic)] && below[std::size_t(link.topic)] < 0)
            out[std::size_t(link.topic)] = -w * link.weight;
    return out;
}

std::vector<DiagnosticAnswer> standingAnswers(const std::vector<DiagnosticAnswer> &answers)
{
    // PLACE.35: a re-assessment's answer replaces the earlier answer on its topic.
    std::vector<DiagnosticAnswer> out;
    for (std::size_t i = 0; i < answers.size(); i++) {
        const auto replacing = [&](const DiagnosticAnswer &later) { return later.replaces && later.topic == answers[i].topic; };
        if (std::none_of(answers.begin() + std::ptrdiff_t(i) + 1, answers.end(), replacing))
            out.push_back(answers[i]);
    }
    return out;
}

std::optional<int> suspectTopic(const Graph &graph, const std::vector<DiagnosticAnswer> &answers)
{
    const std::vector<DiagnosticAnswer> standing = standingAnswers(answers);
    for (const DiagnosticAnswer &a : standing) {
        // PLACE.35: only a wrong answer; "I don't know" is never suspect, nor is a re-assessment.
        if (a.right || a.dontKnow || a.replaces)
            continue;
        const std::vector<int> below = linkDistances(graph, a.topic, false);
        const auto conflicts = [&](const DiagnosticAnswer &d) {
            return d.right && !d.dontKnow && below[std::size_t(d.topic)] > 0;
        };
        if (std::any_of(standing.begin(), standing.end(), conflicts))
            return a.topic; // standing answers keep answer order: the first answered goes first
    }
    return std::nullopt;
}

std::vector<double> diagnosticBalances(const Graph &graph, const LinkRows &weights, const std::vector<bool> &scope,
                                       const std::vector<DiagnosticAnswer> &answers)
{
    // PLACE.15: from 0, every standing answer's changes added (PLACE.35); no other combination.
    std::vector<double> balances(graph.topics.size(), 0);
    for (const DiagnosticAnswer &answer : standingAnswers(answers)) {
        const std::vector<double> changes = balanceChanges(graph, weights, scope, answer);
        for (std::size_t i = 0; i < balances.size(); i++)
            balances[i] += changes[i];
    }
    return balances;
}

std::vector<bool> answerSpan(const Graph &graph, const LinkRows &weights, const std::vector<bool> &scope, int topic)
{
    // PLACE.9: what a right or a wrong answer would move, by PLACE.15-20 themselves.
    const std::vector<double> right = balanceChanges(graph, weights, scope, hypothetical(topic, true));
    const std::vector<double> wrong = balanceChanges(graph, weights, scope, hypothetical(topic, false));
    std::vector<bool> span(graph.topics.size(), false);
    for (std::size_t i = 0; i < span.size(); i++)
        span[i] = right[i] != 0 || wrong[i] != 0;
    return span;
}

bool mayAsk(const Graph &graph, const LinkRows &weights, const std::vector<bool> &scope,
            const std::vector<DiagnosticAnswer> &answers, int topic)
{
    return mayAskAt(graph, weights, scope, answers, diagnosticBalances(graph, weights, scope, answers), topic);
}

bool supplementalNeeded(const Graph &graph, const LinkRows &weights, const std::vector<bool> &scope,
                        const std::vector<int> &pool, const std::vector<DiagnosticAnswer> &replayed)
{
    // PLACE.31: the answers replayed from balance 0 over the scope; the targets are the scope
    // topics left at exactly 0 that no answer asked directly.
    const std::vector<double> balances = diagnosticBalances(graph, weights, scope, replayed);
    std::vector<bool> target(graph.topics.size(), false);
    for (std::size_t i = 0; i < target.size(); i++)
        target[i] = scope[i] && balances[i] == 0 && !answered(replayed, int(i));
    // PLACE.10 with targets in place of topics at 0: a pool topic in scope, not asked, whose span holds one.
    for (const int p : pool) {
        if (!scope[std::size_t(p)] || answered(replayed, p))
            continue;
        const std::vector<bool> span = answerSpan(graph, weights, scope, p);
        for (std::size_t i = 0; i < span.size(); i++)
            if (span[i] && target[i])
                return true;
    }
    return false;
}

std::optional<int> nextDiagnosticTopic(const Graph &graph, const LinkRows &weights, const std::vector<bool> &scope,
                                       const std::vector<int> &pool, const std::vector<DiagnosticAnswer> &answers,
                                       bool reassess)
{
    // PLACE.11, PLACE.35: a pending re-assessment is asked before anything else, and the
    // diagnostic does not end while one is pending (PLACE.12).
    if (reassess)
        if (const std::optional<int> suspect = suspectTopic(graph, answers))
            return suspect;
    const std::vector<double> balances = diagnosticBalances(graph, weights, scope, answers);
    std::optional<int> best;
    double bestDoubt = 0;
    int bestWorstCase = 0;
    for (const int p : pool) {
        if (!mayAskAt(graph, weights, scope, answers, balances, p))
            continue;
        // PLACE.11: the smallest absolute balance; then the largest smaller count of topics at 0
        // moved by a right or a wrong answer; then the first in course order (the pool's order).
        const double doubt = std::abs(balances[std::size_t(p)]);
        const int worstCase =
            std::min(movedAtZero(balanceChanges(graph, weights, scope, hypothetical(p, true)), balances),
                     movedAtZero(balanceChanges(graph, weights, scope, hypothetical(p, false)), balances));
        if (!best || doubt < bestDoubt || (doubt == bestDoubt && worstCase > bestWorstCase)) {
            best = p;
            bestDoubt = doubt;
            bestWorstCase = worstCase;
        }
    }
    return best; // PLACE.12: nothing may be asked, so the diagnostic ends
}

std::vector<PlacementCredit> diagnosticCredits(const std::vector<bool> &scope, const std::vector<double> &balances, Day end)
{
    std::vector<PlacementCredit> credits;
    for (std::size_t i = 0; i < scope.size() && i < balances.size(); i++) {
        const double b = balances[i];
        if (!scope[i] || !(b > 0))
            continue; // PLACE.21, PLACE.24: nothing for 0 or below, nothing outside scope
        // PLACE.21: placed at 1 or more, conditionally placed below; PLACE.22: reps = b exactly.
        credits.push_back({int(i), b, b < 1, placedSchedule(b, end)});
    }
    return credits;
}

std::vector<RefresherResult> refresherResults(const std::vector<bool> &scope, const std::vector<double> &balances,
                                              const Schedules &before, Day end)
{
    std::vector<RefresherResult> results;
    for (std::size_t i = 0; i < scope.size() && i < balances.size(); i++) {
        if (!scope[i])
            continue; // PLACE.24: nothing outside the scope
        // PLACE.37, G-PLACE.19: the mean of the reps before (0 when unlearned) and the balance.
        const double r = i < before.size() && before[i] ? before[i]->reps : 0;
        const double v = (r + balances[i]) / 2;
        RefresherResult result{int(i), v, v > 0, v > 0 && v < 1, {}};
        if (result.credited)
            result.schedule = placedSchedule(v, end); // as PLACE.21, PLACE.22 with v for b
        results.push_back(result);
    }
    return results;
}

std::vector<int> lessonFailureTopics(const Graph &graph, int topic, int kp)
{
    // PLACE.28: a failure on each key prerequisite (GRAPH.15) of the failed knowledge point.
    std::set<int> keys;
    for (const TopicId &id : graph.topics[std::size_t(topic)].knowledgePoints.at(std::size_t(kp)).keyPrerequisites)
        keys.insert(graph.indexOf.at(id));
    return {keys.begin(), keys.end()};
}

std::vector<int> conditionalOutcome(const Graph &graph, Schedules &schedules, std::vector<bool> &conditional, int topic,
                                    bool passed)
{
    if (passed) {
        conditional[std::size_t(topic)] = false; // PLACE.30: its own explicit pass makes it firm
        return {};
    }
    // PLACE.28, PLACE.29: every conditionally placed topic that is the failed one or a descendant
    // loses schedule and mark; topics without the mark are never removed this way.
    const std::vector<int> below = linkDistances(graph, topic, false);
    std::vector<int> lost;
    for (std::size_t i = 0; i < conditional.size(); i++)
        if (below[i] >= 0 && conditional[i]) {
            schedules[i].reset();
            conditional[i] = false;
            lost.push_back(int(i));
        }
    return lost;
}

} // namespace omalearn
