// Conformance tests for the task run rules: the lesson attempt and KP rule (spec/method/lessons.md,
// LES.10-19, LES.22-24, LES.26), the review rule (reviews.md, REV.6-8, REV.13-19) and the question
// picker over one shared history (QUIZ.15, PLACE.13, CONT.12, CONT.25). Answers are written R
// (right) and W (wrong). Each case names the statement it checks.
#include "doctest.h"

#include <omalearn/rng.h>
#include <omalearn/taskrun.h>

#include <algorithm>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

using namespace omalearn;
using doctest::Approx;

namespace {

using Answers = std::vector<TaskAnswer>;

/** One answer, right or wrong, in 30 seconds: the time is no evidence (LES.7, REV.12). */
TaskAnswer graded(bool right) { return {right, 30}; }

/** "RWR" as answers. */
Answers seq(const std::string &text)
{
    Answers out;
    for (char c : text)
        out.push_back(graded(c == 'R'));
    return out;
}

/** The right answers in `s`. */
int rightCount(const Answers &s)
{
    return int(std::count_if(s.begin(), s.end(), [](const TaskAnswer &a) { return a.correct; }));
}

/** Every answer sequence of length 1..n. */
std::vector<Answers> allSequences(int n)
{
    std::vector<Answers> out;
    for (int len = 1; len <= n; ++len)
        for (int bits = 0; bits < (1 << len); ++bits) {
            Answers s;
            for (int i = 0; i < len; ++i)
                s.push_back(graded((bits >> i) & 1));
            out.push_back(s);
        }
    return out;
}

/** A bank of `n` questions named prefix0, prefix1, ... */
std::vector<QuestionId> bank(const std::string &prefix, int n)
{
    std::vector<QuestionId> out;
    for (int i = 0; i < n; ++i)
        out.push_back(prefix + std::to_string(i));
    return out;
}

/** Runs one KP of a lesson attempt through the picker, adding every question shown to `history`. */
std::vector<QuestionId> runKp(const std::vector<QuestionId> &kpBank, const std::string &answers, QuestionHistory &history,
                              Rng &rng)
{
    std::vector<QuestionId> asked;
    Answers given;
    for (char c : answers) {
        const QuestionId q = pickQuestion(kpBank, history, rng);
        history.push_back(q);
        asked.push_back(q);
        given.push_back(graded(c == 'R'));
        if (replayLessonAttempt(1, given).verdict != RunVerdict::Continue)
            break;
    }
    return asked;
}

bool contains(const std::vector<QuestionId> &v, const QuestionId &q) { return std::find(v.begin(), v.end(), q) != v.end(); }

} // namespace

// ---------------------------------------------------------------------------------------------
// Lessons

TEST_CASE("LES.7 REV.12 answer time plays no part in a lesson or a review")
{
    const Answers slow = {{true, 600}, {false, 2}, {true, 90}, {true, 1}, {false, 300}};
    Answers fast = slow;
    for (TaskAnswer &a : fast)
        a.seconds = 3;
    const LessonAttempt a = replayLessonAttempt(2, slow);
    const LessonAttempt b = replayLessonAttempt(2, fast);
    CHECK(a.verdict == b.verdict);
    CHECK(a.kp == b.kp);
    CHECK(a.kpAsked == b.kpAsked);
    CHECK(a.correct == b.correct);
    const Answers review(slow.begin(), slow.begin() + 4);
    const Answers quick(fast.begin(), fast.begin() + 4);
    CHECK(replayReview(review).verdict == replayReview(quick).verdict);
    CHECK(replayReview(review).asked == replayReview(quick).asked);
}

TEST_CASE("LES.11 a KP asks at least 2 and at most 5 questions, whatever the answers")
{
    for (const auto &s : allSequences(5)) {
        // Feed answers one at a time until the KP ends; it must end within 2 to 5.
        Answers given;
        LessonAttempt a;
        for (const TaskAnswer &r : s) {
            given.push_back(r);
            a = replayLessonAttempt(1, given);
            if (a.verdict != RunVerdict::Continue)
                break;
        }
        if (a.verdict == RunVerdict::Continue) {
            CHECK(given.size() < 5);
        } else {
            CHECK(a.asked >= 2);
            CHECK(a.asked <= 5);
        }
    }
}

