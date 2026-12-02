// Practice tests: when one is due (QUIZ.48), which topics and how many it asks and in how long
// (QUIZ.49), and the estimated score it gives (QUIZ.50). Specification: spec/method/quizzes.md
// (QUIZ.47-51), xp.md (XP.7, XP.10, XP.23).
//
// Pure state and transitions on values; a practice test runs in the quiz slot
// (`OpenQuiz::practice`), so only one assessment is in progress at a time (QUIZ.51). Times are days.
#pragma once

#include "omalearn/graph.h"
#include "omalearn/quiz.h"

#include <optional>
#include <vector>

namespace omalearn {

/** XP on tasks other than practice tests that makes a practice test due (QUIZ.48). */
inline constexpr int PRACTICE_DUE_XP = 500;

/** The learner's practice tests. */
struct PracticeTests
{
    /**
     * Positive XP on tasks other than practice tests since the last practice test ended, or since
     * the enrolled course last became enrolled if none has ended since (QUIZ.48, XP.23).
     */
    int clockXp = 0;
    /** A practice test is due and waits on the menu (QUIZ.48). */
    bool waiting = false;
    /** By course: the latest practice test's estimated score, nothing before the first (QUIZ.50). */
    std::vector<std::optional<double>> estimate;
};

/** Counts a finished task's award on the practice-test clock (QUIZ.48, XP.23): positive awards of tasks other than practice tests. */
void countPracticeXp(PracticeTests &state, TaskKind kind, int award);

/** Another course became the enrolled course (QUIZ.48): the clock starts again and a waiting practice test goes. */
void restartPracticeClock(PracticeTests &state);

/**
 * Makes a practice test due when the enrolled course is `marked` (QUIZ.47), 500 XP are on the
 * clock, and none waits or is in progress (`open`, QUIZ.48). Returns whether one became due.
 */
bool addDuePracticeTest(PracticeTests &state, bool marked, bool open);

/**
 * The topics a practice test started at `start` may ask (QUIZ.49): the eligible topics (QUIZ.10)
 * of `graphs[0]` that belong to course `course` or to one of its lower courses (GRAPH.39), in
 * topic order.
 */
std::vector<QuizTopic> practiceTopics(const std::vector<QuizGraph> &graphs, const std::vector<GraphCourse> &courses,
                                      int course, Day start);

/** A practice test's number of questions with `available` topics (QUIZ.49): the marked number, or one per topic when fewer. */
int practiceQuestionCount(const PracticeMark &mark, int available);

/** A practice test's time limit in seconds for `questions` (QUIZ.49): the marked limit scaled by the share of the full number asked. */
double practiceLimitSeconds(const PracticeMark &mark, int questions);

/**
 * The estimated score of `right` of `asked` (QUIZ.50): the table value for the number right, first
 * scaled to the full number of questions and rounded to the nearest whole number, halves up, when
 * fewer were asked.
 */
double estimatedScore(const PracticeMark &mark, int right, int asked);

/**
 * Starts the waiting practice test of course `course` at `start` (QUIZ.49): its topics drawn from
 * `available` (`practiceTopics`) by QUIZ.37 with `rng`, its time from the mark, the learner's
 * time per question neither used nor changed. Refused, changing nothing, when none waits, an
 * assessment is in progress (QUIZ.51), or no topic is available. Returns whether it started.
 */
bool startPracticeTest(QuizState &quiz, PracticeTests &state, int course, const PracticeMark &mark,
                       const std::vector<QuizGraph> &graphs, const std::vector<QuizTopic> &available, Day start, Rng &rng);

/**
 * Ends the practice test in progress (QUIZ.22, QUIZ.23, QUIZ.50): no pass or fail and no retake,
 * the time per question and the quiz clock unchanged; its estimated score becomes the course's
 * latest (none when the course has lost its `mark`), and the practice-test clock starts again
 * (QUIZ.48). The result's `passed` is XP.10's reading, a score of at least 0.8. Throws
 * std::logic_error when no practice test is in progress.
 */
QuizResult finishPracticeTest(QuizState &quiz, PracticeTests &state, const std::optional<PracticeMark> &mark);

} // namespace omalearn
