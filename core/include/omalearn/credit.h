// Credit routing: how the outcome of work on one topic updates the memory of others.
// Passing work reviews the topics it encompasses, each by its share. Failing work
// affects only the topic itself (experiment E3 found no benefit in also weakening the
// topics built on it). Specification: docs/models/memory.md.
#pragma once

#include "omalearn/graph.h"
#include "omalearn/memory.h"


#include <memory>
#include <optional>

namespace omalearn {

struct CreditParams
{
    /**
     * Multiplies every encompassing weight on the way down. 1 trusts the authored
     * weights; 0 turns implicit credit off, leaving independent flashcards. Fitted from
     * data, so that how much indirect practice really counts is measured, not assumed.
     */
    double downGain = 1;
    /** How much of a partner topic a passed contrast review (mixed confusable pair) counts as. */
    double contrastWeight = 0.5;
};

inline constexpr CreditParams CREDIT_DEFAULTS{};

struct CreditContext
{
    Graph graph;
    std::shared_ptr<const MemoryModel> memory;
    CreditParams credit;
};

/** One memory state per topic, by graph index. Empty: not learned yet. */
using MemoryStates = std::vector<std::optional<MemoryState>>;

/**
 * Successful work on `topic`. `weight` is how much of the topic the work covered: 1
 * for a lesson or a review, less for a single question. A topic with no memory yet is
 * taken as newly learned.
 */
MemoryStates creditPass(const CreditContext &ctx, const MemoryStates &states, int topic, PassGrade grade, Day now,
                        double weight = 1);

/**
 * Failed work on `topic`. At weight 1 (a failed review) the topic lapses; at lower
 * weight (one missed question) it is only weakened. A topic with no memory is unchanged.
 */
MemoryStates creditFail(const CreditContext &ctx, const MemoryStates &states, int topic, Day now, double weight = 1);

} // namespace omalearn
