// A short run of the I5.20 simulation (tests/sim): seeded learners through the runtime on the
// five-topic simulation course, checked against the yardsticks the spec gives as numbers (LES.25,
// FIRE.27). The learner is the method's average one: right 80% of the time (SPEED.14). The full
// report, at several accuracies, is `omalearn_sim`.
#include "doctest.h"

#include "../sim/simulation.h"

namespace {

sim::Result run(bool weights, int learners = 40)
{
    const omalearn::PackageFiles files = sim::packageFiles(SIM_FIXTURE_DIR);
    const sim::json pack = omalearn::buildPack(weights ? files : sim::withoutWeights(files));
    sim::Config c;
    c.p = 0.8;
    c.days = 30;
    return sim::simulateMany(pack, c, learners);
}

/** The learners at 0.8 on the course as authored, run once for the cases below. */
const sim::Result &authored()
{
    static const sim::Result r = run(true);
    return r;
}

} // namespace

TEST_CASE("simulation: the same seeds give the same run")
{
    const sim::Result a = run(true, 3), b = run(true, 3);
    CHECK(a.lessonAttempts == b.lessonAttempts);
    CHECK(a.reviews == b.reviews);
    CHECK(a.creditOffers == b.creditOffers);
    CHECK(a.flips == b.flips);
    CHECK(a.lessonsPassed == 15); // every learner learns all five topics
}

TEST_CASE("simulation: lesson pass rates meet LES.25's yardsticks at accuracy 0.8")
{
    const sim::Result &r = authored();
    REQUIRE(r.firstTries == 200);
    CHECK(r.firstTryRate() >= 0.95);  // LES.25: about 95% pass the first time
    CHECK(r.withinTwoRate() >= 0.99); // LES.25: about 99% within two attempts
    if (r.firstFailures > 0)
        CHECK(r.secondAfterFailRate() >= 0.8); // LES.25: about 80% of first failures pass the second time
}

TEST_CASE("simulation: reviews per topic meet FIRE.27's yardstick, and are fewer than with no weights")
{
    const sim::Result &weighted = authored();
    const sim::Result bare = run(false);
    // FIRE.27: roughly one explicit review per topic while the course is being learned (so well
    // under a couple per lesson). After the last lesson nothing knocks reviews out any more, so
    // the count over the whole run is not compared with it.
    CHECK(weighted.reviewsPerLessonWhileLearning() >= 0.5);
    CHECK(weighted.reviewsPerLessonWhileLearning() <= 1.5);
    // FIRE.27: with no encompassings every review is explicit, so more of them.
    CHECK(bare.creditOffers == 0);
    CHECK(weighted.reviewsPerLessonWhileLearning() < bare.reviewsPerLessonWhileLearning());
    CHECK(weighted.reviews < bare.reviews);
}

TEST_CASE("simulation: study time to completion, as tools/course/studytime reports it")
{
    for (const char *dir : {SIM_FIXTURE_DIR, MULTISTEP_FIXTURE_DIR}) {
        CAPTURE(dir);
        const sim::json pack = omalearn::buildPack(sim::packageFiles(dir));
        sim::Config c;
        c.days = 365;
        c.untilComplete = true;
        const sim::Result r = sim::simulateMany(pack, c, 3);
        CHECK(r.completed == 3); // GRAPH.37: every learner completes the course
        CHECK(r.xpBy[0] > 0);    // lessons earn XP (XP.1: about a minute each)
        CHECK(r.xp == r.xpBy[0] + r.xpBy[1] + r.xpBy[2] + r.xpBy[3]);
    }
}

TEST_CASE("simulation: quiz items are found by what they show when item ids repeat across topics")
{
    // Item ids are unique only within a topic (spec/course-format.md) and a quiz screen names no
    // topic (spec/screens.md), so every topic here reuses the ids i00 to i19 for other choices.
    const sim::json pack = omalearn::buildPack(sim::packageFiles(SIM_REPEAT_FIXTURE_DIR));
    sim::Config c;
    c.days = 60; // long enough for reviews to earn the XP that brings quizzes (QUIZ.6)
    sim::Result r;
    REQUIRE_NOTHROW(r = sim::simulateMany(pack, c, 5));
    CHECK(r.lessonsPassed == 25); // every learner learns all five topics
    CHECK(r.quizQuestions > 0);
}
