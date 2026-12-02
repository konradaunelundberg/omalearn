#include "omalearn/flow.h"

#include <algorithm>
#include <stdexcept>

namespace omalearn {
namespace {

/** Memory at or below this is due (REP.10). */
constexpr double DUE_MEMORY = 0.5;

/**
 * The topics a source event on `topic` reaches, with their W, in increasing topic order: on a
 * pass every B with W(topic, B) > 0 (FIRE.2), on a fail every A with W(A, topic) > 0 (FIRE.3,
 * FIRE.9). W already spans every layer (FIRE.5, FIRE.6), so nothing is relayed (FIRE.13).
 */
std::vector<Link> reached(const LinkRows &weights, int topic, bool passed)
{
    std::vector<Link> out;
    if (passed) {
        out = weights[std::size_t(topic)];
    } else {
        for (int a = 0; a < int(weights.size()); ++a)
            if (const double v = effectiveWeight(weights, a, topic); v > 0)
                out.push_back({a, v});
    }
    std::erase_if(out, [](const Link &l) { return !(l.weight > 0); }); // FIRE.16
    std::sort(out.begin(), out.end(), [](const Link &x, const Link &y) { return x.topic < y.topic; });
    return out;
}

} // namespace

std::vector<ImplicitEvent> applySourceEvent(const LinkRows &weights, Schedules &schedules, const SourceEvent &source,
                                            const SpeedOf &speedOf)
{
    const RepetitionEvent &event = source.event;
    std::optional<Schedule> &own = schedules.at(std::size_t(source.topic));

    // FIRE.11, REP.5: a failed lesson is no repetition event and sends nothing.
    if (source.source == EventSource::Lesson && !event.passed)
        return {};
    if (!own && source.source != EventSource::Lesson)
        throw std::invalid_argument("a repetition event on a topic without a schedule");

    // FIRE.24: the source event on its own topic first; a passed lesson starts from REP.6.
    const double ownSpeed = speedOf(source.topic);
    own = own ? applyEvent(*own, event, ownSpeed) : lessonSchedule(event, ownSpeed);

    // FIRE.10, FIRE.12: one flow per source event, from its pass or fail and q.
    const double raw = rawCredit(event);
    std::vector<ImplicitEvent> sent;
    for (const Link &to : reached(weights, source.topic, event.passed)) {
        std::optional<Schedule> &schedule = schedules.at(std::size_t(to.topic));
        if (!schedule)
            continue; // FIRE.14, FIRE.15: no schedule, nothing received, none created
        const double speed = speedOf(to.topic);
        if (event.passed && speed < 1)
            continue; // FIRE.18-20: credit to a slow receiver is dropped; penalties still arrive

        // FIRE.21, FIRE.22: W times the source's raw credit, through the receiver's own update.
        const bool wasDue = isDue(*schedule, event.time);
        const double weighted = to.weight * raw;
        Schedule next = applyCredit(*schedule, event.time, event.passed, weighted, speed);
        if (event.passed && wasDue && to.weight < 1)
            next.memory = std::min(next.memory, DUE_MEMORY); // FIRE.28, REP.20
        *schedule = next;
        sent.push_back({to.topic, to.weight, weighted, wasDue && !isDue(next, event.time)}); // FIRE.25
    }
    return sent;
}

} // namespace omalearn
