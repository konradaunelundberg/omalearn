// Conformance tests for the per-topic repetition schedule of spec/method/repetition.md
// (REP.4-27) and the placement start state (PLACE.22). Times are in days; speed is 1 unless a
// test says otherwise. Each case names the statement it checks.
#include "doctest.h"

#include <omalearn/schedule.h>

#include <cmath>
#include <optional>

using namespace omalearn;
using doctest::Approx;

namespace {

RepetitionEvent pass(Day time, double q = 1) { return {time, true, q}; }
RepetitionEvent fail(Day time, double q = 0) { return {time, false, q}; }

} // namespace

TEST_CASE("REP.1 an early repetition earns less than one done on time")
{
    const Schedule s{2, 1, 0};
    CHECK(applyEvent(s, pass(1), 1).reps < 3);
    CHECK(applyEvent(s, pass(7), 1).reps == Approx(3));
}

TEST_CASE("REP.2 intervals expand with reps")
{
    for (int reps = 1; reps < 6; ++reps)
        CHECK(repetitionInterval(reps) < repetitionInterval(reps + 1));
}

TEST_CASE("REP.3 good results lengthen the wait, poor results shorten it")
{
    const Schedule s{3, 1, 0}; // due at day 14, interval 14
    const double current = repetitionInterval(s.reps);
    const Schedule passed = applyEvent(s, pass(14), 1);
    const Schedule failed = applyEvent(s, fail(14, 0.5), 1);
    CHECK(dueAt(passed) - 14 > current);
    CHECK(dueAt(failed) - 14 < current);
}

TEST_CASE("REP.4 a schedule holds reps, memory and last; schedules are independent")
{
    const std::optional<Schedule> s = lessonSchedule(pass(5, 0.8), 1);
    REQUIRE(s);
    CHECK(s->reps >= 0);
    CHECK(s->memory >= 0);
    CHECK(s->memory <= 1);
    CHECK(s->last == 5);

    // Two topics (or two learners) hold separate values: updating one leaves the other.
    const Schedule a{2, 1, 0};
    Schedule b = a;
    b = applyEvent(b, fail(7), 1);
    CHECK(a.reps == 2);
    CHECK(a.memory == 1);
    CHECK(a.last == 0);
    CHECK(b.reps == Approx(1));
}

TEST_CASE("REP.5 a failed lesson creates no schedule")
{
    CHECK_FALSE(lessonSchedule(fail(0, 0.4), 1).has_value());
    CHECK_FALSE(lessonSchedule(fail(0, 0.9), 2).has_value());
}

TEST_CASE("REP.6 a passed lesson is the first event on a zero state")
{
    const Schedule perfect = *lessonSchedule(pass(0, 1), 1);
    CHECK(perfect.reps == Approx(1));
    CHECK(perfect.memory == Approx(1));
    CHECK(dueAt(perfect) == Approx(1));

    const Schedule partial = *lessonSchedule(pass(0, 0.6), 1);
    CHECK(partial.reps == Approx(0.6));
    CHECK(partial.memory == Approx(0.6));
    CHECK(dueAt(partial) == Approx(std::log2(1.2)));
    CHECK(dueAt(partial) == Approx(0.263).epsilon(0.001));

    const Schedule fast = *lessonSchedule(pass(0, 1), 3);
    CHECK(fast.reps == Approx(3));
    CHECK(dueAt(fast) == Approx(14));
}

TEST_CASE("REP.8 interval anchors, doubling and geometric interpolation")
{
    CHECK(repetitionInterval(0) == 1);
    CHECK(repetitionInterval(0.5) == 1);
    CHECK(repetitionInterval(1) == 1);
    CHECK(repetitionInterval(2) == 7);
    CHECK(repetitionInterval(3) == 14);
    CHECK(repetitionInterval(4) == 30);
    CHECK(repetitionInterval(5) == 60);
    CHECK(repetitionInterval(6) == 120);
    CHECK(repetitionInterval(7) == 240);
    CHECK(repetitionInterval(8) == 480);
    CHECK(repetitionInterval(12) == 60 * 128); // no upper limit
    CHECK(repetitionInterval(2.5) == Approx(7 * std::sqrt(2.0)));
    CHECK(repetitionInterval(2.5) == Approx(9.90).epsilon(0.001));
    CHECK(repetitionInterval(1.5) == Approx(std::sqrt(7.0)));
    CHECK(repetitionInterval(1.5) == Approx(2.65).epsilon(0.002));
}

