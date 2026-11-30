// FSRS-6, the Free Spaced Repetition Scheduler (open-spaced-repetition, MIT), as a second
// memory model behind the same interface as the ladder. Specification: docs/models/memory.md.
//
// A memory has a stability S (days for retrievability to fall to 0.9) and a difficulty D
// (1-10). Retrievability follows a power curve, R(t) = (1 + f t / S)^-w20.
#pragma once

#include "omalearn/memory.h"

#include <array>

namespace omalearn {

/** The FSRS ratings. Pass grades map to them one to one; a lapse is `again`. */
namespace FSRS_RATING {
constexpr int again = 1;
constexpr int hard = 2;
constexpr int good = 3;
constexpr int easy = 4;
} // namespace FSRS_RATING

/** The rating FSRS is told for a passed review: hard, good and easy map to themselves. */
int fsrsRating(PassGrade grade);

struct FsrsParams
{
    /** w0..w20: the FSRS-6 defaults of fsrs-rs, py-fsrs 6 and ts-fsrs 5. */
    std::array<double, 21> w{0.212,  1.2931, 2.3065, 8.2956, 6.4133, 0.8334, 3.0194,
                             0.001,  1.8722, 0.1666, 0.796,  1.4835, 0.0614, 0.2629,
                             1.6483, 0.6014, 1.8729, 0.5425, 0.0912, 0.0658, 0.1542};
    /** As the ladder's: how much of the implicit share each recent lapse removes. */
    double lapseCut = 0.5;
};

inline const FsrsParams FSRS_DEFAULTS{};

constexpr double FSRS_MIN_STABILITY = 0.001;
constexpr double FSRS_MAX_STABILITY = 36500;

/** The plain FSRS-6 formulas, for one full-weight review, as the reference states them. */
class FsrsFormulas
{
public:
    explicit FsrsFormulas(const std::array<double, 21> &w);

    double retrievability(double elapsedDays, double stability) const;
    /** Days after a review at which retrievability falls to `target` (unclamped). */
    double interval(double stability, double target) const;
    double initialStability(int rating) const;
    /** D0, clamped to [1, 10] as for a new card. */
    double initialDifficulty(int rating) const;
    double nextDifficulty(double difficulty, int rating) const;
    /**
     * Stability after a review `elapsedDays` after the last, rated `rating`: the
     * short-term formula within a day, else the recall or forget formula; clamped.
     */
    double nextStability(double difficulty, double stability, double elapsedDays, int rating) const;

private:
    double rawInitialDifficulty(int rating) const;

    std::array<double, 21> w;
    double decay;
    double factor;
};

/** The FSRS-6 model. Its states are `FsrsState`. */
std::shared_ptr<const MemoryModel> createFsrsMemory(const FsrsParams &params = FsrsParams());

} // namespace omalearn
