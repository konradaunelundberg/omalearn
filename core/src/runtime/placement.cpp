// Showing an item, and the placement test.
#include "state.h"

#include "check.h"

#include <algorithm>

namespace omalearn {

using json = nlohmann::json;
using namespace detail;

/**
 * The next item of `topic`: one not yet shown in this task, from knowledge point `point`
 * if it has one, else (unless `keepPoint`) from any of the topic's points; checkable items
 * before self-rated ones if `checkableFirst`. When every candidate has been shown, the one
 * shown longest ago, so an item never comes twice in a row while the topic has another.
 * In authored order if `inOrder`, else at random.
 */
Runtime::State::Candidate Runtime::State::pick(int topic, int point, bool keepPoint, bool checkableFirst, bool inOrder, Rng &r) const
{
    const std::vector<std::string> &seen = active->seen;
    auto lastShown = [&](const json &item) {
        const auto at = std::find(seen.rbegin(), seen.rend(), item["id"].get<std::string>());
        return at == seen.rend() ? -1 : int(seen.rend() - at) - 1;
    };
    // A stepped item (CONT.27) is answered part by part, which these screens cannot show yet:
    // it is left out while the scope has anything else.
    std::vector<Candidate> scope;
    for (const bool withStepped : {false, true}) {
        if (!scope.empty())
            break;
        for (int k = 0; k < points(topic); ++k)
            if (k == point || !keepPoint)
                for (const json &item : pointJson(topic, k)["items"])
                    if (withStepped || item["kind"] != "stepped")
                        scope.push_back({k, &item});
    }
    auto choose = [&](const std::vector<Candidate> &pool) {
        return inOrder ? pool.front() : pool[size_t(r.intBelow(std::int64_t(pool.size())))];
    };
    // Tiers of fresh items, best first: the point's checkable, the point's, the topic's checkable, the topic's.
    for (const bool samePoint : {true, false})
        for (const bool checkableOnly : {checkableFirst, false}) {
            std::vector<Candidate> pool;
            for (const Candidate &c : scope)
                if ((!samePoint || c.point == point) && (!checkableOnly || (*c.item)["kind"] != "selfrated") &&
                    lastShown(*c.item) < 0)
                    pool.push_back(c);
            if (!pool.empty())
                return choose(pool);
        }
    Candidate oldest = scope.front();
    for (const Candidate &c : scope)
        if (lastShown(*c.item) < lastShown(*oldest.item))
            oldest = c;
    return oldest;
}

void Runtime::State::show(const json &item, int topic, int point, Day now, const std::string &key)
{
    active->item = item["id"];
    active->itemTopic = topic;
    active->point = point;
    active->seen.push_back(active->item);
    active->shownAt = now;
    active->pending.reset();
    active->order.clear();
    if (item["kind"] == "choice") {
        for (int i = 0; i < int(item["options"].size()); ++i)
            active->order.push_back(i);
        if (item.value("shuffle", true)) {
            Rng r = rng("order:" + key);
            for (size_t i = active->order.size(); i > 1; --i)
                std::swap(active->order[i - 1], active->order[size_t(r.intBelow(std::int64_t(i)))]);
        }
    }
}

json Runtime::State::placementNext(Day now)
{
    const Placement &p = *profile.placement;
    const auto topic = engine.belief->nextQuestion(p.belief, p.asked);
    if (!topic)
        return placementDone(now);
    // The most advanced case of the topic: answering it shows the whole topic is known.
    const std::string key = "placement:" + std::to_string(p.asked.size()) + ":" + idOf(*topic);
    Rng r = rng(key);
    const Candidate c = pick(*topic, points(*topic) - 1, false, true, false, r);
    show(*c.item, *topic, c.point, now, key);
    active->stage = Stage::PlacementQuestion;
    return screen(now);
}

json Runtime::State::placementDone(Day now)
{
    emit({{"type", "placed"}}, now);
    active->stage = Stage::Placed;
    active->item.clear();
    return screen(now);
}

json Runtime::State::placementAnswer(const json &input, Day now)
{
    if (input.value("stop", false))
        return placementDone(now);
    const json &item = itemJson(active->itemTopic, active->item);
    Response response = Response::Declined;
    if (!input.value("dontKnow", false)) {
        if (item["kind"] == "selfrated") {
            const int rating = ratingOf(input.value("rating", json()));
            if (!rating)
                return withIssue(screen(now), "rate your answer: again, hard, good or easy");
            response = rating >= 2 ? Response::Correct : Response::Incorrect;
        } else {
            const Checked c = checkAnswer(item, input.value("answer", json()), active->order, comma);
            if (!c.readable)
                return withIssue(screen(now), c.issue);
            response = c.correct ? Response::Correct : Response::Incorrect;
        }
    }
    emit({{"type", "placement-answered"}, {"topic", idOf(active->itemTopic)}, {"item", active->item},
          {"response", responseName(response)}, {"pace", 1.0}, {"guess", guessChance(item)}},
         now);
    return placementNext(now);
}

} // namespace omalearn
