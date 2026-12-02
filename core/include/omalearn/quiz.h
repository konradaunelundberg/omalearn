// Quizzes: when an original quiz is due and when it takes over the menu, which topics it draws,
// its clock and expiry, its score, the time per question, the retake, and what its answers feed
// (repetition events, flow, conditional credit, speed, remedial reviews). Specification:
// spec/method/quizzes.md (QUIZ.6-38) and REV.27.
//
// Pure state and transitions on values. Times are days; quiz times per question are seconds.
// A quiz can hold topics of several graphs (QUIZ.10): a topic is named by the index of its graph
// in the caller's list of the graphs the learner has learned in, which must stay in one order,
// and its index in that graph. Questions within a topic come from `taskrun` (`pickQuizKp`,
// `pickQuestion`; QUIZ.15, QUIZ.27).
#pragma once

#include "omalearn/flow.h"
#include "omalearn/graph.h"
#include "omalearn/rng.h"
#include "omalearn/schedule.h"
#include "omalearn/speed.h"
#include "omalearn/task.h"

#include <optional>
#include <vector>

namespace omalearn {

/** XP outside assessments that makes an original quiz due (QUIZ.6). */
inline constexpr int QUIZ_DUE_XP = 100;
/** The fewest eligible topics for an original quiz to be due (QUIZ.6). */
inline constexpr int QUIZ_MIN_TOPICS = 5;
/** XP on other tasks after which the menu offers only the waiting quiz (QUIZ.8). */
inline constexpr int QUIZ_ONLY_XP = 30;
/** Questions in a quiz when enough topics are eligible (QUIZ.14). */
inline constexpr int QUIZ_QUESTIONS = 10;
/** How long a topic must have had its schedule before a quiz may draw it (QUIZ.10). */
inline constexpr Day QUIZ_TOPIC_AGE_DAYS = 1;
/** The time per question every learner starts with, its step and its bounds, in seconds (QUIZ.17, QUIZ.25). */
inline constexpr double START_SECONDS_PER_QUESTION = 90;
inline constexpr double SECONDS_PER_QUESTION_STEP = 10;
inline constexpr double MIN_SECONDS_PER_QUESTION = 60;
inline constexpr double MAX_SECONDS_PER_QUESTION = 120;
/** How long after a failed quiz ends its retake is held back at least (QUIZ.28). */
inline constexpr Day RETAKE_WAIT_DAYS = 1;

/** One graph the learner has learned in, as quizzes see it (QUIZ.10). */
struct QuizGraph
{
    /** The graph, or nothing when its course pack is missing: then none of its topics is eligible. */
    const Graph *graph = nullptr;
    /** By topic: when the topic's current schedule began (REP.5), or nothing when it has none. */
    std::vector<std::optional<Day>> scheduledAt;
    /** The enrolled course's mastery floor when this is its graph, else empty (GRAPH.33). */
    std::vector<int> masteryFloor;
};

/** A topic of one of the learner's graphs: the graph's index in the caller's list, and the topic's in that graph. */
struct QuizTopic
{
    int graph = 0;
    int topic = 0;
    bool operator==(const QuizTopic &) const = default;
};

/**
 * The topics eligible for a quiz started at `start` (QUIZ.10, QUIZ.11, QUIZ.12): each topic with
 * a schedule that began at least 24 hours before, in any graph whose pack is present, off the
 * enrolled course's mastery floor (a floor topic and every ancestor of it). By graph, then topic.
 */
std::vector<QuizTopic> eligibleTopics(const std::vector<QuizGraph> &graphs, Day start);

/**
 * Draws `count` of the `available` topics, one at a time with `rng` (QUIZ.37): each draw is
 * uniform over the topics not yet drawn whose module (GRAPH.32) has been used least so far;
 * modules of different graphs are different. Confusion marks play no part (QUIZ.38). Returns the
 * topics in the order drawn, which is the question order; at most as many as are available.
 */
std::vector<QuizTopic> drawTopics(const std::vector<QuizGraph> &graphs, const std::vector<QuizTopic> &available,
                                  int count, Rng &rng);

/** A quiz's number of questions with `eligible` topics (QUIZ.14): 10, or one per topic when fewer. */
int quizQuestionCount(int eligible);

/** A quiz's time limit in seconds (QUIZ.17): the time per question times the number of questions. */
double quizLimitSeconds(int questions, double secondsPerQuestion);

/** One answer given in a quiz. */
struct QuizResponse
{
    bool correct = false;
    Day at = 0;
};

/** Which course exam an assessment is (QUIZ.39). */
enum class ExamKind { Midterm, Final };

/** A quiz in progress (QUIZ.18), original or retake, or a course exam or practice test run the same way (QUIZ.43, QUIZ.49). */
struct OpenQuiz
{
    bool retake = false;
    /** A course exam or its retake (QUIZ.42), and its course; nothing for a quiz. */
    std::optional<ExamKind> exam;
    /** A practice test of `course` (QUIZ.49), its time per question the marked limit over the full number of questions. */
    bool practice = false;
    int course = 0;
    Day start = 0;
    double secondsPerQuestion = START_SECONDS_PER_QUESTION;
    /** The questions' topics, in the order asked (QUIZ.13, QUIZ.19). */
    std::vector<QuizTopic> topics;
    /** The answers so far, one per question from the first (QUIZ.19). */
    std::vector<QuizResponse> answers;
};

/** When an open quiz's time limit is reached (QUIZ.17, QUIZ.18). */
Day quizEndsAt(const OpenQuiz &quiz);

/**
 * Gives the next question's answer at `at` (QUIZ.19, QUIZ.22). Refused, changing nothing, at or
 * after the limit, before an earlier answer, or when every question is answered. Returns whether
 * it was taken.
 */
bool answerQuiz(OpenQuiz &quiz, bool correct, Day at);

/**
 * When the quiz ends, if it has by `now` (QUIZ.22, QUIZ.23): at its last answer when every
 * question is answered before the limit, else at the limit once `now` reaches it.
 */
std::optional<Day> quizEnd(const OpenQuiz &quiz, Day now);

/** A question of an ended quiz, graded (QUIZ.21, QUIZ.22, QUIZ.31). */
struct GradedQuestion
{
    QuizTopic topic;
    bool correct = false;
    /** The answer's time, or the time limit for a question left unanswered (QUIZ.31). */
    Day time = 0;
};

/** The questions of a quiz ended at the limit or by its last answer, in order; unanswered ones are wrong (QUIZ.22, QUIZ.31). */
std::vector<GradedQuestion> gradeQuiz(const OpenQuiz &quiz);

/** The score (QUIZ.21): right answers over questions. Answer times play no part. */
double quizScore(const std::vector<GradedQuestion> &questions);

/** Whether a quiz with `right` of `questions` passes (QUIZ.24): a score of at least 0.8. */
bool quizPassed(int right, int questions);

/**
 * The time per question after an original quiz with `right` of `questions` (QUIZ.25): 10 seconds
 * less above 0.85, 10 more below 0.8, kept within 60 to 120.
 */
double recalibrate(double secondsPerQuestion, int right, int questions);

/**
 * Counts an ended quiz's answers on graph `graphIndex` for speed, as assessment answers
 * (QUIZ.34, SPEED.7). Count every graph's before applying any events (QUIZ.31, SPEED.18).
 */
void countQuizAnswers(const Graph &graph, const LinkRows &weights, SpeedState &speed,
                      const std::vector<GradedQuestion> &questions, int graphIndex);

/** What an ended quiz's answers did to one graph. Topics are indices into that graph. */
struct QuizEvents
{
    /** The topics given a repetition event, in answer order (QUIZ.31). */
    std::vector<int> applied;
    /** The topics that lost conditional credit (PLACE.28, PLACE.29), in the order lost (QUIZ.33). */
    std::vector<int> lostCredit;
    /** The missed topics that still have a schedule, each to get a remedial review (REV.27), in question order. */
    std::vector<int> remedial;
    /** The topics given a passed event, explicit or implicit (REP.13), in the order given (QUIZ.41). */
    std::vector<int> passed;
};

/**
 * Applies an ended quiz's answers on graph `graphIndex`, in answer order, each at its own time
 * (QUIZ.31, QUIZ.32): a passed event of quality 1 for a right answer and a failed one of quality 0
 * for a wrong or unanswered one, each sent through the graph by `applySourceEvent`, then its
 * effect on conditional credit (PLACE.28-30). A wrong answer on a conditionally placed topic
 * gives its failed event and penalty first, then takes the credit (QUIZ.33, PLACE.29); a question
 * on a topic without a schedule by its turn gives no event. `speedOf` is read after `countQuizAnswers` (SPEED.18). Then each missed
 * topic that still has a schedule is listed for a remedial review (REV.27); the caller puts it
 * on the menu (REM.13, `addRemedialReview` from a quiz).
 */
QuizEvents applyQuizEvents(const Graph &graph, const LinkRows &weights, Schedules &schedules,
                           std::vector<bool> &conditional, const std::vector<GradedQuestion> &questions,
                           int graphIndex, const SpeedOf &speedOf);

/** A retake earned by an original quiz that did not pass (QUIZ.27, QUIZ.28). */
struct PendingRetake
{
    /** The original's topics, in its order. */
    std::vector<QuizTopic> topics;
    /** The original's time per question (QUIZ.27). */
    double secondsPerQuestion = START_SECONDS_PER_QUESTION;
    Day endedAt = 0;
    /** The original's remedial reviews not yet finished or dropped (QUIZ.28, REM.31). */
    std::vector<QuizTopic> pendingReviews;
};

/** The learner's quiz state. */
struct QuizState
{
    /** Positive XP outside assessments since the last original quiz ended (QUIZ.6, XP.23). */
    int clockXp = 0;
    /** While an original quiz waits on the menu: positive XP on other tasks since it was added (QUIZ.8). */
    std::optional<int> waitingXp;
    /** The quiz in progress, original or retake (QUIZ.18). */
    std::optional<OpenQuiz> open;
    /** The learner's time per question in seconds (QUIZ.17, QUIZ.25). */
    double secondsPerQuestion = START_SECONDS_PER_QUESTION;
    std::optional<PendingRetake> retake;
};

/**
 * Counts a finished task's XP award on the quiz clocks (QUIZ.6, QUIZ.8, XP.23): only positive
 * awards count; assessment XP never counts toward the 100, diagnostic XP does; every task other
 * than the waiting quiz counts toward the 30.
 */
void countQuizXp(QuizState &state, TaskKind kind, int award);

/**
 * Whether an original quiz becomes due (QUIZ.6): 100 XP on the clock, at least 5 topics eligible
 * (`eligible`, from `eligibleTopics` at now), and no original quiz waiting or in progress.
 */
bool isQuizDue(const QuizState &state, int eligible);

/**
 * Puts a due quiz on the menu (QUIZ.7): it waits, its 30 XP window starts, and a retake still
 * pending or offered is removed (QUIZ.29).
 */
void addQuiz(QuizState &state);

/** What the menu shows of a waiting quiz (QUIZ.7): its length and limit, never its topics. */
struct QuizOffer
{
    int questions = 0;
    double limitSeconds = 0;
};

/** The waiting quiz's offer with `eligible` topics eligible now (QUIZ.7, QUIZ.14, QUIZ.17), if one waits. */
std::optional<QuizOffer> quizOffer(const QuizState &state, int eligible);

/** Whether the menu offers only the waiting quiz (QUIZ.8): 30 XP on other tasks since it was added. */
bool quizOnly(const QuizState &state);

/**
 * Starts the waiting quiz at `start`, at the learner's request (QUIZ.9): its topics are drawn
 * now by QUIZ.14 and QUIZ.37 with `rng`, however few are eligible. Refused, changing nothing, when
 * no quiz waits or a quiz is in progress. With no topic eligible it does not start and the quiz
 * leaves the menu unrun (QUIZ.52). Returns whether it started.
 */
bool startQuiz(QuizState &state, const std::vector<QuizGraph> &graphs, Day start, Rng &rng);

/**
 * Whether the pending retake is on the menu at `now` (QUIZ.28): every remedial review of its
 * quiz finished or dropped, and 24 hours since its quiz ended. Never the only task (QUIZ.29).
 */
bool retakeOffered(const QuizState &state, Day now);

/** Whether a pending retake is offered at `now` (QUIZ.28): its remedial reviews done, 24 hours after its original ended. */
bool retakeReady(const PendingRetake &retake, Day now);

/** A retake's question order (QUIZ.27): `asked` shuffled with `rng`, never left as it was when it holds two or more. */
std::vector<QuizTopic> retakeOrder(const std::vector<QuizTopic> &asked, Rng &rng);

/**
 * Records that a remedial review on `topic` was finished (passed or failed) or dropped because
 * the topic lost its schedule (QUIZ.28, REM.31); the pending retake no longer waits for it.
 */
void remedialReviewDone(QuizState &state, QuizTopic topic);

/** The topics a retake started at `start` asks (QUIZ.27): the original's still eligible then (QUIZ.10), in its order. */
std::vector<QuizTopic> retakeTopics(const PendingRetake &retake, const std::vector<QuizGraph> &graphs, Day start);

/**
 * Removes, unrun, the waiting quiz and the offered retake when nothing they could ask would be
 * eligible were they started at `now` (QUIZ.52): QUIZ.8's hold goes with the quiz, and the time
 * per question and the QUIZ.6 count are left as they are. Call it whenever topics may have lost
 * their schedule. Returns whether anything was removed.
 */
bool withdrawUnaskable(QuizState &state, const std::vector<QuizGraph> &graphs, Day now);

/**
 * Starts the offered retake at `start` (QUIZ.27): the original's topics still eligible now
 * (`retakeTopics`), in a new order drawn with `rng`, at the original's time per question.
 * Refused, changing nothing, when it is not offered or a quiz is in progress. With no topic
 * eligible it does not start and the retake leaves the menu unrun (QUIZ.52). Returns whether it
 * started.
 */
bool startRetake(QuizState &state, const std::vector<QuizGraph> &graphs, Day start, Rng &rng);

/** What an ended quiz amounts to. */
struct QuizResult
{
    int right = 0;
    int questions = 0;
    double score = 0;
    bool passed = false;
    bool retakeEarned = false;
};

/**
 * Ends the quiz in progress at `endedAt` (QUIZ.22, QUIZ.23), graded by `gradeQuiz`, with the
 * topics given remedial reviews (`applyQuizEvents` on every graph; REV.27). An original quiz
 * restarts the 100 XP clock (QUIZ.6), moves the time per question (QUIZ.25) and, below 0.8, earns
 * a retake waiting on those reviews (QUIZ.27, QUIZ.28). A retake earns none and changes neither
 * (QUIZ.25, QUIZ.30). Throws std::logic_error when no quiz is in progress.
 */
QuizResult finishQuiz(QuizState &state, Day endedAt, const std::vector<QuizTopic> &remedial);

} // namespace omalearn
