// Selection: which lessons and reviews the learner is offered at a moment, and the tasks other
// areas add beside them. Candidates, predicted outcomes, knock-outs and gain, covering lessons,
// greedy reviews, the lesson ranking, the review stretch and its counter, the sticky menu and
// added tasks, pulled (gravity) lessons and early reviews. Specification:
// spec/method/selection.md (SEL.1-26, SEL.28, SEL.30).
//
// Pure functions on values. Topics are indices into a graph's `topics`; times are days. The
// learner's schedules, credit, remediation and quiz state come from their own modules.
#pragma once

#include "omalearn/flow.h"
#include "omalearn/graph.h"
#include "omalearn/quiz.h"
#include "omalearn/remediation.h"
#include "omalearn/schedule.h"
#include "omalearn/task.h"

#include <optional>
#include <vector>

namespace omalearn {

/** Lesson places and review places this area fills (SEL.4). */
inline constexpr int MENU_LESSONS = 3;
inline constexpr int MENU_REVIEWS = 3;
/** How long a lesson passed on a direct prerequisite holds a topic back (SEL.7). */
inline constexpr Day LESSON_SPACING_DAYS = 1;
/** How long a failed review holds back its topic's next scheduled review (SEL.9, REV.23). */
inline constexpr Day FAILED_REVIEW_WAIT_DAYS = 1;
/** Reviews since the last lesson attempt that end a review stretch (SEL.18). */
inline constexpr int REVIEW_STRETCH = 3;
/** How recently a passed lesson makes related candidates close (SEL.24). */
inline constexpr Day CLOSE_LESSON_DAYS = 3;
/** The most gravity marks a course holds (SEL.27). */
inline constexpr int GRAVITY_MARKS = 5;

/** What a menu entry offers (SEL.1). */
enum class Offer {
    /** A lesson chosen by this area (SEL.14, SEL.18). */
    Lesson,
    /** A review chosen by this area (SEL.16). */
    Review,
    /** A waiting lesson back on the menu (REM.7). */
    ReturnedLesson,
    /** A key prerequisite's lesson put on the menu by remediation (REM.17). */
    RemedialLesson,
    /** A remedial review (REM.13, REV.27). */
    RemedialReview,
    /** An early review on a topic not yet due, filling a free review place (SEL.30, REV.3). */
    EarlyReview,
    /** The waiting original quiz (QUIZ.7). */
    Quiz,
    /** The offered retake (QUIZ.28). */
    Retake,
    /** The multistep on the menu (CONT.35, CONT.43); `topic` is its index in the course's list. It knocks out nothing (CONT.46). */
    Multistep,
    /** A due midterm of the enrolled course (QUIZ.40); `topic` is the course's index. */
    Midterm,
    /** The due final exam of the enrolled course (QUIZ.41); `topic` is the course's index. */
    Final,
    /** A failed midterm's offered retake (QUIZ.45); `topic` is the course's index. */
    MidtermRetake,
    /** A failed final's offered retake (QUIZ.45); `topic` is the course's index. */
    FinalRetake,
    /** The waiting practice test of the enrolled course (QUIZ.48); `topic` is the course's index. */
    PracticeTest,
};

/** One menu entry. `graph` and `topic` say which topic it is on; a quiz or retake has none (both 0), a multistep its index. */
struct MenuTask
{
    Offer offer = Offer::Lesson;
    /** Index into `MenuState::graphs`. */
    int graph = 0;
    int topic = 0;
    bool operator==(const MenuTask &) const = default;
};

/** The menu (SEL.2, SEL.26): added tasks first, in the order added, then lessons, then reviews. */
struct Menu
{
    std::vector<MenuTask> added;
    std::vector<MenuTask> lessons;
    std::vector<MenuTask> reviews;
    /** QUIZ.8 holds the menu: only the quiz is shown; the rest is hidden, not dropped (SEL.22). */
    bool quizOnly = false;
};

/** One graph the learner has schedules in (SEL.8, REP.7). */
struct MenuGraph
{
    const Graph *graph = nullptr;
    /** `effectiveWeights(*graph)` (FIRE.6). */
    const LinkRows *weights = nullptr;
    /** Indexed like `graph->topics`. */
    Schedules schedules;
    /** The learner's speed on a topic, asked when an outcome is predicted (SEL.10, SEL.13). Must not change state. */
    SpeedOf speedOf;
    /** By topic: the last answer of its latest failed review, if any (SEL.9, REV.23). Empty means none. */
    std::vector<std::optional<Day>> reviewFailedAt;
};

/** What selection reads of the learner (SEL.3, SEL.25). */
struct MenuState
{
    /** `graphs[0]` is the enrolled course's graph; the others are graphs of earlier courses. */
    std::vector<MenuGraph> graphs;
    /** The enrolled course's topics in `graphs[0]` (GRAPH.31). */
    std::vector<int> course;
    /** The enrolled course's mastery floor (GRAPH.33); it and every ancestor of it are on the floor. */
    std::vector<int> masteryFloor;
    /**
     * By topic of `graphs[0]`: the enrolled course's holistic topics while holistic mode is on,
     * which count as its foundations (GRAPH.40); empty when the mode is off.
     */
    std::vector<bool> holistic;
    /** By topic of `graphs[0]`: passed, placed or conditionally placed (GRAPH.12). */
    std::vector<bool> credited;
    /** By topic of `graphs[0]`: when its lesson was most recently passed, if ever (SEL.7, SEL.24). Empty means never. */
    std::vector<std::optional<Day>> lessonPassedAt;
    /** Remediation on `graphs[0]` (REM.4-31). */
    Remediation remediation;
    /** An automatic diagnostic on the enrolled course is unfinished (SEL.5, PLACE.5). */
    bool diagnosticPending = false;
    /** Reviews finished since the last finished lesson attempt (SEL.19). */
    int reviewsSinceLesson = 0;
    /** The enrolled course's gravity marks (SEL.27), topics of `graphs[0]`; empty when it has none. */
    std::vector<int> gravity;
    /** Test-prep mode is on for the enrolled course (SEL.29), or its review period runs (SEL.31): free review places take early reviews (SEL.30). */
    bool earlyReviews = false;
    /** The enrolled course's review period runs (SEL.31): no lessons are offered. */
    bool noLessons = false;
};

/** The predicted outcome of passing a task with every question right (SEL.10). */
struct Prediction
{
    /** Topics of the task's graph due at the time and not due after it (SEL.11), in topic order. */
    std::vector<int> knockedOut;
    /** The total rise in `reps` over the graph's topics (SEL.12); a topic without a schedule counts as 0. */
    double gain = 0;
    /** Every topic's schedule in the outcome, indexed like the graph's topics. */
    Schedules schedules;
};

/**
 * Predicts a pass of a lesson (`TaskKind::Lesson`) or a review (`TaskKind::Review`) on `topic` of
 * `graph` at `now` with quality 1 (SEL.10-13): the source event and the implicit credit it sends.
 */
Prediction predictPass(const MenuGraph &graph, int topic, TaskKind kind, Day now);

/**
 * The lesson candidates at `now` (SEL.5-7), topics of `graphs[0]` in topic order: on the
 * frontier, in the course or its foundations, not waiting, not a remedial lesson, not held back
 * by a direct prerequisite's lesson passed less than 24 hours before, and no course topic while
 * the diagnostic is pending.
 */
std::vector<int> lessonCandidates(const MenuState &state, Day now);

/**
 * Whether `topic` of `graphs[graph]` is a review candidate at `now` (SEL.8, SEL.9): it has a
 * schedule, is off the enrolled course's mastery floor and is not within 24 hours of its own failed review.
 */
bool isReviewCandidate(const MenuState &state, int graph, int topic, Day now);

/**
 * The tasks remediation and quizzes put on the menu at `now` (SEL.1), in this order: remedial
 * reviews (REM.13; none on a topic that has lost its schedule, REM.31), remedial lessons (REM.17),
 * returned lessons (REM.7, REM.15 checked afresh), the waiting quiz and the offered retake (QUIZ.7,
 * QUIZ.28), each only while something it could ask is in `eligible` (QUIZ.52). `eligible` is
 * `eligibleTopics` at `now`. No quiz or retake is offered while one is in progress.
 */
std::vector<MenuTask> addedTasks(const MenuState &state, const QuizState &quiz, const std::vector<QuizTopic> &eligible,
                                 Day now);

/**
 * Works out the menu at `now` (SEL.3, SEL.14-24, SEL.26, SEL.28). `added` are the tasks of
 * `addedTasks` (or others' added tasks) valid now; those already on `previous` keep their order
 * there and new ones follow. `previous` is the menu last worked out, without the task finished
 * since; its still-valid lessons are kept first (SEL.22), then pulled lessons (SEL.28), covering
 * lessons (SEL.14), kept reviews judged on the backlog left by all those lessons (SEL.22), new
 * reviews (SEL.16), early reviews while `earlyReviews` holds (kept ones first, SEL.22, SEL.30)
 * and the fill (SEL.18), which, when the stretch is over, first restores the
 * lessons withdrawn or skipped for it. `quizOnly` is `quizOnly` of the quiz state; it holds the
 * menu only while a quiz is among `added` (QUIZ.8, QUIZ.52).
 */
Menu buildMenu(const MenuState &state, const std::vector<MenuTask> &added, bool quizOnly, const Menu &previous, Day now);

/** The tasks the learner sees (SEL.2, QUIZ.8): only the quiz while the menu is held, else every task in menu order. */
std::vector<MenuTask> shownTasks(const Menu &menu);

/**
 * The count of reviews since the last lesson after a finished task of `kind` (SEL.19): a review of
 * any kind adds 1, a lesson attempt (passed or failed) resets it to 0, anything else leaves it.
 */
int reviewsSinceLesson(int count, TaskKind kind);

} // namespace omalearn
