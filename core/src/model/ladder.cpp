#include "omalearn/ladder.h"

#include "omalearn/jsnumber.h"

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
    // Not a pass grade: the reference's table lookup gives a non-number here.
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

class LadderMemory final : public MemoryModel
{
public:
    explicit LadderMemory(const LadderParams &params) : params(params) {}

    MemoryState initial(PassGrade grade, Day now) const override
    {
        return LadderState{firstRung(grade), now, std::nullopt};
    }

    MemoryState established(Day now, double days) const override
    {
        return LadderState{std::log(days / params.firstInterval) / std::log(params.ratio), now, std::nullopt};
    }

    MemoryState review(const MemoryState &memory, Day now, PassGrade grade, double weight) const override
    {
        const LadderState &state = std::get<LadderState>(memory);
        if (weight == 0)
            return state;
        const double before = recall(state, now);
        // A share `weight` of what has been forgotten is refreshed.
        const double after = before + weight * (1 - before);
        // A review counts in proportion to how much of the interval has passed.
        const double earned = jsMin(1, (now - state.last) / interval(state.rung));
        const double rung = state.rung + weight * earned * stepFor(grade);
        std::optional<int> lapses = state.lapses;
        if (weight >= 1 && lapses && *lapses != 0)
            lapses = std::max(*lapses - 1, 0);
        // A count of zero is not kept, so a topic with no recent lapses has no such field.
        if (lapses && *lapses == 0)
            lapses.reset();
        return LadderState{rung, now - ageAt(after, rung), lapses};
    }

    MemoryState lapse(const MemoryState &memory, Day now) const override
    {
        const LadderState &state = std::get<LadderState>(memory);
        return LadderState{jsMax(state.rung - 1, LOWEST_RUNG), now,
                           std::min(state.lapses.value_or(0) + 1, MAX_LAPSES)};
    }

    MemoryState weaken(const MemoryState &memory, Day, double weight) const override
    {
        const LadderState &state = std::get<LadderState>(memory);
        if (weight == 0)
            return state;
        return LadderState{jsMax(state.rung - weight, LOWEST_RUNG), state.last, state.lapses};
    }

    double retrievability(const MemoryState &memory, Day now) const override
    {
        return recall(std::get<LadderState>(memory), now);
    }

    Day dueAt(const MemoryState &memory, double target) const override
    {
        const LadderState &state = std::get<LadderState>(memory);
        return state.last + ageAt(target, state.rung);
    }

    double implicitShare(const MemoryState &memory) const override
    {
        const LadderState &state = std::get<LadderState>(memory);
        return jsMax(1 - params.lapseCut * state.lapses.value_or(0), 0);
    }

private:
    double interval(double rung) const { return params.firstInterval * std::pow(params.ratio, rung); }

    // Retrievability falls exponentially and is 0.9 one interval after a review.
    double recall(const LadderState &state, Day now) const
    {
        return std::exp((LOG_TARGET * jsMax(now - state.last, 0)) / interval(state.rung));
    }

    double ageAt(double r, double rung) const { return (interval(rung) * std::log(r)) / LOG_TARGET; }

    LadderParams params;
};

} // namespace

std::shared_ptr<const MemoryModel> createLadderMemory(const LadderParams &params)
{
    return std::make_shared<LadderMemory>(params);
}

} // namespace omalearn
