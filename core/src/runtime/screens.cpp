// The screens (spec/screens.md) and the learner's status, read off the learner reducer.
#include "state.h"

#include "check.h"

#include <algorithm>
#include <cmath>

namespace omalearn {

using json = nlohmann::json;
using namespace detail;

json Runtime::State::itemScreen(const json &item) const
{
    json j = {{"id", item["id"]}, {"kind", item["kind"]}, {"prompt", item["prompt"]}};
    if (item["kind"] == "choice") {
        j["options"] = json::array();
        for (int i : active->order)
            j["options"].push_back(item["options"][size_t(i)]);
        j["multiple"] = item["correct"].size() > 1;
    }
    if (item["kind"] == "number") {
        j["decimalMark"] = comma ? "," : ".";
        if (item.contains("unit"))
            j["unit"] = item["unit"];
    }
    return j;
}

json Runtime::State::taskScreen() const
{
    json j = {{"kind", active->kind}};
    if (active->kind == ActiveKind::Lesson || active->kind == ActiveKind::Review) {
        j["topic"] = idOf(active->topic);
        j["title"] = titleOf(active->topic);
    }
    if (active->kind == ActiveKind::Lesson) {
        j["point"] = active->point;
        j["points"] = points(active->topic);
    }
    if (active->kind == ActiveKind::Quiz) {
        j["question"] = std::min(active->answered + 1, active->questions);
        j["questions"] = active->questions;
        j["deadline"] = active->deadline;
    }
    return j;
}

json Runtime::State::screen(Day now) const
{
    if (!active)
        return {{"kind", "menu"}, {"tasks", menu(now)}};
    const Stage stage = active->stage;
    json s = {{"kind", stage}};
    if (active->kind != ActiveKind::Placement)
        s["task"] = taskScreen();
    if (stage == Stage::PlacementQuestion) {
        s["number"] = active->answered + 1;
        const json &item = itemJson(active->itemTopic, active->item);
        s["item"] = itemScreen(item);
        if (item["kind"] == "selfrated") {
            s["answer"] = item["answer"];
            s["rubric"] = item["rubric"];
        }
    } else if (stage == Stage::Placed) {
        // PLACE.21, PLACE.22: what the diagnostic credited; GRAPH.13: what is ready next.
        const std::vector<bool> known = learnedTopics(graph(), creditedTopics(learner()), method->masteryFloor);
        const std::vector<bool> ready = knowledgeFrontier(graph(), known);
        int learnedCount = 0;
        for (int t = 0; t < graph().size(); ++t)
            learnedCount += taught[size_t(t)] && learned(t) ? 1 : 0;
        s["learned"] = learnedCount;
        s["topics"] = int(std::count(taught.begin(), taught.end(), true));
        s["ready"] = json::array();
        for (int t = 0; t < graph().size(); ++t)
            if (ready[size_t(t)])
                s["ready"].push_back({{"topic", idOf(t)}, {"title", titleOf(t)}});
    } else if (stage == Stage::LessonIntro) {
        const json &t = topicJson(active->topic);
        s["intro"] = t.value("intro", "");
        s["points"] = json::array();
        for (const json &kp : t["knowledgePoints"])
            s["points"].push_back(kp["title"]);
    } else if (stage == Stage::Example) {
        const json &kp = pointJson(active->topic, active->point);
        s["title"] = kp["title"];
        s["explanation"] = kp.value("explanation", "");
        if (kp.contains("example"))
            s["example"] = kp["example"];
    } else if (stage == Stage::Question) {
        const json &item = itemJson(active->itemTopic, active->item);
        s["kind"] = active->kind == ActiveKind::Quiz ? "quiz-question" : "question";
        s["item"] = itemScreen(item);
        if (active->kind == ActiveKind::Lesson)
            s["canShowExample"] = hasExample(active->point);
    } else if (stage == Stage::Selfrate) {
        const json &item = itemJson(active->itemTopic, active->item);
        s["item"] = itemScreen(item);
        s["response"] = active->pending->response;
        s["answer"] = item["answer"];
        s["rubric"] = item["rubric"];
    } else if (stage == Stage::Feedback) {
        const json &item = itemJson(active->itemTopic, active->item);
        const Pending &p = *active->pending;
        s["item"] = itemScreen(item);
        s["correct"] = p.correct;
        s["response"] = p.response;
        s["expected"] = expectedText(item, comma);
        s["solution"] = item["solution"]; // CONT.40: the one solution is the feedback
        if (p.selfRating) {
            s["selfRating"] = RATINGS[p.selfRating - 1];
            s["rating"] = RATINGS[p.rating() - 1];
        }
        if (p.secondOpinion)
            s["secondOpinion"] = {{"rating", RATINGS[p.secondOpinion - 1]}, {"reason", p.reason},
                                  {"used", p.rating() == p.secondOpinion && p.secondOpinion != p.selfRating}};
        s["canKeep"] = p.secondOpinion && !p.kept && !p.committed && p.rating() != p.selfRating;
    } else if (stage == Stage::Summary) {
        s["passed"] = active->passed;
        s["xp"] = active->xp;
        if (active->kind == ActiveKind::Quiz) {
            int right = 0;
            s["questions"] = json::array();
            for (const json &q : active->quizLog) {
                right += q["correct"].get<bool>() ? 1 : 0;
                json row = {{"topic", idOf(q["topic"])}, {"response", q["response"]}, {"correct", q["correct"]}};
                if (!q["item"].get<std::string>().empty()) {
                    const json &item = itemJson(q["topic"], q["item"]);
                    row["prompt"] = item["prompt"];
                    row["expected"] = expectedText(item, comma);
                    row["solution"] = item["solution"];
                }
                s["questions"].push_back(row);
            }
            s["score"] = right;
            s["timeUp"] = active->timeUp;
        }
    }
    return s;
}

// --- Status --------------------------------------------------------------------------

// See spec/screens.md, "Topic states".
std::string Runtime::State::topicState(int t) const
{
    if (floor[size_t(t)])
        return "mastered"; // GRAPH.33
    if (const auto &schedule = learner().schedules[size_t(t)])
        return repetitionInterval(schedule->reps) >= MASTERED_DAYS ? "mastered" : "learned"; // REP.8
    const Profile &p = learner();
    const bool begun = p.task && p.task->kind == TaskKind::Lesson && p.task->topic == t;
    return begun || tally.failedLesson[size_t(t)] ? "in-progress" : "not-started";
}

json Runtime::State::status(Day now) const
{
    const Profile &p = learner();
    json s;
    s["course"] = {{"id", course.course.id},
                   {"title", course.pack.value("title", "")},
                   {"version", course.pack.value("version", "")},
                   {"contentVersion", course.pack["contentVersion"]}};
    s["enrolled"] = enrolled;
    s["placing"] = enrolled && (p.diagnostic.has_value() || p.diagnosticDue); // PLACE.5
    s["xp"] = {{"total", totalXp(p)}, {"today", dayXp(p.xp, localDay(now, 0), 0)}}; // XP.22
    s["tasks"] = p.xp.size();
    int learnedCount = 0, taughtCount = 0, due = 0;
    s["topics"] = json::array();
    for (const json &tj : course.pack["topics"]) {
        const int t = *graph().find(tj["id"]);
        json row = {{"id", tj["id"]}, {"title", tj["title"]}, {"state", topicState(t)}};
        if (const auto &schedule = p.schedules[size_t(t)]) {
            row["retrievability"] = currentMemory(*schedule, now); // REP.9
            row["dueAt"] = dueAt(*schedule);                       // REP.10
            if (taught[size_t(t)] && isDue(*schedule, now))
                ++due;
        }
        if (taught[size_t(t)]) {
            ++taughtCount;
            learnedCount += learned(t) ? 1 : 0;
        }
        s["topics"].push_back(row);
    }
    s["learned"] = learnedCount;
    s["taught"] = taughtCount;
    s["due"] = due;
    json calibration = json::object();
    for (const char *c : CONFIDENCES) {
        const auto found = tally.confidence.find(c);
        const auto [answers, wrong] = found == tally.confidence.end() ? std::pair<int, int>{0, 0} : found->second;
        calibration[c] = {{"answers", answers}, {"wrong", wrong}};
    }
    const auto &sure = calibration["sure"];
    calibration["sureWrongRate"] = sure["answers"].get<int>() > 0
                                       ? json(double(sure["wrong"].get<int>()) / sure["answers"].get<int>())
                                       : json(nullptr);
    s["calibration"] = calibration;
    s["prediction"] = tally.predictions.report();
    return s;
}

} // namespace omalearn
