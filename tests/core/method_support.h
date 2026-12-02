// Shared fixtures for the method conformance tests: small graphs built from topic definitions,
// with their effective weights W.
#pragma once

#include <omalearn/graph.h>

#include <utility>
#include <vector>

namespace method {

using namespace omalearn;

/** A link with an explicit weight. */
inline WeightedLink w(const char *topic, double weight) { return {topic, weight, true}; }
/** A format-2 prerequisite written without a weight (GRAPH.26). */
inline WeightedLink bare(const char *topic) { return {topic, 0, false}; }

/**
 * A topic with one knowledge point. Its key prerequisites are `keys`, or its direct
 * prerequisites when `keys` is empty.
 */
inline TopicDef topic(const char *id, std::vector<WeightedLink> prerequisites = {}, const char *module = "",
                      std::vector<WeightedLink> encompasses = {}, std::vector<TopicId> keys = {})
{
    if (keys.empty())
        for (const WeightedLink &l : prerequisites)
            keys.push_back(l.topic);
    TopicDef t;
    t.id = id;
    t.module = module;
    t.lessonMinutes = 10;
    t.prerequisites = std::move(prerequisites);
    t.encompasses = std::move(encompasses);
    t.knowledgePoints = {KnowledgePointDef{"k", keys}};
    return t;
}

/** A graph and its effective weights W (FIRE.6). */
struct Weighted
{
    Graph graph;
    LinkRows weights;

    explicit Weighted(const std::vector<TopicDef> &defs) : graph(buildGraph(defs)), weights(effectiveWeights(graph)) {}
    int at(const char *id) const { return *graph.find(id); }
};

} // namespace method
