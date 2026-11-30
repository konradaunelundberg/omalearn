// Knowledge belief: for every topic, the probability that the learner has acquired it
// at all. It is what a diagnostic estimates, and it keeps being updated by every later
// answer. Specification: docs/models/belief.md.
#pragma once

#include "omalearn/graph.h"

#include <string>
#include <vector>


#include <memory>
#include <optional>

namespace omalearn {

struct Course; // learner.h

/** How a question was answered. "Declined" is "I don't know", or running out of time. */
enum class Response { Correct, Incorrect, Declined };

/** The reference's names: "correct", "incorrect", "declined". */
std::string responseName(Response response);
/** The response with that name; std::range_error if there is none. */
Response responseFromName(const std::string &name);

struct Observation
{
    int topic = 0;
    Response response = Response::Correct;
    /** The chance of answering correctly without knowing the topic. */
    double guess = 0;
    /** Whether declining to answer was an option (it is in a diagnostic). */
    bool mayDecline = false;
    /**
     * The chance that a learner who has acquired the topic can retrieve it right now.
     * 1 in a diagnostic; the memory model's retrievability afterwards, so that a failure
     * on something long unreviewed is put down to forgetting, not to never having known.
     */
    double retrievability = 1;
    /** Time taken over the time expected of someone who has mastered the topic. */
    double pace = 1;
};

struct BeliefParams
{
    /** Chance that a learner who knows a topic and can retrieve it still answers wrongly. */
    double slip = 0.1;
    /** Chance that a learner who knows a topic declines to answer. */
    double declineKnown = 0.02;
    /** Chance that a learner who does not know a topic declines to answer rather than try. */
    double declineUnknown = 0.6;
    /**
     * How firmly "knows a topic" implies "knows its prerequisite": the strength of a
     * prerequisite link is its encompassing weight, but at least this. At 1 every
     * prerequisite is strictly implied, however little of it the topic exercises.
     */
    double prerequisiteFloor = 0.75;
    /** Implication weaker than this, over a chain of links, is ignored. */
    double strengthCutoff = 0.1;
    /** A correct answer counts in full up to this pace ... */
    double slowFrom = 1;
    /** ... and for `slowWeight` from this pace on, falling linearly in between. */
    double slowTo = 3;
    double slowWeight = 0.3;
    /** Steepness of the starting belief around the learner's stated level, per level. */
    double priorSlope = 1;
    /**
     * The starting belief is kept between this and one minus this. A learner's own idea
     * of their level is weak evidence; one clear answer must be able to outweigh it.
     */
    double priorMargin = 0.1;
    /** Starting belief in topics the course assumes. */
    double assumedBelief = 0.98;
    /** A topic counts as known from this belief up ... */
    double knownAbove = 0.8;
    /** ... and stops counting as known below this. */
    double unknownBelow = 0.5;
    /** Belief in a topic whose lesson has just been passed is at least this. */
    double learnedBelief = 0.97;
    /** A diagnostic asks at least this many questions ... */
    int minQuestions = 12;
    /** ... and at most this many. */
    int maxQuestions = 60;
    /** A topic may be asked about this many times, when one answer left it in doubt. */
    int maxAsksPerTopic = 2;
    /**
     * In between, it stops once the best remaining question would remove less than this
     * much uncertainty (in bits, summed over the course's topics).
     */
    double minGain = 0.05;
    /** A topic placed as known gets a memory lasting between these many days, by strength of belief. */
    double placedStabilityMin = 7;
    double placedStabilityMax = 365;
};

inline constexpr BeliefParams BELIEF_DEFAULTS{};

/** One belief per topic, by graph index: the probability that the topic has been acquired. */
using Belief = std::vector<double>;

class BeliefModel
{
public:
    virtual ~BeliefModel() = default;
    /** The starting belief of a learner who puts themselves at `level`. */
    virtual Belief prior(double level) const = 0;
    /** The belief after one answer. */
    virtual Belief observe(const Belief &belief, const Observation &observation) const = 0;
    /**
     * The most informative topic to ask about next in a diagnostic, or nothing when
     * it should stop. `asked` lists the topics asked so far, in order.
     */
    virtual std::optional<int> nextQuestion(const Belief &belief, const std::vector<int> &asked) const = 0;
    /**
     * How long, in days, the memory of a topic placed as known should be trusted to
     * last: longer the more certain the belief.
     */
    virtual double placedStability(double belief) const = 0;
};

std::shared_ptr<const BeliefModel> createBelief(const Graph &graph, const Course &course,
                                                const BeliefParams &params = BELIEF_DEFAULTS);

} // namespace omalearn