TEST_CASE("REP.9 memory halves every interval")
{
    const Schedule s{2, 1, 0};
    CHECK(currentMemory(s, 0) == 1);
    CHECK(currentMemory(s, 7) == Approx(0.5));
    CHECK(currentMemory(s, 14) == Approx(0.25));
    CHECK(currentMemory(s, 3.5) == Approx(std::sqrt(0.5)));
    CHECK(currentMemory(Schedule{2, 0.8, 10}, 17) == Approx(0.4));
}

TEST_CASE("REP.10 due at memory 0.5 or below")
{
    const Schedule s{3, 1, 10};
    CHECK_FALSE(isDue(s, 23.9));
    CHECK(isDue(s, 24));
    CHECK(dueAt(s) == Approx(24));

    const Schedule low{3, 0.4, 10};
    CHECK(isDue(low, 10));
    CHECK(dueAt(low) == 10);
    CHECK(dueAt(Schedule{3, 0.5, 10}) == 10);
    CHECK(dueAt(Schedule{2, 0.8, 0}) == Approx(7 * std::log2(1.6)));
}

TEST_CASE("REP.11 a due topic with no event stays due")
{
    const Schedule s{2, 1, 0};
    for (Day t : {7.0, 8.0, 30.0, 365.0, 10000.0})
        CHECK(isDue(s, t));
}

TEST_CASE("REP.12 an event carries only time, pass and quality")
{
    // Time taken and reference use are not fields of an event, so two reviews with the same
    // right/wrong answers update the schedule identically.
    const Schedule s{2, 1, 0};
    const RepetitionEvent quick{8, true, 0.75};
    const RepetitionEvent slowWithReference{8, true, 0.75};
    const Schedule a = applyEvent(s, quick, 1);
    const Schedule b = applyEvent(s, slowWithReference, 1);
    CHECK(a.reps == b.reps);
    CHECK(a.memory == b.memory);
    CHECK(a.last == b.last);
}

TEST_CASE("REP.13 a quiz or multistep answer updates like a review with the same pass and q")
{
    // One update rule for every event kind: the owning area decides pass and q, the schedule
    // only sees the event.
    const Schedule s{3, 1, 0};
    const RepetitionEvent review{14, true, 0.8};
    const RepetitionEvent quizAnswer{14, true, 0.8};
    const RepetitionEvent multistepAnswer{14, true, 0.8};
    const Schedule r = applyEvent(s, review, 1);
    for (const RepetitionEvent &e : {quizAnswer, multistepAnswer}) {
        const Schedule other = applyEvent(s, e, 1);
        CHECK(other.reps == r.reps);
        CHECK(other.memory == r.memory);
        CHECK(other.last == r.last);
    }
}

TEST_CASE("REP.14 raw credit is q on a pass and -(1 - q) on a fail")
{
    CHECK(rawCredit(pass(0, 0.8)) == Approx(0.8));
    CHECK(rawCredit(fail(0, 0.4)) == Approx(-0.6));
    CHECK(rawCredit(fail(0, 0)) == -1);

    const Schedule s{2, 1, 0}; // due at day 7
    CHECK(applyEvent(s, pass(7, 0.8), 1).reps == Approx(2.8));
    CHECK(applyEvent(s, fail(7, 0.4), 1).reps == Approx(1.4));
    CHECK(applyEvent(s, fail(7, 0), 1).reps == Approx(1));
}

