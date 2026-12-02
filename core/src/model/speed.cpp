#include "omalearn/speed.h"

#include <algorithm>

namespace omalearn {
namespace {

/** odds(a) = a / (1 − a) (speed.md terms). Callers keep `a` below 1. */
double odds(double a)
{
    return a / (1 - a);
}

/** The accuracy of `kind` in `accuracy`. */
double &part(Accuracy &accuracy, AnswerKind kind)
{
    return kind == AnswerKind::Assessment ? accuracy.assessment : accuracy.practice;
}

/** The topics one answer lands on besides its own, with their weights (SPEED.9, SPEED.10). */
std::vector<Link> receivers(const LinkRows &weights, int topic, bool correct)
{
    // SPEED.9: right answers go down to every B with W(topic, B) > 0.
    if (correct)
        return weights[std::size_t(topic)];
    // SPEED.10: wrong answers go up to every A with W(A, topic) > 0.
    std::vector<Link> out;
    for (int a = 0; a < int(weights.size()); ++a)
        if (const double v = effectiveWeight(weights, a, topic); v > 0)
            out.push_back({a, v});
    return out;
}

} // namespace

std::optional<AnswerKind> answerKind(AnswerSource source)
{
    // SPEED.7
    switch (source) {
    case AnswerSource::Lesson:
    case AnswerSource::Review:
    case AnswerSource::Multistep:
        return AnswerKind::Practice;
    case AnswerSource::Quiz:
    case AnswerSource::Exam:
    case AnswerSource::PracticeTest:
        return AnswerKind::Assessment;
    case AnswerSource::Diagnostic:
    case AnswerSource::SkipCheck:
    case AnswerSource::FactDrill:
        break;
    }
    return std::nullopt;
}

SpeedState newSpeedState(const Graph &graph)
{
    SpeedState state;
    state.topics.resize(std::size_t(graph.size())); // SPEED.12: no record until needed
    return state;                                   // SPEED.27: overall starts at 0.8
}

double meanAccuracy(const Accuracy &accuracy)
{
    return (accuracy.assessment + accuracy.practice) / 2; // SPEED.6, SPEED.27
}

double moveAccuracy(double a, double x, double v)
{
    return a + ACCURACY_STEP * v * (x - a); // SPEED.8
}

std::vector<int> speedNeighbourhood(const Graph &graph, int topic)
{
    // SPEED.13
    std::vector<int> out;
    const TopicDef &def = graph.topics[std::size_t(topic)];
    for (const WeightedLink &l : def.prerequisites)
        out.push_back(graph.indexOf.at(l.topic));
    for (int k : topicKeyPrerequisites(graph, topic))
        out.push_back(k);
    // Explicit encompassing weights above 0, in either direction (GRAPH.23, GRAPH.26).
    const auto explicitPositive = [](const WeightedLink &l) { return l.explicitWeight && l.weight > 0; };
    for (const WeightedLink &l : def.encompasses)
        if (explicitPositive(l))
            out.push_back(graph.indexOf.at(l.topic));
    for (int other = 0; other < graph.size(); ++other) {
        const TopicDef &o = graph.topics[std::size_t(other)];
        for (const auto *links : {&o.prerequisites, &o.encompasses})
            for (const WeightedLink &l : *links)
                if (l.topic == def.id && explicitPositive(l))
                    out.push_back(other);
    }
    // The other topics of its module; none for a module on its own (GRAPH.32).
    for (int m : moduleOf(graph, topic))
        out.push_back(m);
    std::sort(out.begin(), out.end());
    out.erase(std::unique(out.begin(), out.end()), out.end());
    std::erase(out, topic);
    return out;
}

double startingPrediction(const Graph &graph, const SpeedState &state, int topic)
{
    // SPEED.13: mean over the neighbours with records, else the overall accuracy (SPEED.27).
    double sum = 0;
    int count = 0;
    for (int n : speedNeighbourhood(graph, topic))
        if (const std::optional<Accuracy> &record = state.topics[std::size_t(n)]) {
            sum += meanAccuracy(*record);
            ++count;
        }
    return count > 0 ? sum / count : meanAccuracy(state.overall);
}

Accuracy &accuracyRecord(const Graph &graph, SpeedState &state, int topic)
{
    std::optional<Accuracy> &record = state.topics[std::size_t(topic)];
    if (!record) {
        const double start = startingPrediction(graph, state, topic); // SPEED.12
        record = Accuracy{start, start};
    }
    return *record;
}

void countAnswer(const Graph &graph, const LinkRows &weights, SpeedState &state, int topic, AnswerSource source,
                 bool correct)
{
    const std::optional<AnswerKind> kind = answerKind(source);
    if (!kind)
        return; // SPEED.7
    const double x = correct ? 1 : 0;

    std::vector<Link> lands = receivers(weights, topic, correct);
    lands.insert(lands.begin(), Link{topic, 1}); // v = 1 directly on the topic (SPEED.8)

    // SPEED.12: every record this answer lands on is created before it is applied. Reading:
    // one answer is one event, so each new record starts from the state before the answer
    // (records it creates or moves do not feed each other's predictions).
    std::vector<std::optional<double>> starts;
    for (const Link &l : lands)
        starts.push_back(state.topics[std::size_t(l.topic)]
                             ? std::nullopt
                             : std::optional<double>(startingPrediction(graph, state, l.topic)));
    for (std::size_t i = 0; i < lands.size(); ++i)
        if (starts[i])
            state.topics[std::size_t(lands[i].topic)] = Accuracy{*starts[i], *starts[i]};

    // SPEED.8-11: one step each, the same kind, whatever the receiver's speed or learned state.
    for (const Link &l : lands) {
        double &a = part(*state.topics[std::size_t(l.topic)], *kind);
        a = moveAccuracy(a, x, l.weight);
    }

    // SPEED.27: the overall accuracy moves by direct answers only, weight 1.
    double &overall = part(state.overall, *kind);
    overall = moveAccuracy(overall, x, 1);
}

double speedup(double a)
{
    return odds(a) / odds(BASELINE_ACCURACY); // SPEED.14
}

double slowdown(std::optional<double> difficulty)
{
    // SPEED.15: the figure lies strictly between 0 and 1 (SPEED.16).
    return difficulty ? odds(BASELINE_ACCURACY) / odds(*difficulty) : 1.0;
}

double speedFrom(double a, std::optional<double> difficulty)
{
    // SPEED.16. Accuracies moved by SPEED.8 never reach 0 or 1; a record stated at an end
    // takes the matching bound instead of dividing by zero.
    if (a >= 1)
        return MAX_SPEED;
    if (a <= 0)
        return MIN_SPEED;
    return std::clamp(speedup(a) / slowdown(difficulty), MIN_SPEED, MAX_SPEED);
}

double topicSpeed(const Graph &graph, SpeedState &state, int topic, std::optional<double> difficulty)
{
    // SPEED.17, SPEED.18: not stored; follows from the record (created if needed) right now.
    return speedFrom(meanAccuracy(accuracyRecord(graph, state, topic)), difficulty);
}

} // namespace omalearn
