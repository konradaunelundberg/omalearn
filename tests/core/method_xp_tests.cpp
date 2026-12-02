// Conformance tests for XP of spec/method/xp.md (XP.3-33): nominal XP, bands, rushed and
// blown-off tasks, penalty runs and the ramp, totals and local days, the quiz clocks, the daily
// goal, pace, the completion estimate, progress and the weekly leagues. Each case names the
// statement it checks.
#include "doctest.h"

#include <omalearn/taskrun.h>
#include <omalearn/xp.h>

#include <optional>
#include <string>
#include <vector>

using namespace omalearn;
using doctest::Approx;

namespace {

/** A Monday as a day number (1970-01-05 plus whole weeks), at midnight UTC. */
constexpr long long MONDAY = 4 + 7 * 2900;
constexpr Day HOUR = 1.0 / 24;

/** Answers from a string: R right, W wrong (60 s each), w wrong in 5 s (rushed). Others skipped. */
std::vector<TaskAnswer> answers(const std::string &text)
{
    std::vector<TaskAnswer> out;
    for (char c : text) {
        if (c == 'R')
            out.push_back({true, 60});
        else if (c == 'W')
            out.push_back({false, 60});
        else if (c == 'w')
            out.push_back({false, 5});
    }
    return out;
}

/** A finished lesson attempt of `kps` KPs, its pass or fail replayed by the lesson rules. */
FinishedTask lesson(int kps, const std::string &text)
{
    const std::vector<TaskAnswer> list = answers(text);
    const LessonAttempt attempt = replayLessonAttempt(kps, (list));
    REQUIRE(attempt.verdict != RunVerdict::Continue);
    return {TaskKind::Lesson, lessonNominalXp(kps), attempt.verdict == RunVerdict::Pass, list, 0};
}

FinishedTask review(bool passed, const std::string &text)
{
    return {TaskKind::Review, REVIEW_NOMINAL_XP, passed, answers(text), 0};
}

/** A lesson failed and blown off: four rushed wrong answers on its first KP. */
FinishedTask blownLesson() { return lesson(3, "wwww"); }
/** A review passed cleanly. */
FinishedTask cleanReview() { return review(true, "RRR"); }

FinishedTask diagnostic(int asked)
{
    FinishedTask t{TaskKind::Diagnostic, 0, true, {}, 0};
    for (int i = 0; i < asked; ++i)
        t.answers.push_back({i % 3 == 0, 4});
    return t;
}

/** A learner past the ramp (XP.16): nine blown-off tasks, each followed by a passed review. */
PenaltyState pastRamp()
{
    PenaltyState s;
    for (int i = 0; i < 9; ++i) {
        settleTaskXp(s, blownLesson());
        settleTaskXp(s, cleanReview());
    }
    return s;
}

XpEntry at(long long localDay, double hours, int award, bool lessonAward = false)
{
    return {Day(localDay) + hours * HOUR, award, lessonAward};
}

} // namespace

TEST_CASE("XP.3 an award is settled once, when the task finishes")
{
    // XP.3: only finished tasks are settled; the award does not change when later tasks finish.
    PenaltyState s;
    std::vector<XpEntry> ledger;
    const TaskXp first = settleTaskXp(s, lesson(3, "RRRRRR"));
    ledger.push_back({1, first.award, true});
    CHECK(xpTotal(ledger) == 18);
    const TaskXp later = settleTaskXp(s, review(true, "RRR"));
    ledger.push_back({2, later.award, false});
    CHECK(ledger.front().award == 18);
    CHECK(xpTotal(ledger) == 24);
}

TEST_CASE("XP.4 XP.5 lesson nominal is 4 per KP, the same for a re-attempt")
{
    CHECK(lessonNominalXp(3) == 12); // XP.5
    CHECK(lessonNominalXp(4) == 16); // XP.4, XP.5
    // XP.5: a failed attempt and its re-attempt share the nominal.
    CHECK(lesson(3, "RRWWWW").nominal == 12);
    CHECK(lesson(3, "RRRRRR").nominal == 12);
    CHECK_THROWS(lessonNominalXp(0));
}

TEST_CASE("XP.6 every review is worth 4")
{
    CHECK(REVIEW_NOMINAL_XP == 4);
    CHECK(review(true, "RRR").nominal == 4);
}

