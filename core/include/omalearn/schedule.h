// The per-topic repetition schedule: how long to wait, how much is remembered, when a topic
// is due, and how one repetition event changes it. Specification: spec/method/repetition.md
// (REP.4-27) and the placement start state (PLACE.22).
//
// Pure functions on values. Where an event comes from (lesson, review, quiz, multistep answer,
// implicit flow) and the learner's speed are decided elsewhere and arrive as arguments.
#pragma once

#include <optional>

namespace omalearn {

/** A point in time, in days. Fractions are parts of a day. Any fixed origin will do. */
using Day = double;

/** Memory at or below this is due (REP.10). */
inline constexpr double DUE_MEMORY = 0.5;

/** One learner's schedule on one topic (REP.4). A topic without one is never due (REP.5). */
struct Schedule
{
    /** Successful, well-timed repetitions built up; real, at least 0. */
    double reps = 0;
    /** Recall at `last`, in [0, 1]. */
    double memory = 0;
    /** Time of the most recent repetition event on the topic. */
    Day last = 0;
};

/**
 * One repetition event on a topic (REP.12): its time, pass or fail, and `q`, the fraction of
 * its questions answered correctly. Nothing else (time taken, reference use) is an input.
 */
struct RepetitionEvent
{
    Day time = 0;
    bool passed = false;
    double q = 0;
};

/** The ideal wait in days at `reps` (REP.8): 1, 7, 14, 30, 60 at 1..5, doubling after. */
double repetitionInterval(double reps);

/** Recall at `now` (REP.9): halves every interval from `last`. */
double currentMemory(const Schedule &schedule, Day now);

/** When the topic becomes due (REP.10): `last` if memory is already at or below 0.5. */
Day dueAt(const Schedule &schedule);

/** Whether the topic is due at `now` (REP.10): current memory at or below 0.5. */
bool isDue(const Schedule &schedule, Day now);

/** The raw credit of an event (REP.14): `q` on a pass, −(1 − `q`) on a fail. */
double rawCredit(const RepetitionEvent &event);

/** The share of raw credit an event counts for at current memory `memory` (REP.15, REP.16). */
double earlyDiscount(double memory);

/** The overdue factor at `now` (REP.17): max(1, days since `last` / interval). */
double overdueDecay(const Schedule &schedule, Day now);

/**
 * Applies one event with an already-known raw credit (REP.15-21). `passed` decides whether
 * `decay` applies; `speed` is the learner's speed on the topic (REP.18, REP.19). Implicit
 * events (weighted raw credit) use this directly.
 */
Schedule applyCredit(const Schedule &schedule, Day time, bool passed, double rawCredit, double speed);

/** Applies one repetition event (REP.13-21). */
Schedule applyEvent(const Schedule &schedule, const RepetitionEvent &event, double speed);

/**
 * The schedule a lesson creates on a topic with none (REP.5, REP.6): the first event on
 * `reps` 0, `memory` 0. A failed lesson creates none.
 */
std::optional<Schedule> lessonSchedule(const RepetitionEvent &lesson, double speed);

/** The schedule of a topic a diagnostic credits with `reps` `b`, ending at `time` (PLACE.22). */
Schedule placedSchedule(double b, Day time);

/** Progress from baseline to full mastery at `reps` (REP.27): (reps − 1) / 4 within 0..1. */
double masteryProgress(double reps);

/**
 * The knowledge profile's shading of a topic (REP.27): 1 on the enrolled course's mastery
 * floor, else the schedule's progress, 0 without a schedule.
 */
double profileProgress(const std::optional<Schedule> &schedule, bool onMasteryFloor);

} // namespace omalearn
