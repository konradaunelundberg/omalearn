// XP: what each finished task is worth and gives, penalties for blown-off tasks, the learner's
// totals per local day, the quiz clocks' count, the daily goal, pace, the completion estimate,
// course progress and the weekly leagues. Specification: spec/method/xp.md (XP.3-33).
//
// Pure functions on values. Pass and fail of a task come from its own area and arrive as
// arguments (XP.12). Times are `Day`s counted from 1970-01-01 00:00 UTC, as the front ends give
// them; the learner's time zone arrives as `utcOffset`, in days (east positive), and turns a time
// into a local day number (XP.22).
#pragma once

#include "omalearn/schedule.h"

#include <optional>
#include <vector>

namespace omalearn {

// ---------------------------------------------------------------------------------------------
// Nominal XP (XP.4-8)

/** A review's nominal XP, any kind of review (XP.6). */
constexpr int REVIEW_NOMINAL_XP = 4;

/** A fact drill's XP, which is also its nominal (FACT.22). */
constexpr int FACT_DRILL_XP = 1;

/** A lesson attempt's nominal XP: 4 per KP (XP.5). Throws std::invalid_argument below 1 KP. */
int lessonNominalXp(int kpCount);

/**
 * The nominal XP of a quiz, retake, course exam, practice test (XP.7) or multistep (CONT.47):
 * 1.5 per question, halves up. Throws std::invalid_argument below 1 question.
 */
int quizNominalXp(int questions);

// ---------------------------------------------------------------------------------------------
// Bands and penalties (XP.9-17)

/** The kinds of finished task XP tells apart. */
enum class XpTaskKind {
    Lesson,
    Review,
    /** Original quizzes, retakes, course exams and their retakes (XP.7, XP.10, QUIZ.51). */
    Quiz,
    /** Has no pass or fail; counts as passed at a score of at least 0.8 (XP.10). */
    PracticeTest,
    /** Banded and penalised as a quiz (CONT.47). */
    Multistep,
    Diagnostic,
    FactDrill,
};

/** The six bands, best to worst (XP.9). */
enum class XpBand { Bonus, Full, Most, Little, Zero, Penalty };

/** One answer: right or wrong, and its answer time in seconds (XP.13). */
struct XpAnswer
{
    bool correct = false;
    double seconds = 0;
};

/** A wrong answer under 15 seconds (XP.13). A right answer never is. */
bool isRushed(const XpAnswer &answer);

/** A failed task holding at least 3 rushed answers (XP.14). A passed task never is. */
bool isBlownOff(bool passed, const std::vector<XpAnswer> &answers);

/**
 * The band of a finished lesson, review or assessment (XP.10), taking the first that applies:
 * blown off, passed with 0 / 1 / 2+ wrong, failed with at least half right, failed.
 */
XpBand xpBand(bool passed, int right, int wrong, bool blownOff);

/**
 * The award of a non-penalty band on nominal `nominal` (XP.11): 1.5, 1, 0.75, 0.25 or 0 times,
 * halves up. Throws std::invalid_argument for `Penalty`, which XP.15 and XP.16 price.
 */
int bandAward(XpBand band, int nominal);

/** What a learner carries between tasks for penalties (XP.15, XP.16). */
struct PenaltyState
{
    /** Blown-off tasks since the learner began, capped ones included (XP.16). */
    int blownOff = 0;
    /** Blown-off tasks in the current run; 0 when there is none (XP.15). */
    int run = 0;
};

/** One finished task, as XP sees it. */
struct FinishedTask
{
    XpTaskKind kind = XpTaskKind::Lesson;
    /** The task's nominal XP (XP.4); a diagnostic's and a fact drill's are worked out here. */
    int nominal = 0;
    /** Passed under its own area's rules; ignored for a practice test, diagnostic or drill. */
    bool passed = false;
    /** The answers given, in order; for a diagnostic, every question asked (XP.8). */
    std::vector<XpAnswer> answers;
    /** Assessment questions left unanswered when time ran out: wrong for the band (XP.10). */
    int unanswered = 0;
};

/** What a finished task gives (XP.3, XP.17). */
struct TaskXp
{
    int nominal = 0;
    /** The band; none for a diagnostic or fact drill (XP.8, FACT.22). */
    std::optional<XpBand> band;
    /** The XP applied, negative for a penalty. Settled once, never revised (XP.3). */
    int award = 0;
    bool blownOff = false;
    /** While the ramp caps the penalty, the full penalty it replaced (XP.17). */
    std::optional<int> fullPenalty;
};

/**
 * Settles a finished task's XP (XP.3) and moves the penalty state on: bands for lessons, reviews,
 * assessments and multisteps (XP.10, XP.11), penalties by run and ramp (XP.14-17), 1 per question
 * for a diagnostic (XP.8) and 1 for a fact drill (FACT.22), which leave the state alone (XP.15).
 */
TaskXp settleTaskXp(PenaltyState &state, const FinishedTask &task);

// ---------------------------------------------------------------------------------------------
// Totals, goal and pace (XP.22-27)

/** One finished task's award at the time it finished (XP.22). */
struct XpEntry
{
    Day at = 0;
    int award = 0;
    /** The task was a lesson attempt (XP.26). */
    bool lesson = false;
};

/** The local day number of `at` (XP.22): whole days since 1970-01-01 in local time. */
long long localDay(Day at, Day utcOffset);

/** The day of the week of a local day: 0 Monday to 6 Sunday. */
int weekday(long long localDay);

/** The sum of every award, penalties included; no floor (XP.22). */
int xpTotal(const std::vector<XpEntry> &entries);

/** The XP of one local day: the awards of tasks finished on it (XP.22). */
int dayXp(const std::vector<XpEntry> &entries, long long day, Day utcOffset);

/** An XP clock's reading: the sum of the positive awards given (XP.23). */
int clockXp(const std::vector<int> &awards);

/** The daily goal of a learner who never set one (XP.24). */
constexpr int DEFAULT_DAILY_GOAL = 40;

/** The daily goal in force: the one set, else 40 (XP.24). */
int dailyGoal(std::optional<int> setGoal);

/** A requested goal if it is a whole number of XP from 1 up, else nothing: refused (XP.24). */
std::optional<int> acceptDailyGoal(double requested);

/** Whether a local day's XP meets the goal (XP.24). Changes nothing else. */
bool goalMet(int dayXp, int goal);

/** The pace span and the pace (XP.25). */
struct Pace
{
    /** First and last (today) local day of the span. */
    long long first = 0;
    long long last = 0;
    /** Days and Monday-to-Friday days in the span. */
    int days = 0;
    int weekdays = 0;
    /** XP of the span, net (XP.22). */
    int xp = 0;
    /** `xp` over `weekdays`, at least 1. */
    double perWeekday = 0;
};

/**
 * Pace at `now` (XP.25): the 28 local days ending today, or from the local day of the first
 * finished task when that is later. Without any finished task the span is today alone.
 */
Pace pace(const std::vector<XpEntry> &entries, Day now, Day utcOffset);

/**
 * The XP still needed before the completion estimate's ratio (XP.26): the lesson nominal of every
 * unlearned topic, given by its KP count, and the nominal of every unpassed required multistep,
 * given by its question count (CONT.47, CONT.49).
 */
int remainingNominalXp(const std::vector<int> &unlearnedKpCounts, const std::vector<int> &unpassedMultistepQuestions);

/**
 * The estimated completion local day (XP.26): today plus R / D rounded up, R the remaining nominal
 * times the pace span's positive awards over its positive lesson awards (2 without any), D the
 * span's XP over its days. Nothing when D is at or below 0.
 */
std::optional<long long> completionDay(const std::vector<XpEntry> &entries, Day now, Day utcOffset, int remainingNominal);

/**
 * Course progress (XP.27): learned topics plus passed required multisteps over all topics plus
 * required multisteps. 0 for an empty course.
 */
double courseProgress(int learnedTopics, int topics, int passedRequired = 0, int required = 0);

// ---------------------------------------------------------------------------------------------
// Weekly leagues (XP.29-33). They only rank XP already earned (XP.33).

/** A learner's league state (XP.29, XP.30): a new learner takes part, in tier 1. */
struct LeagueStanding
{
    int tier = 1;
    /** Opting out keeps the tier for a return (XP.29). */
    bool optedOut = false;
};

/** The members of tier `tier`'s league: the learners taking part in that tier (XP.29, XP.30). */
std::vector<int> leagueMembers(const std::vector<LeagueStanding> &learners, int tier);

/** The Monday of the week holding a local day (XP.31). */
long long weekStart(long long localDay);

/** The week XP of the week starting on local Monday `monday`: net of penalties (XP.31). */
int weekXp(const std::vector<XpEntry> &entries, long long monday, Day utcOffset);

/** One leaderboard line (XP.31): a member's index, week XP and rank (1 + members with more). */
struct LeaderboardRow
{
    int member = 0;
    int weekXp = 0;
    int rank = 0;
};

/** The leaderboard of a league from its members' week XP: highest first, ties in given order (XP.31). */
std::vector<LeaderboardRow> leaderboard(const std::vector<int> &weekXp);

/** Whether the week starting on local Monday `monday` has ended for a member at `now` (XP.32). */
bool weekEnded(long long monday, Day now, Day utcOffset);

/**
 * Settles a league of tier `tier` from its members' week XP (XP.32): each member's new tier, in
 * the given order. Throws std::invalid_argument when `tier` < 1.
 */
std::vector<int> settleLeague(int tier, const std::vector<int> &weekXp);

} // namespace omalearn
