// The learner reducer: one learner's whole state on the enrolled course, and one pure
// `apply(state, event)` that moves it on by one event. It combines the method modules (schedule,
// flow, speed, taskrun, xp, placement, remediation, quiz, menu) and decides nothing they do not;
// what it adds is the order in which their rules meet (SPEED.18, REM.16, PLACE.29, QUIZ.31,
// REM.31) and the facts they read of each other.
//
// Pure: times are days and arrive in the events, as does every seed. One graph, with its courses, is
// learned in; the learner's other graphs come in as they stand (OtherGraphsSeen), for their reviews
// on the menu (REP.7, SEL.8); quizzes across graphs come later. Topics are indices into the
// course's `Graph::topics`.
#pragma once

#include "omalearn/exam.h"
#include "omalearn/flow.h"
#include "omalearn/graph.h"
#include "omalearn/menu.h"
#include "omalearn/practice.h"
#include "omalearn/multistep.h"
#include "omalearn/placement.h"
#include "omalearn/quiz.h"
#include "omalearn/remediation.h"
#include "omalearn/schedule.h"
#include "omalearn/speed.h"
#include "omalearn/task.h"
#include "omalearn/taskrun.h"
#include "omalearn/xp.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <variant>
#include <vector>

namespace omalearn {

/**
 * The graph and its courses as the reducer reads them; never changed by an event. A learner has
 * one profile per graph, whichever of its courses they are enrolled in (GRAPH.2, GRAPH.3).
 */
struct ProfileCourse
{
    Graph graph;
    /** `effectiveWeights(graph)` (FIRE.6). */
    LinkRows weights;
    /**
     * The courses of the graph, with their topics as listed (GRAPH.31, PLACE.6), floors (GRAPH.33)
     * and next-course links (GRAPH.37); at least one. A new learner is enrolled in the first.
     */
    std::vector<GraphCourse> courses;
    /**
     * The package's multisteps in course order (CONT.30, CONT.35); empty when it has none. They
     * are the first course's: the package lists them beside its first course (spec/course-format.md).
     */
    std::vector<MultistepDef> multisteps;
};

/** Builds a graph of one course for the reducer, with its effective weights. */
std::shared_ptr<const ProfileCourse> profileCourse(Graph graph, std::vector<int> topics, std::vector<int> masteryFloor,
                                                   std::vector<MultistepDef> multisteps = {});

/** Builds a graph of several courses for the reducer (at least one), with its effective weights. */
std::shared_ptr<const ProfileCourse> profileCourses(Graph graph, std::vector<GraphCourse> courses,
                                                   std::vector<MultistepDef> multisteps = {});

/**
 * A diagnostic in progress (PLACE.4-12, PLACE.33-35): its kind, its scope, its pool and the
 * answers so far, a re-assessment's answer after the one it replaces.
 */
struct OpenDiagnostic
{
    DiagnosticKind kind = DiagnosticKind::First;
    /** Re-assessment is on (PLACE.35); off for diagnostics recorded before it was built. */
    bool reassess = true;
    std::vector<bool> scope;
    /** The pool in the diagnostic order of PLACE.6: course topics as listed, then foundations by id. */
    std::vector<int> pool;
    std::vector<DiagnosticAnswer> answers;
};

/** A lesson attempt or review started and not yet finished, with its answers so far (LES.22, REV.22). */
struct OpenTask
{
    /** `TaskKind::Lesson` or `TaskKind::Review`. */
    TaskKind kind = TaskKind::Lesson;
    int topic = 0;
    Day start = 0;
    std::vector<TaskAnswer> answers;
};

/**
 * Another graph the learner has schedules in, as its own profile stands (REP.7, SEL.8): what the
 * menu reads of it. Separate graphs share nothing else and never credit each other.
 */
struct OtherGraph
{
    std::shared_ptr<const ProfileCourse> course;
    Schedules schedules;
    /** The last answer of each topic's latest failed review (SEL.9, REV.23). */
    std::vector<std::optional<Day>> reviewFailedAt;
    /** The learner's speed state there, for predicting a review's outcome (SEL.10). */
    SpeedState speed;
};

/** A course's diagnostic while the learner is enrolled elsewhere: the first still owed, or one paused part way (PLACE.5, PLACE.33). */
struct CourseDiagnostic
{
    bool due = false;
    std::optional<OpenDiagnostic> diagnostic;
};

/** One learner's state on the graph. Every vector by topic is indexed like the graph's topics. */
struct Profile
{
    std::shared_ptr<const ProfileCourse> course;
    /** The repetition schedules (REP.4); a topic has one exactly while it is credited (GRAPH.12). */
    Schedules schedules;
    /** When each topic's current schedule began (REP.5, QUIZ.10). */
    std::vector<std::optional<Day>> scheduledAt;
    /** Conditionally placed topics (PLACE.21, PLACE.28-30). */
    std::vector<bool> conditional;
    /** When each topic's lesson was last passed (SEL.7, SEL.24). */
    std::vector<std::optional<Day>> lessonPassedAt;
    /** The last answer of each topic's latest failed review (SEL.9, REV.23). */
    std::vector<std::optional<Day>> reviewFailedAt;
    SpeedState speed;
    Remediation remediation;
    QuizState quiz;
    /** The answer times of the open quiz's answers, in seconds, one per answer (XP.13). */
    std::vector<double> quizSeconds;
    PenaltyState penalty;
    /** Every finished task's award (XP.22). */
    std::vector<XpEntry> xp;
    /** Reviews finished since the last finished lesson attempt (SEL.19). */
    int reviewsSinceLesson = 0;
    /** The one question history (LES.26). */
    QuestionHistory history;
    /** A first diagnostic is owed and not yet finished: no course lesson is offered (PLACE.5). */
    bool diagnosticDue = true;
    std::optional<OpenDiagnostic> diagnostic;
    /** The menu last worked out, less the tasks finished or started since (SEL.22). */
    Menu menu;
    /** The lesson attempt or review in progress, if any (LES.22, REV.22). */
    std::optional<OpenTask> task;
    /** Multisteps: the clock, the one on the menu with its answers, and those done (CONT.35, CONT.43-52). */
    MultistepState multisteps;
    /** The daily goal the learner set, if any (XP.24): nothing until first set. */
    std::optional<int> dailyGoal;
    /** Taking part in leagues, and the tier (XP.29, XP.30). */
    LeagueStanding league;
    /** The local Monday of the last week whose league settled with the learner in it (XP.32). */
    std::optional<long long> settledWeek;

