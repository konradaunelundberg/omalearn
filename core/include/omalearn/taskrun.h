// Task run rules: how one lesson attempt and one review run from answer to answer, what they hand
// on when they end, and which question a task asks next from the learner's one question history.
// Specification: spec/method/lessons.md (LES.10-19, LES.22-24, LES.26), reviews.md (REV.6-8,
// REV.13-19), quizzes.md (QUIZ.15), placement.md (PLACE.13) and content.md (CONT.12, CONT.25).
//
// Pure functions on values. A run is replayed from its answers, right or wrong, in the order given:
// nothing else about an answer is evidence (LES.7, REV.12), and an unfinished run resumes by
// replaying the answers already given (LES.22, REV.22). Every random draw takes the caller's `Rng`,
// made from the session seed (CONT.12).
#pragma once

#include "omalearn/rng.h"
#include "omalearn/schedule.h"
#include "omalearn/task.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace omalearn {

/** Where a run stands after its answers so far. */
enum class RunVerdict { Continue, Pass, Fail };

// ---------------------------------------------------------------------------------------------
// Lesson attempts (LES.11-19, LES.22-23)

/** One lesson attempt replayed from its answers. */
struct LessonAttempt
{
    RunVerdict verdict = RunVerdict::Continue;
    /**
     * Index (from 0) of the KP being run while the attempt continues, of the KP it failed at, or
     * of the last KP once passed.
     */
    int kp = 0;
    /** Questions answered and answered right in the current KP (LES.12, LES.13). */
    int kpAsked = 0;
    int kpCorrect = 0;
    /** Questions answered and answered right over the whole attempt (REP.12). */
    int asked = 0;
    int correct = 0;
};

/**
 * Replays one attempt at a lesson of `kpCount` KPs from `answers`, starting at the
 * first KP with no answers counted (LES.23). Each KP passes at its 2nd right answer (LES.12) and
 * fails at its 4th wrong one (LES.13), the same for every KP (LES.14); the next KP starts only on a
 * pass (LES.15); the attempt passes with its last KP (LES.16) and fails with any KP (LES.18).
 * Throws std::invalid_argument when `kpCount` < 1 or an answer comes after the attempt ended.
 */
LessonAttempt replayLessonAttempt(int kpCount, const std::vector<TaskAnswer> &answers);

/** The reach of a failed attempt: the position (1, 2, ...) of the KP it failed at (LES.19). */
int attemptReach(const LessonAttempt &attempt);

/**
 * Whether a later finished attempt made further progress than the failed attempt just before it,
 * whose reach was `previousReach` (LES.19): it passed, or failed with a higher reach.
 */
bool madeFurtherProgress(int previousReach, const LessonAttempt &later);

/**
 * The repetition event of a finished attempt at `time` (REP.6, REP.12): a passed attempt gives a
 * pass with `q` = right answers / questions over the attempt; a failed or unfinished one gives
 * none (LES.20, LES.22).
 */
std::optional<RepetitionEvent> lessonEvent(const LessonAttempt &attempt, Day time);

// ---------------------------------------------------------------------------------------------
// Reviews (REV.13-19, REV.22)

/** One review replayed from its answers. */
struct ReviewRun
{
    RunVerdict verdict = RunVerdict::Continue;
    int asked = 0;
    int correct = 0;
};

/**
 * Replays one review from `answers`, in order (REV.15). It passes at once with 3
 * right answers whose two latest are both right (REV.16), and fails at once when no way of
 * answering the questions left, up to the 5th, could still pass (REV.17); so it asks 3 to 5
 * (REV.13), the same for every topic, learner and kind (REV.18). Throws std::invalid_argument when
 * an answer comes after the review ended.
 */
ReviewRun replayReview(const std::vector<TaskAnswer> &answers);

/**
 * The one repetition event of a finished review, at `time`, the time of its last answer (REV.19):
 * passed or failed, `q` = right answers / questions asked. An unfinished review gives none (REV.22).
 */
std::optional<RepetitionEvent> reviewEvent(const ReviewRun &review, Day time);

// ---------------------------------------------------------------------------------------------
// Question picking (LES.10, LES.24, LES.26, REV.6-8, QUIZ.15, PLACE.13, CONT.12, CONT.25)

/** A question's identity, unique across everything the learner can be shown. */
using QuestionId = std::string;

/**
 * Every question shown to the learner in any task, in the order shown, one entry per showing
 * (LES.26). A question shown in the running task is in it too.
 */
using QuestionHistory = std::vector<QuestionId>;

/**
 * The next question from one KP's `bank` under the one shared history: one never shown is drawn
 * with `rng` (CONT.12), uniformly; when the bank has none left, the one whose latest showing is
 * oldest is reused (LES.10, LES.24, REV.6, REV.7). Since the running task's questions are the
 * latest in the history, none repeats within a task while the bank has another.
 * Throws std::invalid_argument on an empty bank.
 */
QuestionId pickQuestion(const std::vector<QuestionId> &bank, const QuestionHistory &history, Rng &rng);

/**
 * The KP (index from 0) of a review's next question (REV.8): one with the fewest questions so far
 * in this review, other than the previous question's KP when another such KP exists, ties drawn
 * with `rng`. `kpsSoFar` lists the KP of each question asked so far in the review, in order.
 * Throws std::invalid_argument when `kpCount` < 1.
 */
int pickReviewKp(int kpCount, const std::vector<int> &kpsSoFar, Rng &rng);

/** The KP (index from 0) of a quiz question on a topic, drawn with `rng` (QUIZ.15). */
int pickQuizKp(int kpCount, Rng &rng);

/** The KP (index from 0) a diagnostic question on a topic comes from: its last (PLACE.13). */
int diagnosticKp(int kpCount);

/**
 * The one order of a question's `count` options (CONT.25): a permutation of 0..count-1, where
 * entry i is the written option shown at position i. It is drawn from `identity` alone (the
 * question's identity, plus the place of a blank or part within it), never from the session seed,
 * so it is the same in every task. A format-1 question marked not to be reordered does not call it.
 */
std::vector<int> optionOrder(std::string_view identity, int count);

} // namespace omalearn
