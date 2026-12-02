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
 * other than one right option, in any task; loading makes sure every point has one. A stepped
 * item is a member like any other (CONT.12, CONT.27).
 */
const json &Runtime::State::pickItem(int topic, int point, Rng &r) const
{
    std::vector<QuestionId> bank;
    for (const json &item : pointJson(topic, point)["items"])
        if (served(item))
            bank.push_back(questionId(idOf(topic), item["id"]));
    const QuestionId picked = pickQuestion(bank, learner().history, r);
    return itemJson(topic, picked.substr(idOf(topic).size() + 1));
}

/**
 * The one order the options of `item` (or of part `part` of a stepped item) are shown in, from
 * the question's identity and the part's place in it (CONT.25); written order for a format-1
 * item marked not to be reordered. Empty for anything but a choice.
 */
std::vector<int> Runtime::State::orderOf(const json &item, int topic, int part) const
{
    const bool stepped = item["kind"] == "stepped";
    const json &shown = stepped ? item["parts"][size_t(part)] : item;
    std::vector<int> order;
    if (shown["kind"] != "choice")
        return order;
    const int count = int(shown["options"].size());
    if (shown.value("shuffle", true)) {
        const QuestionId id = shownId(item, topic);
        return optionOrder(stepped ? id + "#" + std::to_string(part) : id, count);
    }
    for (int i = 0; i < count; ++i)
        order.push_back(i);
    return order;
}

/**
 * The one order of each blank's options of a select question `item`, or of part `part` of a
 * stepped one (CONT.25, CONT.42), from the question's identity, the part's place and the
 * blank's. Empty for anything but a select question.
 */
std::vector<std::vector<int>> Runtime::State::blankOrdersOf(const json &item, int topic, int part) const
{
    const bool stepped = item["kind"] == "stepped";
    const json &shown = stepped ? item["parts"][size_t(part)] : item;
    std::vector<std::vector<int>> orders;
    if (shown["kind"] != "select")
        return orders;
    const QuestionId id = shownId(item, topic) + (stepped ? "#" + std::to_string(part) : "");
    for (size_t k = 0; k < shown["blanks"].size(); ++k)
        orders.push_back(optionOrder(id + "@" + std::to_string(k), int(shown["blanks"][k]["options"].size())));
    return orders;
}

/** Puts `item` on screen: its first part if stepped, options in their one order (CONT.25), its time from now (XP.13). */
void Runtime::State::show(const json &item, int topic, int point, Day now)
{
    active->item = item["id"];
    active->itemTopic = topic;
    active->point = point;
    active->shownAt = now;
    active->pending.reset();
    active->part = 0;
    active->partResponses.clear();
    active->order = orderOf(item, topic, 0);
}

/**
 * Reads `{answer}` to the question on screen. A stepped item takes it as the answer to its
 * current part (CONT.27): a right part with parts left shows the next one, and a wrong part or a
 * right last part makes the whole question, right only when every part was. `out` then holds the
 * whole: right or wrong, and the answers given as text.
 */
Runtime::State::Reading Runtime::State::readAnswer(const json &input, Checked &out)
{
    const json &item = shownItem();
    const json answer = input.value("answer", json());
    if (item["kind"] != "stepped") {
        out = checkAnswer(item, answer, active->order, comma, blankOrdersOf(item, active->itemTopic, 0));
        return out.readable ? Reading::Whole : Reading::Issue;
    }
    const Checked c = checkPart(item, size_t(active->part), answer, active->order, comma,
                                blankOrdersOf(item, active->itemTopic, active->part));
    if (!c.readable) {
        out = c;
        return Reading::Issue;
    }
    active->partResponses.push_back(c.response);
    const Step step = stepAfter(item, size_t(active->part), c.correct);
    if (!step.done) {
        ++active->part;
        active->order = orderOf(item, active->itemTopic, active->part);
        return Reading::NextPart;
    }
    out = Checked();
    out.correct = step.correct;
    out.note = c.note; // CONT.41: the notes of a stepped question are its parts'
    for (const std::string &r : active->partResponses)
        out.response += (out.response.empty() ? "" : "; ") + r;
    return Reading::Whole;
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
    const bool dontKnow = input.value("dontKnow", false); // PLACE.14
    bool correct = false;
    if (!dontKnow) {
        // CONT.38: the item is served, so the engine grades it; there is no self-rating.
        Checked c;
        switch (readAnswer(input, c)) {
        case Reading::Issue:
            return withIssue(screen(now), c.issue);
        case Reading::NextPart:
            return screen(now); // CONT.27: the next part of the same question
        case Reading::Whole:
            break;
        }
        correct = c.correct;
    }
    const double seconds = std::max(0.0, (now - active->shownAt) * SECONDS_PER_DAY); // PLACE.16
    json answered = {{"type", "placement-answered"}, {"topic", idOf(active->itemTopic)}, {"item", active->item},
                     {"response", correct ? "correct" : "incorrect"}, {"seconds", seconds}, {"dontKnow", dontKnow}};
    if (pendingReassessment(learner()) == active->itemTopic)
        answered["replaces"] = true; // PLACE.35, for reading: replay works it out the same way
    emit(answered, now);
    ++active->answered;
    if (!learner().diagnostic)
        return placementDone(now);
    return placementNext(now);
}

} // namespace omalearn
