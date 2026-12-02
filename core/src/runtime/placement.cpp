// Showing an item, and the diagnostic.
#include "state.h"

#include "check.h"

#include <algorithm>

namespace omalearn {

using json = nlohmann::json;
using namespace detail;

/**
 * The next item of knowledge point `point` of `topic`, by the one question history (LES.24,
 * LES.26, REV.6, REV.7): one never shown, drawn with `r`, else the one shown longest ago.
 * The bank is the point's served items only (CONT.38): never a self-rated one, nor a choice with
 * other than one right option, in any task; loading makes sure every point has one. Until I5.17,
 * a stepped item (CONT.27) is served only when the point has nothing else.
 */
const json &Runtime::State::pickItem(int topic, int point, Rng &r) const
{
    const json &items = pointJson(topic, point)["items"];
    std::vector<QuestionId> bank;
    for (int tier = 0; tier < 2 && bank.empty(); ++tier)
        for (const json &item : items)
            if (served(item) && (tier == 1 || item["kind"] != "stepped"))
                bank.push_back(questionId(idOf(topic), item["id"]));
    const QuestionId picked = pickQuestion(bank, learner().history, r);
    return itemJson(topic, picked.substr(idOf(topic).size() + 1));
}

/** Puts `item` on screen: its options in their one order (CONT.25), its time from now (XP.13). */
void Runtime::State::show(const json &item, int topic, int point, Day now)
{
    active->item = item["id"];
    active->itemTopic = topic;
    active->point = point;
    active->shownAt = now;
    active->pending.reset();
    active->order.clear();
    if (item["kind"] == "choice") {
        const int count = int(item["options"].size());
        if (item.value("shuffle", true)) {
            active->order = optionOrder(questionId(idOf(topic), item["id"]), count);
        } else {
            for (int i = 0; i < count; ++i)
                active->order.push_back(i);
        }
    }
}

/**
 * The diagnostic's next question (PLACE.11), from its topic's last KP (PLACE.13); or its end.
 * The question is recorded as asked when shown (LES.26), so one left on screen at a pause stays
 * in the history and is never put back: a resumed diagnostic comes here again (PLACE.33).
 */
json Runtime::State::placementNext(Day now)
{
    const std::optional<int> topic = nextDiagnosticQuestion(learner());
    if (!topic)
        return placementDone(now);
    Rng r = rng("placement:" + std::to_string(learner().history.size()));
    const int point = diagnosticKp(points(*topic));
    show(pickItem(*topic, point, r), *topic, point, now); // CONT.38: a served item
    emit({{"type", "asked"}, {"task", "diagnostic"}, {"topic", idOf(*topic)}, {"item", active->item}}, now);
    active->stage = Stage::PlacementQuestion;
    return screen(now);
}

/** The diagnostic ended by PLACE.12; `placed` is for reading. */
json Runtime::State::placementDone(Day now)
{
    emit({{"type", "placed"}}, now);
    active->stage = Stage::Placed;
    active->item.clear();
    return screen(now);
}

json Runtime::State::placementAnswer(const json &input, Day now)
{
    if (input.value("stop", false)) {
        // PLACE.33: a stopped diagnostic is paused; the menu offers it again. The question on
        // screen was recorded as asked when shown; it gives no answer and no XP (XP.8).
        active.reset();
        offerMenu(now);
        return screen(now);
    }
    const json &item = itemJson(active->itemTopic, active->item);
    const bool dontKnow = input.value("dontKnow", false); // PLACE.14
    bool correct = false;
    if (!dontKnow) {
        // CONT.38: the item is served, so the engine grades it; there is no self-rating.
        const Checked c = checkAnswer(item, input.value("answer", json()), active->order, comma);
        if (!c.readable)
            return withIssue(screen(now), c.issue);
        correct = c.correct;
    }
    const double seconds = std::max(0.0, (now - active->shownAt) * SECONDS_PER_DAY); // PLACE.16
    emit({{"type", "placement-answered"}, {"topic", idOf(active->itemTopic)}, {"item", active->item},
          {"response", correct ? "correct" : "incorrect"}, {"seconds", seconds}, {"dontKnow", dontKnow}},
         now);
    ++active->answered;
    if (!learner().diagnostic)
        return placementDone(now);
    return placementNext(now);
}

} // namespace omalearn
