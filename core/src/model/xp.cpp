#include "omalearn/xp.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace omalearn {
namespace {

/** The length of the pace span in local days (XP.25). */
constexpr int PACE_DAYS = 28;

/** Wrong answers under this many seconds are rushed (XP.13). */
constexpr double RUSHED_SECONDS = 15;

/** Rushed answers that make a failed task blown off (XP.14). */
constexpr int BLOWN_OFF_RUSHED = 3;

/** The full penalty of the first blown-off task in a run, and of every later one (XP.15). */
constexpr int FIRST_PENALTY = -10;
constexpr int LATER_PENALTY = -20;

/** The factor on the remaining nominal when the span holds no positive lesson award (XP.26). */
constexpr long long DEFAULT_RATIO = 2;

/** n × quarters / 4 for n ≥ 0, halves rounded up (XP.7, XP.11). */
int quartersHalfUp(int n, int quarters)
{
    return (n * quarters + 2) / 4;
}

/** a / b rounded up, for a ≥ 0 and b > 0. */
long long ceilDiv(long long a, long long b)
{
    return (a + b - 1) / b;
}

/** The ramp's cap on the `nth` blown-off task since the learner began, if any (XP.16). */
std::optional<int> rampCap(int nth)
{
    if (nth <= 3)
        return 0;
    if (nth <= 6)
        return -1;
    if (nth <= 9)
        return -2;
    return std::nullopt;
}

/** The span of pace and the completion estimate (XP.25, XP.26). */
Pace paceSpan(const std::vector<XpEntry> &entries, Day now, Day utcOffset)
{
    Pace p;
    p.last = localDay(now, utcOffset);
    long long first = p.last;
    for (const XpEntry &e : entries)
        first = std::min(first, localDay(e.at, utcOffset));
    p.first = std::max(first, p.last - (PACE_DAYS - 1));
    p.days = int(p.last - p.first + 1);
    for (long long d = p.first; d <= p.last; ++d)
        if (weekday(d) < 5)
            ++p.weekdays;
    for (const XpEntry &e : entries)
        if (const long long d = localDay(e.at, utcOffset); d >= p.first && d <= p.last)
            p.xp += e.award;
    p.perWeekday = double(p.xp) / std::max(1, p.weekdays);
    return p;
}

} // namespace

int lessonNominalXp(int kpCount)
{
    if (kpCount < 1)
        throw std::invalid_argument("a lesson has at least one knowledge point");
    return 4 * kpCount; // XP.5
}

int quizNominalXp(int questions)
{
    if (questions < 1)
        throw std::invalid_argument("an assessment has at least one question");
    return quartersHalfUp(questions, 6); // XP.7: 1.5 per question
}

bool isRushed(const TaskAnswer &answer)
{
    return !answer.correct && answer.seconds < RUSHED_SECONDS; // XP.13
}

bool isBlownOff(bool passed, const std::vector<TaskAnswer> &answers)
{
    if (passed)
        return false; // XP.14
    return std::count_if(answers.begin(), answers.end(), isRushed) >= BLOWN_OFF_RUSHED;
}

XpBand xpBand(bool passed, int right, int wrong, bool blownOff)
{
    // XP.10, first that applies.
    if (blownOff)
        return XpBand::Penalty;
    if (passed)
        return wrong == 0 ? XpBand::Bonus : wrong == 1 ? XpBand::Full : XpBand::Most;
    return 2 * right >= right + wrong ? XpBand::Little : XpBand::Zero;
}

int bandAward(XpBand band, int nominal)
{
    // XP.11, in quarters of the nominal.
    switch (band) {
    case XpBand::Bonus:
        return quartersHalfUp(nominal, 6);
    case XpBand::Full:
        return nominal;
    case XpBand::Most:
        return quartersHalfUp(nominal, 3);
    case XpBand::Little:
        return quartersHalfUp(nominal, 1);
    case XpBand::Zero:
        return 0;
    case XpBand::Penalty:
        break;
    }
    throw std::invalid_argument("a penalty is priced by its run and the ramp");
}