TEST_CASE("XP.7 quiz and assessment nominal is 1.5 per question, halves up")
{
    CHECK(quizNominalXp(10) == 15);
    CHECK(quizNominalXp(7) == 11);
    CHECK(quizNominalXp(5) == 8);
    CHECK(quizNominalXp(14) == 21); // a midterm
    CHECK(quizNominalXp(44) == 66); // a practice test
    CHECK_THROWS(quizNominalXp(0));
}

TEST_CASE("XP.8 a diagnostic gives 1 per question asked, no bands or penalty")
{
    PenaltyState s;
    // 12 questions, four counted as "I don't know" (wrong), some fast wrong answers.
    const TaskXp x = settleTaskXp(s, diagnostic(12));
    CHECK(x.award == 12);
    CHECK_FALSE(x.band.has_value());
    CHECK_FALSE(x.blownOff);
    CHECK(s.blownOff == 0);
}

TEST_CASE("XP.9 XP.11 the five non-penalty bands decrease strictly")
{
    const XpBand order[] = {XpBand::Bonus, XpBand::Full, XpBand::Most, XpBand::Little, XpBand::Zero};
    for (int nominal : {4, 12, 15})
        for (int i = 0; i + 1 < 5; ++i)
            CHECK(bandAward(order[i], nominal) > bandAward(order[i + 1], nominal));
}

TEST_CASE("XP.10 the band follows from pass or fail and the wrong answers")
{
    PenaltyState s;
    CHECK(settleTaskXp(s, lesson(3, "RRRRRR")).band == XpBand::Bonus);
    CHECK(settleTaskXp(s, lesson(3, "RRWRRRR")).band == XpBand::Full);
    CHECK(settleTaskXp(s, lesson(3, "WRRWRRRR")).band == XpBand::Most);
    CHECK(settleTaskXp(s, lesson(3, "RRRRRWWWW")).band == XpBand::Little); // failed, 5 of 9 right
    CHECK(settleTaskXp(s, lesson(3, "WWWW")).band == XpBand::Zero);
    // A 10-question quiz timed out with 9 answered, all right: the unanswered one is wrong.
    CHECK(settleTaskXp(s, {TaskKind::Quiz, quizNominalXp(10), true, answers("RRRRRRRRR"), 1}).band ==
          XpBand::Full);
    // A 20-question final with 17 right fails (QUIZ.44): a little.
    CHECK(settleTaskXp(s, {TaskKind::Quiz, quizNominalXp(20), false,
                           answers(std::string(17, 'R') + "WWW"), 0})
              .band == XpBand::Little);
    // A course exam and its retakes are banded as a quiz (XP.7, QUIZ.51).
    const std::vector<TaskAnswer> exam = answers(std::string(17, 'R') + "WWW");
    CHECK(settleTaskXp(s, {TaskKind::Exam, quizNominalXp(20), false, exam, 0}).award ==
          settleTaskXp(s, {TaskKind::Quiz, quizNominalXp(20), false, exam, 0}).award);
    // A practice test counts as passed at a score of at least 0.8.
    CHECK(settleTaskXp(s, {TaskKind::PracticeTest, quizNominalXp(44), false,
                           answers(std::string(36, 'R') + std::string(8, 'W')), 0})
              .band == XpBand::Most);
    CHECK(settleTaskXp(s, {TaskKind::PracticeTest, quizNominalXp(44), true,
                           answers(std::string(30, 'R') + std::string(14, 'W')), 0})
              .band == XpBand::Little);
    // Band (5) needs at least half right: 4 of 9 right is zero.
    CHECK(xpBand(false, 4, 5, false) == XpBand::Zero);
    CHECK(xpBand(false, 4, 4, false) == XpBand::Little);
    // Band (1) comes first.
    CHECK(xpBand(false, 5, 4, true) == XpBand::Penalty);
}

TEST_CASE("XP.11 band awards are 1.5, 1, 0.75, 0.25 and 0 times nominal, halves up")
{
    auto awards = [](int n) {
        return std::vector<int>{bandAward(XpBand::Bonus, n), bandAward(XpBand::Full, n),
                                bandAward(XpBand::Most, n), bandAward(XpBand::Little, n),
                                bandAward(XpBand::Zero, n)};
    };
    CHECK(awards(12) == std::vector<int>{18, 12, 9, 3, 0});
    CHECK(awards(4) == std::vector<int>{6, 4, 3, 1, 0});
    CHECK(awards(15) == std::vector<int>{23, 15, 11, 4, 0});
    CHECK_THROWS(bandAward(XpBand::Penalty, 12));
}

