// The study flow: enrolling, the placement test, the menu, lessons, reviews and quizzes.
// This file holds the public calls and the course lookups; state.h says where the rest is.
#include "state.h"

#include "check.h"

#include <algorithm>

namespace omalearn {

using json = nlohmann::json;

namespace detail {

int ratingOf(const json &v)
{
    for (int i = 0; i < 4; ++i)
        if (v == RATINGS[i])
            return i + 1;
    if (v.is_number_integer() && v.get<int>() >= 1 && v.get<int>() <= 4)
        return v.get<int>();
    return 0;
}

} // namespace detail

Runtime::State::State(const json &pack, const json &learner)
    : course(loadPack(pack)), engine(createEngine(course.graph, compileCourse(course.graph, course.course), config))
{
    comma = detail::decimalComma(pack.value("language", "en"));
    learnerSeed = learner.is_object() ? learner.value("seed", 0.0) : 0.0;
    if (learner.is_object() && learner.contains("level") && learner["level"].is_number())
        learnerLevel = learner["level"].get<double>();
}

int Runtime::State::indexOf(const std::string &id) const
{
    const auto i = graph().find(id);
    if (!i)
        throw std::runtime_error("the record names topic \"" + id + "\", which this course does not have");
    return *i;
}

const json &Runtime::State::itemJson(int topic, const std::string &id) const
{
    for (const json &kp : topicJson(topic)["knowledgePoints"])
        for (const json &item : kp["items"])
            if (item["id"] == id)
                return item;
    throw std::runtime_error("no item \"" + id + "\" in topic \"" + idOf(topic) + "\"");
}

std::vector<int> Runtime::State::learnedTaught() const
{
    std::vector<int> out;
    for (int t = 0; t < graph().size(); ++t)
        if (engine.course.taught[size_t(t)] && learned(t))
            out.push_back(t);
    return out;
}

double Runtime::State::lowestLevel() const
{
    double low = 0;
    bool any = false;
    for (int t = 0; t < graph().size(); ++t)
        if (engine.course.taught[size_t(t)]) {
            low = any ? std::min(low, graph().topics[size_t(t)].level) : graph().topics[size_t(t)].level;
            any = true;
        }
    return low;
}

// --- The public calls ------------------------------------------------------------------------

Runtime::Runtime(const json &pack, const json &learner) : m(std::make_unique<State>(pack, learner)) {}

Runtime::~Runtime() = default;

json Runtime::replay(std::span<const std::string> recordLines, Day now)
{
    m->profile = detail::Profile();
    m->active.reset();
    m->pending.clear();
    m->lines = 0;
    bool header = false;
    for (const std::string &line : recordLines) {
        ++m->lines;
        if (line.find_first_not_of(" \t\r") == std::string::npos)
            continue;
        const std::string where = "record line " + std::to_string(m->lines) + ": ";
        json e;
        try {
            e = json::parse(line);
        } catch (const json::exception &) {
            throw std::runtime_error(where + "not JSON");
        }
        if (!header) {
            header = true;
            if (e.value("record", "") != "omalearn" || !e.contains("version") || !e["version"].is_number_integer())
                throw std::runtime_error(where + "not an OmaLearn record header");
            if (e["version"].get<int>() > detail::RECORD_VERSION)
                throw std::runtime_error(where + "the record is from a newer OmaLearn (version " + e["version"].dump() + ")");
            continue;
        }
        try {
            m->apply(e);
        } catch (const std::exception &x) {
            throw std::runtime_error(where + x.what());
        }
    }
    return m->status(now);
}

json Runtime::status(Day now) const { return m->status(now); }
json Runtime::menu(Day now) const { return m->menu(now); }
json Runtime::begin(const json &task, Day now) { return m->begin(task, now); }
json Runtime::answer(const json &input, Day now) { return m->answer(input, now); }
json Runtime::proceed(Day now) { return m->proceed(now); }
json Runtime::secondOpinion(const json &opinion, Day now) { return m->secondOpinion(opinion, now); }
json Runtime::screen(Day now) const { return m->screen(now); }

json Runtime::active() const
{
    if (!m->active)
        return nullptr;
    json j = *m->active;
    j["contentVersion"] = m->course.pack["contentVersion"];
    return j;
}

json Runtime::resume(const json &saved, Day now)
{
    m->active.reset();
    if (saved.is_object() && saved.value("contentVersion", json()) == m->course.pack["contentVersion"] && m->profile.enrolled) {
        try {
            const auto a = saved.get<detail::Active>();
            // A placement belongs to a learner being placed, a task to one who is placed.
            if ((a.kind == detail::ActiveKind::Placement) == m->profile.placement.has_value())
                m->active = a;
        } catch (const std::exception &) {
            // A damaged save loses only the open task; the record has everything else.
        }
    }
    return m->screen(now);
}

json Runtime::graph() const
{
    json topics = json::array(), links = json::array();
    for (const json &t : m->course.pack["topics"]) {
        const int i = *m->graph().find(t["id"]);
        topics.push_back({{"id", t["id"]}, {"title", t["title"]}, {"strand", t.value("strand", "")},
                          {"module", t.value("module", "")}, {"level", t["level"]}, {"state", m->topicState(i)}});
        for (const json &p : t["prerequisites"])
            links.push_back({{"from", p["topic"]}, {"to", t["id"]}, {"weight", p.contains("weight") ? p["weight"] : json(0)}}); // GRAPH.23: none written reads 0
    }
    return {{"topics", topics}, {"links", links}};
}

std::vector<std::string> Runtime::takeEvents()
{
    std::vector<std::string> out;
    out.swap(m->pending);
    return out;
}

} // namespace omalearn
