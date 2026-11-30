// FSRS-6: the formulas against the reference, and the engine's adaptation of them.
//
// Reference values come from py-fsrs 6.3.4 (open-spaced-repetition, the FSRS-6 default
// 21 parameters), run with no learning steps and no fuzzing, reviews on whole-day gaps:
//   Scheduler(learning_steps=(), relearning_steps=(), enable_fuzzing=False)
// and review_card(card, Rating(r), review_datetime=t) for each (rating, gap) below.
#include "support.h"

#include <omalearn/fsrs.h>
#include <omalearn/engine.h>
#include <omalearn/ladder.h>
#include <omalearn/rng.h>

#include <limits>

using namespace omalearn;
using namespace testing;

namespace {

struct Step
{
    int rating;
    double gap;
    double stability;
    double difficulty;
};

struct Sequence
{
    const char *name;
    std::vector<Step> steps;
};

const std::vector<Sequence> REFERENCE = {
    {"good-run", {{3, 0, 2.3065, 2.118103970459016}, {3, 3, 13.826903694354568, 2.111214235785395},
                  {3, 10, 47.45203372847688, 2.1043313908464483}, {3, 30, 132.16821320033708, 2.0974554287524403}}},
    {"easy-hard", {{4, 0, 8.2956, 1.0}, {2, 5, 21.188393337448307, 4.010608969296839},
                   {3, 2, 27.46940866954098, 4.00182672962438}, {4, 20, 115.7779432747514, 1.9827451068360853}}},
    {"lapse", {{3, 0, 2.3065, 2.118103970459016}, {3, 4, 16.17726320265468, 2.111214235785395},
               {1, 15, 1.8422515217105582, 7.392238132342694}, {3, 1, 3.8717975145023042, 7.38007426350719},
               {3, 6, 11.981043483185259, 7.3679225585405215}}},
    {"again-first", {{1, 0, 0.212, 6.4133}, {2, 1, 1.219217274379578, 7.604209769076838},
                     {3, 3, 5.051299363917064, 7.5918339286046}}},
};

/** Agreement with the reference: Python's and the C library's pow and exp may differ in the last bit. */
bool near(double actual, double expected)
{
    return std::abs(actual - expected) <= 1e-12 * std::max(1.0, std::abs(expected));
}

PassGrade gradeOf(int rating)
{
    return rating == 2 ? GRADE::hard : rating == 4 ? GRADE::easy : GRADE::good;
}

const FsrsState &fsrs(const MemoryState &state)
{
    return std::get<FsrsState>(state);
}

} // namespace

TEST_CASE("fsrsFormulasMatchReference")
{
    const FsrsFormulas f(FSRS_DEFAULTS.w);
    for (const Sequence &seq : REFERENCE) {
        CAPTURE(seq.name);
        double s = 0, d = 0;
        for (std::size_t i = 0; i < seq.steps.size(); i++) {
            const Step &step = seq.steps[i];
            CAPTURE(i);
            if (i == 0) {
                s = f.initialStability(step.rating);
                d = f.initialDifficulty(step.rating);
            } else {
                s = f.nextStability(d, s, step.gap, step.rating);
                d = f.nextDifficulty(d, step.rating);
            }
            VERIFY(near(s, step.stability));
            VERIFY(near(d, step.difficulty));
        }
    }
}

TEST_CASE("fsrsModelMatchesReference")
{
    // The engine's model at full weight is plain FSRS-6, with a pass grade's own rating
    // and a lapse rated "again".
    const auto memory = createFsrsMemory();
    for (const Sequence &seq : REFERENCE) {
        CAPTURE(seq.name);
        Day now = 0;
        std::optional<MemoryState> state;
        for (const Step &step : seq.steps) {
            now += step.gap;
            if (!state) {
                // A first attempt that is not passed has no memory in the engine; FSRS's
                // first "again" is the initial state for rating 1.
                if (step.rating == 1) {
                    state = FsrsState{FsrsFormulas(FSRS_DEFAULTS.w).initialStability(1), 6.4133, now, std::nullopt};
                } else {
                    state = memory->initial(gradeOf(step.rating), now);
                }
            } else if (step.rating == 1) {
                state = memory->lapse(*state, now);
            } else {
                state = memory->review(*state, now, gradeOf(step.rating), 1);
            }
            VERIFY(near(fsrs(*state).stability, step.stability));
            VERIFY(near(fsrs(*state).difficulty, step.difficulty));
        }
    }
}

