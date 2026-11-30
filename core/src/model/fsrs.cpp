// FSRS-6, ported from ~/Work/minne/src/fsrs.cpp (MIT) and checked against py-fsrs 6.3.4.
// Fixed against minne: mean reversion pulls towards the unclamped D0(easy), as the
// reference does. Specification and the engine's adaptations: docs/models/memory.md.
#include "omalearn/fsrs.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace omalearn {

int fsrsRating(PassGrade grade)
{
    switch (grade) {
    case GRADE::hard: return FSRS_RATING::hard;
    case GRADE::good: return FSRS_RATING::good;
    case GRADE::easy: return FSRS_RATING::easy;
    }
    throw std::range_error("not a pass grade: " + std::to_string(grade));
}

// --- The formulas ----------------------------------------------------------------------

FsrsFormulas::FsrsFormulas(const std::array<double, 21> &weights) : w(weights)
{
    decay = -w[20];
    factor = std::pow(0.9, 1.0 / decay) - 1.0;
}

double FsrsFormulas::retrievability(double elapsedDays, double stability) const
{
    return std::pow(1.0 + factor * std::max(0.0, elapsedDays) / stability, decay);
}

double FsrsFormulas::interval(double stability, double target) const
{
    return stability / factor * (std::pow(target, 1.0 / decay) - 1.0);
}

double FsrsFormulas::initialStability(int rating) const
{
    return std::max(w[static_cast<std::size_t>(rating - 1)], FSRS_MIN_STABILITY);
}

double FsrsFormulas::rawInitialDifficulty(int rating) const
{
    return w[4] - std::exp(w[5] * (rating - 1)) + 1.0;
}

double FsrsFormulas::initialDifficulty(int rating) const
{
    return std::clamp(rawInitialDifficulty(rating), 1.0, 10.0);
}

double FsrsFormulas::nextDifficulty(double d, int rating) const
{
    const double delta = -w[6] * (rating - 3);
    // Linear damping keeps difficulty from saturating at 10.
    const double damped = d + delta * (10.0 - d) / 9.0;
    // Mean reversion towards D0(easy), unclamped, as fsrs-rs and ts-fsrs do.
    const double reverted = w[7] * rawInitialDifficulty(FSRS_RATING::easy) + (1.0 - w[7]) * damped;
    return std::clamp(reverted, 1.0, 10.0);
}

double FsrsFormulas::nextStability(double d, double s, double elapsedDays, int rating) const
{
    double next = 0;
    if (elapsedDays < 1.0) {
        // Same-day review: the short-term formula.
        double increase = std::exp(w[17] * (rating - 3 + w[18])) * std::pow(s, -w[19]);
        if (rating >= FSRS_RATING::hard)
            increase = std::max(increase, 1.0);
        next = s * increase;
    } else if (rating == FSRS_RATING::again) {
        const double r = retrievability(elapsedDays, s);
        const double longTerm =
            w[11] * std::pow(d, -w[12]) * (std::pow(s + 1.0, w[13]) - 1.0) * std::exp(w[14] * (1.0 - r));
        next = std::min(longTerm, s / std::exp(w[17] * w[18]));
    } else {
        const double r = retrievability(elapsedDays, s);
        const double hard = rating == FSRS_RATING::hard ? w[15] : 1.0;
        const double easy = rating == FSRS_RATING::easy ? w[16] : 1.0;
        next = s * (1.0 + std::exp(w[8]) * (11.0 - d) * std::pow(s, -w[9]) * (std::exp(w[10] * (1.0 - r)) - 1.0)
                              * hard * easy);
    }
    return std::clamp(next, FSRS_MIN_STABILITY, FSRS_MAX_STABILITY);
}

// --- The memory model ------------------------------------------------------------------

namespace {

const int MAX_LAPSES = 2;

class FsrsMemory final : public MemoryModel
{
public:
    explicit FsrsMemory(const FsrsParams &params) : params(params), f(params.w) {}

    MemoryState initial(PassGrade grade, Day now) const override
    {
        const int rating = fsrsRating(grade);
        return FsrsState{f.initialStability(rating), f.initialDifficulty(rating), now, std::nullopt};
    }

    MemoryState established(Day now, double days) const override
    {
        // Stability is by definition the time for retrievability to fall to 0.9.
        return FsrsState{std::clamp(days, FSRS_MIN_STABILITY, FSRS_MAX_STABILITY),
                         f.initialDifficulty(FSRS_RATING::good), now, std::nullopt};
    }

    MemoryState review(const MemoryState &memory, Day now, PassGrade grade, double weight) const override
    {
        const FsrsState &state = std::get<FsrsState>(memory);
        if (weight == 0)
            return state;
        const int rating = fsrsRating(grade);
        const double fullS = f.nextStability(state.difficulty, state.stability, now - state.last, rating);
        const double fullD = f.nextDifficulty(state.difficulty, rating);
        // A partial review moves stability geometrically and difficulty linearly the
        // share `weight` of the way, and refreshes that share of what was forgotten.
        const double stability = state.stability * std::pow(fullS / state.stability, weight);
        const double difficulty = state.difficulty + weight * (fullD - state.difficulty);
        const double before = f.retrievability(now - state.last, state.stability);
        const double after = before + weight * (1 - before);
        std::optional<int> lapses = state.lapses;
        if (weight >= 1 && lapses && *lapses != 0)
            lapses = std::max(*lapses - 1, 0);
        if (lapses && *lapses == 0)
            lapses.reset();
        return FsrsState{stability, difficulty, now - f.interval(stability, after), lapses};
    }

    MemoryState lapse(const MemoryState &memory, Day now) const override
    {
        const FsrsState &state = std::get<FsrsState>(memory);
        return FsrsState{f.nextStability(state.difficulty, state.stability, now - state.last, FSRS_RATING::again),
                         f.nextDifficulty(state.difficulty, FSRS_RATING::again), now,
                         std::min(state.lapses.value_or(0) + 1, MAX_LAPSES)};
    }

    MemoryState weaken(const MemoryState &memory, Day now, double weight) const override
    {
        const FsrsState &state = std::get<FsrsState>(memory);
        if (weight == 0)
            return state;
        // The share `weight` of the way (geometrically) to what a lapse would leave;
        // nothing was practised, so the time of the last review stands.
        const double failed =
            f.nextStability(state.difficulty, state.stability, now - state.last, FSRS_RATING::again);
        return FsrsState{state.stability * std::pow(failed / state.stability, weight), state.difficulty, state.last,
                         state.lapses};
    }

    double retrievability(const MemoryState &memory, Day now) const override
    {
        const FsrsState &state = std::get<FsrsState>(memory);
        return f.retrievability(now - state.last, state.stability);
    }

    Day dueAt(const MemoryState &memory, double target) const override
    {
        const FsrsState &state = std::get<FsrsState>(memory);
        return state.last + f.interval(state.stability, target);
    }

    double implicitShare(const MemoryState &memory) const override
    {
        const FsrsState &state = std::get<FsrsState>(memory);
        return std::max(1 - params.lapseCut * state.lapses.value_or(0), 0.0);
    }

private:
    FsrsParams params;
    FsrsFormulas f;
};

} // namespace

std::shared_ptr<const MemoryModel> createFsrsMemory(const FsrsParams &params)
{
    return std::make_shared<FsrsMemory>(params);
}

} // namespace omalearn
