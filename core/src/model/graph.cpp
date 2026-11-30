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

Graph buildGraph(const std::vector<TopicDef> &defs, const GraphOptions &options)
{
    const std::vector<GraphProblem> problems = validateTopics(defs);
    if (!problems.empty())
        throw GraphError(problems);

    const double cutoff = options.reachCutoff.value_or(DEFAULT_REACH_CUTOFF);
    Graph graph;
    graph.topics = topologicalOrder(defs).sorted;
    const int n = graph.size();
    for (int i = 0; i < n; i++)
        graph.indexOf[graph.topics[static_cast<std::size_t>(i)].id] = i;
    const auto toLinks = [&graph](const std::vector<WeightedLink> &links) {
        std::vector<Link> out;
        for (const WeightedLink &l : links)
            out.push_back({graph.indexOf.at(l.topic), l.weight});
        std::stable_sort(out.begin(), out.end(), [](const Link &a, const Link &b) { return a.topic < b.topic; });
        return out;
    };

    LinkRows explicitLinks;
    LinkRows direct;
    for (const TopicDef &t : graph.topics) {
        graph.prerequisites.push_back(toLinks(t.prerequisites));
        explicitLinks.push_back(toLinks(t.encompasses));
        std::vector<Link> both = graph.prerequisites.back();
        both.insert(both.end(), explicitLinks.back().begin(), explicitLinks.back().end());
        direct.push_back(std::move(both));
    }
    graph.encompassed = maxProductClosure(direct, cutoff, explicitLinks);
    graph.dependents = transpose(graph.prerequisites);
    graph.encompassing = transpose(graph.encompassed);
    return graph;
}

LinkRows maxProductClosure(const LinkRows &direct, double cutoff, const LinkRows &pinned)
{
    LinkRows rows;
    for (std::size_t i = 0; i < direct.size(); i++) {
        // Keyed by topic index, so reading it back in key order gives the sorted row.
        std::map<int, double> best;
        const auto consider = [&best, cutoff](int topic, double weight) {
            const auto it = best.find(topic);
            if (weight >= cutoff && weight > (it == best.end() ? 0.0 : it->second))
                best[topic] = weight;
        };
        for (const Link &link : direct[i]) {
            if (link.topic < 0 || static_cast<std::size_t>(link.topic) >= i)
                throw std::range_error("links must point to lower indices");
            consider(link.topic, link.weight);
            if (link.weight < cutoff)
                continue;
            for (const Link &further : rows[static_cast<std::size_t>(link.topic)])
                consider(further.topic, link.weight * further.weight);
        }
        if (i < pinned.size()) {
            for (const Link &pin : pinned[i]) {
                if (pin.weight >= cutoff)
                    best[pin.topic] = pin.weight;
                else
                    best.erase(pin.topic);
            }
        }
        std::vector<Link> row;
        for (const auto &[topic, weight] : best)
            row.push_back({topic, weight});
        rows.push_back(std::move(row));
    }
    return rows;
}

} // namespace omalearn