TEST_CASE("XP.12 a band below full is still a full pass of the lesson")
{
    // The repetition event a lesson hands on comes from its answers alone, not its band.
    const LessonAttempt bonus = replayLessonAttempt(3, answers("RRRRRR"));
    const LessonAttempt most = replayLessonAttempt(3, answers("WRRWRRRR"));
    PenaltyState s;
    CHECK(settleTaskXp(s, lesson(3, "WRRWRRRR")).band == XpBand::Most);
    CHECK(bonus.verdict == RunVerdict::Pass);
    CHECK(most.verdict == RunVerdict::Pass);
    CHECK(lessonEvent(bonus, 1)->passed == lessonEvent(most, 1)->passed);
}

TEST_CASE("XP.13 a rushed answer is wrong and under 15 seconds")
{
    CHECK(isRushed({false, 14}));
    CHECK_FALSE(isRushed({false, 15}));
    CHECK_FALSE(isRushed({true, 3}));
    // A failed review with wrong answers at 40, 50 and 70 seconds is not penalised.
    PenaltyState s;
    const TaskXp x = settleTaskXp(s, {TaskKind::Review, 4, false,
                                      {{false, 40}, {false, 50}, {true, 20}, {false, 70}}, 0});
    CHECK_FALSE(x.blownOff);
    CHECK(x.award >= 0);
}

TEST_CASE("XP.14 a failed task with at least 3 rushed answers is blown off")
{
    // The failing KP had wrong answers in 5, 6, 8 and 30 seconds.
    const std::vector<TaskAnswer> failing = {{true, 40}, {true, 40}, {false, 5}, {false, 6}, {false, 8}, {false, 30}};
    CHECK(isBlownOff(false, failing));
    // A passed review with three wrong answers in 5 seconds each is not.
    CHECK_FALSE(isBlownOff(true, answers("wwwRRR")));
    // Two rushed answers are not a pattern.
    CHECK_FALSE(isBlownOff(false, answers("wwWW")));
    PenaltyState s;
    CHECK(settleTaskXp(s, {TaskKind::Lesson, 12, false, failing, 0}).blownOff);
}

TEST_CASE("XP.15 penalties grow within a run and reset after it")
{
    PenaltyState s = pastRamp();
    CHECK(settleTaskXp(s, blownLesson()).award == -10);
    CHECK(settleTaskXp(s, blownLesson()).award == -20);
    CHECK(settleTaskXp(s, blownLesson()).award == -20);
    settleTaskXp(s, cleanReview());
    CHECK(settleTaskXp(s, blownLesson()).award == -10);
    // A diagnostic or a fact drill neither ends nor extends the run.
    settleTaskXp(s, diagnostic(8));
    settleTaskXp(s, {TaskKind::FactDrill, 1, true, {}, 0});
    CHECK(settleTaskXp(s, blownLesson()).award == -20);
    // A failed task that is not blown off ends the run too.
    settleTaskXp(s, lesson(3, "WWWW"));
    CHECK(settleTaskXp(s, blownLesson()).award == -10);
}

TEST_CASE("XP.16 the newcomer ramp caps the first nine penalties")
{
    PenaltyState s;
    std::vector<int> got;
    for (int i = 0; i < 11; ++i) {
        got.push_back(settleTaskXp(s, blownLesson()).award);
        settleTaskXp(s, cleanReview());
    }
    CHECK(got == std::vector<int>{0, 0, 0, -1, -1, -1, -2, -2, -2, -10, -10});

    // Four in one run from the start: the 4th is capped at -1, its run still counting.
    PenaltyState run;
    for (int i = 0; i < 3; ++i)
        CHECK(settleTaskXp(run, blownLesson()).award == 0);
    CHECK(settleTaskXp(run, blownLesson()).award == -1);
    CHECK(run.run == 4);
    CHECK(run.blownOff == 4);
}

TEST_CASE("XP.17 a blown-off result gives the applied and, while capped, the full penalty")
{
    PenaltyState s;
    settleTaskXp(s, blownLesson());
    const TaskXp second = settleTaskXp(s, blownLesson());
    CHECK(second.blownOff);
    CHECK(second.band == XpBand::Penalty);
    CHECK(second.award == 0);
    CHECK(second.fullPenalty == std::optional<int>(-20));
    // Past the ramp the full penalty is the one applied, and none is reported apart.
    PenaltyState late = pastRamp();
    const TaskXp x = settleTaskXp(late, blownLesson());
    CHECK(x.award == -10);
    CHECK_FALSE(x.fullPenalty.has_value());
    // A task that is not blown off reports no penalty.
    CHECK_FALSE(settleTaskXp(late, cleanReview()).fullPenalty.has_value());
}

