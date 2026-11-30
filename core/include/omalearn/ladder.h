// The interval ladder: the default memory model. Specification: docs/models/memory.md.
//
// Each successful review moves a topic one rung up (less if it was early or partial),
// each failure one rung down, and a rung's review interval is a fixed multiple of the
// one below. Retrievability falls exponentially and is 0.9 one interval after a review.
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
};

inline constexpr LadderParams LADDER_DEFAULTS{};

/** The ladder model. Its states are `LadderState`. */
std::shared_ptr<const MemoryModel> createLadderMemory(const LadderParams &params = LadderParams());

} // namespace omalearn
