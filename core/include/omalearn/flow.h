// Fractional implicit repetition: one explicit repetition event on a topic, applied to its own
// schedule and then sent through the effective weights W to the schedules of related topics.
// Specification: spec/method/fire.md (FIRE.1-28).
//
// Pure functions on values. The weights come from `effectiveWeights` (FIRE.6); what each
// schedule does with an event is `schedule.h`; the learner's speed on a topic is asked of the
// caller, who reads it from `speed.h` (SPEED.18).
#pragma once

#include "omalearn/graph.h"
#include "omalearn/schedule.h"

#include <functional>
#include <optional>
#include <vector>

namespace omalearn {

/** Where a source event comes from (FIRE.10). Only a lesson behaves differently (FIRE.11, REP.6). */
enum class EventSource {
    Lesson,
    /** A review, remedial ones included. */
    Review,
    /** One answer in a quiz, a retake or another assessment. */
    Assessment,
    /** One multistep answer. */
    Multistep,
};

/** One explicit repetition event (REP.12, REP.13) on `topic`, an index into `Graph::topics`. */
struct SourceEvent
{
    int topic = 0;
    EventSource source = EventSource::Review;
    RepetitionEvent event;
};

/** One implicit event a source event sent (FIRE.14, FIRE.21). */
struct ImplicitEvent
{
    int topic = 0;
    /** W from the source to the receiver on a pass, from the receiver to the source on a fail. */
    double weight = 0;
    /** W times the source event's raw credit (FIRE.21), before the receiver's own discount. */
    double rawCredit = 0;
    /** The receiver was due at the event's time and no longer is (FIRE.25). */
    bool knockedOut = false;
};

/** A learner's schedules, indexed like `Graph::topics`; nothing for a topic without one (REP.5). */
using Schedules = std::vector<std::optional<Schedule>>;

/** The learner's speed on a topic at the moment an event is applied to it (REP.18, SPEED.18). */
using SpeedOf = std::function<double(int topic)>;

/**
 * Applies a source event to its own topic, then its implicit events to every receiver
 * (FIRE.1-28), and returns those implicit events in increasing topic order.
 *
 * A failed lesson changes nothing (FIRE.11). A passed lesson on a topic without a schedule
 * creates it (REP.6); any other source needs its topic to have a schedule
 * (std::invalid_argument otherwise). `weights` is `effectiveWeights(graph)` and `schedules` has
 * one entry per topic. `speedOf` is asked once for the source topic and once for each topic
 * with a schedule and W > 0, in increasing topic order.
 */
std::vector<ImplicitEvent> applySourceEvent(const LinkRows &weights, Schedules &schedules, const SourceEvent &source,
                                            const SpeedOf &speedOf);

} // namespace omalearn