TEST_CASE("REP.15 an early pass earns part of its credit, still pushing the due date later")
{
    const Schedule s{2, 1, 0};
    const double m = currentMemory(s, 3);
    CHECK(m == Approx(0.743).epsilon(0.001));
    CHECK(earlyDiscount(m) == Approx((1 - m) / 0.5));
    CHECK(earlyDiscount(m) == Approx(0.514).epsilon(0.001));
    CHECK(earlyDiscount(1) == 0);
    CHECK(earlyDiscount(0.5) == 1);
    CHECK(earlyDiscount(0.2) == 1);

    const Schedule after = applyEvent(s, pass(3), 1);
    CHECK(after.reps == Approx(2 + (1 - m) / 0.5));
    CHECK(after.reps == Approx(2.514).epsilon(0.001));
    CHECK(after.memory == 1);
    CHECK(dueAt(after) == Approx(3 + repetitionInterval(after.reps)));
    CHECK(dueAt(after) == Approx(13.0).epsilon(0.005));
    CHECK(dueAt(after) > dueAt(s));
}

TEST_CASE("REP.16 the early discount applies to fails too")
{
    const Schedule s{2, 1, 0};
    const double m = currentMemory(s, 1);
    CHECK(m == Approx(0.906).epsilon(0.001));

    const Schedule early = applyEvent(s, fail(1), 1);
    CHECK(early.reps == Approx(2 - earlyDiscount(m)));
    CHECK(early.reps == Approx(1.811).epsilon(0.001));
    CHECK(early.memory == Approx(m - earlyDiscount(m)));
    CHECK(early.memory == Approx(0.717).epsilon(0.001));
    CHECK(dueAt(early) == Approx(3.52).epsilon(0.002));
    CHECK(dueAt(early) < dueAt(s));

    const Schedule onTime = applyEvent(s, fail(7), 1);
    CHECK(onTime.reps == Approx(1));
    CHECK(onTime.memory == 0);
}

TEST_CASE("REP.17 decay grows past one interval and applies to fails only")
{
    const Schedule s{2, 1, 0};
    CHECK(overdueDecay(s, 21) == Approx(3));
    CHECK(overdueDecay(s, 7) == 1);
    CHECK(overdueDecay(s, 3) == 1);
    CHECK(applyEvent(s, fail(21), 1).reps == 0);
    CHECK(applyEvent(s, fail(7), 1).reps == Approx(1));
    CHECK(applyEvent(s, pass(21), 1).reps == Approx(3));
    // A partial fail late: 2 - 3 * 0.5.
    CHECK(applyEvent(s, fail(21, 0.5), 1).reps == Approx(0.5));
}

TEST_CASE("REP.18 reps never go below 0")
{
    const Schedule s{0.3, 0.5, 0};
    const Schedule after = applyEvent(s, fail(0), 1);
    CHECK(after.reps == 0);
}

TEST_CASE("REP.19 speed scales every event both ways")
{
    const Schedule s{2, 1, 0}; // due at day 7
    CHECK(applyEvent(s, pass(7), 2).reps == Approx(4));
    CHECK(applyEvent(s, pass(7), 0.5).reps == Approx(2.5));
    CHECK(applyEvent(s, fail(7), 2).reps == Approx(0));
    CHECK(applyEvent(Schedule{3, 1, 0}, fail(14), 2).reps == Approx(1));
    // Speed and decay multiply on a late fail.
    CHECK(applyEvent(Schedule{5, 1, 0}, fail(120), 1.5).reps == Approx(2));
}

TEST_CASE("REP.20 new memory is current memory plus credit, kept within 0 and 1")
{
    const Schedule s{2, 1, 0}; // memory 0.5 at day 7
    CHECK(applyEvent(s, pass(7), 1).memory == 1);
    CHECK(applyEvent(s, fail(7), 1).memory == 0);
    CHECK(applyEvent(s, pass(7, 0.3), 1).memory == Approx(0.8));
    // Speed scales reps, not memory.
    CHECK(applyEvent(s, pass(7, 0.3), 2).memory == Approx(0.8));
}

TEST_CASE("REP.20 FIRE.21 a weighted raw credit goes through the same update")
{
    // An implicit event arrives with its raw credit already weighted; the receiver's own
    // discount, decay and speed apply.
    const Schedule s{2, 1, 0};
    const double m = currentMemory(s, 3);
    const Schedule after = applyCredit(s, 3, true, 0.5 * 1.0, 1);
    CHECK(after.reps == Approx(2 + 0.5 * earlyDiscount(m)));
    CHECK(after.reps == Approx(2.257).epsilon(0.001));
    CHECK(after.last == 3);
    const Schedule late = applyCredit(s, 21, false, -0.5, 1);
    CHECK(late.reps == Approx(0.5));
}

