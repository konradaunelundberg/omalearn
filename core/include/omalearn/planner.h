// Task selection: which lessons and reviews to offer next, so that the learner keeps
// advancing while what they know is kept alive with as little explicit review as
// possible. Specification: docs/models/selection.md.
#pragma once

#include "omalearn/credit.h"
#include "omalearn/learner.h"
#include "omalearn/memory.h"

#include <functional>

namespace omalearn {

struct PlannerParams
{
    /** A topic is due for review when its retrievability has fallen to this. */
    double target = 0.9;
    /** How many tasks to offer. */
    int menuSize = 4;
    /**
     * What learning one new topic is worth, in units of "one due review cleared",
     * before the adjustments below.
     */
    double lessonValue = 1.5;
    /** Multiplies the value of a topic that is not core. */
    double supplementalFactor = 0.5;
    /** How strongly lessons at the lowest open level are preferred, per level above it. */
    double evenness = 0.3;
    /** After this many reviews in a row, the first task offered is a lesson if one is ready. */
    int reviewsPerLesson = 3;
    /** A failed lesson is not offered again until this many other tasks are done ... */
    int retryAfterTasks = 2;
    /** ... and this many days have passed. */
    double retryAfterDays = 0.02;
    /** Weight of the penalty for a new topic that is similar to one learned recently. */
    double interference = 1;
    /** How similar two unrelated topics of the same module count as (authored pairs count 1). */
    double siblingSimilarity = 0.3;
    /** The interference penalty fades with this time constant, in days. */
    double interferenceDays = 2;
    /** Extra value of a review that a stuck lesson or a re-test is waiting for. */
    double remedialValue = 3;
    /**
     * A re-test (FollowUp) waits until this many other tasks are done, or `retestAfterDays`
     * has passed, so that it is a retrieval from memory rather than an echo of the feedback
     * just shown. Relearning to criterion with retrievals spaced within and across
     * sessions is what makes relearning last (Rawson & Dunlosky 2011, successive
     * relearning). With nothing else to do, a waiting re-test is offered at once.
     */
    int retestAfterTasks = 2;
    double retestAfterDays = 1.0 / 24;
    /**
     * A lesson is ready only while every prerequisite's retrievability is at least this.
     * Below it the prerequisite is reviewed first: new material built on half-forgotten
     * steps overloads working memory (Sweller's cognitive load). 0.8 is twice the
     * forgetting allowed at the review target, where review debt reaches its cap, so such a
     * prerequisite always has a review on offer and the learner is never left without work.
     */
    double retained = 0.8;
    /**
     * Reviews picked for the menu are folded into one mixed review of up to this many
     * topics, its questions shuffled across them. Interleaving topics in practice improves
     * delayed tests because each question first asks which method applies (Rohrer &
     * Taylor 2007; meta-analysis: Brunmair & Richter 2019). Two to four keeps it one sitting.
     */
    int mixedReviewMax = 4;
    /** How much a task loses for sharing a module with one already on the menu. */
    double diversity = 0.3;
    /**
     * A review is only offered once it would clear at least this much debt, its own and
     * implicit together. (A topic 71% of the way to due owes 0.5.)
     */
    double minReviewValue = 0.5;
    /** A quiz is offered after this many minutes of benchmark work. Infinity: no quizzes. */
    double quizEvery = 150;
    /** Past this many times `quizEvery`, the quiz is the only thing offered. */
    double quizOverdue = 1.5;
    /** No quiz until at least this many of the course's topics are learned. */
    int quizMinTopics = 10;
    int quizQuestions = 10;
    /**
     * Random spread of when each review falls due, as a fraction of the interval (0.2:
     * plus or minus 20%). Deterministic given the learner's seed, topic and last review.
     * It makes retrievability at review time vary, so forgetting curves can be fitted.
     */
    double jitter = 0.2;
    /**
     * Interleaving of confusable pairs: the share of reviews, and of quiz slots, on a topic
     * with a learned `interferesWith` partner that mix in the partner's questions.
     */
    double contrastShare = 0.5;
};

inline constexpr PlannerParams PLANNER_DEFAULTS{};

/** Whether a re-test is ready to be offered: enough other work has come between. */
bool followUpReady(const PlannerParams &params, const FollowUp &followUp, const LearnerState &state, Day now);

/** A task on the menu, with what made it worth offering. */
struct RankedTask : Task
{
    /** Value per expected minute, after the menu's diversity adjustment. Infinite for a quiz. */
    double score = 0;
    double minutes = 0;
    /** Review debt it clears: on its own topic and, implicitly, on those it encompasses. */
    double cleared = 0;
    /** Value of the new material (lessons only), after the interference penalty. */
    double progress = 0;
    /** Value for unblocking a stuck lesson (reviews only). */
    double remedial = 0;
};

/**
 * How much review a topic is owed: 0 just after a review, 1 exactly when due, rising
 * to 4 when badly overdue. One continuous number, so "due now" and "due soon" need no
 * separate handling.
 */
double reviewDebt(double retrievability, double target);

/**
 * The retrievability a learned topic is reviewed at: `target`, spread by `jitter` with a
 * draw from the learner's seed, the topic and its memory. A topic is due once below it.
 */
double reviewTarget(const PlannerParams &params, const Ladder &memory, const MemoryState &state, double seed, int topic);

/** The tasks to offer a learner now, best first. */
using RankingPlanner = std::function<std::vector<RankedTask>(const LearnerState &state, Day now)>;

RankingPlanner createPlanner(const CreditContext &ctx, const Course &course,
                             const PlannerParams &params = PLANNER_DEFAULTS);

} // namespace omalearn
