#include "omalearn/multistep.h"

#include "omalearn/placement.h"

#include <stdexcept>

namespace omalearn {

using Index = std::size_t;

MultistepState newMultistepState(int count)
{
    MultistepState s;
    s.done.assign(Index(count), false);
    s.runs.assign(Index(count), 0);
    return s;
}

void countMultistepXp(MultistepState &state, int award)
{
    if (award > 0)
        state.clockXp += award; // XP.23: positive awards only; CONT.47: a multistep's own too
}

bool canTakeMultistep(const std::vector<MultistepDef> &defs, const MultistepState &state, int m,
                      const std::vector<bool> &learned)
{
    if (m < 0 || Index(m) >= defs.size())
        return false;
    // CONT.35, CONT.51: not finished (optional) or not passed (required).
    if (Index(m) < state.done.size() && state.done[Index(m)])
        return false;
    // CONT.35, CONT.50: its linked topics, its prerequisites, are all learned (GRAPH.12).
    for (int t : defs[Index(m)].topics)
        if (t < 0 || Index(t) >= learned.size() || !learned[Index(t)])
            return false;
    return true;
}

std::optional<int> firstTakableMultistep(const std::vector<MultistepDef> &defs, const MultistepState &state,
                                         const std::vector<bool> &learned)
{
    for (int m = 0; m < int(defs.size()); m++) // CONT.35: the course's order
        if (canTakeMultistep(defs, state, m, learned))
            return m;
    return std::nullopt;
}

namespace {

void add(MultistepState &state, int m)
{
    state.current = MultistepRun{m, false, {}};
    state.clockXp = 0; // CONT.35: counted again from the moment one is added
}

} // namespace

bool addDueMultistep(const std::vector<MultistepDef> &defs, MultistepState &state, const std::vector<bool> &learned)
{
    // CONT.43: none becomes due while one waits or is under way.
    if (state.current || state.clockXp < MULTISTEP_DUE_XP)
        return false;
    const std::optional<int> m = firstTakableMultistep(defs, state, learned);
    if (!m)
        return false; // CONT.35: nothing the learner can take serves none
    add(state, *m);
    return true;
}

bool addRequiredWhenIdle(const std::vector<MultistepDef> &defs, MultistepState &state, const std::vector<bool> &learned)
{
    if (state.current)
        return false;
    for (int m = 0; m < int(defs.size()); m++)
        if (defs[Index(m)].required && canTakeMultistep(defs, state, m, learned)) {
            add(state, m); // CONT.51: at once, without waiting for the clock
            return true;
        }
    return false;
}

void startMultistep(MultistepState &state)
{
    if (state.current)
        state.current->started = true;
}

bool answerMultistep(const std::vector<MultistepDef> &defs, MultistepState &state, const MultistepAnswer &answer)
{
    if (!state.current || !state.current->started)
        return false;
    const MultistepDef &def = defs.at(Index(state.current->multistep));
    if (state.current->answers.size() >= def.topics.size())
        return false;
    state.current->answers.push_back(answer); // CONT.44: every question in order
    return true;
}

bool multistepComplete(const std::vector<MultistepDef> &defs, const MultistepState &state)
{
    return state.current && state.current->started &&
           state.current->answers.size() >= defs.at(Index(state.current->multistep)).topics.size();
}

bool multistepPassed(int right, int questions)
{
    return 5 * right >= 4 * questions; // CONT.46: the quiz bar of QUIZ.24, 80 percent
}

MultistepResult applyMultistepEvents(const Graph &graph, const LinkRows &weights, Schedules &schedules,
                                     std::vector<bool> &conditional, const MultistepDef &def,
                                     const std::vector<MultistepAnswer> &answers, const SpeedOf &speedOf)
{
    MultistepResult out;
    out.questions = int(def.topics.size());
    out.required = def.required;
    for (Index i = 0; i < answers.size() && i < def.topics.size(); i++) {
        const MultistepAnswer &a = answers[i];
        out.right += a.correct ? 1 : 0;
        const int t = def.topics[i];
        // CONT.45, QUIZ.33: a topic that has no schedule by its turn gives no event.
        if (!schedules[Index(t)])
            continue;
        // CONT.45, QUIZ.31, QUIZ.32: one event of quality 1 or 0 at its own time, with its flow;
        // then PLACE.28-30: a wrong answer takes conditional credit, a right one makes it firm.
        const std::vector<ImplicitEvent> implicit =
            applySourceEvent(weights, schedules, {t, TaskKind::Multistep, {a.at, a.correct, a.correct ? 1.0 : 0.0}}, speedOf);
        out.applied.push_back(t);
        if (a.correct) {
            out.passedEvents.push_back(t); // REP.13: and its pass flows down (FIRE.14)
            for (const ImplicitEvent &e : implicit)
                out.passedEvents.push_back(e.topic);
        }
        const std::vector<int> lost = conditionalOutcome(graph, schedules, conditional, t, a.correct);
        out.lostCredit.insert(out.lostCredit.end(), lost.begin(), lost.end());
    }
    out.passed = multistepPassed(out.right, out.questions);
    return out;
}

void countMultistepAnswers(const Graph &graph, const LinkRows &weights, SpeedState &speed, const MultistepDef &def,
                           const std::vector<MultistepAnswer> &answers)
{
    // SPEED.7, CONT.45: practice answers on the question's linked topic.
    for (Index i = 0; i < answers.size() && i < def.topics.size(); i++)
        countAnswer(graph, weights, speed, def.topics[i], TaskKind::Multistep, answers[i].correct);
}

void finishMultistep(const std::vector<MultistepDef> &defs, MultistepState &state, bool passed)
{
    if (!multistepComplete(defs, state))
        throw std::logic_error("finishMultistep: no multistep has every question answered");
    const Index m = Index(state.current->multistep);
    if (state.done.size() < defs.size())
        state.done.resize(defs.size(), false);
    if (state.runs.size() < defs.size())
        state.runs.resize(defs.size(), 0);
    ++state.runs[m];
    // CONT.46: an optional one is done either way. CONT.52: a required one only when passed; a
    // pass is never undone (CONT.49), and a failure leaves it to come back as a fresh run.
    if (!defs[m].required || passed)
        state.done[m] = true;
    state.current.reset();
}

int requiredMultisteps(const std::vector<MultistepDef> &defs)
{
    int n = 0;
    for (const MultistepDef &d : defs)
        n += d.required ? 1 : 0;
    return n;
}

int passedRequiredMultisteps(const std::vector<MultistepDef> &defs, const MultistepState &state)
{
    int n = 0;
    for (Index m = 0; m < defs.size(); m++)
        n += defs[m].required && m < state.done.size() && state.done[m] ? 1 : 0;
    return n;
}

std::vector<int> unpassedRequiredQuestions(const std::vector<MultistepDef> &defs, const MultistepState &state)
{
    std::vector<int> out;
    for (Index m = 0; m < defs.size(); m++)
        if (defs[m].required && !(m < state.done.size() && state.done[m]))
            out.push_back(int(defs[m].topics.size()));
    return out;
}

bool courseComplete(int courseLearned, int courseTopics, const std::vector<MultistepDef> &defs,
                    const MultistepState &state)
{
    // GRAPH.37, CONT.49: every course topic learned and every required multistep passed.
    return courseLearned >= courseTopics && passedRequiredMultisteps(defs, state) == requiredMultisteps(defs);
}

} // namespace omalearn
