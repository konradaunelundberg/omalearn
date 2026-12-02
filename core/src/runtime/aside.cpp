// Looking aside (spec/screens.md): reference mode (LES.27, REV.10, CONT.44), a lesson's
// look-back (LES.9), its prerequisites (GRAPH.15) and content flags (LES.28). Nothing here
// changes the learner: an aside is neither recorded nor saved, and a flag is recorded only for
// the authors (CONT.20, G-LES.11).
#include "state.h"

#include "check.h"

#include <algorithm>

namespace omalearn {

using json = nlohmann::json;
using namespace detail;

namespace {

bool blank(const std::string &s) { return s.find_first_not_of(" \t\r\n") == std::string::npos; }

} // namespace

/** Whether `input` is one of the inputs of Looking aside rather than an answer. */
bool Runtime::State::asksAside(const json &input)
{
    if (!input.is_object())
        return false;
    return input.contains("reference") || input.contains("flag") || input.value("lookBack", false) ||
           input.value("openLesson", false) || input.value("showExample", false);
}

/** A lesson is being worked on: a flag can be sent and its look-back opened (LES.9, LES.28). */
bool Runtime::State::lessonOpen() const
{
    return active && active->kind == ActiveKind::Lesson && active->stage != Stage::Summary;
}

/**
 * LES.27, GRAPH.15: the topics a lesson lists, the topic's direct prerequisites as it lists them,
 * then the current KP's key prerequisites not listed yet.
 */
std::vector<int> Runtime::State::lessonPrerequisites() const
{
    std::vector<int> out;
    const auto add = [&](const TopicId &id) {
        const auto t = graph().find(id);
        if (t && std::find(out.begin(), out.end(), *t) == out.end())
            out.push_back(*t);
    };
    const TopicDef &def = graph().topics[size_t(active->topic)];
    for (const WeightedLink &l : def.prerequisites)
        add(l.topic);
    if (active->point >= 0 && active->point < int(def.knowledgePoints.size()))
        for (const TopicId &k : def.knowledgePoints[size_t(active->point)].keyPrerequisites)
            add(k);
    return out;
}

json Runtime::State::lookAside(const json &input, Day now)
{
    // LES.27: no reference mode, look-back or flag in a quiz or a diagnostic.
    if (active && (active->kind == ActiveKind::Quiz || active->kind == ActiveKind::Placement))
        throw misuse("nothing can be opened beside a quiz or the placement test");
    if (input.contains("flag")) {
        // LES.28: only while working in a lesson, on content the screen shows.
        if (!lessonOpen())
            throw misuse("flags are sent from a lesson");
        const json &f = input["flag"];
        const std::string item = f.is_object() && f.value("item", json()).is_string() ? f["item"].get<std::string>() : "";
        const std::string text = f.is_object() && f.value("text", json()).is_string() ? f["text"].get<std::string>() : "";
        const json shown = screen(now);
        bool onScreen = false;
        for (const json &c : shown.value("flags", json::array()))
            onScreen = onScreen || c["id"] == item;
        if (!onScreen)
            return withIssue(shown, "that is not on this screen");
        if (blank(text))
            return withIssue(shown, "say what could be explained better");
        emit({{"type", "flag"}, {"item", item}, {"text", text}}, now); // G-LES.11: for the authors only
        return screen(now);
    }
    if (input.value("lookBack", false)) {
        if (!lessonOpen())
            throw misuse("only a lesson has a look-back");
        aside = Aside{Aside::Kind::LookBack, active->topic, active->point}; // LES.9
        return screen(now);
    }
    if (input.value("showExample", false)) {
        // LES.9: the current KP's worked example again, over its question.
        if (!lessonOpen() || (active->stage != Stage::Question && !aside) || !hasExample(active->point))
            throw misuse("this question has no example to show");
        aside = Aside{Aside::Kind::Example, active->topic, active->point};
        return screen(now);
    }
    if (input.value("openLesson", false)) {
        // REV.10, CONT.44: the task's own topic, whatever its state.
        if (!active || (active->kind != ActiveKind::Review && active->kind != ActiveKind::Multistep))
            throw misuse("only a review or a multistep opens its lesson for reference");
        aside = Aside{Aside::Kind::Reference, active->topic, 0};
        return screen(now);
    }
    // LES.27, G-LES.10: a learned topic, or inside a lesson one it lists, learned or not.
    const json &id = input["reference"];
    const auto topic = id.is_string() ? graph().find(id.get<std::string>()) : std::nullopt;
    if (!topic)
        return withIssue(screen(now), "the course has no such topic");
    const std::string state = topicState(*topic);
    bool open = state == "learned" || state == "mastered";
    if (!open && lessonOpen()) {
        const std::vector<int> listed = lessonPrerequisites();
        open = std::find(listed.begin(), listed.end(), *topic) != listed.end();
    }
    if (!open)
        return withIssue(screen(now), "only a topic already learned can be read here");
    aside = Aside{Aside::Kind::Reference, *topic, 0};
    return screen(now);
}

/** `{id, about}` naming one piece of content for a flag (LES.28; spec/screens.md, Looking aside). */
json Runtime::State::flagOf(int topic, const std::string &about, const std::string &id) const
{
    const std::string prefix = idOf(topic) + ":" + about;
    return {{"id", about == "intro" ? prefix : prefix + ":" + id}, {"about", about}};
}

/** The worked examples of `topic`'s KPs 0 to `last`, with the flags that name them. */
json Runtime::State::pointsJson(int topic, int last, json &flags) const
{
    json out = json::array();
    for (int k = 0; k <= last && k < points(topic); ++k) {
        const json &kp = pointJson(topic, k);
        json p = {{"title", kp["title"]}, {"explanation", kp.value("explanation", "")}};
        if (kp.contains("example"))
            p["example"] = kp["example"];
        out.push_back(p);
        json f = flagOf(topic, "example", kp["id"]);
        f["title"] = kp["title"];
        flags.push_back(f);
    }
    return out;
}

json Runtime::State::asideScreen(Day) const
{
    json s;
    json flags = json::array();
    switch (aside->kind) {
    case Aside::Kind::Reference: {
        // LES.27: the introduction and every KP's worked example, and no question.
        s = {{"kind", "reference"}, {"topic", idOf(aside->topic)}, {"title", titleOf(aside->topic)},
             {"intro", topicJson(aside->topic).value("intro", "")}};
        flags.push_back(flagOf(aside->topic, "intro", ""));
        s["points"] = pointsJson(aside->topic, points(aside->topic) - 1, flags);
        break;
    }
    case Aside::Kind::LookBack: {
        // LES.9: the introduction, the worked examples up to the current KP, and the solutions
        // of the attempt's questions answered so far.
        s = {{"kind", "look-back"}, {"intro", topicJson(aside->topic).value("intro", "")}};
        flags.push_back(flagOf(aside->topic, "intro", ""));
        s["points"] = pointsJson(aside->topic, aside->point, flags);
        s["answered"] = json::array();
        for (const json &e : attemptAnswers) {
            const int topic = indexOf(e["topic"]);
            const json &item = itemJson(topic, e["item"]);
            json row = {{"prompt", item["prompt"]},
                        {"response", e.value("response", "")},
                        {"correct", e["correct"]},
                        {"expected", expectedText(item, comma)},
                        {"solution", item.value("solution", "")}};
            if (e.contains("misconception") && e["misconception"].is_string() && !e.value("correct", false))
                row["misconception"] = e["misconception"]; // CONT.41
            s["answered"].push_back(row);
            flags.push_back(flagOf(topic, "question", e["item"]));
            flags.push_back(flagOf(topic, "solution", e["item"]));
        }
        break;
    }
    case Aside::Kind::Example: {
        const json &kp = pointJson(aside->topic, aside->point);
        s = {{"kind", "example"}, {"title", kp["title"]}, {"explanation", kp.value("explanation", "")}};
        if (kp.contains("example"))
            s["example"] = kp["example"];
        json f = flagOf(aside->topic, "example", kp["id"]);
        f["title"] = kp["title"];
        flags.push_back(f);
        break;
    }
    }
    if (active)
        s["task"] = taskScreen();
    if (lessonOpen())
        s["flags"] = flags; // LES.28: while working in a lesson
    return s;
}

} // namespace omalearn
