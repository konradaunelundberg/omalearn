// The learner reducer: one learner's whole state on the enrolled course, and one pure
// `apply(state, event)` that moves it on by one event. It combines the method modules (schedule,
// flow, speed, taskrun, xp, placement, remediation, quiz, menu) and decides nothing they do not;
// what it adds is the order in which their rules meet (SPEED.18, REM.16, PLACE.29, QUIZ.31,
// REM.31) and the facts they read of each other.
//
// Pure: times are days and arrive in the events, as does every seed. Only the enrolled course's
// graph is learned in yet; reviews and quizzes across graphs come later. Topics are indices into
// the course's `Graph::topics`.
#pragma once

#include "omalearn/flow.h"
#include "omalearn/graph.h"
#include "omalearn/menu.h"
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

/** The enrolled course as the reducer reads it; never changed by an event. */
struct ProfileCourse
{
    Graph graph;
    /** `effectiveWeights(graph)` (FIRE.6). */
    LinkRows weights;
    /** The course's own topics, as the course lists them (GRAPH.31, PLACE.6). */
    std::vector<int> topics;
    /** The mastery floor (GRAPH.33); it and every ancestor of it are on the floor. */
    std::vector<int> masteryFloor;
    /** The course's multisteps in course order (CONT.30, CONT.35); empty when it has none. */
    std::vector<MultistepDef> multisteps;
};

/** Builds the course the reducer reads, with its effective weights. */
std::shared_ptr<const ProfileCourse> profileCourse(Graph graph, std::vector<int> topics, std::vector<int> masteryFloor,
                                                   std::vector<MultistepDef> multisteps = {});

/** A first diagnostic in progress (PLACE.4-12, PLACE.33): its scope, its pool and the answers so far. */
struct OpenDiagnostic
{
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

/** One learner's state on the enrolled course. Every vector by topic is indexed like the graph's topics. */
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
};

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

/** The owed first diagnostic is started (PLACE.4, PLACE.5). */
struct DiagnosticStarted
{
    Day at = 0;
};

/** The open diagnostic's question on `answer.topic` was answered at `at` (PLACE.15). */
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

using ProfileEvent =
    std::variant<QuestionAsked, LessonFinished, ReviewFinished, TaskStarted, TaskAnswered, DiagnosticStarted,
                 DiagnosticAnswered, DiagnosticEnded, QuizStarted, QuizAnswered, QuizEnded, RecordedQuiz,
                 MultistepStarted, MultistepAnswered, MenuAsked, GoalSet, LeaguesChosen, LeagueSettled>;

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

/** The topic of the open diagnostic's next question (PLACE.11), or nothing when none is open. */
std::optional<int> nextDiagnosticQuestion(const Profile &state);

/** The topics credited: those with a schedule (GRAPH.12, without the floor). */
std::vector<bool> creditedTopics(const Profile &state);

/** The topics learned for graph purposes (GRAPH.12): credited, or on the mastery floor. */
std::vector<bool> learnedNow(const Profile &state);

/** The XP total (XP.22). */
int totalXp(const Profile &state);

} // namespace omalearn
