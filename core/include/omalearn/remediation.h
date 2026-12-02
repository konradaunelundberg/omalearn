// Remediation: what follows a finished, failed task. Waiting lessons and their return, plateaus
// and the remedial reviews they bring on key prerequisites, remedial lessons, and the credit a
// failed remedial review takes back. Specification: spec/method/remediation.md (REM.4-23).
//
// Pure state and transitions on values. Topics are indices into `Graph::topics`; times are days.
// Remediation decides only from finished tasks, their reach and time, the key prerequisites and
// which topics are learned (REM.2). It never touches a task's run or its questions (REM.1, REM.8):
// a re-attempt is a new attempt by the lesson rules (`taskrun`).
#pragma once

#include "omalearn/flow.h"
#include "omalearn/graph.h"
#include "omalearn/schedule.h"
#include "omalearn/taskrun.h"

#include <vector>

namespace omalearn {

/** How long a failed lesson is paused, from the last answer of the failed attempt (REM.5). */
inline constexpr Day LESSON_PAUSE_DAYS = 1;

/** A lesson whose latest finished attempt failed (REM.4-7). */
struct WaitingLesson
{
    int topic = 0;
    /** The last answer of the latest failed attempt (REM.5). */
    Day failedAt = 0;
    /** Index (from 0) of the KP the latest attempt failed at; its reach is `kp + 1` (LES.19). */
    int kp = 0;
    /** The remedial reviews created for its latest plateau and not yet finished (REM.15), in topic order. */
    std::vector<int> pendingReviews;
};

/** A remedial review on the menu, not yet finished (REM.13). */
struct RemedialReview
{
    int topic = 0;
    /** Created or taken over by a plateau (REM.11); only then does failing it take credit (REM.16, REM.23). */
    bool fromPlateau = false;
};

/** The learner's remediation state. Both lists are in topic order, one entry per topic. */
struct Remediation
{
    std::vector<WaitingLesson> waiting;
    std::vector<RemedialReview> reviews;
};

/**
 * Whether a finished, failed `attempt` at `topic`'s lesson is a plateau (REM.9): the finished
 * attempt just before it also failed and the new reach is not higher. Call it before
 * `finishLesson` records the attempt.
 */
bool isPlateau(const Remediation &state, int topic, const LessonAttempt &attempt);

/**
 * Records a finished lesson attempt at `topic` whose last answer was at `end`. A pass ends the
 * wait (REM.7, REM.19). A failure makes the lesson wait (REM.4, REM.5); on a plateau it creates
 * one remedial review on each key prerequisite of the failed KP that has a schedule and is not on
 * the mastery floor, which holds `masteryFloor` and every ancestor of it (REM.11, REM.12, REM.18,
 * REM.20). An unfinished attempt changes nothing (LES.22). Returns the topics given a remedial
 * review, in topic order.
 */
std::vector<int> finishLesson(const Graph &graph, Remediation &state, int topic, const LessonAttempt &attempt, Day end,
                              const Schedules &schedules, const std::vector<int> &masteryFloor);

/**
 * Puts a remedial review on `topic` on the menu at once (REM.13): from a plateau, or from a quiz
 * or other assessment (REV.27, REM.23), whose caller checks the topic has a schedule. A topic that
 * already has one keeps it, now from a plateau if either is.
 */
void addRemedialReview(Remediation &state, int topic, bool fromPlateau);

/**
 * Records a finished review on `topic`, of any kind: it ends the topic's remedial review, if one
 * is open, and clears it from every waiting lesson's pending reviews (REM.13, REM.15). Returns
 * whether the topic now loses its credit: a failed remedial review from a plateau (REM.16). A
 * failed scheduled or early review, or a failed remedial review from a quiz, brings nothing
 * (REM.22, REM.23).
 */
bool finishReview(Remediation &state, int topic, bool passed);

/**
 * Drops the open remedial review on `topic`, unrun, because the topic lost its schedule (REM.31):
 * it leaves the menu and no waiting lesson waits for it any more (REM.15). Nothing else changes.
 */
void dropRemedialReview(Remediation &state, int topic);

/**
 * Takes `topic`'s credit (REM.16): its schedule is deleted and it is no longer credited. Only that
 * topic; topics built on it keep theirs. Call it after the failed event has been applied.
 */
void removeCredit(Schedules &schedules, std::vector<bool> &credited, int topic);

/** Whether `topic`'s lesson is waiting, paused or returned, and so no ordinary lesson candidate (REM.4, SEL.5). */
bool isWaiting(const Remediation &state, int topic);

/**
 * The waiting lessons that return at `now` (REM.7, REM.15): the pause is over, every pending
 * remedial review is finished, every key prerequisite of the failed KP is learned and the topic is
 * ready. `learned` is the learned set (GRAPH.12). In topic order.
 */
std::vector<int> returnedLessons(const Graph &graph, const Remediation &state, const std::vector<bool> &learned, Day now);

/**
 * The remedial lessons (REM.17): each key prerequisite of a waiting lesson's failed KP that is
 * not learned, is ready and is not itself waiting. In topic order, once each.
 */
std::vector<int> remedialLessons(const Graph &graph, const Remediation &state, const std::vector<bool> &learned);

/**
 * The topics with a remedial review on the menu (REM.13). No wait holds them back: the 24 hours
 * after a topic's own failed review (REV.23) hold only scheduled and early reviews.
 */
std::vector<int> remedialReviews(const Remediation &state);

} // namespace omalearn