TEST_CASE("XP.18 a penalty changes XP only")
{
    // Blown off or not, the same failed answers hand on the same repetition event.
    const std::vector<TaskAnswer> fast = answers("wwww");
    const std::vector<TaskAnswer> slow = answers("WWWW");
    PenaltyState s = pastRamp();
    CHECK(settleTaskXp(s, lesson(3, "wwww")).award == -10);
    CHECK(settleTaskXp(s, lesson(3, "WWWW")).award == 0);
    const LessonAttempt a = replayLessonAttempt(3, (fast));
    const LessonAttempt b = replayLessonAttempt(3, (slow));
    CHECK(a.verdict == b.verdict);
    CHECK(a.kp == b.kp);
    CHECK(a.correct == b.correct);
    CHECK(lessonEvent(a, 1).has_value() == lessonEvent(b, 1).has_value());
}

TEST_CASE("XP.19 rushing and guessing earns less than careful work")
{
    PenaltyState guesser = pastRamp();
    PenaltyState careful = pastRamp();
    int guessed = 0;
    int worked = 0;
    for (int i = 0; i < 20; ++i) {
        guessed += settleTaskXp(guesser, lesson(3, "wwww")).award;
        worked += settleTaskXp(careful, lesson(3, "RRWRRWRR")).award;
    }
    CHECK(guessed < worked);
}

TEST_CASE("XP.20 time does not change an award outside the rushed rule")
{
    PenaltyState a;
    PenaltyState b;
    const TaskXp quick = settleTaskXp(a, {TaskKind::Review, 4, true, {{true, 60}, {false, 60}, {true, 60}}, 0});
    const TaskXp slow = settleTaskXp(b, {TaskKind::Review, 4, true, {{true, 180}, {false, 180}, {true, 180}}, 0});
    CHECK(quick.award == slow.award);
}

TEST_CASE("XP.22 totals have no floor and days are local")
{
    // A day with awards 12, 4 and -10 has 6 XP.
    const std::vector<XpEntry> day = {at(MONDAY, 9, 12), at(MONDAY, 10, 4), at(MONDAY, 11, -10)};
    CHECK(dayXp(day, MONDAY, 0) == 6);
    // A total of 5 then -10 is -5.
    CHECK(xpTotal({at(MONDAY, 9, 5), at(MONDAY, 10, -10)}) == -5);
    // A task finished at 23:50 local time, two hours ahead of the record's clock, counts that day.
    const Day offset = 2 * HOUR;
    const std::vector<XpEntry> late = {{Day(MONDAY) + 21 * HOUR + 50.0 / 1440, 12, true}};
    CHECK(localDay(late[0].at, offset) == MONDAY);
    CHECK(dayXp(late, MONDAY, offset) == 12);
    // An hour later (00:50 local) it is the next local day.
    CHECK(localDay(late[0].at + HOUR, offset) == MONDAY + 1);
    // West of the clock the local day can be the one before.
    CHECK(localDay(Day(MONDAY) + 1 * HOUR, -5 * HOUR) == MONDAY - 1);
}

TEST_CASE("XP.23 quiz clocks count positive awards only")
{
    // 95 XP of positive awards, then a -10 penalty and a 4-XP review: the clock reads 99.
    CHECK(clockXp({50, 45, -10, 4}) == 99);
    CHECK(clockXp({50, 45, -10, 4, 1}) == 100);
}

TEST_CASE("XP.24 the daily goal is a setting, 40 until set")
{
    CHECK(DEFAULT_DAILY_GOAL == 40);
    CHECK(dailyGoal(std::nullopt) == 40);
    CHECK_FALSE(goalMet(30, dailyGoal(std::nullopt)));
    CHECK(goalMet(45, dailyGoal(std::nullopt)));
    // Set to 25 with 30 XP today: today is met at once.
    const std::optional<int> set = acceptDailyGoal(25);
    REQUIRE(set.has_value());
    CHECK(goalMet(30, dailyGoal(set)));
    // Only whole numbers from 1 up are accepted.
    CHECK(acceptDailyGoal(15) == std::optional<int>(15));
    CHECK(acceptDailyGoal(200) == std::optional<int>(200));
    CHECK(acceptDailyGoal(1) == std::optional<int>(1));
    CHECK_FALSE(acceptDailyGoal(0).has_value());
    CHECK_FALSE(acceptDailyGoal(-5).has_value());
    CHECK_FALSE(acceptDailyGoal(12.5).has_value());
    CHECK_FALSE(acceptDailyGoal(1e12).has_value());
}