TEST_CASE("LES.12 a KP passes at its 2nd right answer, consecutive or not")
{
    for (const char *s : {"RR", "RWR", "WRWR", "WWWRR"}) {
        const LessonAttempt a = replayLessonAttempt(1, seq(s));
        CHECK(a.verdict == RunVerdict::Pass);
        CHECK(a.asked == int(std::string(s).size()));
    }
    // Before the 2nd right answer it goes on.
    CHECK(replayLessonAttempt(1, seq("R")).verdict == RunVerdict::Continue);
    CHECK(replayLessonAttempt(1, seq("WRW")).verdict == RunVerdict::Continue);
}

TEST_CASE("LES.13 a KP fails at its 4th wrong answer, with no question that cannot change the outcome")
{
    const LessonAttempt a = replayLessonAttempt(1, seq("WWWW"));
    CHECK(a.verdict == RunVerdict::Fail);
    CHECK(a.asked == 4);
    CHECK_THROWS_AS(replayLessonAttempt(1, seq("WWWWR")), std::invalid_argument);

    CHECK(replayLessonAttempt(1, seq("RWWW")).verdict == RunVerdict::Continue);
    const LessonAttempt b = replayLessonAttempt(1, seq("RWWWW"));
    CHECK(b.verdict == RunVerdict::Fail);
    CHECK(b.asked == 5);
}

TEST_CASE("LES.14 the same answers give the same KP outcome in any KP")
{
    for (const char *s : {"RWR", "WWWW", "WRWR", "RWWWW"}) {
        // KP1 of a 1-KP lesson against KP3 of a 3-KP lesson after two clean KPs.
        const LessonAttempt first = replayLessonAttempt(1, seq(s));
        const LessonAttempt third = replayLessonAttempt(3, seq(std::string("RRRR") + s));
        CHECK(third.kp == 2);
        CHECK(third.verdict == first.verdict);
        CHECK(third.kpAsked == first.kpAsked);
        CHECK(third.kpCorrect == first.kpCorrect);
    }
}

TEST_CASE("LES.15 the next KP starts only after the current one is passed")
{
    LessonAttempt a = replayLessonAttempt(3, seq("WRW"));
    CHECK(a.kp == 0);
    a = replayLessonAttempt(3, seq("WRWR"));
    CHECK(a.kp == 1);
    CHECK(a.kpAsked == 0);
    CHECK(a.kpCorrect == 0);
    CHECK(a.verdict == RunVerdict::Continue);
}

TEST_CASE("LES.16 a lesson passes with its last KP, wrong answers along the way or not")
{
    const LessonAttempt mixed = replayLessonAttempt(3, seq("RWR" "RR" "WRR"));
    const LessonAttempt clean = replayLessonAttempt(3, seq("RRRRRR"));
    CHECK(mixed.verdict == RunVerdict::Pass);
    CHECK(clean.verdict == RunVerdict::Pass);
    CHECK(mixed.kp == 2);
    CHECK_THROWS_AS(replayLessonAttempt(3, seq("RRRRRRR")), std::invalid_argument);
}

TEST_CASE("LES.18 failing any KP fails the attempt at once")
{
    const LessonAttempt a = replayLessonAttempt(4, seq("RR" "WWWW"));
    CHECK(a.verdict == RunVerdict::Fail);
    CHECK(a.kp == 1);
    CHECK_THROWS_AS(replayLessonAttempt(4, seq("RR" "WWWW" "R")), std::invalid_argument);
}

