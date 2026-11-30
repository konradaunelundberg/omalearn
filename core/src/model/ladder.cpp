#include "omalearn/ladder.h"


#include <algorithm>
#include <cmath>
#include <limits>

namespace omalearn {
namespace {

const double LOG_TARGET = std::log(0.9);
/** However often a topic is failed, its interval does not shrink below this rung's. */
const double LOWEST_RUNG = -1;
const int MAX_LAPSES = 2;

/** Where a newly learned topic starts, by how well the lesson went. */
double firstRung(PassGrade grade)
{
    switch (grade) {
    case GRADE::hard: return -0.5;
    case GRADE::good: return 0;
    case GRADE::easy: return 1;
    }
    return std::numeric_limits<double>::quiet_NaN();
}

/** How many rungs a full, on-time review climbs, by how well it went. */
double stepFor(PassGrade grade)
{
    switch (grade) {
    case GRADE::hard: return 0.6;
    case GRADE::good: return 1;
    case GRADE::easy: return 1.3;
    }
    return std::numeric_limits<double>::quiet_NaN();
}

} // namespace

double Ladder::interval(double rung) const
{
    return params.firstInterval * std::pow(params.ratio, rung);
}

double Ladder::ageAt(double r, double rung) const
{
    return (interval(rung) * std::log(r)) / LOG_TARGET;
}

MemoryState Ladder::initial(PassGrade grade, Day now) const
{
    return MemoryState{firstRung(grade), now, std::nullopt};
}

MemoryState Ladder::established(Day now, double days) const
{
    return MemoryState{std::log(days / params.firstInterval) / std::log(params.ratio), now, std::nullopt};
}

MemoryState Ladder::review(const MemoryState &state, Day now, PassGrade grade, double weight) const
{
    if (weight == 0)
        return state;
    const double before = retrievability(state, now);
    // A share `weight` of what has been forgotten is refreshed.
    const double after = before + weight * (1 - before);
    // A review counts in proportion to how much of the interval has passed.
    const double earned = std::min(1.0, (now - state.last) / interval(state.rung));
    const double rung = state.rung + weight * earned * stepFor(grade);
    std::optional<int> lapses = state.lapses;
    if (weight >= 1 && lapses && *lapses != 0)
        lapses = std::max(*lapses - 1, 0);
    // A count of zero is not kept, so a topic with no recent lapses has no such field.
    if (lapses && *lapses == 0)
        lapses.reset();
    return MemoryState{rung, now - ageAt(after, rung), lapses};
}

MemoryState Ladder::lapse(const MemoryState &state, Day now) const
{
    const double rung = LOWEST_RUNG + params.lapseKeep * std::max(state.rung - LOWEST_RUNG, 0.0);
    return MemoryState{rung, now, std::min(state.lapses.value_or(0) + 1, MAX_LAPSES)};
}

MemoryState Ladder::weaken(const MemoryState &state, Day, double weight) const
{
    if (weight == 0)
        return state;
    return MemoryState{std::max(state.rung - weight, LOWEST_RUNG), state.last, state.lapses};
}

// Retrievability falls exponentially and is 0.9 one interval after a review.
double Ladder::retrievability(const MemoryState &state, Day now) const
{
    return std::exp((LOG_TARGET * std::max(now - state.last, 0.0)) / interval(state.rung));
}

Day Ladder::dueAt(const MemoryState &state, double target) const
{
    return state.last + ageAt(target, state.rung);
}

double Ladder::implicitShare(const MemoryState &state) const
{
    return std::max(1 - params.lapseCut * state.lapses.value_or(0), 0.0);
}

} // namespace omalearn
