#include "omalearn/engine.h"

namespace omalearn {

const EngineConfig ENGINE_DEFAULTS = EngineConfig();

std::shared_ptr<const MemoryModel> createMemory(const MemoryConfig &config)
{
    if (config.model == MemoryKind::Fsrs)
        return createFsrsMemory(config.fsrs);
    return createLadderMemory(config.ladder);
}

Engine createEngine(const Graph &graph, const Course &course, const EngineConfig &config)
{
    Engine engine;
    engine.graph = graph;
    engine.memory = createMemory(config.memory);
    engine.credit = config.credit;
    engine.course = course;
    engine.belief = createBelief(graph, course, config.belief);
    engine.beliefParams = config.belief;
    engine.learner = config.learner;
    engine.mastery = config.mastery;
    engine.plan = createPlanner(static_cast<const CreditContext &>(engine), course, config.planner);
    return engine;
}

} // namespace omalearn
