// The interval ladder: the engine's memory model. Specification: docs/models/memory.md.
//
// Each successful review moves a topic one rung up (less if it was early or partial),
// each failure one rung down, and a rung's review interval is a fixed multiple of the
// one below. Retrievability falls exponentially and is 0.9 one interval after a review.
// Most practice a topic gets is indirect, so a review has a weight: 0 changes nothing,
// 1 is an ordinary review.
#pragma once

#include "omalearn/memory.h"

namespace omalearn {

struct LadderParams
{
    /** Interval of the lowest rung, in days. */
    double firstInterval = 2;
    /** Each rung's interval is this many times the one below. */
    double ratio = 3;
    /** How much of the implicit share each recent lapse removes (0: implicit credit never cut). */
    double lapseCut = 0.5;
    /**
     * After a lapse, the share of the rungs above the lowest that is kept, so the interval
     * becomes lowest * (before / lowest)^lapseKeep. Relearning is faster than learning
     * (Ebbinghaus's savings), but only a little faster: in FSRS fitted to millions of
     * Anki reviews, stability after a lapse grows with about the 0.3 power of the
     * stability before it. A forgotten 162-day topic comes back after about 3 days, not 54.
     */
    double lapseKeep = 0.3;
};

inline constexpr LadderParams LADDER_DEFAULTS{};

class Ladder
{
public:
    explicit Ladder(const LadderParams &params = LadderParams()) : params(params) {}

    /** The state right after a topic has first been learned. */
    MemoryState initial(PassGrade grade, Day now) const;
    /**
     * The state of a topic taken as already known without having been taught here (the
     * course assumes it, or a diagnostic placed the learner past it). `days` is how long
     * the memory is trusted to last: the time for retrievability to fall to 0.9.
     */
    MemoryState established(Day now, double days) const;
    /** A passed review. `weight` in [0, 1] is the share of the topic that was exercised. */
    MemoryState review(const MemoryState &state, Day now, PassGrade grade, double weight) const;
    /**
     * A failed review of this topic, after which the learner has seen it again. The rung
     * falls to keep `lapseKeep` of its height above the lowest rung.
     */
    MemoryState lapse(const MemoryState &state, Day now) const;
    /**
     * Evidence that the memory is weaker than believed, without any practice of it: a
     * failure on something this topic depends on. `weight` in [0, 1] is how much of
     * such a failure applies here.
     */
    MemoryState weaken(const MemoryState &state, Day now, double weight) const;
    /** Probability in (0, 1] that the topic can be retrieved at `now`. */
    double retrievability(const MemoryState &state, Day now) const;
    /** The time at which retrievability will have fallen to `target`. */
    Day dueAt(const MemoryState &state, double target) const;
    /**
     * How much of an implicit review this topic can absorb, in [0, 1]. Topics a learner
     * finds hard get less out of indirect practice and need to be reviewed directly.
     */
    double implicitShare(const MemoryState &state) const;

private:
    double interval(double rung) const;
    double ageAt(double r, double rung) const;

    LadderParams params;
};

} // namespace omalearn
