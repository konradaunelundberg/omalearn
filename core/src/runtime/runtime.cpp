// The study flow: enrolling, the diagnostic, the menu, lessons, reviews and quizzes, on the
// learner reducer. This file holds the public calls and the course lookups; state.h says where
// the rest is.
#include "state.h"

#include "check.h"

#include <algorithm>

namespace omalearn {

using json = nlohmann::json;

namespace {

std::vector<int> indices(const Graph &graph, const std::vector<TopicId> &ids)
{
    std::vector<int> out;
    for (const TopicId &id : ids)
        if (const auto t = graph.find(id))
            out.push_back(*t);
    return out;
}

} // namespace

Runtime::State::State(const json &pack, const json &learner) : course(loadPack(pack))
{
    // CONT.30, CONT.35: the course's multisteps, in course order, as the engine reads them.
    std::vector<MultistepDef> multisteps;
    for (const json &ms : course.pack.value("multisteps", json::array())) {
        MultistepDef def;
        def.required = ms.value("required", false); // CONT.49
        for (const json &q : ms["questions"])
            def.topics.push_back(*graph().find(q["topic"]));
        multisteps.push_back(def);
    }
    for (const CourseDef &c : course.courses) {
        // GRAPH.33: the floor is its topics and every ancestor of them.
        std::vector<bool> floor = learnedTopics(graph(), std::vector<bool>(size_t(graph().size()), false),
                                                indices(graph(), c.masteryFloor));
        std::vector<bool> taught(size_t(graph().size()), false);
        for (int t : indices(graph(), c.topics))
            taught[size_t(t)] = !floor[size_t(t)];
        taughtBy.push_back(std::move(taught));
        floorBy.push_back(std::move(floor));
    }
    // GRAPH.2: one profile across the courses; the multisteps are the package's, beside its first course.
    method = profileCourses(course.graph, graphCourses(course), multisteps);
    reader.emplace(method, course.course.id);
    tally.failedLesson.assign(size_t(graph().size()), false);
    comma = detail::decimalComma(pack.value("language", "en"));
    learnerSeed = learner.is_object() ? learner.value("seed", 0.0) : 0.0;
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

const json &Runtime::State::multistepJson(int m) const { return course.pack["multisteps"][size_t(m)]; }

const json &Runtime::State::shownItem() const
{
    if (active->kind == detail::ActiveKind::Multistep)
        return multistepJson(active->multistep)["questions"][size_t(active->point)];
    return itemJson(active->itemTopic, active->item);
}

QuestionId Runtime::State::shownId(const json &item, int topic) const
{
    // CONT.25: a multistep question's identity is its own, under its multistep's id.
    if (active && active->kind == detail::ActiveKind::Multistep)
        return "multistep:" + multistepJson(active->multistep)["id"].get<std::string>() + "/" +
               item["id"].get<std::string>();
    return questionId(idOf(topic), item["id"]);
}

int Runtime::State::pointOf(int topic, const std::string &id) const
{
    for (int k = 0; k < points(topic); ++k)
        for (const json &item : pointJson(topic, k)["items"])
            if (item["id"] == id)
                return k;
    throw std::runtime_error("no item \"" + id + "\" in topic \"" + idOf(topic) + "\"");
}

// --- The public calls ------------------------------------------------------------------------

Runtime::Runtime(const json &pack, const json &learner) : m(std::make_unique<State>(pack, learner)) {}

Runtime::~Runtime() = default;

json Runtime::replay(std::span<const std::string> recordLines, Day now, Day utcOffset)
{
    m->startRecord();
    for (const std::string &line : recordLines)
        m->read(line);
    m->rebuildActive(now);
    return m->status(now, utcOffset, nullptr);
}

json Runtime::status(Day now, Day utcOffset, const json &others) const { return m->status(now, utcOffset, others); }
json Runtime::set(const json &input, Day now, Day utcOffset) { return m->set(input, now, utcOffset); }
json Runtime::settle(const json &others, Day now, Day utcOffset) { return m->settle(others, now, utcOffset); }
json Runtime::menu(Day now) const { return m->menu(now); }
json Runtime::begin(const json &task, Day now) { return m->begin(task, now); }
json Runtime::answer(const json &input, Day now) { return m->answer(input, now); }
json Runtime::proceed(Day now) { return m->proceed(now); }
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
    // The record rebuilt the open task already (LES.22, REV.22, QUIZ.18); the save adds where on
    // screen it was. One that does not fit the record is dropped: the record has everything else.
    m->aside.reset(); // LES.9, LES.27: an aside is not saved
    if (saved.is_object() && saved.value("contentVersion", json()) == m->course.pack["contentVersion"] &&
        saved.value("format", 0) == detail::ACTIVE_FORMAT) {
        try {
            const auto a = saved.get<detail::Active>();
            if (m->fitsRecord(a))
                m->active = a;
            if (m->active && a.kind == detail::ActiveKind::Placement && a.stage == detail::Stage::PlacementQuestion) {
                // PLACE.33: a diagnostic question is not held open across a pause; the next is
                // picked afresh, steered by the history away from the one left on screen.
                m->active->item.clear();
                return m->placementNext(now);
            }
        } catch (const std::exception &) {
            // A damaged save loses only the screen it was on.
        }
    }
    if (!m->active)
        m->offerMenu(now);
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