TEST_CASE("XP.25 pace is XP per weekday over the last 28 local days")
{
    // Today is a Wednesday four weeks after MONDAY; 800 XP over the span's 20 weekdays.
    const long long today = MONDAY + 30;
    std::vector<XpEntry> ledger = {at(MONDAY - 60, 12, 500, true)}; // before the span
    for (long long d = today - 27; d <= today; ++d)
        if (weekday(d) < 5)
            ledger.push_back(at(d, 12, 40, true));
    const Pace p = pace(ledger, Day(today) + 18 * HOUR, 0);
    CHECK(p.first == today - 27);
    CHECK(p.days == 28);
    CHECK(p.weekdays == 20);
    CHECK(p.xp == 800);
    CHECK(p.perWeekday == Approx(40));

    // Began on a Monday; today is Wednesday; 90 XP over three weekdays.
    const std::vector<XpEntry> fresh = {at(MONDAY, 10, 40), at(MONDAY + 1, 10, 30), at(MONDAY + 2, 10, 20)};
    const Pace q = pace(fresh, Day(MONDAY + 2) + 20 * HOUR, 0);
    CHECK(q.weekdays == 3);
    CHECK(q.perWeekday == Approx(30));

    // Began on the Saturday of this weekend with 20 XP: no weekday yet, divisor 1.
    const std::vector<XpEntry> weekend = {at(MONDAY + 5, 10, 20)};
    const Pace w = pace(weekend, Day(MONDAY + 6) + 10 * HOUR, 0);
    CHECK(w.weekdays == 0);
    CHECK(w.perWeekday == Approx(20));
    // Weekend work counts in the XP.
    const Pace v = pace({at(MONDAY, 10, 20), at(MONDAY + 5, 10, 20)}, Day(MONDAY + 6) + 10 * HOUR, 0);
    CHECK(v.perWeekday == Approx(8));
}

TEST_CASE("XP.25 weekdays follow the calendar")
{
    CHECK(weekday(0) == 3); // 1970-01-01 was a Thursday
    CHECK(weekday(MONDAY) == 0);
    CHECK(weekday(MONDAY + 6) == 6);
    CHECK(weekday(-1) == 2);
}

TEST_CASE("XP.26 the completion estimate")
{
    const long long today = MONDAY + 30;
    // 840 XP over the 28 days (D = 30), 420 of them from lessons.
    std::vector<XpEntry> ledger;
    for (long long d = today - 27; d <= today; ++d) {
        ledger.push_back(at(d, 9, 15, true));
        ledger.push_back(at(d, 10, 15, false));
    }
    const Day now = Day(today) + 20 * HOUR;
    // 10 unlearned 3-KP topics: R = 120 x 2 = 240, 240 / 30 = 8 days.
    const int remaining = remainingNominalXp(std::vector<int>(10, 3), {});
    CHECK(remaining == 120);
    CHECK(completionDay(ledger, now, 0, remaining) == std::optional<long long>(today + 8));
    // No lesson award in the span: the factor is 2.
    std::vector<XpEntry> noLessons;
    for (long long d = today - 27; d <= today; ++d)
        noLessons.push_back(at(d, 9, 30, false));
    CHECK(completionDay(noLessons, now, 0, remaining) == std::optional<long long>(today + 8));
    // Rounded up: 121 x 2 = 242 needed at 30 a day is 9 days.
    CHECK(completionDay(ledger, now, 0, remaining + 1) == std::optional<long long>(today + 9));
    // D = 0: no estimate.
    CHECK_FALSE(completionDay({at(today - 3, 9, 10), at(today - 2, 9, -10)}, now, 0, remaining).has_value());
    CHECK_FALSE(completionDay({}, now, 0, remaining).has_value());
    // Required multisteps add their nominal (CONT.47).
    CHECK(remainingNominalXp({3, 4}, {10}) == 12 + 16 + 15);
}

