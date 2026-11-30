#include "omalearn/credit.h"

#include "omalearn/jsnumber.h"

namespace omalearn {

MemoryStates creditPass(const CreditContext &ctx, const MemoryStates &states, int topic, PassGrade grade, Day now,
                        double weight)
{
    MemoryStates next = states;
    const std::optional<MemoryState> &own = states[topic];
    next[topic] = own ? ctx.memory->review(*own, now, grade, weight) : ctx.memory->initial(grade, now);

    for (const Link &link : ctx.graph.encompassed[topic]) {
        const std::optional<MemoryState> &below = states[link.topic];
        if (!below)
            continue;
        const double share = jsMin(1, weight * ctx.credit.downGain * link.weight) * ctx.memory->implicitShare(*below);
        // Indirect practice says nothing about how well the simpler topic went, so it
        // counts as an ordinary good review of that share.
        if (share > 0)
            next[link.topic] = ctx.memory->review(*below, now, GRADE::good, share);
    }
    return next;
}

MemoryStates creditFail(const CreditContext &ctx, const MemoryStates &states, int topic, Day now, double weight)
{
    MemoryStates next = states;
    const std::optional<MemoryState> &own = states[topic];
    if (own)
        next[topic] = weight >= 1 ? ctx.memory->lapse(*own, now) : ctx.memory->weaken(*own, now, weight);
    return next;
}

} // namespace omalearn
