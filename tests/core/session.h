// A learner at a front end, driving whole study sessions through the runtime's JSON boundary:
// shows screens, answers, and keeps the record (and the records of the learner's other graphs).
#pragma once

#include "doctest.h"
#include "fixture.h"

#include <omalearn/runtime.h>

#include <algorithm>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace session {

using nlohmann::json;
using omalearn::Runtime;

/** A learner at a front end: shows screens, answers, and keeps the record. */
struct Learner
{
    json pack;
    Runtime rt;
    double now = 100;
    std::vector<std::string> record;
    json screen;
    int questions = 0;
    /** The packs of the learner's other graphs, by course id (REP.7). */
    std::map<std::string, json> otherPacks;
    /** The lines the runtime gave for the other graphs' records, by course id (REP.7). */
    std::map<std::string, std::vector<std::string>> otherRecords;

    explicit Learner(json learner = {{"seed", 7}}, json course = fixture::pack())
        : pack(std::move(course)), rt(pack, learner)
    {
        screen = rt.screen(now);
    }

    json keep(json s)
    {
        for (std::string &line : rt.takeEvents())
            record.push_back(line);
        const json other = rt.takeOtherEvents();
        for (auto it = other.begin(); it != other.end(); ++it)
            for (const json &line : it.value())
                otherRecords[it.key()].push_back(line.get<std::string>());
        // CONT.38: no screen in any session shows a self-rated or multi-answer item.
        CHECK(s["kind"] != "selfrate");
        if (s.contains("item")) {
            CHECK(s["item"]["kind"] != "selfrated");
            CHECK(!s["item"].contains("multiple")); // screens version 2: a choice has one right option
        }
        screen = s;
        return s;
    }
    json begin(const json &task) { return keep(rt.begin(task, now)); }
    json answer(const json &input)
    {
        now += 20.0 / 86400;
        return keep(rt.answer(input, now));
    }
    json proceed() { return keep(rt.proceed(now)); }

    const json &item(const std::string &id) const
    {
        // A review from another graph (REP.7) asks that graph's items.
        const json *course = &pack;
        if (screen.contains("task") && screen["task"].contains("course"))
            course = &otherPacks.at(screen["task"]["course"].get<std::string>());
        for (const json &t : (*course)["topics"])
            for (const json &kp : t["knowledgePoints"])
                for (const json &i : kp["items"])
                    if (i["id"] == id)
                        return i;
        throw std::runtime_error("no item " + id);
    }

    /** The right answer to the question on screen (or a wrong one). */
    json input(bool right) const
    {
        const json &shown = screen["item"];
        const json &i = item(shown["id"]);
        json a;
        const std::string kind = i["kind"];
        if (kind == "choice") {
            // The options are shuffled on screen: find the right ones by their text.
            const json correct = i["correct"].is_array() ? i["correct"] : json::array({i["correct"]});
            json picks = json::array();
            for (size_t k = 0; k < shown["options"].size(); ++k) {
                bool good = false;
                for (const json &c : correct)
                    good = good || shown["options"][k] == i["options"][c.get<size_t>()];
                if (good == right)
                    picks.push_back(int(k));
            }
            a = correct.size() > 1 && right ? picks : picks[0];
        } else if (kind == "text")
            a = right ? i["accept"][0].get<std::string>() : "no idea";
        else if (kind == "number")
            a = right ? i["value"].dump() : "999";
        else if (kind == "select") {
            // CONT.42: an index into each blank's options as shown, found by their text.
            a = json::array();
            for (size_t b = 0; b < i["blanks"].size(); ++b) {
                const json &blank = i["blanks"][b];
                const json &options = shown["blanks"][b]["options"];
                for (size_t k = 0; k < options.size(); ++k)
                    if ((options[k] == blank["options"][blank["correct"].get<size_t>()]) == right) {
                        a.push_back(int(k));
                        break;
                    }
            }
        } else
            FAIL("an item of kind " << kind << " was served (CONT.38)");
        return {{"answer", a}};
    }

    /** Answers until the task's summary, right except for the questions listed as misses. */
    void finish(std::vector<int> misses = {})
    {
        for (int guard = 0; guard < 100 && screen["kind"] != "summary"; ++guard) {
            const std::string kind = screen["kind"];
            if (kind == "question" || kind == "quiz-question") {
                const bool miss = std::find(misses.begin(), misses.end(), questions) != misses.end();
                ++questions;
                answer(input(!miss));
            } else
                proceed();
        }
        REQUIRE(screen["kind"] == "summary");
    }

    /** PLACE.5: enrols and takes the first diagnostic, answering "I don't know" (PLACE.14) throughout. */
    void place()
    {
        begin({{"kind", "placement"}});
        for (int guard = 0; guard < 100 && screen["kind"] == "placement-question"; ++guard)
            answer({{"dontKnow", true}});
        REQUIRE(screen["kind"] == "placed");
        proceed();
        REQUIRE(screen["kind"] == "menu");
    }

    json topicStatus(const std::string &id) const
    {
        const json status = rt.status(now);
        for (const json &t : status["topics"])
            if (t["id"] == id)
                return t;
        throw std::runtime_error("no topic " + id);
    }

    json task(const std::string &kind, const std::string &topic = "") const
    {
        for (const json &t : rt.menu(now))
            if (t["kind"] == kind && (topic.empty() || t.value("topic", "") == topic))
                return t;
        return nullptr;
    }

    /** The task on the menu, waiting a day at a time for it (SEL.7: a day after a prerequisite's lesson). */
    json await(const std::string &kind, const std::string &topic = "")
    {
        json t = task(kind, topic);
        for (int day = 0; day < 3 && t.is_null(); ++day) {
            now += 1;
            t = task(kind, topic);
        }
        return t;
    }

    void learn(const std::string &topic)
    {
        const json t = await("lesson", topic);
        REQUIRE(!t.is_null());
        begin(t);
        finish();
        CHECK(screen["passed"] == true);
        proceed();
    }
};

inline std::vector<json> events(const Learner &l, const std::string &type)
{
    std::vector<json> out;
    for (const std::string &line : l.record) {
        const json e = json::parse(line);
        if (e.value("type", "") == type)
            out.push_back(e);
    }
    return out;
}

} // namespace session