TaskXp settleTaskXp(PenaltyState &state, const FinishedTask &task)
{
    TaskXp out;
    if (task.kind == TaskKind::SkipCheck)
        throw std::invalid_argument("skip check XP (XP.34) is not settled here");
    if (task.kind == TaskKind::Diagnostic) {
        // XP.8: 1 per question answered ("I don't know" included); no band, no penalty, the run untouched (XP.15).
        out.nominal = out.award = int(task.answers.size());
        return out;
    }
    if (task.kind == TaskKind::FactDrill) {
        // FACT.22: 1 XP; no band, no penalty, the run untouched (XP.15).
        out.nominal = out.award = FACT_DRILL_XP;
        return out;
    }

    out.nominal = task.nominal;
    const int right = int(std::count_if(task.answers.begin(), task.answers.end(),
                                        [](const TaskAnswer &a) { return a.correct; }));
    // XP.10: unanswered assessment questions count as wrong.
    const int wrong = int(task.answers.size()) - right + task.unanswered;
    // XP.10: a practice test counts as passed at a score of at least 0.8.
    const bool passed = task.kind == TaskKind::PracticeTest ? 5 * right >= 4 * (right + wrong) : task.passed;
    out.blownOff = isBlownOff(passed, task.answers); // XP.14
    out.band = xpBand(passed, right, wrong, out.blownOff);
    if (!out.blownOff) {
        state.run = 0; // XP.15: the run ends at a task that is not blown off.
        out.award = bandAward(*out.band, task.nominal);
        return out;
    }
    ++state.run;
    ++state.blownOff;
    const int full = state.run == 1 ? FIRST_PENALTY : LATER_PENALTY; // XP.15
    out.award = full;
    if (const std::optional<int> cap = rampCap(state.blownOff)) { // XP.16
        out.award = std::max(full, *cap);
        out.fullPenalty = full; // XP.17
    }
    return out;
}

long long localDay(Day at, Day utcOffset)
{
    return (long long)std::floor(at + utcOffset); // XP.22
}

int weekday(long long localDay)
{
    // Day 0, 1970-01-01, was a Thursday.
    return int(((localDay + 3) % 7 + 7) % 7);
}

int xpTotal(const std::vector<XpEntry> &entries)
{
    int total = 0; // XP.22: no floor.
    for (const XpEntry &e : entries)
        total += e.award;
    return total;
}

int dayXp(const std::vector<XpEntry> &entries, long long day, Day utcOffset)
{
    int total = 0; // XP.22
    for (const XpEntry &e : entries)
        if (localDay(e.at, utcOffset) == day)
            total += e.award;
    return total;
}

int clockXp(const std::vector<int> &awards)
{
    int total = 0; // XP.23: penalties neither add nor take away.
    for (int a : awards)
        total += std::max(0, a);
    return total;
}

int dailyGoal(std::optional<int> setGoal)
{
    return setGoal.value_or(DEFAULT_DAILY_GOAL); // XP.24
}

std::optional<int> acceptDailyGoal(double requested)
{
    // XP.24: a whole number of XP, 1 or more.
    if (!(requested >= 1) || requested > double(std::numeric_limits<int>::max()) ||
        requested != std::floor(requested))
        return std::nullopt;
    return int(requested);
}

bool goalMet(int dayXp, int goal)
{
    return dayXp >= goal; // XP.24
}

Pace pace(const std::vector<XpEntry> &entries, Day now, Day utcOffset)
{
    return paceSpan(entries, now, utcOffset); // XP.25
}

int remainingNominalXp(const std::vector<int> &unlearnedKpCounts, const std::vector<int> &unpassedMultistepQuestions)
{
    int total = 0; // XP.26
    for (int kps : unlearnedKpCounts)
        total += lessonNominalXp(kps); // XP.5
    for (int questions : unpassedMultistepQuestions)
        total += quizNominalXp(questions); // CONT.47
    return total;
}