TEST_CASE("LES.19 a failed attempt records its reach; further progress is a higher reach or a pass")
{
    const LessonAttempt atKp2 = replayLessonAttempt(4, seq("RR" "WWWW"));
    CHECK(attemptReach(atKp2) == 2);
    const LessonAttempt atKp3 = replayLessonAttempt(4, seq("RR" "RR" "RWWWW"));
    CHECK(attemptReach(atKp3) == 3);
    const LessonAttempt atKp1 = replayLessonAttempt(4, seq("WWWW"));
    CHECK(attemptReach(atKp1) == 1);
    const LessonAttempt passed = replayLessonAttempt(4, seq("RRRRRRRR"));

    CHECK(madeFurtherProgress(2, atKp3));
    CHECK_FALSE(madeFurtherProgress(2, atKp2));
    CHECK_FALSE(madeFurtherProgress(2, atKp1));
    CHECK(madeFurtherProgress(4, passed));
    CHECK_THROWS_AS(attemptReach(passed), std::invalid_argument);
    CHECK_THROWS_AS(madeFurtherProgress(2, replayLessonAttempt(4, seq("RR"))), std::invalid_argument);
}

TEST_CASE("LES.19 REP.12 a passed attempt gives one pass event with q the fraction right; a failed one none (LES.20)")
{
    const LessonAttempt passed = replayLessonAttempt(2, seq("RWR" "WRR"));
    const auto event = lessonEvent(passed, 3.5);
    REQUIRE(event);
    CHECK(event->passed);
    CHECK(event->time == 3.5);
    CHECK(event->q == Approx(4.0 / 6));
    CHECK(lessonEvent(replayLessonAttempt(1, seq("RR")), 0)->q == 1.0);

    CHECK_FALSE(lessonEvent(replayLessonAttempt(2, seq("RR" "WWWW")), 1));
    CHECK_FALSE(lessonEvent(replayLessonAttempt(2, seq("RR" "R")), 1)); // LES.22 unfinished
}

TEST_CASE("LES.22 an unfinished attempt resumes in the same KP with its answers still counting")
{
    const Answers soFar = seq("RR" "R");
    const LessonAttempt stopped = replayLessonAttempt(3, soFar);
    CHECK(stopped.verdict == RunVerdict::Continue);
    CHECK(stopped.kp == 1);
    CHECK(stopped.kpCorrect == 1);
    Answers resumed = soFar;
    resumed.push_back(graded(true));
    const LessonAttempt after = replayLessonAttempt(3, resumed);
    CHECK(after.kp == 2);
    CHECK(after.kpAsked == 0);
}

TEST_CASE("LES.23 a new attempt starts at KP1 with no answers counted")
{
    const LessonAttempt fresh = replayLessonAttempt(3, {});
    CHECK(fresh.verdict == RunVerdict::Continue);
    CHECK(fresh.kp == 0);
    CHECK(fresh.kpAsked == 0);
    CHECK(fresh.asked == 0);
    CHECK_THROWS_AS(replayLessonAttempt(0, {}), std::invalid_argument);
}

TEST_CASE("LES.10 within one attempt a KP with a bank of 10 asks 5 different questions")
{
    for (std::uint32_t seed = 0; seed < 50; ++seed) {
        Rng rng(seed);
        QuestionHistory history;
        const auto asked = runKp(bank("q", 10), "RWWWW", history, rng);
        REQUIRE(asked.size() == 5);
        CHECK(std::set<QuestionId>(asked.begin(), asked.end()).size() == 5);
    }
}

TEST_CASE("LES.10 a bank smaller than the KP needs reuses the question shown longest ago")
{
    Rng rng(7);
    QuestionHistory history;
    const auto asked = runKp(bank("q", 3), "WWWW", history, rng);
    REQUIRE(asked.size() == 4);
    CHECK(std::set<QuestionId>(asked.begin(), asked.begin() + 3).size() == 3);
    CHECK(asked[3] == asked[0]);
}

TEST_CASE("LES.24 a re-attempt asks none of the questions of the failed attempt while the bank has others")
{
    for (std::uint32_t seed = 0; seed < 50; ++seed) {
        Rng rng(seed);
        QuestionHistory history;
        const auto first = runKp(bank("q", 10), "WWWW", history, rng);
        REQUIRE(first.size() == 4);
        const auto second = runKp(bank("q", 10), "RWWWW", history, rng);
        for (const QuestionId &q : second)
            CHECK_FALSE(contains(first, q));
    }
}

