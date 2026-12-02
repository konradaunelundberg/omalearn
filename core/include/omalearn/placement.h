// Placement: the diagnostic's rules. Which topics it covers (scope) and may ask about (pool),
// which question comes next, which answer is re-assessed and when it stops, how answers become
// balances, what a balance credits, and how conditional credit is later taken back or made firm.
// Specification: spec/method/placement.md (PLACE.4, PLACE.6-12, PLACE.14-25, PLACE.28-30,
// PLACE.33-37) and the check of PLACE.31.
//
// Pure functions on values. A running diagnostic is its scope and its answers, both kept by the
// caller, so pausing and resuming is keeping them (PLACE.33). Sets over the graph are flags by
// topic index; lists of topics are indices. The question within a topic is `diagnosticKp` and
// the shared question picker (`taskrun.h`, PLACE.13). How supplemental diagnostics end (PLACE.32)
// builds on these and is not here yet; a clean slate (PLACE.38) is the reducer's (`profile.h`).
#pragma once

#include "omalearn/flow.h"
#include "omalearn/graph.h"
#include "omalearn/schedule.h"

#include <optional>
#include <vector>

namespace omalearn {

/** A right answer within this many seconds weighs 1 (PLACE.16). */
inline constexpr double DIAGNOSTIC_FULL_WEIGHT_SECONDS = 180;

/** Covering reaches an ancestor and a descendant at most this many links away (PLACE.7). */
inline constexpr int POOL_COVER_LINKS = 3;

/** The three kinds of diagnostic (PLACE.4, PLACE.5, PLACE.31, PLACE.36). */
enum class DiagnosticKind
{
    First,        ///< owed on entering a course with no course topic learned, or after a clean slate
    Refresher,    ///< asked for by the learner; its scope holds the learned topics too
    Supplemental, ///< owed when a new graph version or holistic mode widens the scope
};

/** One diagnostic answer (PLACE.3): its topic, right or wrong, and its time. */
struct DiagnosticAnswer
{
    int topic = 0;
    bool right = false;
    double seconds = 0;
    /** "I don't know" (PLACE.14): scored as a wrong answer, whatever `right` says. */
    bool dontKnow = false;
    /** The re-assessment of PLACE.35: this answer replaces the earlier one on the same topic. */
    bool replaces = false;
};

/**
 * The answers that stand (PLACE.35): every answer in order, less each one that a later
 * re-assessment of its topic replaced.
 */
std::vector<DiagnosticAnswer> standingAnswers(const std::vector<DiagnosticAnswer> &answers);

/**
 * The topic whose answer is to be re-assessed next (PLACE.35), if any: a standing wrong answer
 * (not "I don't know") on a topic not yet re-assessed, while a standing right answer on one of its
 * descendants exists; of several, the one answered first.
 */
std::optional<int> suspectTopic(const Graph &graph, const std::vector<DiagnosticAnswer> &answers);

/**
 * The topics a diagnostic on the course may ever consider (PLACE.6): the course's topics and its
 * foundations (GRAPH.34), never the mastery floor (GRAPH.33). `holistic` flags the holistic
 * topics while holistic mode is on, which count as foundations (GRAPH.40); empty for none.
 */
std::vector<bool> diagnosticCandidates(const Graph &graph, const std::vector<int> &course, const std::vector<int> &masteryFloor,
                                       const std::vector<bool> &holistic = {});

/**
 * The scope of a first diagnostic (PLACE.4): the candidates the learner has not learned.
 * `credited` flags the topics the learner holds credit on (GRAPH.12); `holistic` as for
 * `diagnosticCandidates`.
 */
std::vector<bool> diagnosticScope(const Graph &graph, const std::vector<int> &course, const std::vector<int> &masteryFloor,
                                  const std::vector<bool> &credited, const std::vector<bool> &holistic = {});

/**
 * Whether `set` covers the candidate `topic` (PLACE.7): it is in `set`, or `set` holds a candidate
 * ancestor and a candidate descendant of it, each at most 3 links away.
 */
bool isCovered(const Graph &graph, const std::vector<bool> &candidates, const std::vector<bool> &set, int topic);

/**
 * The course's pool (PLACE.8): starting from every candidate in `candidates`, which lists them in
 * the course's topic order, each one is dropped in that order when every candidate stays covered
 * without it. Returned in that same order. It depends on the graph alone (PLACE.6).
 */
std::vector<int> diagnosticPool(const Graph &graph, const std::vector<int> &candidates);

/** How much one answer moves balances (PLACE.16): 1, or 180 / t for a right answer slower than 180 s. */
double answerWeight(const DiagnosticAnswer &answer);

/**
 * What one answer adds to each topic's balance (PLACE.17-20), indexed like `Graph::topics`; 0
 * outside `scope`. `weights` is `effectiveWeights(graph)`.
 */
std::vector<double> balanceChanges(const Graph &graph, const LinkRows &weights, const std::vector<bool> &scope,
                                   const DiagnosticAnswer &answer);

/**
 * The balances after `answers` (PLACE.15): 0 to start, then every standing answer's changes
 * added (PLACE.35: a replaced answer counts for nothing).
 */
std::vector<double> diagnosticBalances(const Graph &graph, const LinkRows &weights, const std::vector<bool> &scope,
                                       const std::vector<DiagnosticAnswer> &answers);

/** The span of `topic` (PLACE.9): the scope topics a right or a wrong answer on it would move. */
std::vector<bool> answerSpan(const Graph &graph, const LinkRows &weights, const std::vector<bool> &scope, int topic);

/**
 * Whether the pool topic `topic` may be asked next (PLACE.10, PLACE.34): in scope, not yet
 * answered, and with a topic at balance exactly 0 in its span.
 */
bool mayAsk(const Graph &graph, const LinkRows &weights, const std::vector<bool> &scope,
            const std::vector<DiagnosticAnswer> &answers, int topic);

/**
 * The check of PLACE.31 on a widened scope: `replayed` are the assessment answers given on the
 * graph since the first diagnostic on the course, replayed from balance 0 over `scope` (PLACE.4);
 * the targets are the scope topics whose balance is then exactly 0 and that none of them asked
 * directly. True when some topic of `pool` (the new pool) may be asked by PLACE.10 with the
 * targets in place of topics at 0: a supplemental diagnostic is needed.
 */
bool supplementalNeeded(const Graph &graph, const LinkRows &weights, const std::vector<bool> &scope,
                        const std::vector<int> &pool, const std::vector<DiagnosticAnswer> &replayed);

/**
 * The topic of the next question (PLACE.11), or nothing when the diagnostic has ended
 * (PLACE.12). A pending re-assessment comes first and holds the end back (PLACE.35); with
 * `reassess` false there is none, as in diagnostics recorded before it was built. `pool` is the
 * course's pool in course order, which breaks the last ties.
 */
std::optional<int> nextDiagnosticTopic(const Graph &graph, const LinkRows &weights, const std::vector<bool> &scope,
                                       const std::vector<int> &pool, const std::vector<DiagnosticAnswer> &answers,
                                       bool reassess = true);

/** The credit a diagnostic gives one topic (PLACE.21, PLACE.22). */
struct PlacementCredit
{
    int topic = 0;
    double balance = 0;
    /** Conditionally placed: a balance above 0 and below 1. */
    bool conditional = false;
    Schedule schedule;
};

/**
 * The credits of a first diagnostic ending at `end` (PLACE.21, PLACE.22, PLACE.24): one for each
 * scope topic with a balance above 0, in topic order. Nothing else changes: no speed, no flow.
 */
std::vector<PlacementCredit> diagnosticCredits(const std::vector<bool> &scope, const std::vector<double> &balances, Day end);

/** What a refresher's end does to one scope topic (PLACE.37). */
struct RefresherResult
{
    int topic = 0;
    /** v = (reps before, 0 when unlearned, + final balance) / 2. */
    double value = 0;
    /** v above 0: the topic is credited with `schedule`, replacing any earlier one; else it has none. */
    bool credited = false;
    /** Conditionally placed: v above 0 and below 1. */
    bool conditional = false;
    Schedule schedule;
};

/**
 * The end of a refresher at `end` (PLACE.37, G-PLACE.19): one result for each scope topic, in
 * topic order, from its `reps` in `before` and its balance. Nothing outside the scope, no flow.
 */
std::vector<RefresherResult> refresherResults(const std::vector<bool> &scope, const std::vector<double> &balances,
                                              const Schedules &before, Day end);

/**
 * The topics a lesson attempt failing at knowledge point `kp` (index from 0) of `topic` counts
 * a failure on (PLACE.28): that knowledge point's key prerequisites, in topic order.
 */
std::vector<int> lessonFailureTopics(const Graph &graph, int topic, int kp);

/**
 * What one explicit outcome on `topic` does to conditional credit, after the event itself has
 * been applied (PLACE.28-30). `conditional` flags the conditionally placed topics. A pass (a
 * passed review, or a quiz or multistep question answered right) makes the topic's credit firm.
 * A failure (a failed review, a wrong quiz or multistep answer, or a lesson failure on a key
 * prerequisite) takes the schedule and the mark from every conditionally placed topic that is
 * `topic` or a descendant of it. Returns the topics that lost credit, in topic order.
 */
std::vector<int> conditionalOutcome(const Graph &graph, Schedules &schedules, std::vector<bool> &conditional, int topic,
                                    bool passed);

} // namespace omalearn
