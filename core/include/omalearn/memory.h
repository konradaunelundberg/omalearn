// Memory: how well a learner can retrieve a topic now. The model is the interval ladder
// (ladder.h); this header holds the types it shares with the rest of the engine.
// Specification: docs/models/memory.md.
#pragma once

#include <nlohmann/json.hpp>

#include <optional>

namespace omalearn {

using json = nlohmann::json;

/** A point in time, in days. Fractions are parts of a day. Any fixed origin will do. */
using Day = double;

/** How a review went. The numbers follow the usual 1-4 spaced-repetition scale. */
namespace GRADE {
constexpr int again = 1;
constexpr int hard = 2;
constexpr int good = 3;
constexpr int easy = 4;
} // namespace GRADE
using Grade = int;
/** A grade for a review that was passed (hard, good or easy). A failed review is a lapse, not a grade. */
using PassGrade = int;

/** What the ladder keeps per learner and topic. */
struct MemoryState
{
    /** Position on the ladder; fractional after partial reviews. */
    double rung = 0;
    /** When retrievability was last 1. */
    Day last = 0;
    /** Recent lapses, 0 to 2: each cuts the topic's implicit share; a clean explicit pass removes one. */
    std::optional<int> lapses;
};

} // namespace omalearn