TEST_CASE("LES.24 a bank of 3 all used repeats the one asked longest ago")
{
    Rng rng(1);
    const QuestionHistory history = {"q2", "q0", "q1"};
    CHECK(pickQuestion(bank("q", 3), history, rng) == "q2");
    // The latest showing is what counts: q2 shown again later is no longer the oldest.
    const QuestionHistory again = {"q2", "q0", "q1", "q2"};
    CHECK(pickQuestion(bank("q", 3), again, rng) == "q0");
}

TEST_CASE("LES.26 a question shown on the diagnostic is not asked in the lesson while its bank has another")
{
    const auto lastKp = bank("t.k3.", 10);
    for (std::uint32_t seed = 0; seed < 50; ++seed) {
        Rng rng(seed);
        QuestionHistory history = {"other.topic.q", lastKp[4]};
        const auto asked = runKp(lastKp, "WWWRW", history, rng);
        CHECK_FALSE(contains(asked, lastKp[4]));
    }
}

// ---------------------------------------------------------------------------------------------
// Reviews

TEST_CASE("REV.13 a review ends after 3, 4 or 5 questions, never fewer or more")
{
    for (const auto &s : allSequences(5)) {
        Answers given;
        ReviewRun r;
        for (const TaskAnswer &a : s) {
            given.push_back(a);
            r = replayReview(given);
            if (r.verdict != RunVerdict::Continue)
                break;
        }
        if (r.verdict == RunVerdict::Continue) {
            CHECK(given.size() < 5);
        } else {
            CHECK(r.asked >= 3);
            CHECK(r.asked <= 5);
        }
    }
}

TEST_CASE("REV.14 no answer sequence with exactly one right answer passes")
{
    for (const auto &s : allSequences(5)) {
        if (rightCount(s) != 1)
            continue;
        ReviewRun r;
        try {
            r = replayReview(s);
        } catch (const std::invalid_argument &) {
            continue; // ended before the whole sequence
        }
        CHECK(r.verdict != RunVerdict::Pass);
    }
}

TEST_CASE("REV.15 the order of the answers matters, not only the count")
{
    CHECK(replayReview(seq("WRWRR")).verdict == RunVerdict::Pass);
    // RRWRW: the 5th answer decides it, after 3 right of 5 either way.
    const ReviewRun r = replayReview(seq("RRWRW"));
    CHECK(r.verdict == RunVerdict::Fail);
    CHECK(r.correct == 3);
}

TEST_CASE("REV.16 a review passes at 3 right answers with the last two right")
{
    CHECK(replayReview(seq("RRR")).verdict == RunVerdict::Pass);
    CHECK(replayReview(seq("WRRR")).verdict == RunVerdict::Pass);
    CHECK(replayReview(seq("RRWRR")).verdict == RunVerdict::Pass);
    CHECK(replayReview(seq("WWRRR")).verdict == RunVerdict::Pass);
    CHECK(replayReview(seq("RRR")).asked == 3);
    CHECK(replayReview(seq("WRRR")).asked == 4);
    CHECK_THROWS_AS(replayReview(seq("RRRR")), std::invalid_argument);
}

TEST_CASE("REV.17 a review fails as soon as a pass is impossible")
{
    CHECK(replayReview(seq("WWW")).verdict == RunVerdict::Fail);
    CHECK(replayReview(seq("RRWW")).verdict == RunVerdict::Fail);
    CHECK(replayReview(seq("WRRW")).verdict == RunVerdict::Fail);
    CHECK(replayReview(seq("RRWRW")).verdict == RunVerdict::Fail);
    CHECK(replayReview(seq("WRR")).verdict == RunVerdict::Continue);
}