    // Courses of the graph (GRAPH.37-40). Every vector by course is indexed like `course->courses`.

    /** The enrolled course (SEL.5), chosen by the learner (GRAPH.38) or reached by promotion (GRAPH.37). */
    int enrolled = 0;
    /** Holistic mode, by course: off until the learner switches it on (GRAPH.40). */
    std::vector<bool> holistic;
    /**
     * Gravity marks, by course: topics of that course the learner wants sooner, in the order
     * marked, at most GRAVITY_MARKS each. Kept when the learner moves to another course; only the
     * enrolled course's pull (SEL.27, SEL.28).
     */
    std::vector<std::vector<int>> gravity;
    /**
     * Test-prep mode, by course: off until the learner switches it on, off again only by them
     * (SEL.29). While on for the enrolled course, no promotion (GRAPH.37) and early reviews (SEL.30).
     */
    std::vector<bool> testPrep;
    /**
     * Course exams, by course: their settings (off and empty at first, QUIZ.39), the midterm
     * markers spent, the exams due and retakes pending, and the review period (SEL.31, QUIZ.40-46).
     */
    std::vector<CourseExams> exams;
    /**
     * Practice tests (QUIZ.47-50): the clock and the waiting test of the enrolled course, and by
     * course the latest estimated score.
     */
    PracticeTests practice;
    /**
     * By course: its first diagnostic as left when the learner moved to another course, for each
     * course they were enrolled in before and are not now; `diagnosticDue` and `diagnostic` above
     * are the enrolled course's (PLACE.5, PLACE.33).
     */
    std::vector<std::optional<CourseDiagnostic>> away;
    /**
     * Every answer of every finished diagnostic on the graph, in order (PLACE.31), and by course
     * where in that list the answers of its first finished diagnostic begin, if it has one.
     */
    std::vector<DiagnosticAnswer> diagnosticAnswers;
    std::vector<std::optional<std::size_t>> diagnosedFrom;
    /**
     * By course: the check of PLACE.31 found, when holistic mode was switched on, that a
     * supplemental diagnostic is needed. Running it (PLACE.32) is not built yet.
     */
    std::vector<bool> supplementalDue;
    /** When the learner last asked for a clean slate on the graph, if ever (PLACE.31, PLACE.38). */
    std::optional<Day> cleanSlateAt;
    /**
     * The learner's other graphs as they stand, kept from outside the record (REP.7, SEL.8): a menu
     * task with `graph` g above 0 is on `others[g - 1]`.
     */
    std::vector<OtherGraph> others;
};

/** What the menu reads of a graph from the learner's profile there (REP.7, SEL.8). */
OtherGraph otherGraph(const Profile &profile);

/** A new learner on `course`: nothing learned, so a first diagnostic is owed (PLACE.5, SPEED.27). */
Profile newProfile(std::shared_ptr<const ProfileCourse> course);

// ---------------------------------------------------------------------------------------------
// Events. Each carries its own time; a task's answers are its whole run, which the reducer
// replays by the task's rules (LES.11-19, REV.13-19).

/** A question was shown (LES.26). */
struct QuestionAsked
{
    QuestionId question;
};

/**
 * What a version-1 record stored about a finished lesson or review, kept on replay in place of
 * replaying its answers by the task's rules (spec/record-format.md, "Replaying a version-1
 * record"): its pass or fail, the KP (index from 0) a failed lesson stopped at, and its XP award.
 * q still comes from the answers (REP.12).
 */
struct RecordedResult
{
    bool passed = false;
    int stuckAt = 0;
    int xp = 0;
};

/** A lesson attempt on `topic` ended; `at` is its last answer (LES.16, LES.18, REM.5). */
struct LessonFinished
{
    int topic = 0;
    std::vector<TaskAnswer> answers;
    Day at = 0;
    /** Only from a version-1 record. */
    std::optional<RecordedResult> recorded = std::nullopt;
};

/** A review on `topic`, of any kind, ended; `at` is its last answer (REV.19). */
struct ReviewFinished
{
    int topic = 0;
    std::vector<TaskAnswer> answers;
    Day at = 0;
    /** Only from a version-1 record; its `stuckAt` is not read. */
    std::optional<RecordedResult> recorded = std::nullopt;
};

/**
 * A lesson attempt or review on `topic` is started (LES.22, REV.22): it becomes the open task,
 * replacing any other, and leaves the kept menu (SEL.22). `kind` is `TaskKind::Lesson` or
 * `TaskKind::Review`.
 */
struct TaskStarted
{
    TaskKind kind = TaskKind::Lesson;
    int topic = 0;
    Day at = 0;
};

/** The open lesson attempt or review got an answer (LES.22, REV.22); nothing when none is open. */
struct TaskAnswered
{
    TaskAnswer answer;
    Day at = 0;
};

/**
 * A diagnostic of `kind` is started (PLACE.4, PLACE.5): the owed first diagnostic, or a refresher
 * the learner asked for on the enrolled course (PLACE.36), which needs no diagnostic owed or open.
 * Supplemental diagnostics (PLACE.32) are not run yet; starting one changes nothing. `reassess`
 * false runs it without re-assessment (PLACE.35), as it was recorded before that was built.
 */
struct DiagnosticStarted
{
    Day at = 0;
    DiagnosticKind kind = DiagnosticKind::First;
    bool reassess = true;
};

/**
 * The learner asks for a clean slate on the enrolled course at `at` (PLACE.38, G-PLACE.20): every
 * topic of the graph loses its schedule and marks and is unlearned, with what remediation and
 * selection keep per topic (waiting and remedial lessons, outstanding remedial reviews, when a
 * lesson last passed or a review failed); the unfinished tasks on the graph (a lesson or review,
 * quiz, exam, practice test or multistep under way, an open diagnostic of any course) and the
 * stored diagnostic answers go. XP, the question history, speed records, settings and other graphs
 * stay. A first diagnostic is then owed on the course (PLACE.5).
 */
struct CleanSlate
{
    Day at = 0;
};
/**
 * The open diagnostic's question on `answer.topic` was answered at `at` (PLACE.15). An answer on
 * the topic of a pending re-assessment replaces its earlier one (PLACE.35); `answer.replaces` is
 * worked out here, not read.
 */
struct DiagnosticAnswered
{
    DiagnosticAnswer answer;
    Day at = 0;
};

/**
 * A version-1 record's `placed`: the open diagnostic ends now, as at PLACE.12, with the answers
 * given so far. Nothing when none is open.
 */
struct DiagnosticEnded
{
    Day at = 0;
};

/** The learner starts the waiting quiz (QUIZ.9) or the offered retake (QUIZ.27); `seed` draws its topics. */
struct QuizStarted
{
    bool retake = false;
    Day at = 0;
    std::uint32_t seed = 0;
};

/** The open quiz's next question was answered (QUIZ.19). */
struct QuizAnswered
{
    bool correct = false;
    double seconds = 0;
    Day at = 0;
};

/** The open quiz is over by `at` (QUIZ.22, QUIZ.23); the engine is asked about the learner then. */
struct QuizEnded
{
    Day at = 0;
};

/** One answer of a version-1 quiz: the question's topic, right or wrong, its time in seconds and when it was given. */
struct RecordedQuizAnswer
{
    int topic = 0;
    bool correct = false;
    double seconds = 0;
    Day at = 0;
};

/**
 * A quiz from a version-1 record, kept as it ran: an original quiz (QUIZ.9) on the topics it
 * asked, ended at `at` with these answers and its recorded XP award. It is taken as the waiting
 * quiz if one waits, and drops a pending retake as a new quiz would (QUIZ.29).
 */
struct RecordedQuiz
{
    std::vector<RecordedQuizAnswer> answers;
    int xp = 0;
    Day at = 0;
};

/**
 * The learner starts the enrolled course's due exam of kind `exam` (QUIZ.43), or its offered
 * retake (QUIZ.45); `seed` draws its topics (QUIZ.42). Refused, changing nothing, when there is
 * none, an assessment is in progress (QUIZ.51), or it is outside its start window.
 */
struct ExamStarted
{
    ExamKind exam = ExamKind::Midterm;
    bool retake = false;
    Day at = 0;
    std::uint32_t seed = 0;
};

/**
 * The learner starts the enrolled course's waiting practice test (QUIZ.48); `seed` draws its
 * topics (QUIZ.49). Refused, changing nothing, when none waits or an assessment is in progress
 * (QUIZ.51).
 */
struct PracticeStarted
{
    Day at = 0;
    std::uint32_t seed = 0;
};

/** The multistep on the menu is begun (CONT.44); nothing when none is on the menu. */
struct MultistepStarted
{
    Day at = 0;
};

/**
 * The multistep under way got its next answer (CONT.44); its last answer ends it (CONT.45-47,
 * CONT.52). Nothing when none is under way.
 */
struct MultistepAnswered
{
    bool correct = false;
    double seconds = 0;
    Day at = 0;
};

/** The menu is worked out at `at` (SEL.3); the engine is asked about the learner then (QUIZ.23). */
struct MenuAsked
{
    Day at = 0;
};

// Settings and leagues: untimed, and they change no teaching decision (XP.24, XP.33).

/** The daily goal is set (XP.24); one that `acceptDailyGoal` refuses changes nothing. */
struct GoalSet
{
    int goal = 0;
};

/** The learner opts in to leagues or out of them (XP.29). */
struct LeaguesChosen
{
    bool takingPart = true;
};

/**
 * The league of the week starting on local Monday `week` settled (XP.32): the learner's week XP
 * and the other members'. It moves a learner taking part from their tier, once per week; for a
 * learner opted out (XP.30) or a week not after the last one settled it changes nothing.
 */
struct LeagueSettled
{
    long long week = 0;
    int weekXp = 0;
    std::vector<int> others;
};

// Courses of the graph: untimed, like the settings.

/**
 * The learner chooses to enrol in `course` (GRAPH.38, REP.7). Refused, changing nothing, for a
 * course reached only by promotion, the course already enrolled, or while a lesson, review or quiz
 * is open. A diagnostic open on the course left is paused there (PLACE.33); one owed or paused on
 * the chosen course is taken up again, and a course entered for the first time with no topic of
 * its own learned owes a first diagnostic (PLACE.5).
 */
struct CourseChosen
{
    int course = 0;
};

/**
 * The learner switches holistic mode on or off for `course` (GRAPH.40). Switching it on is refused
 * for a course that does not allow it; switching it on for the enrolled course, after a finished
 * diagnostic on it, runs the check of PLACE.31 on the widened scope.
 */
struct HolisticSet
{
    int course = 0;
    bool on = false;
};

/**
 * The learner puts a gravity mark on `topic` of `course`, or takes it off (SEL.27). A mark is
 * refused on a topic that is not one of the course's own, and beyond GRAVITY_MARKS on the course;
 * one that already holds changes nothing.
 */
struct GravitySet
{
    int course = 0;
    int topic = 0;
    bool on = false;
};

/**
 * The learner switches test-prep mode on or off for `course` (SEL.29), any course they could
 * choose (GRAPH.38) or the enrolled one; refused, changing nothing, for a promotion-only course they
 * are not in. Switching it off for a complete enrolled course with a next course promotes (GRAPH.37).
 */
struct TestPrepSet
{
    int course = 0;
    bool on = false;
};

/**
 * The exam settings of `course` are set at `at` (QUIZ.39), by the learner or a parent or teacher
 * directing their work (XP.24): the final on or off, the midterm markers and the start window
 * (QUIZ.43). Markers outside (0, 1) are refused, changing nothing.
 */
struct ExamsSet
{
    int course = 0;
    ExamSettings settings;
    Day at = 0;
};

/** Whether the learner may switch test-prep mode for `course` (SEL.29, GRAPH.38). */
bool testPrepSwitchable(const Profile &state, int course);

// The learner's other graphs (REP.7): not in this graph's record, given by whoever holds them.

/** The learner's other graphs as they stand now (REP.7, SEL.8); the menu reads them from here on. */
struct OtherGraphsSeen
{
    std::vector<OtherGraph> graphs;
};

/**
 * A review on `topic` of the other graph `graph` (1 or more, as `MenuTask::graph`), begun from
 * this graph's menu, started or finished in its own graph (REP.7): it leaves the menu (SEL.22),
 * and a finished one counts among the reviews since the last lesson (SEL.19).
 */
struct ReviewElsewhere
{
    int graph = 1;
    int topic = 0;
    bool finished = false;
    Day at = 0;
};

using ProfileEvent =
    std::variant<QuestionAsked, LessonFinished, ReviewFinished, TaskStarted, TaskAnswered, DiagnosticStarted,
                 DiagnosticAnswered, DiagnosticEnded, QuizStarted, QuizAnswered, QuizEnded, RecordedQuiz, ExamStarted, PracticeStarted,
                 MultistepStarted, MultistepAnswered, MenuAsked, CleanSlate, GoalSet, LeaguesChosen, LeagueSettled, CourseChosen,
                 HolisticSet, GravitySet, TestPrepSet, ExamsSet, OtherGraphsSeen, ReviewElsewhere>;

/**
 * The learner's state after `event`. Before and after every timed event, an open quiz past its
 * limit ends as of the limit (QUIZ.23), a due quiz is added (QUIZ.6, QUIZ.7) and a quiz or retake
 * with nothing to ask leaves the menu (QUIZ.52). An event that does not apply (no quiz to start
 * or answer, no diagnostic owed or open) changes nothing else. A finished lesson or review ends
 * the open task when it is on the same kind and topic. Throws std::invalid_argument for a topic
 * outside the graph, a lesson or review run that has not ended or goes on past its end, a review
 * on a topic without a schedule (REV.1), a recorded lesson or review without answers, and a task
 * started that is neither a lesson nor a review. A recorded (version-1) review on a topic without
 * a schedule under the rebuilt schedules keeps only its XP and its answers' effect on speed.
 */
Profile apply(Profile state, const ProfileEvent &event);

/**
 * Course `course`'s progress (XP.27): its topics off its mastery floor that are learned, and for
 * the first course its required multisteps passed, over all of them.
 */
double courseProgressOf(const Profile &state, int course);

/** Whether course `course`'s review period runs (SEL.31): its final is on and not passed, and it is complete. */
bool inReviewPeriod(const Profile &state, int course);

/** The enrolled course (SEL.5). */
const GraphCourse &enrolledCourse(const Profile &state);

/** The enrolled course's holistic topics while its holistic mode is on (GRAPH.40); empty when it is off. */
std::vector<bool> activeHolisticTopics(const Profile &state);

/** What a gravity mark would do (SEL.27). */
enum class GravityChange
{
    Changes,     ///< it is put on or taken off
    Holds,       ///< it is already so: nothing to record
    NotInCourse, ///< refused: not a topic of the course
    Full,        ///< refused: the course holds GRAVITY_MARKS already
};

/** What putting a gravity mark on `topic` of `course` (`on`), or taking it off, would do (SEL.27). */
GravityChange gravityChange(const Profile &state, int course, int topic, bool on);

/**
 * The topic of the open diagnostic's next question (PLACE.11), a pending re-assessment first
 * (PLACE.35), or nothing when none is open.
 */
std::optional<int> nextDiagnosticQuestion(const Profile &state);

/** The topic of the open diagnostic's pending re-assessment (PLACE.35), if any. */
std::optional<int> pendingReassessment(const Profile &state);

/** The topics credited: those with a schedule (GRAPH.12, without the floor). */
std::vector<bool> creditedTopics(const Profile &state);

/** The topics learned for graph purposes (GRAPH.12): credited, or on the mastery floor. */
std::vector<bool> learnedNow(const Profile &state);

/** The XP total (XP.22). */
int totalXp(const Profile &state);

} // namespace omalearn
