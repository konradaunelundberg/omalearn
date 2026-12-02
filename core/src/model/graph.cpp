#include "omalearn/graph.h"

#include "util.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <map>
#include <set>
#include <unordered_set>

namespace omalearn {
namespace {

/** The shortest text that reads back as `value`, for messages. */
std::string number(double value)
{
    char buffer[32];
    const auto end = std::to_chars(buffer, buffer + sizeof buffer, value).ptr;
    return std::string(buffer, end);
}

using detail::contains;

std::string describe(const std::vector<GraphProblem> &problems)
{
    std::string out = "The knowledge graph has " + std::to_string(problems.size()) + " problem(s):\n";
    for (std::size_t i = 0; i < problems.size(); i++) {
        if (i > 0)
            out += '\n';
        out += "  [" + problems[i].code + "] " + problems[i].topic + ": " + problems[i].message;
    }
    return out;
}

struct Ordering
{
    std::vector<TopicDef> sorted;
    std::vector<TopicDef> cyclic;
};

/**
 * Orders topics so that each comes after its prerequisites and after everything it
 * encompasses. The order depends only on the definitions, not on the order they were
 * given in: ties are broken by level, then id. Topics caught in a cycle are returned
 * separately. Every link must resolve to one of `defs`, and ids must be unique.
 */
Ordering topologicalOrder(const std::vector<TopicDef> &defs)
{
    // A level difference that is zero or not a number falls through to the ids, which
    // are compared byte by byte (UTF-8 byte order is code point order).
    const auto byLevelThenId = [](const TopicDef *a, const TopicDef *b) {
        const double d = a->level - b->level;
        if (d < 0)
            return true;
        if (d > 0)
            return false;
        return a->id < b->id;
    };
    std::vector<const TopicDef *> all;
    for (const TopicDef &def : defs)
        all.push_back(&def);
    std::stable_sort(all.begin(), all.end(), byLevelThenId);

    std::unordered_map<TopicId, int> waitingOn;
    // Lists keep the order in which dependents were met, which decides the final order.
    std::unordered_map<TopicId, std::vector<const TopicDef *>> unblocks;
    for (const TopicDef *def : all)
        unblocks[def->id];
    for (const TopicDef *def : all) {
        std::vector<TopicId> below;
        for (const WeightedLink &l : def->prerequisites)
            if (!contains(below, l.topic))
                below.push_back(l.topic);
        for (const WeightedLink &l : def->encompasses)
            if (!contains(below, l.topic))
                below.push_back(l.topic);
        waitingOn[def->id] = static_cast<int>(below.size());
        for (const TopicId &id : below)
            unblocks[id].push_back(def);
    }

    Ordering out;
    std::unordered_set<TopicId> placed;
    std::vector<const TopicDef *> ready;
    for (const TopicDef *def : all)
        if (waitingOn[def->id] == 0)
            ready.push_back(def);
    while (!ready.empty()) {
        std::vector<const TopicDef *> next;
        for (const TopicDef *def : ready) {
            out.sorted.push_back(*def);
            placed.insert(def->id);
            for (const TopicDef *dependent : unblocks[def->id]) {
                const int left = --waitingOn[dependent->id];
                if (left == 0)
                    next.push_back(dependent);
            }
        }
        std::stable_sort(next.begin(), next.end(), byLevelThenId);
        ready = next;
    }

    for (const TopicDef *def : all)
        if (!placed.count(def->id))
            out.cyclic.push_back(*def);
    return out;
}

/** Direct prerequisite links by id, upward (to prerequisites) and downward (to dependents). */
struct Links
{
    std::map<TopicId, const TopicDef *> byId;
    std::unordered_map<TopicId, std::vector<TopicId>> up, down;

    /** The first definition of each id; links to unknown topics are left out. */
    explicit Links(const std::vector<TopicDef> &defs)
    {
        for (const TopicDef &def : defs)
            byId.emplace(def.id, &def);
        for (const auto &[id, def] : byId)
            for (const WeightedLink &link : def->prerequisites)
                if (byId.count(link.topic)) {
                    up[id].push_back(link.topic);
                    down[link.topic].push_back(id);
                }
    }

