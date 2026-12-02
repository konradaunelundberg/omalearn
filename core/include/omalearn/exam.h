// Course exams: the settings per learner and course (QUIZ.39), when a midterm or the final becomes
// due (QUIZ.40, QUIZ.41), the start window (QUIZ.43), an exam's length (QUIZ.42), its pass line
// (QUIZ.44) and its retakes (QUIZ.45), and the review period before the final (SEL.31, QUIZ.46).
// Specification: spec/method/quizzes.md (QUIZ.39-46, QUIZ.51), selection.md (SEL.31).
//
// Pure state and transitions on values; an exam runs in the quiz slot (`OpenQuiz::exam`), so only
// one assessment is in progress at a time (QUIZ.51). Times are days.
#pragma once

#include "omalearn/quiz.h"

#include <optional>
#include <vector>

namespace omalearn {

/** N evenly spaced midterm markers (QUIZ.39): 1/(N+1), ..., N/(N+1); none for N below 1. */
std::vector<double> evenMarkers(int n);

/** Whether every marker is a course progress value above 0 and below 1 (QUIZ.39). */
bool validMarkers(const std::vector<double> &markers);

/** When a due exam can be started (QUIZ.43): from `from` until `until`, both included. */
struct ExamWindow
{
    Day from = 0;
    Day until = 0;
    bool operator==(const ExamWindow &) const = default;
};

/** The exam settings of one course for the learner (QUIZ.39, QUIZ.43). */
struct ExamSettings
{
    /** The final exam: off until switched on. */
    bool finalOn = false;
    /** Midterm markers, course progress values in (0, 1); empty until set. */
    std::vector<double> midterms;
    /** The start window of the course's due exams; none means any time. */
    std::optional<ExamWindow> window;
    bool operator==(const ExamSettings &) const = default;
};

/** The learner's course exams on one course. */
struct CourseExams
{
    ExamSettings settings;
    /** By marker of `settings.midterms`: reached already, so it gives no midterm again (QUIZ.40). */
    std::vector<bool> spent;
    /** A midterm is due and waits on the menu (QUIZ.40, QUIZ.43). */
    bool midtermWaiting = false;
    /** The final is due and waits on the menu (QUIZ.41, QUIZ.43). */
    bool finalWaiting = false;
    /** A failed midterm's one retake (QUIZ.45, QUIZ.27, QUIZ.28). */
    std::optional<PendingRetake> midtermRetake;
    /** A failed final's retake (QUIZ.45), until a final passes. */
    std::optional<PendingRetake> finalRetake;
    /** When the review period began (SEL.31), while it runs. */
    std::optional<Day> reviewStart;
    /** By topic of the graph: had a passed repetition event since the period began (QUIZ.41). Empty outside it. */
    std::vector<bool> passedSince;
    /** The final was passed (QUIZ.46): no review period until the final is switched off and on again. */
    bool finalPassed = false;
};

/**
 * Sets the course's exam settings (QUIZ.39). A marker the course's `progress` has reached already
 * is spent, as is one spent before, so neither gives a midterm (QUIZ.40). Switching the final on
 * clears an earlier pass, so a complete course starts a review period (QUIZ.46); switching it off
 * ends the period and drops a waiting final and its retake.
 */
void setExams(CourseExams &exams, ExamSettings settings, double progress);

/**
 * The enrolled course's progress is `progress` (XP.27): the markers it has reached are spent, and
 * a midterm becomes due when one was reached and no midterm of the course is waiting or in
 * progress (`midtermOpen`); a pending midterm retake goes then (QUIZ.40, QUIZ.45). Returns whether
 * one became due.
 */
bool reachMarkers(CourseExams &exams, double progress, bool midtermOpen);

/** Whether a due exam of the course can be started at `now` (QUIZ.43): inside the window, or any time without one. */
bool examStartable(const CourseExams &exams, Day now);

/**
 * A course exam's number of questions with the course's `eligible` topics (QUIZ.42): one per
 * module holding one of them (GRAPH.32), never fewer than a quiz would have (QUIZ.14).
 */
int examQuestionCount(const std::vector<QuizGraph> &graphs, const std::vector<QuizTopic> &eligible);

/** The topics eligible at `start` (QUIZ.10) that belong to `course`, topics of `graphs[0]`, in topic order (QUIZ.42). */
std::vector<QuizTopic> examTopics(const std::vector<QuizGraph> &graphs, const std::vector<int> &course, Day start);

/** Whether an exam with `right` of `questions` passes (QUIZ.44): a score of at least 0.9. */
bool examPassed(int right, int questions);

/**
 * Starts a due exam of `kind` of course `course` at `start` (QUIZ.42, QUIZ.43): its topics drawn
 * from `eligible` (`examTopics`) by QUIZ.37 with `rng`, at the learner's time per question.
 * Refused, changing nothing, when no such exam waits, an assessment is in progress (QUIZ.51), it
 * is outside the start window, or no course topic is eligible. Returns whether it started.
 */
bool startExam(QuizState &quiz, CourseExams &exams, int course, ExamKind kind, const std::vector<QuizGraph> &graphs,
               const std::vector<QuizTopic> &eligible, Day start, Rng &rng);

/**
 * Starts the course's offered retake of `kind` at `start` (QUIZ.45 by QUIZ.27, QUIZ.28): the
 * original's topics still eligible, in a new order drawn with `rng`, at the original's time per
 * question. Refused, changing nothing, when it is not offered (`retakeReady`), an assessment is in
 * progress, it is outside the start window, or none of its topics is eligible.
 */
bool startExamRetake(QuizState &quiz, CourseExams &exams, int course, ExamKind kind,
                     const std::vector<QuizGraph> &graphs, Day start, Rng &rng);

/**
 * Ends the exam in progress at `endedAt` (QUIZ.22, QUIZ.23) with the topics given remedial reviews
 * (REV.27): passed at 0.9 (QUIZ.44), the time per question and the quiz clock unchanged (QUIZ.44,
 * QUIZ.6). A failed original midterm earns one retake, a failed final or final retake another
 * retake (QUIZ.45), each waiting on those reviews (QUIZ.28); a passed final ends the review period
 * (QUIZ.46). Throws std::logic_error when no exam is in progress.
 */
QuizResult finishExam(QuizState &quiz, CourseExams &exams, Day endedAt, const std::vector<QuizTopic> &remedial);

/** A remedial review on `topic` was finished or dropped (QUIZ.28, REM.31): the course's exam retakes no longer wait for it. */
void examReviewDone(CourseExams &exams, QuizTopic topic);

/**
 * Keeps the review period in step at `at` (SEL.31, QUIZ.41, QUIZ.46): it runs while the final is
 * on, not yet passed, and the course is complete (`complete`, GRAPH.37); it begins with no topic
 * passed since, and when it stops, a waiting final and its retake go. While it runs, the final
 * becomes due once every topic of `taught` has had a passed event since it began, unless a final
 * or its retake is waiting or the final is in progress (`finalOpen`). `topics` is the graph's size.
 */
void syncReviewPeriod(CourseExams &exams, bool complete, const std::vector<int> &taught, bool finalOpen, int topics,
                      Day at);

/** `topics` had a passed repetition event, explicit or implicit (REP.13), counted while the period runs (QUIZ.41). */
void notePassed(CourseExams &exams, const std::vector<int> &topics);

} // namespace omalearn
