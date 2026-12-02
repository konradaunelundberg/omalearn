#include "omalearn/remediation.h"

#include "omalearn/placement.h"

#include <algorithm>

namespace omalearn {
namespace {

WaitingLesson *findWaiting(Remediation &state, int topic)
{
    for (WaitingLesson &w : state.waiting)
        if (w.topic == topic)
            return &w;
    return nullptr;
}

const WaitingLesson *findWaiting(const Remediation &state, int topic)
{
    for (const WaitingLesson &w : state.waiting)
        if (w.topic == topic)
            return &w;
    return nullptr;
}

/** The key prerequisites of the KP a waiting lesson failed at (GRAPH.15), in topic order. */
std::vector<int> failedKpKeys(const Graph &graph, const WaitingLesson &w)
{
    return lessonFailureTopics(graph, w.topic, w.kp);
}

bool allLearned(const std::vector<int> &topics, const std::vector<bool> &learned)
{
    return std::all_of(topics.begin(), topics.end(), [&](int t) { return learned[std::size_t(t)]; });
}

} // namespace

bool isPlateau(const Remediation &state, int topic, const LessonAttempt &attempt)
{
    // REM.9: the finished attempt just before failed (the lesson waits) and this one failed
    // without getting further (LES.19).
    const WaitingLesson *before = findWaiting(state, topic);
    return attempt.verdict == RunVerdict::Fail && before && !madeFurtherProgress(before->kp + 1, attempt);
}

std::vector<int> finishLesson(const Graph &graph, Remediation &state, int topic, const LessonAttempt &attempt, Day end,
                              const Schedules &schedules, const std::vector<int> &masteryFloor)
{
    if (attempt.verdict == RunVerdict::Continue)
        return {}; // LES.22: not finished
    if (attempt.verdict == RunVerdict::Pass) {
        // REM.7, REM.19: an attempt passed ends the wait; a later failure is a first failure again.
        std::erase_if(state.waiting, [&](const WaitingLesson &w) { return w.topic == topic; });
        return {};
    }

    const bool plateau = isPlateau(state, topic, attempt);
    WaitingLesson *w = findWaiting(state, topic);
    if (!w) {
        const auto at = std::find_if(state.waiting.begin(), state.waiting.end(),
                                     [&](const WaitingLesson &x) { return x.topic > topic; });
        w = &*state.waiting.insert(at, WaitingLesson{topic, end, attempt.kp, {}});
    }
    // REM.4, REM.5: the lesson waits from the last answer of this attempt.
    w->failedAt = end;
    w->kp = attempt.kp;
    if (!plateau)
        return {}; // REM.6, REM.10

    // REM.11, REM.12: one review on each key prerequisite of the failed KP that has a schedule and
    // is not on the floor (GRAPH.33). REM.18, REM.20: the same for every lesson and every plateau.
    const std::vector<bool> floor = learnedTopics(graph, std::vector<bool>(std::size_t(graph.size()), false), masteryFloor);
    std::vector<int> created;
    for (int key : failedKpKeys(graph, *w))
        if (schedules[std::size_t(key)] && !floor[std::size_t(key)])
            created.push_back(key);
    w->pendingReviews = created; // REM.15: the reviews of its latest plateau
    for (int key : created)
        addRemedialReview(state, key, true);
    return created;
}

void addRemedialReview(Remediation &state, int topic, bool fromPlateau)
{
    // REM.13: one review per topic; one already on the menu serves as the remedial one.
    for (RemedialReview &r : state.reviews)
        if (r.topic == topic) {
            r.fromPlateau = r.fromPlateau || fromPlateau;
            return;
        }
    const auto at = std::find_if(state.reviews.begin(), state.reviews.end(),
                                 [&](const RemedialReview &r) { return r.topic > topic; });
    state.reviews.insert(at, RemedialReview{topic, fromPlateau});
}

bool finishReview(Remediation &state, int topic, bool passed)
{
    for (WaitingLesson &w : state.waiting)
        std::erase(w.pendingReviews, topic); // REM.15: finished, passed or failed
    const auto open = std::find_if(state.reviews.begin(), state.reviews.end(),
                                   [&](const RemedialReview &r) { return r.topic == topic; });
    if (open == state.reviews.end())
        return false; // REM.22: a scheduled or early review brings nothing
    const bool fromPlateau = open->fromPlateau;
    state.reviews.erase(open);
    // REM.16: failing a plateau's remedial review takes the credit; REM.23: a quiz's does not.
    return !passed && fromPlateau;
}

void dropRemedialReview(Remediation &state, int topic)
{
    // REM.31: a review needs a schedule; once dropped it holds back no waiting lesson (REM.15).
    std::erase_if(state.reviews, [&](const RemedialReview &r) { return r.topic == topic; });
    for (WaitingLesson &w : state.waiting)
        std::erase(w.pendingReviews, topic);
}

void removeCredit(Schedules &schedules, std::vector<bool> &credited, int topic)
{
    // REM.16: this topic only; topics built on it keep their credit.
    schedules[std::size_t(topic)].reset();
    credited[std::size_t(topic)] = false;
}

bool isWaiting(const Remediation &state, int topic) { return findWaiting(state, topic) != nullptr; }

std::vector<int> returnedLessons(const Graph &graph, const Remediation &state, const std::vector<bool> &learned, Day now)
{
    std::vector<int> out;
    for (const WaitingLesson &w : state.waiting)
        if (now >= w.failedAt + LESSON_PAUSE_DAYS && w.pendingReviews.empty() // REM.5, REM.15
            && allLearned(failedKpKeys(graph, w), learned) && isReady(graph, w.topic, learned))
            out.push_back(w.topic);
    return out;
}

std::vector<int> remedialLessons(const Graph &graph, const Remediation &state, const std::vector<bool> &learned)
{
    // REM.17: not learned, ready and not itself waiting.
    std::vector<int> out;
    for (const WaitingLesson &w : state.waiting)
        for (int key : failedKpKeys(graph, w))
            if (!learned[std::size_t(key)] && isReady(graph, key, learned) && !isWaiting(state, key))
                out.push_back(key);
    std::sort(out.begin(), out.end());
    out.erase(std::unique(out.begin(), out.end()), out.end());
    return out;
}

std::vector<int> remedialReviews(const Remediation &state)
{
    std::vector<int> out;
    for (const RemedialReview &r : state.reviews)
        out.push_back(r.topic);
    return out;
}

} // namespace omalearn
