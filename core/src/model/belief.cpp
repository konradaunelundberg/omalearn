#include "omalearn/belief.h"

#include "omalearn/jsnumber.h"
#include "omalearn/learner.h"
#include "util.h"


#include <cmath>
#include <functional>
#include <stdexcept>
#include <utility>

namespace omalearn {

std::string responseName(Response response)
{
    switch (response) {
    case Response::Correct: return std::string("correct");
    case Response::Incorrect: return std::string("incorrect");
    case Response::Declined: return std::string("declined");
    }
    return std::string();
}

Response responseFromName(const std::string &name)
{
    for (const Response r : {Response::Correct, Response::Incorrect, Response::Declined})
        if (responseName(r) == name)
            return r;
    throw std::range_error("unknown response \"" + name + "\"");
}

namespace {

const double EPSILON = 1e-4;
/** Diagnostic questions are typed answers; a lucky guess is rare. */
const double DIAGNOSTIC_GUESS = 0.03;
const Response RESPONSES[] = {Response::Correct, Response::Incorrect, Response::Declined};
/** Beliefs this close to 0 or 1 are not worth a diagnostic question. */
const double SETTLED = 0.02;

double clamp(double p)
{
    return jsMin(jsMax(p, EPSILON), 1 - EPSILON);
}
double logit(double p)
{
    return std::log(p / (1 - p));
}
double sigmoid(double x)
{
    return 1 / (1 + std::exp(-x));
}
double entropy(double p)
{
    return -(p * std::log2(p) + (1 - p) * std::log2(1 - p));
}

class GraphBelief final : public BeliefModel
{
public:
    GraphBelief(const Graph &graph, const Course &course, const BeliefParams &params)
        : graph(graph), course(course), params(params), n(graph.size())
    {
        for (int i = 0; i < n; i++)
            inScope.push_back(detail::valueAt(course.teachable, i));

        // How firmly knowing each topic implies knowing each topic below it, and the mirror.
        std::vector<std::vector<Link>> strict;
        for (const std::vector<Link> &row : graph.prerequisites) {
            std::vector<Link> out;
            for (const Link &link : row)
                out.push_back({link.topic, jsMax(link.weight, params.prerequisiteFloor)});
            strict.push_back(out);
        }
        below = maxProductClosure(strict, params.strengthCutoff);
        above = std::vector<std::vector<Link>>(below.size());
        for (int from = 0; from < std::ssize(below); from++)
            for (const Link &link : below[from])
                above[link.topic].push_back({from, link.weight});
    }

    Belief prior(double level) const override
    {
        Belief belief;
        for (int i = 0; i < n; i++) {
            double p = detail::valueAt(course.assumed, i)
                ? params.assumedBelief
                : jsMin(jsMax(sigmoid(params.priorSlope * (level - graph.topics[i].level)), params.priorMargin),
                        1 - params.priorMargin);
            // No topic starts out more likely known than what it rests on.
            for (const Link &link : graph.prerequisites[i])
                p = jsMin(p, belief[link.topic]);
            belief.push_back(p);
        }
        return belief;
    }

    Belief observe(const Belief &belief, const Observation &o) const override
    {
        Belief next = belief;
        effects(belief, o, [&next](int topic, double p) { next[topic] = p; });
        return next;
    }

    std::optional<int> nextQuestion(const Belief &belief, const std::vector<int> &asked) const override
    {
        if (std::ssize(asked) >= params.maxQuestions)
            return std::nullopt;

        std::unordered_map<int, int> asks;
        for (const int q : asked)
            asks[q] += 1;
        std::optional<int> best;
        double bestGain = 0;
        for (int q = 0; q < n; q++) {
            if (!inScope[q] || (asks.count(q) ? asks.at(q) : 0) >= params.maxAsksPerTopic)
                continue;
            // A topic already settled cannot be an informative question.
            const double pq = belief[q];
            if (pq < SETTLED || pq > 1 - SETTLED)
                continue;
            // Expected reduction in uncertainty, summed over the course's topics.
            double gain = 0;
            for (const Response response : RESPONSES) {
                Observation observation;
                observation.topic = q;
                observation.response = response;
                observation.guess = DIAGNOSTIC_GUESS;
                observation.mayDecline = true;
                observation.retrievability = 1;
                observation.pace = 1;
                const auto [known, unknown] = likelihoods(observation);
                const double chance = pq * known + (1 - pq) * unknown;
                if (chance <= 0)
                    continue;
                effects(belief, observation, [&](int topic, double p) {
                    if (inScope[topic])
                        gain += chance * (entropy(clamp(belief[topic])) - entropy(p));
                });
            }
            if (gain > bestGain) {
                best = q;
                bestGain = gain;
            }
        }
        if (std::ssize(asked) >= params.minQuestions && bestGain < params.minGain)
            return std::nullopt;
        return best;
    }