TEST_CASE("fsrsRetrievabilityAndSameDay")
{
    const FsrsFormulas f(FSRS_DEFAULTS.w);
    // py-fsrs get_card_retrievability after one "good".
    VERIFY(near(f.retrievability(1, 2.3065), 0.9468474993825461));
    VERIFY(near(f.retrievability(7, 2.3065), 0.8083099402375552));
    VERIFY(near(f.retrievability(30, 2.3065), 0.6675263338730357));
    // R(S) = 0.9 by construction, and the interval inverts R.
    VERIFY(near(f.retrievability(10, 10), 0.9));
    VERIFY(near(f.interval(10, 0.9), 10));
    // Same-day reviews (2 hours later) use the short-term formula, at least x1 on a pass.
    VERIFY(near(f.nextStability(2.118103970459016, 2.3065, 2.0 / 24, 3), 2.3065));
    VERIFY(near(f.nextDifficulty(2.118103970459016, 3), 2.111214235785395));
    VERIFY(near(f.nextStability(f.initialDifficulty(2), 1.2931, 2.0 / 24, 2), 1.2931));
    VERIFY(near(f.nextDifficulty(f.initialDifficulty(2), 2), 6.7404595108297));
}

TEST_CASE("fsrsInvariants")
{
    const FsrsFormulas f(FSRS_DEFAULTS.w);
    const auto memory = createFsrsMemory();
    Rng rng = createRng(17).fork("fsrs");
    for (int run = 0; run < 100; run++) {
        const double s = 0.1 + rng.next() * 400;
        const double d = 1 + rng.next() * 9;
        const double t = 0.5 + rng.next() * 400;
        // Retrievability falls with time, from 1 at the review.
        VERIFY(near(f.retrievability(0, s), 1));
        VERIFY(f.retrievability(t * 2, s) < f.retrievability(t, s));
        // A successful review a day or more later raises stability; a lapse never does.
        for (int rating = 2; rating <= 4; rating++)
            VERIFY(f.nextStability(d, s, 1 + t, rating) > s);
        VERIFY(f.nextStability(d, s, 1 + t, 1) <= s);
        // Difficulty stays in [1, 10].
        for (int rating = 1; rating <= 4; rating++) {
            const double next = f.nextDifficulty(d, rating);
            VERIFY(next >= 1);
            VERIFY(next <= 10);
        }
    }

    // Partial reviews lie between none and a full one.
    const MemoryState start = memory->initial(GRADE::good, 0);
    const MemoryState none = memory->review(start, 5, GRADE::good, 0);
    const MemoryState half = memory->review(start, 5, GRADE::good, 0.5);
    const MemoryState full = memory->review(start, 5, GRADE::good, 1);
    COMPARE(memoryStateToJson(none), memoryStateToJson(start));
    VERIFY(fsrs(half).stability > fsrs(start).stability);
    VERIFY(fsrs(half).stability < fsrs(full).stability);
    VERIFY(memory->retrievability(half, 5) > memory->retrievability(start, 5));
    VERIFY(memory->retrievability(half, 5) < 1);

    // A lapse resets the clock and counts.
    const MemoryState lapsed = memory->lapse(full, 40);
    VERIFY(fsrs(lapsed).stability < fsrs(full).stability);
    COMPARE(fsrs(lapsed).lapses.value_or(0), 1);
    VERIFY(near(memory->retrievability(lapsed, 40), 1));
}

TEST_CASE("fsrsGradeMapping")
{
    COMPARE(fsrsRating(GRADE::hard), FSRS_RATING::hard);
    COMPARE(fsrsRating(GRADE::good), FSRS_RATING::good);
    COMPARE(fsrsRating(GRADE::easy), FSRS_RATING::easy);
    CHECK_THROWS_AS(fsrsRating(GRADE::again), std::range_error);
}

TEST_CASE("fsrsStateJson")
{
    const FsrsState state{12.5, 4.25, 3, 2};
    const json written = memoryStateToJson(state);
    COMPARE(jstr(jget(written, "model")), std::string("fsrs"));
    COMPARE(memoryStateToJson(memoryStateFromJson(written)), written);
    // Ladder states keep the reference's untagged shape.
    VERIFY(!contains(memoryStateToJson(LadderState{1, 2, std::nullopt}), "model"));
    VERIFY(std::holds_alternative<LadderState>(memoryStateFromJson(LadderState{1, 2, 1}.toJson())));
}

TEST_CASE("fsrsSelectableInEngineConfig")
{
    COMPARE(int(EngineConfig().memory.model), int(MemoryKind::Ladder));
    MemoryConfig config;
    config.model = MemoryKind::Fsrs;
    const auto memory = createMemory(config);
    VERIFY(std::holds_alternative<FsrsState>(memory->initial(GRADE::good, 0)));
    VERIFY(std::holds_alternative<LadderState>(createMemory(MemoryConfig())->initial(GRADE::good, 0)));
}