    /** Every topic reachable from `start` along `next` in one or more steps. Safe on cycles. */
    static std::set<TopicId> reach(const std::unordered_map<TopicId, std::vector<TopicId>> &next, const TopicId &start)
    {
        std::set<TopicId> seen;
        std::vector<TopicId> stack = {start};
        while (!stack.empty()) {
            const TopicId id = stack.back();
            stack.pop_back();
            const auto it = next.find(id);
            if (it == next.end())
                continue;
            for (const TopicId &other : it->second)
                if (seen.insert(other).second)
                    stack.push_back(other);
        }
        return seen;
    }
    std::set<TopicId> ancestors(const TopicId &id) const { return reach(up, id); }
    std::set<TopicId> descendants(const TopicId &id) const { return reach(down, id); }
};

LinkRows transpose(const LinkRows &rows)
{
    LinkRows out(rows.size());
    for (std::size_t from = 0; from < rows.size(); from++)
        for (const Link &link : rows[from])
            out[static_cast<std::size_t>(link.topic)].push_back({static_cast<int>(from), link.weight});
    return out;
}

} // namespace

std::optional<int> Graph::find(const TopicId &id) const
{
    const auto it = indexOf.find(id);
    if (it == indexOf.end())
        return std::nullopt;
    return it->second;
}

GraphError::GraphError(const std::vector<GraphProblem> &problems)
    : std::runtime_error(describe(problems)), problems(problems)
{
}

std::vector<GraphProblem> validateTopics(const std::vector<TopicDef> &defs)
{
    std::vector<GraphProblem> problems;
    const auto report = [&problems](const char *code, const TopicId &topic, const std::string &message) {
        problems.push_back({code, topic, message});
    };
    const auto quoted = [](const std::string &s) { return "\"" + s + "\""; };

    // The first definition of each id, in the order given.
    std::unordered_set<TopicId> byId;
    std::vector<TopicDef> unique;
    for (const TopicDef &def : defs) {
        if (byId.count(def.id)) {
            report("duplicate-id", def.id, "defined more than once");
        } else {
            byId.insert(def.id);
            unique.push_back(def);
        }
    }

    for (const TopicDef &def : unique) {
        if (!std::isfinite(def.level))
            report("bad-number", def.id, "level is not a number");
        if (!(std::isfinite(def.lessonMinutes) && def.lessonMinutes > 0))
            report("bad-number", def.id, "lessonMinutes must be a positive number");

        std::unordered_set<TopicId> linked;
        const auto checkLinks = [&](const std::vector<WeightedLink> &links, const std::string &kind) {
            for (const WeightedLink &link : links) {
                if (link.topic == def.id)
                    report("self-link", def.id, "lists itself under " + kind);
                else if (!byId.count(link.topic))
                    report("unknown-topic", def.id, kind + " refers to unknown topic " + quoted(link.topic));
                if (linked.count(link.topic))
                    report("duplicate-link", def.id, quoted(link.topic) + " is linked more than once");
                linked.insert(link.topic);
                if (!(link.weight >= 0 && link.weight <= 1)) {
                    report("weight-out-of-range", def.id,
                           "weight to " + quoted(link.topic) + " is " + number(link.weight)
                               + "; it must be between 0 and 1");
                }
            }
        };
        checkLinks(def.prerequisites, "prerequisites");
        checkLinks(def.encompasses, "encompasses");

        if (def.knowledgePoints.empty())
            report("no-knowledge-points", def.id, "has no knowledge points");
        std::unordered_set<std::string> pointIds;
        for (const KnowledgePointDef &point : def.knowledgePoints) {
            if (pointIds.count(point.id))
                report("duplicate-knowledge-point", def.id, "knowledge point " + quoted(point.id) + " is repeated");
            pointIds.insert(point.id);
            for (const TopicId &key : point.keyPrerequisites) {
                if (!byId.count(key)) {
                    report("unknown-topic", def.id,
                           "knowledge point " + quoted(point.id) + " refers to unknown topic " + quoted(key));
                }
            }
        }

        for (const TopicId &other : def.interferesWith) {
            if (other == def.id)
                report("self-link", def.id, "lists itself under interferesWith");
            else if (!byId.count(other))
                report("unknown-topic", def.id, "interferesWith refers to unknown topic " + quoted(other));
        }
    }

    // The checks below need every link to resolve.
    for (const GraphProblem &p : problems)
        if (p.code == "unknown-topic" || p.code == "duplicate-id" || p.code == "self-link")
            return problems;

    // GRAPH.29: the simpler topic of a weight is never a descendant of the advanced one. Such
    // a weight also closes a cycle below; this names it plainly.
    const Links links(unique);
    for (const TopicDef &def : unique)
        for (const WeightedLink &link : def.encompasses)
            if (links.ancestors(link.topic).count(def.id))
                report("weight-reversed", def.id,
                       "encompasses " + quoted(link.topic)
                           + ", which rests on it: a weight runs from a topic to one it rests on, never the other way");

    const Ordering order = topologicalOrder(unique);
    if (!order.cyclic.empty()) {
        std::string shown;
        const std::size_t count = std::min<std::size_t>(order.cyclic.size(), 8);
        for (std::size_t i = 0; i < count; i++)
            shown += (i ? ", " : "") + order.cyclic[i].id;
        const std::string more = order.cyclic.size() > count ? ", ..." : "";
        report("cycle", order.cyclic.front().id,
               "prerequisite or encompassing links form a cycle among: " + shown + more);
        return problems;
    }

    std::unordered_map<TopicId, std::set<TopicId>> ancestors;
    for (const TopicDef &def : order.sorted) {
        std::set<TopicId> mine;
        for (const WeightedLink &link : def.prerequisites) {
            mine.insert(link.topic);
            const auto &theirs = ancestors[link.topic];
            mine.insert(theirs.begin(), theirs.end());
        }
        for (const KnowledgePointDef &point : def.knowledgePoints) {
            for (const TopicId &key : point.keyPrerequisites) {
                if (!mine.count(key)) {
                    report("key-prerequisite-not-ancestor", def.id,
                           "knowledge point " + quoted(point.id) + " names " + quoted(key)
                               + " as a key prerequisite, but it is not a prerequisite of this topic, "
                                 "directly or indirectly");
                }
            }
        }
        ancestors[def.id] = std::move(mine);
    }

    return problems;
}

std::vector<GraphProblem> validateCourse(const std::vector<TopicDef> &defs, const std::vector<TopicId> &course,
                                         const std::vector<TopicId> &masteryFloor)
{
    std::vector<GraphProblem> problems;
    const auto report = [&problems](const char *code, const TopicId &topic, const std::string &message) {
        problems.push_back({code, topic, message});
    };
    const auto quoted = [](const std::string &s) { return "\"" + s + "\""; };
    const Links links(defs);

    // GRAPH.16: a topic with a direct prerequisite keys each of its knowledge points.
    for (const auto &[id, def] : links.byId)
        if (!def->prerequisites.empty())
            for (const KnowledgePointDef &point : def->knowledgePoints)
                if (point.keyPrerequisites.empty())
                    report("no-key-prerequisites", id,
                           "knowledge point " + quoted(point.id)
                               + " lists no key prerequisites, but the topic has direct prerequisites");

    std::set<TopicId> inCourse;
    for (const TopicId &id : course)
        if (links.byId.count(id))
            inCourse.insert(id);

    // GRAPH.33: the floor is its topics and everything they rest on; none of it is in the course.
    std::set<TopicId> floor;
    for (const TopicId &id : masteryFloor)
        if (links.byId.count(id)) {
            floor.insert(id);
            const std::set<TopicId> below = links.ancestors(id);
            floor.insert(below.begin(), below.end());
        }
    for (const TopicId &id : course)
        if (floor.count(id))
            report("floor-in-course", id, "in the course but on its mastery floor (a floor topic or one it rests on)");

    // GRAPH.31: a topic outside the course with course topics both behind and ahead of it.
    for (const auto &[id, def] : links.byId) {
        if (inCourse.count(id))
            continue;
        const auto first = [&inCourse](const std::set<TopicId> &ids) -> std::optional<TopicId> {
            for (const TopicId &x : ids)
                if (inCourse.count(x))
                    return x;
            return std::nullopt;
        };
        const std::optional<TopicId> from = first(links.ancestors(id));
        const std::optional<TopicId> to = from ? first(links.descendants(id)) : std::nullopt;
        if (from && to)
            report("course-hole", id,
                   "the course has a hole here: " + quoted(*from) + " leads to " + quoted(*to)
                       + " through this topic, which is not in the course");
    }

    // GRAPH.35: every ancestor of a core topic is core, wherever either lies in the graph: the
    // course, its foundations, its floor or beyond.
    for (const auto &[id, def] : links.byId) {
        if (def->core)
            continue;
        for (const TopicId &above : links.descendants(id))
            if (links.byId.at(above)->core) {
                report("supplemental-ancestor", id, "supplemental, but the core topic " + quoted(above) + " rests on it");
                break;
            }
    }
    return problems;
}

std::string coreBalanceWarning(const std::vector<TopicDef> &defs, const std::vector<TopicId> &course,
                               const std::string &courseId)
{
    // GRAPH.41: a course of two or more topics holds some core and some supplemental ones.
    const Links links(defs);
    std::set<TopicId> own;
    for (const TopicId &id : course)
        if (links.byId.count(id))
            own.insert(id);
    if (own.size() < 2)
        return "";
    const auto core = std::count_if(own.begin(), own.end(), [&links](const TopicId &id) { return links.byId.at(id)->core; });
    if (core != 0 && std::size_t(core) != own.size())
        return "";
    return "the course \"" + courseId + "\" has only " + (core ? "core" : "supplemental")
           + " topics; a course should hold some of each";
}

std::vector<bool> withFoundations(const Graph &graph, const std::vector<int> &start)
{
    std::vector<bool> seen(graph.topics.size(), false);
    std::vector<int> stack = start;
    while (!stack.empty()) {
        const int i = stack.back();
        stack.pop_back();
        if (seen[std::size_t(i)])
            continue;
        seen[std::size_t(i)] = true;
        for (const Link &link : graph.prerequisites[std::size_t(i)])
            stack.push_back(link.topic);
    }
    return seen;
}

Graph buildGraph(const std::vector<TopicDef> &defs)
{
    const std::vector<GraphProblem> problems = validateTopics(defs);
    if (!problems.empty())
        throw GraphError(problems);

    Graph graph;
    graph.topics = topologicalOrder(defs).sorted;
    const int n = graph.size();
    for (int i = 0; i < n; i++)
        graph.indexOf[graph.topics[static_cast<std::size_t>(i)].id] = i;
    for (const TopicDef &t : graph.topics) {
        std::vector<Link> row;
        for (const WeightedLink &l : t.prerequisites)
            row.push_back({graph.indexOf.at(l.topic), l.weight});
        std::stable_sort(row.begin(), row.end(), [](const Link &a, const Link &b) { return a.topic < b.topic; });
        graph.prerequisites.push_back(std::move(row));
    }
    graph.dependents = transpose(graph.prerequisites);
    return graph;
}

LinkRows maxProductClosure(const LinkRows &direct, const LinkRows &pinned)
{
    LinkRows rows;
    for (std::size_t i = 0; i < direct.size(); i++) {
        // Keyed by topic index, so reading it back in key order gives the sorted row.
        std::map<int, double> best;
        const auto consider = [&best](int topic, double weight) {
            const auto it = best.find(topic);
            if (weight > (it == best.end() ? 0.0 : it->second))
                best[topic] = weight;
        };
        for (const Link &link : direct[i]) {
            if (link.topic < 0 || static_cast<std::size_t>(link.topic) >= i)
                throw std::range_error("links must point to lower indices");
            consider(link.topic, link.weight);
            for (const Link &further : rows[static_cast<std::size_t>(link.topic)])
                consider(further.topic, link.weight * further.weight);
        }
        if (i < pinned.size()) {
            for (const Link &pin : pinned[i])
                best[pin.topic] = pin.weight;
        }
        std::vector<Link> row;
        for (const auto &[topic, weight] : best)
            row.push_back({topic, weight});
        rows.push_back(std::move(row));
    }
    return rows;
}

// --- Queries of spec/method/graph.md for the new engine.

std::vector<bool> learnedTopics(const Graph &graph, const std::vector<bool> &credited, const std::vector<int> &masteryFloor)
{
    std::vector<bool> learned = withFoundations(graph, masteryFloor); // GRAPH.33
    for (std::size_t i = 0; i < learned.size() && i < credited.size(); i++)
        learned[i] = learned[i] || credited[i]; // GRAPH.12
    return learned;
}

bool isReady(const Graph &graph, int topic, const std::vector<bool> &learned)
{
    // GRAPH.10: all direct prerequisites, not any; key prerequisites add nothing (GRAPH.18).
    for (const Link &link : graph.prerequisites[std::size_t(topic)])
        if (!learned[std::size_t(link.topic)])
            return false;
    return true;
}

std::vector<bool> knowledgeFrontier(const Graph &graph, const std::vector<bool> &learned)
{
    std::vector<bool> out(graph.topics.size(), false);
    for (int i = 0; i < graph.size(); i++)
        out[std::size_t(i)] = !learned[std::size_t(i)] && isReady(graph, i, learned); // GRAPH.11
    return out;
}

namespace {

/** Breadth-first over direct prerequisite links, from `from` down to its descendant `to` (GRAPH.13). */
std::optional<int> linksDown(const Graph &graph, int from, int to)
{
    std::vector<int> depth(graph.topics.size(), -1);
    std::vector<int> layer{from};
    depth[std::size_t(from)] = 0;
    for (int d = 0; !layer.empty(); d++) {
        std::vector<int> next;
        for (const int t : layer) {
            if (t == to)
                return d;
            for (const Link &link : graph.dependents[std::size_t(t)])
                if (depth[std::size_t(link.topic)] < 0) {
                    depth[std::size_t(link.topic)] = d + 1;
                    next.push_back(link.topic);
                }
        }
        layer = std::move(next);
    }
    return std::nullopt;
}

} // namespace

std::optional<int> topicDistance(const Graph &graph, int a, int b)
{
    // GRAPH.9: the links are acyclic, so at most one direction has a path.
    if (const auto down = linksDown(graph, a, b))
        return down;
    return linksDown(graph, b, a);
}

std::vector<int> linkDistances(const Graph &graph, int topic, bool up)
{
    // GRAPH.13: breadth-first along one direction of the direct prerequisite links.
    const LinkRows &next = up ? graph.prerequisites : graph.dependents;
    std::vector<int> depth(graph.topics.size(), -1);
    std::vector<int> layer{topic};
    depth[std::size_t(topic)] = 0;
    for (int d = 1; !layer.empty(); d++) {
        std::vector<int> following;
        for (const int t : layer)
            for (const Link &link : next[std::size_t(t)])
                if (depth[std::size_t(link.topic)] < 0) {
                    depth[std::size_t(link.topic)] = d;
                    following.push_back(link.topic);
                }
        layer = std::move(following);
    }
    return depth;
}

std::vector<int> topicKeyPrerequisites(const Graph &graph, int topic)
{
    std::set<int> keys; // GRAPH.19
    for (const KnowledgePointDef &kp : graph.topics[std::size_t(topic)].knowledgePoints)
        for (const TopicId &id : kp.keyPrerequisites)
            keys.insert(graph.indexOf.at(id));
    return {keys.begin(), keys.end()};
}

std::vector<int> moduleOf(const Graph &graph, int topic)
{
    // GRAPH.32: a topic that names no module is a module on its own.
    const std::string &module = graph.topics[std::size_t(topic)].module;
    if (module.empty())
        return {topic};
    std::vector<int> out;
    for (int i = 0; i < graph.size(); i++)
        if (graph.topics[std::size_t(i)].module == module)
            out.push_back(i);
    return out;
}

bool isLeaf(const Graph &graph, int topic)
{
    const std::string &module = graph.topics[std::size_t(topic)].module;
    if (module.empty())
        return true; // GRAPH.32: a module on its own is its own leaf
    for (const Link &link : graph.dependents[std::size_t(topic)])
        if (graph.topics[std::size_t(link.topic)].module == module)
            return false;
    return true;
}

std::vector<bool> courseFoundations(const Graph &graph, const std::vector<int> &course, const std::vector<int> &masteryFloor)
{
    // GRAPH.34: ancestors of the course, outside it, off the floor (GRAPH.33).
    std::vector<bool> out = withFoundations(graph, course);
    const std::vector<bool> floor = withFoundations(graph, masteryFloor);
    for (std::size_t i = 0; i < out.size(); i++)
        out[i] = out[i] && !floor[i] && !contains(course, int(i));
    return out;
}

std::vector<bool> widenedFoundations(const Graph &graph, const std::vector<int> &course, const std::vector<int> &masteryFloor,
                                     const std::vector<bool> &holistic)
{
    // GRAPH.40: while holistic mode is on, the holistic topics count as foundations.
    std::vector<bool> out = courseFoundations(graph, course, masteryFloor);
    for (std::size_t i = 0; i < out.size() && i < holistic.size(); i++)
        out[i] = out[i] || holistic[i];
    return out;
}

namespace {

/** Whether the chain of next-course links from `start` reaches `stop` within as many links as there are courses. */
bool reaches(const std::vector<GraphCourse> &courses, int start, int stop)
{
    const int n = int(courses.size());
    int c = start;
    for (int steps = 0; steps < n; steps++) {
        const std::optional<int> next = courses[std::size_t(c)].next;
        if (!next || *next < 0 || *next >= n)
            return false;
        c = *next;
        if (c == stop)
            return true;
    }
    return false;
}

} // namespace

std::vector<int> courseCycle(const std::vector<GraphCourse> &courses)
{
    // GRAPH.37: each course names at most one next course, so a course is on a cycle exactly when
    // its own chain of links comes back to it.
    std::vector<int> out;
    for (int c = 0; c < int(courses.size()); c++)
        if (reaches(courses, c, c))
            out.push_back(c);
    return out;
}

std::vector<int> lowerCourses(const std::vector<GraphCourse> &courses, int course)
{
    // GRAPH.39: the courses whose chain of next-course links reaches `course`.
    std::vector<int> out;
    for (int c = 0; c < int(courses.size()); c++)
        if (c != course && reaches(courses, c, course))
            out.push_back(c);
    return out;
}

std::vector<bool> holisticTopics(const Graph &graph, const std::vector<GraphCourse> &courses, int course)
{
    // GRAPH.40: the lower courses' topics and all their ancestors, less the course, its
    // foundations (GRAPH.34) and its floor (GRAPH.33).
    const GraphCourse &c = courses[std::size_t(course)];
    std::vector<int> lower;
    for (int l : lowerCourses(courses, course))
        lower.insert(lower.end(), courses[std::size_t(l)].topics.begin(), courses[std::size_t(l)].topics.end());
    std::vector<bool> out = withFoundations(graph, lower);
    const std::vector<bool> foundations = courseFoundations(graph, c.topics, c.masteryFloor);
    const std::vector<bool> floor = withFoundations(graph, c.masteryFloor);
    for (std::size_t i = 0; i < out.size(); i++)
        out[i] = out[i] && !foundations[i] && !floor[i] && !contains(c.topics, int(i));
    return out;
}

bool isCourseComplete(const GraphCourse &course, const std::vector<bool> &learned)
{
    // GRAPH.37: every course topic learned (GRAPH.12). The required multisteps of CONT.49 would
    // be waited on here too; they are not built.
    return std::all_of(course.topics.begin(), course.topics.end(), [&](int t) { return learned[std::size_t(t)]; });
}

int promotedCourse(const std::vector<GraphCourse> &courses, int enrolled, const std::vector<bool> &learned,
                   const std::vector<bool> &held)
{
    // GRAPH.37: on along the sequence while the enrolled course is complete and names a next
    // course; never while promotion is held there (SEL.29, SEL.31). The bound guards against a
    // cycle, which a valid graph does not have.
    int c = enrolled;
    for (std::size_t steps = 0; steps < courses.size(); steps++) {
        const GraphCourse &course = courses[std::size_t(c)];
        const bool isHeld = std::size_t(c) < held.size() && held[std::size_t(c)];
        if (!course.next || isHeld || !isCourseComplete(course, learned))
            break;
        c = *course.next;
    }
    return c;
}

LinkRows effectiveWeights(const Graph &graph)
{
    // FIRE.6: the explicit weights, from prerequisites that carry one (GRAPH.26) and from
    // encompassings. Topological order puts every simpler topic below its advanced one.
    LinkRows explicitWeights;
    for (const TopicDef &t : graph.topics) {
        std::vector<Link> row;
        for (const WeightedLink &l : t.prerequisites)
            if (l.explicitWeight)
                row.push_back({graph.indexOf.at(l.topic), l.weight});
        for (const WeightedLink &l : t.encompasses)
            row.push_back({graph.indexOf.at(l.topic), l.weight});
        explicitWeights.push_back(std::move(row));
    }
    // Strongest product over paths (FIRE.7), explicit weights pinned (GRAPH.23), no cutoff.
    LinkRows rows = maxProductClosure(explicitWeights, explicitWeights);
    for (std::vector<Link> &row : rows)
        std::erase_if(row, [](const Link &l) { return l.weight <= 0; });
    return rows;
}

double effectiveWeight(const LinkRows &weights, int a, int b)
{
    const std::vector<Link> &row = weights[std::size_t(a)];
    const auto it = std::lower_bound(row.begin(), row.end(), b, [](const Link &l, int t) { return l.topic < t; });
    return it != row.end() && it->topic == b ? it->weight : 0.0;
}

std::vector<Link> reachedTopics(const LinkRows &weights, int topic, bool passed)
{
    std::vector<Link> out;
    if (passed) {
        out = weights[std::size_t(topic)]; // FIRE.2, SPEED.9
    } else {
        for (int a = 0; a < int(weights.size()); ++a) // FIRE.3, SPEED.10
            if (const double v = effectiveWeight(weights, a, topic); v > 0)
                out.push_back({a, v});
    }
    std::erase_if(out, [](const Link &l) { return !(l.weight > 0); }); // FIRE.16
    std::sort(out.begin(), out.end(), [](const Link &x, const Link &y) { return x.topic < y.topic; });
    return out;
}

} // namespace omalearn
