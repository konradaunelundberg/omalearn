// The screens (spec/screens.md) and the learner's status.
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
    if (active->task.mixedReview()) {
        j["topics"] = json::array();
        for (int t : active->task.topics)
            j["topics"].push_back(idOf(t));
        j["title"] = mixedTitle(active->task);
    } else if (active->kind == ActiveKind::Lesson || active->kind == ActiveKind::Review) {
        j["topic"] = idOf(active->task.topic);
        j["title"] = titleOf(active->task.topic);
    }
    if (active->kind == ActiveKind::Lesson) {
        j["point"] = active->point;
        j["points"] = points(active->task.topic);
    }
    if (active->kind == ActiveKind::Quiz) {
        j["question"] = active->answers.size() + 1;
        j["questions"] = active->task.topics.size();
        j["deadline"] = active->deadline;
    }
    return j;
}

json Runtime::State::screen(Day now) const
{
    if (!active) {
        return {{"kind", "menu"}, {"tasks", menu(now)}};
    }
    const Stage stage = active->stage;
    json s = {{"kind", stage}};
    if (active->kind != ActiveKind::Placement)
        s["task"] = taskScreen();
    if (stage == Stage::PlacementQuestion) {
        s["number"] = profile.placement->asked.size() + 1;
        const json &item = itemJson(active->itemTopic, active->item);
        s["item"] = itemScreen(item);
        if (item["kind"] == "selfrated") {
            s["answer"] = item["answer"];
            s["rubric"] = item["rubric"];
        }
    } else if (stage == Stage::Placed) {
        s["learned"] = learnedTaught().size();
        s["topics"] = int(std::count(engine.course.taught.begin(), engine.course.taught.end(), true));
        s["ready"] = json::array();
        for (int t : frontier(graph(), engine.course, engine.memory, *profile.learner, now, config.planner.retained))
            s["ready"].push_back({{"topic", idOf(t)}, {"title", titleOf(t)}});
    } else if (stage == Stage::LessonIntro) {
        const json &t = topicJson(active->task.topic);
        s["intro"] = t.value("intro", "");
        s["points"] = json::array();
        for (const json &kp : t["knowledgePoints"])
            s["points"].push_back(kp["title"]);
    } else if (stage == Stage::Example) {
        const json &kp = pointJson(active->task.topic, active->point);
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
        s["solution"] = item["solution"];
        if (!p.misconception.empty())
            s["misconception"] = p.misconception;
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
        if (active->task.mixedReview()) {
            s["results"] = json::array();
            for (size_t i = 0; i < active->parts.size(); ++i) {
                const int t = active->task.topics[i];
                s["results"].push_back({{"topic", idOf(t)}, {"title", titleOf(t)}, {"passed", active->parts[i].passed.value_or(false)}});
            }
        }
    }
    return s;
}

// --- Status --------------------------------------------------------------------------

// See spec/screens.md, "Topic states".
std::string Runtime::State::topicState(int t) const
{
    if (engine.course.assumed[size_t(t)])
        return "mastered";
    if (const auto &memory = profile.learner ? profile.learner->memory[size_t(t)] : std::nullopt) {
        return engine.memory.dueAt(*memory, config.planner.target) - memory->last >= MASTERED_DAYS ? "mastered" : "learned";
    }
    const bool begun = active && !active->finished && active->kind == ActiveKind::Lesson && active->task.topic == t;
    const bool failed = profile.learner && profile.learner->trouble[size_t(t)].has_value();
    return begun || failed ? "in-progress" : "not-started";
}

json Runtime::State::status(Day now) const
{
    json s;
    s["course"] = {{"id", course.course.id},
                   {"title", course.pack.value("title", "")},
                   {"version", course.pack.value("version", "")},
                   {"contentVersion", course.pack["contentVersion"]}};
    s["enrolled"] = profile.enrolled;
    s["placing"] = profile.placement.has_value();
    s["xp"] = {{"total", profile.xp}, {"today", std::floor(now) == profile.xpDay ? profile.xpToday : 0}};
    s["tasks"] = profile.learner ? profile.learner->tasks : 0;
    int learnedCount = 0, taught = 0, due = 0;
    s["topics"] = json::array();
    for (const json &tj : course.pack["topics"]) {
        const int t = *graph().find(tj["id"]);
        json row = {{"id", tj["id"]}, {"title", tj["title"]}, {"state", topicState(t)}};
        if (profile.learner) {
            row["belief"] = profile.learner->belief[size_t(t)];
            if (const auto &memory = profile.learner->memory[size_t(t)]) {
                row["retrievability"] = engine.memory.retrievability(*memory, now);
                // Due when the planner takes it to be: at the topic's own, jittered target.
                const double target = reviewTarget(config.planner, engine.memory, *memory,
                                                   profile.learner->seed.value_or(0), t);
                row["dueAt"] = engine.memory.dueAt(*memory, target);
                if (engine.course.taught[size_t(t)] && row["dueAt"].get<double>() <= now)
                    ++due;
            }
        }
        if (engine.course.taught[size_t(t)]) {
            ++taught;
            learnedCount += learned(t) ? 1 : 0;
        }
        s["topics"].push_back(row);
    }
    s["learned"] = learnedCount;
    s["taught"] = taught;
    s["due"] = due;
    json calibration = json::object();
    for (const Confidence c : {Confidence::Sure, Confidence::Unsure, Confidence::Guessing}) {
        const auto found = profile.confidence.find(c);
        const auto [answers, wrong] = found == profile.confidence.end() ? std::pair<int, int>{0, 0} : found->second;
        calibration[nameOf(c)] = {{"answers", answers}, {"wrong", wrong}};
    }
    const auto &sure = calibration["sure"];
    calibration["sureWrongRate"] = sure["answers"].get<int>() > 0
                                       ? json(double(sure["wrong"].get<int>()) / sure["answers"].get<int>())
                                       : json(nullptr);
    s["calibration"] = calibration;
    s["prediction"] = profile.predictions.report();
    return s;
}

} // namespace omalearn
