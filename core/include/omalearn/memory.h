// Memory: how well a learner can retrieve a topic now, and how each review changes that.
// Specification: docs/models/memory.md.
#pragma once

#include <nlohmann/json.hpp>

#include <memory>
#include <optional>
#include <variant>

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

/** The state the interval ladder (ladder.h) keeps per topic. */
struct LadderState
{
    /** Position on the ladder; fractional after partial reviews. */
    double rung = 0;
    Day last = 0;
    /** Recent lapses, 0 to 2: each cuts the topic's implicit share; a clean explicit pass removes one. */
    std::optional<int> lapses;

    /** `{rung, last}` plus `lapses` when present, as the reference serialises it. */
    json toJson() const;
    static LadderState fromJson(const json &in);
};

/** The state FSRS-6 (fsrs.h) keeps per topic. */
struct FsrsState
{
    /** Days for retrievability to fall from 1 to 0.9. */
    double stability = 0;
    /** 1 (easy) to 10 (hard). */
    double difficulty = 0;
    /** When retrievability was last 1, or would have been, after a partial review. */
    Day last = 0;
    /** Recent lapses, 0 to 2, as for the ladder. */
    std::optional<int> lapses;

    /** `{model: "fsrs", stability, difficulty, last}` plus `lapses` when present. */
    json toJson() const;
    static FsrsState fromJson(const json &in);
};

/** One topic's memory state: the state of whichever memory model the engine uses. */
using MemoryState = std::variant<LadderState, FsrsState>;

json memoryStateToJson(const MemoryState &state);
/** A ladder state unless the object says `"model": "fsrs"`. */
MemoryState memoryStateFromJson(const json &json);

/**
 * A memory model keeps one state per learner and topic. Every model must make sense of
 * a review of fractional weight, because most practice a topic gets is indirect:
 * weight 0 changes nothing, weight 1 is an ordinary review. A model given another
 * model's state throws std::bad_variant_access.
 */
class MemoryModel
{
public:
    virtual ~MemoryModel() = default;
    /** The state right after a topic has first been learned. */
    virtual MemoryState initial(PassGrade grade, Day now) const = 0;
    /**
     * The state of a topic taken as already known without having been taught here (the
     * course assumes it, or a diagnostic placed the learner past it). `days` is how long
     * the memory is trusted to last: the time for retrievability to fall to 0.9.
     */
    virtual MemoryState established(Day now, double days) const = 0;
    /** A passed review. `weight` in [0, 1] is the share of the topic that was exercised. */
    virtual MemoryState review(const MemoryState &state, Day now, PassGrade grade, double weight) const = 0;
    /** A failed review of this topic, after which the learner has seen it again. */
    virtual MemoryState lapse(const MemoryState &state, Day now) const = 0;
    /**
     * Evidence that the memory is weaker than believed, without any practice of it: a
     * failure on something this topic depends on. `weight` in [0, 1] is how much of
     * such a failure applies here.
     */
    virtual MemoryState weaken(const MemoryState &state, Day now, double weight) const = 0;
    /** Probability in (0, 1] that the topic can be retrieved at `now`. */
    virtual double retrievability(const MemoryState &state, Day now) const = 0;
    /** The time at which retrievability will have fallen to `target`. */
    virtual Day dueAt(const MemoryState &state, double target) const = 0;
    /**
     * How much of an implicit review this topic can absorb, in [0, 1]. Topics a learner
     * finds hard get less out of indirect practice and need to be reviewed directly.
     */
    virtual double implicitShare(const MemoryState &state) const = 0;
};

} // namespace omalearn
