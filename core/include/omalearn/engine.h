// The engine for one course: every model, built from one configuration object. A
// different method is a different configuration; nothing else needs to change.
#pragma once

#include "omalearn/belief.h"
#include "omalearn/fsrs.h"
#include "omalearn/credit.h"
#include "omalearn/graph.h"
#include "omalearn/ladder.h"
#include "omalearn/learner.h"
#include "omalearn/mastery.h"
#include "omalearn/memory.h"
#include "omalearn/planner.h"

namespace omalearn {

/** Which memory model the engine uses. The ladder is the model; FSRS-6 is kept for comparison. */
enum class MemoryKind { Ladder, Fsrs };

struct MemoryConfig
{
    MemoryKind model = MemoryKind::Ladder;
    LadderParams ladder;
    FsrsParams fsrs;
};

/** The memory model a configuration names. */
std::shared_ptr<const MemoryModel> createMemory(const MemoryConfig &config);

struct EngineConfig
{
    MemoryConfig memory;
    CreditParams credit;
    MasteryParams mastery;
    PlannerParams planner;
    BeliefParams belief;
    LearnerParams learner;
};

/**
 * The defaults, the same as a default-constructed `EngineConfig`. Use `EngineConfig()`
 * rather than this constant in the initialiser of another global, whose turn may come
 * first.
 */
extern const EngineConfig ENGINE_DEFAULTS;

struct Engine : LearnerContext
{
    MasteryParams mastery;
    /** The tasks to offer a learner now, best first. */
    RankingPlanner plan;
};

Engine createEngine(const Graph &graph, const Course &course, const EngineConfig &config = EngineConfig());

} // namespace omalearn