    double placedStability(double p) const override
    {
        const double low = logit(params.knownAbove);
        const double high = logit(0.999);
        const double share = jsMin(jsMax((logit(clamp(p)) - low) / (high - low), 0), 1);
        return params.placedStabilityMin * std::pow(params.placedStabilityMax / params.placedStabilityMin, share);
    }

private:
    /** The likelihood of the response if the topic is known, and if it is not. */
    std::pair<double, double> likelihoods(const Observation &o) const
    {
        const double declineKnown = o.mayDecline ? params.declineKnown : 0;
        const double declineUnknown = o.mayDecline ? params.declineUnknown : 0;
        const double right = o.guess + (1 - params.slip - o.guess) * o.retrievability;
        if (o.response == Response::Declined)
            return {declineKnown, declineUnknown};
        if (o.response == Response::Incorrect)
            return {(1 - declineKnown) * (1 - right), (1 - declineUnknown) * (1 - o.guess)};
        const double known = (1 - declineKnown) * right;
        const double unknown = (1 - declineUnknown) * o.guess;
        // A slow correct answer is weaker evidence: its likelihood ratio is tempered.
        const double slowness = jsMin(jsMax((o.pace - params.slowFrom) / (params.slowTo - params.slowFrom), 0), 1);
        const double weight = 1 - slowness * (1 - params.slowWeight);
        return {unknown * std::pow(known / unknown, weight), unknown};
    }

    /** Moves a belief the share `strength` of the way to `target`, on the log-odds scale. */
    static double towards(double from, double target, double strength)
    {
        return strength >= 1 ? clamp(target)
                             : clamp(sigmoid(logit(from) + strength * (logit(clamp(target)) - logit(from))));
    }

    /**
     * Calls `change(topic, new belief)` for every belief an answer changes.
     *
     * Only the certain inferences are drawn: an answer that shows a topic is known shows
     * its prerequisites are known, and one that shows it is not known rules out what
     * builds on it. For such a pair the joint distribution follows from the two beliefs
     * alone, so the update is exact. (The merely probable inferences in the other two
     * directions made placement worse in simulation and were dropped.)
     */
    void effects(const Belief &belief, const Observation &o, const std::function<void(int, double)> &change) const
    {
        const auto [known, unknown] = likelihoods(o);
        const int q = o.topic;
        const double pq = belief[q];
        const double evidence = pq * known + (1 - pq) * unknown;
        const double after = clamp((pq * known) / evidence);
        change(q, after);

        if (known > unknown) {
            for (const Link &link : below[q]) {
                const double pa = belief[link.topic];
                const double exact = (pq * known + jsMax(pa - pq, 0) * unknown) / evidence;
                // Beliefs that contradict the graph can arise from conflicting answers;
                // even then, evidence for a topic never lowers belief in a prerequisite.
                change(link.topic, towards(pa, jsMax(exact, pa), link.weight));
            }
        } else {
            for (const Link &link : above[q]) {
                const double pd = belief[link.topic];
                const double exact = (jsMin(pd, pq) * known + jsMax(pd - pq, 0) * unknown) / evidence;
                change(link.topic, towards(pd, jsMin(exact, pd), link.weight));
            }
        }
    }

    Graph graph;
    Course course;
    BeliefParams params;
    int n;
    std::vector<bool> inScope;
    std::vector<std::vector<Link>> below;
    std::vector<std::vector<Link>> above;
};

} // namespace

std::shared_ptr<const BeliefModel> createBelief(const Graph &graph, const Course &course, const BeliefParams &params)
{
    return std::make_shared<GraphBelief>(graph, course, params);
}

} // namespace omalearn
