// The learner's other graphs (REP.7, SEL.8, G-REP.11). Each is a course package of its own, with
// its own record and its own runtime here; this runtime's menu offers their due reviews, and a
// review begun from it runs in its own graph and is recorded there. Separate graphs share no
// state and never credit each other: what this graph's learner reads of them is their schedules
// (for the menu) and that a review begun here has started or finished (SEL.22, SEL.19).
//
// Replay goes through the other records in step with this one, by time, so the menu laid out at
// each event of this record sees the other graphs as they stood then.
#include "state.h"

#include <algorithm>

namespace omalearn {

using json = nlohmann::json;
using namespace detail;

namespace {

/** The time of a record line, or nothing for a header, a blank line or one that is not an event. */
std::optional<Day> lineAt(const std::string &line)
{
    const json e = json::parse(line, nullptr, false);
    if (e.is_discarded() || !e.is_object() || !e.contains("type") || !e.contains("at") || !e["at"].is_number())
        return std::nullopt;
    return e["at"].get<Day>();
}

} // namespace

void Runtime::State::loadOthers(const json &graphs)
{
    if (!graphs.is_array())
        throw misuse("otherGraphs takes a list of {course, pack, record}");
    if (elsewhere)
        throw misuse("a task is open; finish it first");
    std::vector<json> list;
    for (const json &g : graphs) {
        if (!g.is_object() || !g.contains("course") || !g["course"].is_string())
            throw misuse("each other graph is {course, pack, record}");
        if (g.contains("record") && !g["record"].is_array())
            throw misuse("an other graph's record is a list of lines");
        list.push_back(g);
    }
    std::stable_sort(list.begin(), list.end(), [](const json &a, const json &b) { return a["course"] < b["course"]; });

    others.clear();
    skipped.clear();
    otherPending = json::object();
    for (const json &g : list) {
        const std::string id = g["course"];
        const auto seen = [&](const auto &o) { return o.id == id; };
        if (id == course.course.id || std::any_of(others.begin(), others.end(), seen) ||
            std::any_of(skipped.begin(), skipped.end(), [&](const json &s) { return s["id"] == id; }))
            continue;
        const json pack = g.value("pack", json());
        const std::string title = pack.is_object() ? pack.value("title", id) : id;
        Other o{id, title, nullptr, {}, 0, false};
        try {
            for (const json &line : g.value("record", json::array()))
                o.lines.push_back(line.get<std::string>());
            if (!pack.is_object())
                throw std::runtime_error("no pack");
            o.runtime = std::make_unique<Runtime>(pack);
            State &b = *o.runtime->m;
            if (b.course.course.id != id)
                throw std::runtime_error("the pack is of another course");
            b.asOther = true;
            b.startRecord();
            for (const std::string &line : o.lines)
                b.read(line);
        } catch (const std::exception &) {
            // G-REP.11: a graph whose content the learner no longer has, or that no longer fits
            // their record, cannot be asked about; it is skipped until it is back.
            skipped.push_back({{"id", id}, {"title", title}});
            continue;
        }
        o.next = o.lines.size();
        others.push_back(std::move(o));
    }
    // What was done before is in the records; only the open review and the schedules count now.
    for (int g = 0; g < int(others.size()); g++)
        for (const std::string &line : others[size_t(g)].lines)
            otherLine(g, line, false);
    seeOthers();
}

void Runtime::State::restartOthers()
{
    elsewhere.reset();
    for (Other &o : others) {
        o.runtime->m->startRecord();
        o.next = 0;
        o.openFromHere = false;
    }
    seeOthers();
}

void Runtime::State::advanceOthers(std::optional<Day> upTo)
{
    bool moved = false;
    for (int g = 0; g < int(others.size()); g++) {
        Other &o = others[size_t(g)];
        while (o.next < o.lines.size()) {
            const std::string &line = o.lines[o.next];
            const std::optional<Day> at = lineAt(line);
            if (upTo && at && *at > *upTo)
                break;
            o.runtime->m->read(line);
            otherLine(g, line, true);
            ++o.next;
            moved = true;
        }
    }
    if (moved)
        seeOthers();
}

void Runtime::State::otherLine(int g, const std::string &line, bool notify)
{
    Other &o = others[size_t(g)];
    const json e = json::parse(line, nullptr, false);
    if (e.is_discarded() || !e.is_object() || !e.contains("type"))
        return;
    const std::string type = e["type"];
    const Day at = e.value("at", 0.0);
    if (type == "started") {
        o.openFromHere = e.value("task", "") == "review" && e.value("from", "") == course.course.id;
        if (o.openFromHere && notify)
            reader->applyOutside(ReviewElsewhere{g + 1, otherState(g).indexOf(e["topic"]), false, at}); // SEL.22
    } else if (type == "finished") {
        const json outcome = e.value("outcome", json::object());
        if (o.openFromHere && notify && outcome.value("kind", "") == "review")
            reader->applyOutside(ReviewElsewhere{g + 1, otherState(g).indexOf(outcome["topic"]), true, at}); // SEL.19
        o.openFromHere = false;
    } else if (type == "enrolled") {
        o.openFromHere = false;
    }
}

void Runtime::State::seeOthers()
{
    std::vector<OtherGraph> graphs;
    for (const Other &o : others)
        graphs.push_back(otherGraph(o.runtime->m->learner()));
    reader->applyOutside(OtherGraphsSeen{std::move(graphs)}); // REP.7, SEL.8
}

void Runtime::State::forwardOther(int g)
{
    Other &o = others[size_t(g)];
    for (const std::string &line : o.runtime->takeEvents()) {
        otherLine(g, line, true);
        otherPending[o.id].push_back(line);
        o.lines.push_back(line);
    }
    o.next = o.lines.size();
    seeOthers();
}

json Runtime::State::fromOther(json screen) const
{
    // The task on screen says which graph it is from, for the front end to name it.
    if (elsewhere && screen.contains("task") && screen["task"].is_object()) {
        screen["task"]["course"] = others[size_t(*elsewhere)].id;
        screen["task"]["courseTitle"] = others[size_t(*elsewhere)].title;
    }
    return screen;
}

json Runtime::State::otherStep(json screen, Day now)
{
    forwardOther(*elsewhere);
    if (!otherState(*elsewhere).active) {
        // Past its summary: back to this graph's menu.
        elsewhere.reset();
        offerMenu(now);
        return this->screen(now);
    }
    return fromOther(std::move(screen));
}

json Runtime::State::beginElsewhere(int g, int topic, Day now)
{
    elsewhere = g;
    return otherStep(otherState(g).beginReviewFrom(topic, course.course.id, now), now);
}

/** REP.7: a review of this graph begun from another graph's menu; `from` names that course. */
json Runtime::State::beginReviewFrom(int topic, const std::string &from, Day now)
{
    active = Active();
    active->shownAt = now;
    active->kind = ActiveKind::Review;
    active->topic = topic;
    emit({{"type", "started"}, {"task", "review"}, {"topic", idOf(topic)}, {"remedial", false}, {"from", from}}, now);
    return question(now);
}

void Runtime::State::rebuildElsewhere(Day now)
{
    if (active)
        return;
    for (int g = 0; g < int(others.size()); g++) {
        if (!others[size_t(g)].openFromHere)
            continue;
        State &b = otherState(g);
        b.rebuildActive(now);
        if (b.active) {
            elsewhere = g;
            forwardOther(g);
            return;
        }
    }
}

json Runtime::State::graphsJson(Day now) const
{
    std::vector<json> rows;
    for (const Other &o : others) {
        int due = 0;
        for (const auto &schedule : o.runtime->m->learner().schedules)
            due += schedule && isDue(*schedule, now) ? 1 : 0; // REP.10
        rows.push_back({{"id", o.id}, {"title", o.title}, {"due", due}, {"missing", false}});
    }
    for (const json &s : skipped)
        rows.push_back({{"id", s["id"]}, {"title", s["title"]}, {"due", 0}, {"missing", true}}); // G-REP.11
    std::sort(rows.begin(), rows.end(), [](const json &a, const json &b) { return a["id"] < b["id"]; });
    return rows;
}

} // namespace omalearn