TEST_CASE("REP.21 last becomes the event time; the next wait is interval(new reps)")
{
    const Schedule after = applyEvent(Schedule{2, 1, 0}, pass(7), 1);
    CHECK(after.last == 7);
    CHECK(after.reps == Approx(3));
    CHECK(dueAt(after) == Approx(21));
}

TEST_CASE("REP.22 a fail leaving memory at or below 0.5 leaves the topic due at once")
{
    const Schedule after = applyEvent(Schedule{3, 1, 0}, fail(14, 0.4), 1);
    CHECK(after.reps == Approx(2.4));
    CHECK(after.memory == 0);
    CHECK(dueAt(after) == 14);
    CHECK(isDue(after, 14));

    // A failure never makes the next wait longer than before it.
    for (Day t : {0.5, 3.0, 7.0, 14.0, 40.0}) {
        const Schedule s{3, 1, 0};
        for (double q : {0.0, 0.4, 0.9})
            CHECK(dueAt(applyEvent(s, fail(t, q), 1)) <= std::max(dueAt(s), t) + 1e-9);
    }
}

TEST_CASE("REP.23 lateness costs more on a short interval")
{
    // Due memory 0.5, then two more days.
    CHECK(currentMemory(Schedule{1, 1, 0}, 3) == Approx(0.125));
    CHECK(currentMemory(Schedule{5, 1, 0}, 62) == Approx(0.489).epsilon(0.001));
}

TEST_CASE("REP.24 a long break and a fail can take reps to 0")
{
    const Schedule after = applyEvent(Schedule{4, 1, 0}, fail(150), 1);
    CHECK(after.reps == 0);
    CHECK(repetitionInterval(after.reps) == 1);
    CHECK(isDue(after, 150));
}

TEST_CASE("REP.25 reps grow only through passes; no mastery flag")
{
    const Schedule s{3, 1, 0};
    for (Day t : {1.0, 14.0, 50.0})
        for (double q : {0.0, 0.5, 1.0}) {
            CHECK(applyEvent(s, pass(t, q), 1).reps >= s.reps);
            CHECK(applyEvent(s, fail(t, q), 1).reps <= s.reps);
        }
}

TEST_CASE("REP.26 the update depends only on schedule, event and speed")
{
    const Schedule s{2.4, 0.9, 3};
    const RepetitionEvent e{11, true, 0.7};
    const Schedule a = applyEvent(s, e, 1.3);
    const Schedule b = applyEvent(s, e, 1.3);
    CHECK(a.reps == b.reps);
    CHECK(a.memory == b.memory);
    CHECK(a.last == b.last);
}

TEST_CASE("REP.27 profile progress from baseline to full mastery")
{
    CHECK(masteryProgress(0.6) == 0);
    CHECK(masteryProgress(1) == 0);
    CHECK(masteryProgress(3) == Approx(0.5));
    CHECK(masteryProgress(5) == 1);
    CHECK(masteryProgress(8) == 1);

    // Follows reps both ways.
    const Schedule s{3, 1, 0};
    const Schedule failed = applyEvent(s, fail(14), 1);
    CHECK(failed.reps == Approx(2));
    CHECK(profileProgress(s, false) == Approx(0.5));
    CHECK(profileProgress(failed, false) == Approx(0.25));

    // A mastery-floor topic shows full mastery, with or without a schedule.
    CHECK(profileProgress(std::nullopt, true) == 1);
    CHECK(profileProgress(failed, true) == 1);
    CHECK(profileProgress(std::nullopt, false) == 0);
}

TEST_CASE("PLACE.22 a credited topic starts at reps b, memory 1, last the diagnostic's end")
{
    const Schedule s = placedSchedule(2.37, 40);
    CHECK(s.reps == 2.37);
    CHECK(s.memory == 1);
    CHECK(s.last == 40);
    CHECK(dueAt(s) == Approx(40 + repetitionInterval(2.37)));

    // Small b makes the topic due about a day later.
    CHECK(dueAt(placedSchedule(0.4, 0)) == Approx(1));
}
