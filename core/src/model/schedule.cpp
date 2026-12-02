#include "omalearn/schedule.h"

#include <algorithm>
#include <cmath>

namespace omalearn {
namespace {

/** Memory at or below this is due (REP.10). */
constexpr double DUE_MEMORY = 0.5;

/** The interval at whole `reps` k (REP.8). */
double anchor(double k)
{
    if (k <= 1)
        return 1;
    if (k <= 5) {
        constexpr double ANCHORS[] = {7, 14, 30, 60};
        return ANCHORS[int(k) - 2];
    }
    return std::ldexp(60.0, int(k) - 5); // doubles for each unit beyond 5
}

/** Days from `last` to `now`; an event dated before `last` counts as no time passed. */
double daysSince(const Schedule &schedule, Day now)
{
    return std::max(0.0, now - schedule.last);
}

} // namespace

double repetitionInterval(double reps)
{
    // REP.8: 1 day at or below 1, geometric interpolation between anchors, no upper limit.
    if (reps <= 1)
        return 1;
    const double k = std::floor(reps);
    if (k == reps)
        return anchor(k);
    return anchor(k) * std::pow(anchor(k + 1) / anchor(k), reps - k);
}

double currentMemory(const Schedule &schedule, Day now)
{
    // REP.9
    return schedule.memory * std::pow(0.5, daysSince(schedule, now) / repetitionInterval(schedule.reps));
}

Day dueAt(const Schedule &schedule)
{
    // REP.10
    if (schedule.memory <= DUE_MEMORY)
        return schedule.last;
    return schedule.last + repetitionInterval(schedule.reps) * std::log2(schedule.memory / DUE_MEMORY);
}

bool isDue(const Schedule &schedule, Day now)
{
    return currentMemory(schedule, now) <= DUE_MEMORY; // REP.10, REP.11
}

double rawCredit(const RepetitionEvent &event)
{
    return event.passed ? event.q : -(1 - event.q); // REP.14
}

double earlyDiscount(double memory)
{
    // REP.15, REP.16: full when due or late, none at memory 1, straight-line between.
    return std::clamp((1 - memory) / (1 - DUE_MEMORY), 0.0, 1.0);
}

double overdueDecay(const Schedule &schedule, Day now)
{
    return std::max(1.0, daysSince(schedule, now) / repetitionInterval(schedule.reps)); // REP.17
}

Schedule applyCredit(const Schedule &schedule, Day time, bool passed, double raw, double speed)
{
    const double memory = currentMemory(schedule, time);
    const double credit = raw * earlyDiscount(memory);                       // REP.15, REP.16
    const double decay = passed ? 1.0 : overdueDecay(schedule, time);        // REP.17: fails only
    Schedule next;
    next.reps = std::max(0.0, schedule.reps + speed * decay * credit);       // REP.18, REP.19
    next.memory = std::clamp(memory + credit, 0.0, 1.0);                     // REP.20
    next.last = time;                                                        // REP.21
    return next;
}

Schedule applyEvent(const Schedule &schedule, const RepetitionEvent &event, double speed)
{
    return applyCredit(schedule, event.time, event.passed, rawCredit(event), speed); // REP.13
}

std::optional<Schedule> lessonSchedule(const RepetitionEvent &lesson, double speed)
{
    if (!lesson.passed)
        return std::nullopt; // REP.5
    return applyEvent(Schedule{0, 0, lesson.time}, lesson, speed); // REP.6
}

Schedule placedSchedule(double b, Day time)
{
    return Schedule{b, 1, time}; // PLACE.22: speed does not scale it
}

double masteryProgress(double reps)
{
    return std::clamp((reps - 1) / 4, 0.0, 1.0); // REP.27
}

double profileProgress(const std::optional<Schedule> &schedule, bool onMasteryFloor)
{
    if (onMasteryFloor)
        return 1; // REP.27, GRAPH.33
    return schedule ? masteryProgress(schedule->reps) : 0;
}

} // namespace omalearn
