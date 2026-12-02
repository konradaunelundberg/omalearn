#include "omalearn/taskrun.h"

#include <algorithm>
#include <map>
#include <stdexcept>

namespace omalearn {
namespace {

/** A KP passes at this many right answers (LES.12) ... */
constexpr int KP_PASS_RIGHT = 2;
/** ... within at most this many questions (LES.11), so it fails at this many wrong (LES.13). */
constexpr int KP_MAX_QUESTIONS = 5;
constexpr int KP_FAIL_WRONG = KP_MAX_QUESTIONS - KP_PASS_RIGHT + 1;

/** A review passes at this many right answers, the two latest right (REV.16) ... */
constexpr int REVIEW_PASS_RIGHT = 3;
/** ... within at most this many questions (REV.13). */
constexpr int REVIEW_MAX_QUESTIONS = 5;

void needKps(int kpCount)
{
    if (kpCount < 1)
        throw std::invalid_argument("a lesson has at least one knowledge point");
}

} // namespace

LessonAttempt replayLessonAttempt(int kpCount, const std::vector<TaskAnswer> &answers)
{
    needKps(kpCount);
    LessonAttempt a; // LES.23: KP1, nothing counted
    for (const TaskAnswer &answer : answers) {
        const bool right = answer.correct; // LES.7, REV.12: only right or wrong is evidence
        if (a.verdict != RunVerdict::Continue)
            throw std::invalid_argument("an answer after the attempt ended");
        ++a.asked;
        ++a.kpAsked;
        if (right) {
            ++a.correct;
            ++a.kpCorrect;
        }
        if (a.kpCorrect >= KP_PASS_RIGHT) { // LES.12
            if (a.kp + 1 == kpCount) {
                a.verdict = RunVerdict::Pass; // LES.16
            } else {
                ++a.kp; // LES.15
                a.kpAsked = 0;
                a.kpCorrect = 0;
            }
        } else if (a.kpAsked - a.kpCorrect >= KP_FAIL_WRONG) { // LES.13
            a.verdict = RunVerdict::Fail; // LES.18
        }
    }
    return a;
}

int attemptReach(const LessonAttempt &attempt)
{
    if (attempt.verdict != RunVerdict::Fail)
        throw std::invalid_argument("only a failed attempt has a reach");
    return attempt.kp + 1; // LES.19
}

bool madeFurtherProgress(int previousReach, const LessonAttempt &later)
{
    if (later.verdict == RunVerdict::Continue)
        throw std::invalid_argument("an unfinished attempt is neither passed nor failed");
    return later.verdict == RunVerdict::Pass || attemptReach(later) > previousReach; // LES.19
}

std::optional<RepetitionEvent> lessonEvent(const LessonAttempt &attempt, Day time)
{
    if (attempt.verdict != RunVerdict::Pass) // LES.20, LES.22
        return std::nullopt;
    return RepetitionEvent{time, true, double(attempt.correct) / attempt.asked}; // REP.12
}

ReviewRun replayReview(const std::vector<TaskAnswer> &answers)
{
    ReviewRun r;
    bool lastRight = false, beforeLastRight = false;
    for (const TaskAnswer &answer : answers) {
        const bool right = answer.correct; // LES.7, REV.12: only right or wrong is evidence
        if (r.verdict != RunVerdict::Continue)
            throw std::invalid_argument("an answer after the review ended");
        ++r.asked;
        if (right)
            ++r.correct;
        beforeLastRight = lastRight;
        lastRight = right;
        const int left = REVIEW_MAX_QUESTIONS - r.asked;
        if (r.correct >= REVIEW_PASS_RIGHT && lastRight && beforeLastRight)
            r.verdict = RunVerdict::Pass; // REV.16
        else if (r.correct + left < REVIEW_PASS_RIGHT || (!lastRight && left < 2) || left == 0)
            r.verdict = RunVerdict::Fail; // REV.17, REV.13
    }
    return r;
}

std::optional<RepetitionEvent> reviewEvent(const ReviewRun &review, Day time)
{
    if (review.verdict == RunVerdict::Continue) // REV.22
        return std::nullopt;
    return RepetitionEvent{time, review.verdict == RunVerdict::Pass, double(review.correct) / review.asked}; // REV.19
}

QuestionId pickQuestion(const std::vector<QuestionId> &bank, const QuestionHistory &history, Rng &rng)
{
    if (bank.empty())
        throw std::invalid_argument("a question bank is empty");
    // The latest showing of each question (LES.26).
    std::map<QuestionId, std::size_t> latest;
    for (std::size_t i = 0; i < history.size(); ++i)
        latest[history[i]] = i;

    std::vector<const QuestionId *> unseen;
    for (const QuestionId &q : bank)
        if (!latest.contains(q))
            unseen.push_back(&q);
    if (!unseen.empty()) // LES.24, REV.7: never-asked first, drawn by CONT.12
        return *unseen[std::size_t(rng.intBelow(std::int64_t(unseen.size())))];

    // The bank is used up: reuse the one asked longest ago (LES.10, LES.24, REV.6, REV.7).
    return *std::min_element(bank.begin(), bank.end(),
                             [&](const QuestionId &x, const QuestionId &y) { return latest.at(x) < latest.at(y); });
}

int pickReviewKp(int kpCount, const std::vector<int> &kpsSoFar, Rng &rng)
{
    needKps(kpCount);
    std::vector<int> counts(std::size_t(kpCount), 0);
    for (int k : kpsSoFar)
        ++counts.at(std::size_t(k));
    const int fewest = *std::min_element(counts.begin(), counts.end());
    std::vector<int> candidates;
    for (int k = 0; k < kpCount; ++k)
        if (counts[std::size_t(k)] == fewest)
            candidates.push_back(k);
    // REV.8: not the previous question's KP when another of the fewest exists.
    if (!kpsSoFar.empty() && candidates.size() > 1)
        std::erase(candidates, kpsSoFar.back());
    return candidates[std::size_t(rng.intBelow(std::int64_t(candidates.size())))];
}

int pickQuizKp(int kpCount, Rng &rng)
{
    needKps(kpCount);
    return int(rng.intBelow(kpCount)); // QUIZ.15
}

int diagnosticKp(int kpCount)
{
    needKps(kpCount);
    return kpCount - 1; // PLACE.13
}

std::vector<int> optionOrder(std::string_view identity, int count)
{
    // CONT.25: one draw from the identity alone; the fixed seed keeps it apart from any session.
    Rng rng = Rng(0).fork(identity);
    std::vector<int> order;
    for (int i = 0; i < count; ++i)
        order.push_back(i);
    for (int i = count - 1; i > 0; --i)
        std::swap(order[std::size_t(i)], order[std::size_t(rng.intBelow(i + 1))]);
    return order;
}

} // namespace omalearn