TEST_CASE("REV.17 failing is exactly: no way of answering the questions left could pass")
{
    // An oracle written from REV.16 alone: 3 or more right with the two latest right.
    const auto meets16 = [](const Answers &s) {
        return rightCount(s) >= 3 && s.size() >= 2 && s[s.size() - 1].correct && s[s.size() - 2].correct;
    };
    // Some answers to the questions left, up to the 5th, meet REV.16 somewhere.
    const auto canStillPass = [&](const Answers &s) {
        for (const auto &rest : allSequences(5 - int(s.size()))) {
            Answers full = s;
            full.insert(full.end(), rest.begin(), rest.end());
            if (meets16(full))
                return true;
        }
        return false;
    };
    int fails = 0;
    for (const auto &s : allSequences(5)) {
        ReviewRun r;
        try {
            r = replayReview(s);
        } catch (const std::invalid_argument &) {
            continue; // ended before the whole sequence
        }
        if (r.verdict == RunVerdict::Pass)
            CHECK(meets16(s));
        if (r.verdict == RunVerdict::Continue)
            CHECK(canStillPass(s));
        if (r.verdict == RunVerdict::Fail) {
            ++fails;
            CHECK_FALSE(meets16(s));
            CHECK_FALSE(canStillPass(s));
            // The equivalent counting form.
            const int correct = rightCount(s);
            const int left = 5 - int(s.size());
            CHECK((correct + left < 3 || (!s.back().correct && left < 2)));
        }
    }
    CHECK(fails > 0);
}

TEST_CASE("REV.18 the same answers give the same length and outcome every time")
{
    for (const auto &s : allSequences(5)) {
        try {
            const ReviewRun a = replayReview(s);
            const ReviewRun b = replayReview(s);
            CHECK(a.verdict == b.verdict);
            CHECK(a.asked == b.asked);
        } catch (const std::invalid_argument &) {
        }
    }
}

TEST_CASE("REV.19 a finished review gives one event with q = right / asked at the last answer's time")
{
    const auto passed = reviewEvent(replayReview(seq("WRWRR")), 12.25);
    REQUIRE(passed);
    CHECK(passed->passed);
    CHECK(passed->q == Approx(0.6));
    CHECK(passed->time == 12.25);
    const auto failed = reviewEvent(replayReview(seq("RRWW")), 3);
    REQUIRE(failed);
    CHECK_FALSE(failed->passed);
    CHECK(failed->q == Approx(0.5));
    CHECK_FALSE(reviewEvent(replayReview(seq("RW")), 3)); // REV.22 unfinished: no event
}

TEST_CASE("REV.6 a review never asks a question answered in the lesson while the KP's bank has another")
{
    const auto kp = bank("q", 10);
    for (std::uint32_t seed = 0; seed < 50; ++seed) {
        Rng rng(seed);
        const QuestionHistory lesson = {"q0", "q1", "q2", "q3"};
        QuestionHistory history = lesson;
        for (int i = 0; i < 5; ++i) {
            const QuestionId q = pickQuestion(kp, history, rng);
            CHECK_FALSE(contains(lesson, q));
            history.push_back(q);
        }
    }
}

TEST_CASE("REV.7 no repeat within a review; a later review prefers questions never asked, then the oldest")
{
    const auto kp = bank("q", 10);
    Rng rng(3);
    QuestionHistory history;
    std::vector<QuestionId> first;
    for (int i = 0; i < 5; ++i) {
        first.push_back(pickQuestion(kp, history, rng));
        history.push_back(first.back());
    }
    CHECK(std::set<QuestionId>(first.begin(), first.end()).size() == 5);
    for (int i = 0; i < 5; ++i) {
        const QuestionId q = pickQuestion(kp, history, rng);
        CHECK_FALSE(contains(first, q));
        history.push_back(q);
    }
    // All 10 asked now: the next one is the first ever asked.
    CHECK(pickQuestion(kp, history, rng) == history.front());
}

TEST_CASE("REV.8 a review spreads its questions over the KPs, never the same KP twice in a row when there is a choice")
{
    std::set<std::vector<int>> orders;
    for (std::uint32_t seed = 0; seed < 40; ++seed) {
        Rng rng(seed);
        std::vector<int> kps;
        for (int i = 0; i < 5; ++i)
            kps.push_back(pickReviewKp(3, kps, rng));
        std::map<int, int> counts;
        for (int k : kps)
            ++counts[k];
        std::vector<int> spread;
        for (const auto &[k, n] : counts)
            spread.push_back(n);
        std::sort(spread.begin(), spread.end());
        CHECK(spread == std::vector<int>{1, 2, 2});
        for (std::size_t i = 1; i < kps.size(); ++i)
            CHECK(kps[i] != kps[i - 1]);
        orders.insert(kps);

        // The same seed gives the same order.
        Rng again(seed);
        std::vector<int> replay;
        for (int i = 0; i < 5; ++i)
            replay.push_back(pickReviewKp(3, replay, again));
        CHECK(replay == kps);
    }
    CHECK(orders.size() > 1); // ties are drawn, not fixed

    Rng one(5);
    std::vector<int> single;
    for (int i = 0; i < 5; ++i)
        single.push_back(pickReviewKp(1, single, one));
    CHECK(single == std::vector<int>(5, 0));
    CHECK_THROWS_AS(pickReviewKp(0, {}, one), std::invalid_argument);
}