TEST_CASE("XP.27 progress is the learned share of the course")
{
    CHECK(courseProgress(30, 100) == Approx(0.30));
    CHECK(courseProgress(31, 100) == Approx(0.31));
    CHECK(courseProgress(29, 100) == Approx(0.29));
    CHECK(courseProgress(34, 100) == Approx(0.34));
    // Required multisteps count as one unit each, done once passed.
    CHECK(courseProgress(30, 100, 1, 2) == Approx(31.0 / 102));
    CHECK(courseProgress(100, 100, 2, 2) == Approx(1));
}

TEST_CASE("XP.29 XP.30 taking part, opting out and tiers")
{
    // XP.29, XP.30: a new learner takes part, in tier 1.
    LeagueStanding a;
    CHECK_FALSE(a.optedOut);
    CHECK(a.tier == 1);
    // XP.29: opted out in tier 3, in no league; back in, still tier 3.
    LeagueStanding b{3, true};
    const std::vector<LeagueStanding> all = {a, {2, false}, {2, false}, {2, true}, b};
    CHECK(leagueMembers(all, 3).empty());
    // XP.30: the tier-2 league holds exactly the two participants of tier 2.
    CHECK(leagueMembers(all, 2) == std::vector<int>{1, 2});
    CHECK(leagueMembers(all, 1) == std::vector<int>{0});
    b.optedOut = false;
    CHECK(leagueMembers({a, b}, 3) == std::vector<int>{1});
}

TEST_CASE("XP.31 week XP is net over the Monday-to-Sunday local week")
{
    const std::vector<XpEntry> ledger = {at(MONDAY, 10, 12), at(MONDAY + 2, 10, -10), at(MONDAY + 6, 22, 30),
                                         at(MONDAY + 7, 0.0833, 50)};
    CHECK(weekStart(MONDAY + 6) == MONDAY);
    CHECK(weekStart(MONDAY) == MONDAY);
    CHECK(weekXp(ledger, MONDAY, 0) == 32);
    // 00:05 on the next Monday counts in the next week.
    CHECK(weekXp(ledger, MONDAY + 7, 0) == 50);
    // The leaderboard: highest first, with ranks.
    const std::vector<LeaderboardRow> board = leaderboard({30, 90, 30, -5});
    REQUIRE(board.size() == 4);
    CHECK(board[0].member == 1);
    CHECK(board[0].rank == 1);
    CHECK(board[1].member == 0);
    CHECK(board[1].rank == 2);
    CHECK(board[2].member == 2);
    CHECK(board[2].rank == 2);
    CHECK(board[3].member == 3);
    CHECK(board[3].rank == 4);
}

TEST_CASE("XP.32 settling a league")
{
    // Tier 3, eight members: the top two up, the bottom two down.
    CHECK(settleLeague(3, {90, 80, 70, 60, 50, 40, 30, 20}) == std::vector<int>{4, 4, 3, 3, 3, 3, 2, 2});
    // Tier 1, five members: the bottom two stay in tier 1.
    CHECK(settleLeague(1, {50, 40, 30, 20, 10}) == std::vector<int>{2, 2, 1, 1, 1});
    // Four at 40: everyone is near both ends, so no one moves.
    CHECK(settleLeague(2, {40, 40, 40, 40}) == std::vector<int>{2, 2, 2, 2});
    // A league of one: no move.
    CHECK(settleLeague(2, {100}) == std::vector<int>{2});
    // Moving up needs more than 0 week XP.
    CHECK(settleLeague(2, {0, -10, -10}) == std::vector<int>{2, 1, 1});
    // Order of members does not matter.
    CHECK(settleLeague(3, {20, 90, 50}) == std::vector<int>{2, 4, 3});
    CHECK_THROWS(settleLeague(0, {1, 2}));
}

TEST_CASE("XP.32 a league settles once the week has ended for its members")
{
    const Day nextMonday = Day(MONDAY + 7);
    CHECK_FALSE(weekEnded(MONDAY, nextMonday - HOUR, 0));
    CHECK(weekEnded(MONDAY, nextMonday, 0));
    // Two hours behind the clock the week still runs.
    CHECK_FALSE(weekEnded(MONDAY, nextMonday + HOUR, -2 * HOUR));
    CHECK(weekEnded(MONDAY, nextMonday + 2 * HOUR, -2 * HOUR));
}