std::optional<long long> completionDay(const std::vector<XpEntry> &entries, Day now, Day utcOffset, int remainingNominal)
{
    const Pace span = paceSpan(entries, now, utcOffset);
    // XP.26: D = span XP / span days; no estimate when D <= 0.
    if (span.xp <= 0)
        return std::nullopt;
    long long positive = 0;
    long long positiveLessons = 0;
    for (const XpEntry &e : entries)
        if (const long long d = localDay(e.at, utcOffset); d >= span.first && d <= span.last && e.award > 0) {
            positive += e.award;
            if (e.lesson)
                positiveLessons += e.award;
        }
    // R / D = remaining × ratio × days / xp, in whole numbers so the rounding up is exact.
    long long numerator = (long long)std::max(0, remainingNominal) * span.days;
    long long denominator = span.xp;
    if (positiveLessons > 0) {
        numerator *= positive;
        denominator *= positiveLessons;
    } else {
        numerator *= DEFAULT_RATIO;
    }
    return span.last + ceilDiv(numerator, denominator);
}

double courseProgress(int learnedTopics, int topics, int passedRequired, int required)
{
    // XP.27: each required multistep is one more unit (CONT.49).
    const int units = topics + required;
    return units > 0 ? double(learnedTopics + passedRequired) / units : 0;
}

std::vector<int> leagueMembers(const std::vector<LeagueStanding> &learners, int tier)
{
    std::vector<int> out; // XP.29, XP.30
    for (int i = 0; i < int(learners.size()); ++i)
        if (!learners[std::size_t(i)].optedOut && learners[std::size_t(i)].tier == tier)
            out.push_back(i);
    return out;
}

long long weekStart(long long localDay)
{
    return localDay - weekday(localDay); // XP.31: weeks run Monday to Sunday.
}

int weekXp(const std::vector<XpEntry> &entries, long long monday, Day utcOffset)
{
    int total = 0; // XP.31: net of penalties.
    for (const XpEntry &e : entries)
        if (const long long d = localDay(e.at, utcOffset); d >= monday && d < monday + 7)
            total += e.award;
    return total;
}

std::vector<LeaderboardRow> leaderboard(const std::vector<int> &weekXp)
{
    std::vector<LeaderboardRow> rows; // XP.31
    for (int i = 0; i < int(weekXp.size()); ++i) {
        const int xp = weekXp[std::size_t(i)];
        const int more = int(std::count_if(weekXp.begin(), weekXp.end(), [xp](int o) { return o > xp; }));
        rows.push_back({i, xp, 1 + more});
    }
    std::stable_sort(rows.begin(), rows.end(), [](const LeaderboardRow &a, const LeaderboardRow &b) {
        return a.weekXp > b.weekXp;
    });
    return rows;
}

bool weekEnded(long long monday, Day now, Day utcOffset)
{
    return localDay(now, utcOffset) >= monday + 7; // XP.32
}

std::vector<int> settleLeague(int tier, const std::vector<int> &weekXp)
{
    if (tier < 1)
        throw std::invalid_argument("tiers start at 1");
    const int n = int(weekXp.size());
    std::vector<int> out(weekXp.size(), tier);
    if (n < 2)
        return out; // XP.32: a league of one settles with no move.
    const int k = (n + 3) / 4; // n / 4 rounded up
    for (int i = 0; i < n; ++i) {
        const int xp = weekXp[std::size_t(i)];
        const int more = int(std::count_if(weekXp.begin(), weekXp.end(), [xp](int o) { return o > xp; }));
        const int less = int(std::count_if(weekXp.begin(), weekXp.end(), [xp](int o) { return o < xp; }));
        const bool nearTop = more < k;
        const bool nearBottom = less < k;
        if (nearTop && !nearBottom && xp > 0)
            out[std::size_t(i)] = tier + 1;
        else if (nearBottom && !nearTop && tier > 1)
            out[std::size_t(i)] = tier - 1;
    }
    return out;
}

} // namespace omalearn