TEST_CASE("REV.8 the previous KP is taken again only when it alone has the fewest questions")
{
    Rng rng(2);
    // KP0 asked once, KP1 twice: KP0 alone has the fewest, so it comes again after itself.
    CHECK(pickReviewKp(2, {1, 1, 0}, rng) == 0);
}

// ---------------------------------------------------------------------------------------------
// Quizzes, diagnostics and the draw itself

TEST_CASE("QUIZ.15 a quiz question comes from one of the topic's KP banks, drawn with the seed, and not from the lesson")
{
    const std::vector<std::vector<QuestionId>> kps = {bank("a", 10), bank("b", 10), bank("c", 10)};
    const QuestionHistory lesson = {"a0", "a1", "b0", "b1", "c0", "c1", "c2"};
    std::set<int> picked;
    for (std::uint32_t seed = 0; seed < 60; ++seed) {
        Rng rng(seed);
        const int kp = pickQuizKp(3, rng);
        REQUIRE(kp >= 0);
        REQUIRE(kp < 3);
        picked.insert(kp);
        const QuestionId q = pickQuestion(kps[std::size_t(kp)], lesson, rng);
        CHECK(contains(kps[std::size_t(kp)], q));
        CHECK_FALSE(contains(lesson, q));

        Rng again(seed);
        CHECK(pickQuizKp(3, again) == kp);
    }
    CHECK(picked.size() == 3);
}

TEST_CASE("PLACE.13 a diagnostic question comes from the topic's last KP")
{
    CHECK(diagnosticKp(3) == 2);
    CHECK(diagnosticKp(1) == 0);
    CHECK_THROWS_AS(diagnosticKp(0), std::invalid_argument);
}

TEST_CASE("CONT.12 the same state and seed pick the same question; over seeds every question comes up")
{
    const auto kp = bank("q", 10);
    const QuestionHistory history = {"x", "y"};
    std::set<QuestionId> seen;
    for (std::uint32_t seed = 0; seed < 200; ++seed) {
        Rng a(seed), b(seed);
        const QuestionId q = pickQuestion(kp, history, a);
        CHECK(pickQuestion(kp, history, b) == q);
        seen.insert(q);
    }
    CHECK(seen.size() == 10);
    Rng rng(0);
    CHECK_THROWS_AS(pickQuestion({}, history, rng), std::invalid_argument);
}

TEST_CASE("CONT.25 a question's option order comes from its identity alone and spreads the right option")
{
    const std::vector<int> once = optionOrder("t/item-3", 4);
    CHECK(optionOrder("t/item-3", 4) == once);
    std::vector<int> sorted = once;
    std::sort(sorted.begin(), sorted.end());
    CHECK(sorted == std::vector<int>{0, 1, 2, 3});

    // Written right option first: over 200 questions it lands in every position.
    std::map<int, int> rightAt;
    for (int i = 0; i < 200; ++i) {
        const std::vector<int> order = optionOrder("t/item-" + std::to_string(i), 4);
        const auto pos = std::find(order.begin(), order.end(), 0) - order.begin();
        ++rightAt[int(pos)];
    }
    CHECK(rightAt.size() == 4);
    for (const auto &[pos, n] : rightAt)
        CHECK(n > 25);

    // A blank's place is part of its identity.
    bool differs = false;
    for (int i = 0; i < 20 && !differs; ++i)
        differs = optionOrder("t/item/blank" + std::to_string(i), 4) != optionOrder("t/item/blank" + std::to_string(i + 1), 4);
    CHECK(differs);
    CHECK(optionOrder("t/one", 1) == std::vector<int>{0});
}
