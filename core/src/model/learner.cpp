#include "omalearn/learner.h"

#include "util.h"


#include <cmath>
#include <limits>
#include <stdexcept>

namespace omalearn {

namespace {

using detail::field;

bool remediationHas(const std::optional<LessonTrouble> &trouble, int topic)
{
    return trouble && detail::contains(trouble->remediation, topic);
}

/** Marks `topic` as successfully reviewed in every lesson's remediation list. */
std::vector<std::optional<LessonTrouble>> remediated(const std::vector<std::optional<LessonTrouble>> &trouble, int topic)
{
    std::vector<std::optional<LessonTrouble>> out = trouble;
    for (std::optional<LessonTrouble> &t : out)
        if (remediationHas(t, topic))
            detail::removeAll(t->remediation, topic);
    return out;
}

/**
 * Peels back the knowledge profile: a topic no longer believed to be known loses its
 * memory, and so returns to the lessons the learner can be given. What the course
 * assumes is never peeled back, since the course cannot teach it.
 */
MemoryStates peeled(const LearnerContext &ctx, const MemoryStates &memory, const Belief &belief)
{
    MemoryStates out = memory;
    for (std::size_t i = 0; i < out.size(); i++) {
        if (out[i] && !detail::valueAt(ctx.course.assumed, std::ptrdiff_t(i)) && belief[i] < ctx.beliefParams.unknownBelow)
            out[i].reset();
    }
    return out;
}

/** Owes `topic` a re-test, unless it is owed one already. */
void owe(std::vector<FollowUp> &followUps, int topic, Day at, int tasks)
{
    for (const FollowUp &f : followUps)
        if (f.topic == topic)
            return;
    followUps.push_back({topic, at, tasks});
}

void forgive(std::vector<FollowUp> &followUps, int topic)
{
    std::erase_if(followUps, [topic](const FollowUp &f) { return f.topic == topic; });
}

} // namespace

// --- JSON -------------------------------------------------------------------------------

std::string taskKindName(PlanTaskKind kind)
{
    switch (kind) {
    case PlanTaskKind::Lesson: return "lesson";
    case PlanTaskKind::Review: return "review";
    case PlanTaskKind::Quiz: return "quiz";
    }
    return std::string();
}

PlanTaskKind taskKindFromName(const std::string &name)
{
    for (const PlanTaskKind k : {PlanTaskKind::Lesson, PlanTaskKind::Review, PlanTaskKind::Quiz})
        if (taskKindName(k) == name)
            return k;
    throw std::range_error("unknown task kind \"" + name + "\"");
}

Outcome Outcome::lessonPassed(int topic, Day at, PassGrade grade)
{
    Outcome o;
    o.kind = PlanTaskKind::Lesson;
    o.topic = topic;
    o.at = at;
    o.passed = true;
    o.grade = grade;
    return o;
}

Outcome Outcome::lessonFailed(int topic, Day at, int stuckAt)
{
    Outcome o;
    o.kind = PlanTaskKind::Lesson;
    o.topic = topic;
    o.at = at;
    o.passed = false;
    o.stuckAt = stuckAt;
    return o;
}

Outcome Outcome::reviewPassed(int topic, Day at, PassGrade grade, std::optional<int> mixedWith)
{
    Outcome o;
    o.kind = PlanTaskKind::Review;
    o.topic = topic;
    o.at = at;
    o.passed = true;
    o.grade = grade;
    o.mixedWith = mixedWith;
    return o;
}

Outcome Outcome::reviewFailed(int topic, Day at, std::optional<int> mixedWith)
{
    Outcome o;
    o.kind = PlanTaskKind::Review;
    o.topic = topic;
    o.at = at;
    o.passed = false;
    o.mixedWith = mixedWith;
    return o;
}

Outcome Outcome::quiz(Day at, const std::vector<QuizAnswer> &answers)
{
    Outcome o;
    o.kind = PlanTaskKind::Quiz;
    o.at = at;
    o.answers = answers;
    return o;
}

json Task::toJson() const
{
    json out{{"kind", taskKindName(kind)}};
    if (kind == PlanTaskKind::Quiz) {
        out["topics"] = detail::intsToJson(topics);
        return out;
    }
    out["topic"] = topic;
    if (mixedReview())
        out["topics"] = detail::intsToJson(topics);
    if (kind == PlanTaskKind::Review && mixWith)
        out["mixWith"] = *mixWith;
    return out;
}

Task Task::fromJson(const json &in)
{
    Task t;
    t.kind = taskKindFromName(detail::toString(field(in, "kind")));
    t.topic = detail::toInt(field(in, "topic"));
    if (field(in, "mixWith").is_number())
        t.mixWith = detail::toInt(field(in, "mixWith"));
    t.topics = detail::intsFromJson(field(in, "topics"));
    return t;
}

// --- Courses ----------------------------------------------------------------------------

Course compileCourse(const Graph &graph, const CourseDef &def)
{
    const int n = graph.size();
    const auto index = [&](const TopicId &id) {
        const std::optional<int> i = graph.find(id);
        if (!i)
            throw std::range_error("course \"" + def.id + "\" refers to unknown topic \"" + id + "\"");
        return *i;
    };
    std::vector<int> floorList;
    for (const TopicId &id : def.masteryFloor)
        floorList.push_back(index(id));
    Course course;
    course.id = def.id;
    course.assumed = withFoundations(graph, floorList);
    std::vector<int> taughtList;
    for (const TopicId &id : def.topics)
        taughtList.push_back(index(id));
    for (const int i : taughtList) {
        if (course.assumed[i]) {
            throw std::range_error("\"" + graph.topics[std::size_t(i)].id
                                   + "\" is both taught and under the mastery floor");
        }
    }
    course.taught = std::vector<bool>(n, false);
    for (const int i : taughtList)
        course.taught[i] = true;
    course.teachable = withFoundations(graph, taughtList);
    for (int i = 0; i < n; i++)
        course.teachable[i] = course.teachable[i] && !course.assumed[i];
    return course;
}

// --- Learner state ----------------------------------------------------------------------

LearnerState startLearner(const LearnerContext &ctx, Day now, const std::optional<Belief> &belief, double seed)
{
    Belief start = belief ? *belief : ctx.belief->prior(-std::numeric_limits<double>::infinity());
    const int n = ctx.graph.size();
    // Placement's inference down to prerequisites is partial, so a topic can end up known
    // while one it rests on is not. Knowing a topic needs its prerequisites: lift them to
    // it, dependents first (the graph is in topological order), so none is taught under it.
    for (int i = n - 1; i >= 0; i--)
        if (start[i] >= ctx.beliefParams.knownAbove)
            for (const Link &link : ctx.graph.prerequisites[i])
                start[link.topic] = std::max(start[link.topic], start[i]);
    LearnerState state;
    for (int i = 0; i < n; i++) {
        if (ctx.course.assumed[i]) {
            state.memory.push_back(ctx.memory.established(now, ctx.learner.assumedStability));
        } else if (ctx.course.teachable[i] && start[i] >= ctx.beliefParams.knownAbove) {
            state.memory.push_back(ctx.memory.established(now, ctx.belief->placedStability(start[i])));
        } else {
            state.memory.push_back(std::nullopt);
        }
    }
    state.belief = start;
    state.trouble = std::vector<std::optional<LessonTrouble>>(n);
    state.seed = seed;
    return state;
}

LearnerState applyOutcome(const LearnerContext &ctx, const LearnerState &state, const Outcome &outcome)
{
    const LearnerParams &params = ctx.learner;
    const Day at = outcome.at;
    const int tasks = state.tasks + 1;

    // What an answer on a topic says about whether it is known, given how fresh its
    // memory was. The freshness is always read from the state before this outcome.
    const auto seen = [&](const Belief &belief, int topic, Response response, double guess) {
        const std::optional<MemoryState> &memory = state.memory[topic];
        Observation observation;
        observation.topic = topic;
        observation.response = response;
        observation.guess = std::max(params.guess, guess);
        observation.mayDecline = false;
        observation.retrievability = memory ? ctx.memory.retrievability(*memory, at) : 1;
        return ctx.belief->observe(belief, observation);
    };

    LearnerState next = state;
    next.tasks = tasks;

    if (outcome.kind == PlanTaskKind::Quiz) {
        MemoryStates memory = state.memory;
        Belief belief = state.belief;
        for (const QuizAnswer &answer : outcome.answers) {
            belief = seen(belief, answer.topic, answer.correct ? Response::Correct : Response::Incorrect, answer.guess);
            if (answer.correct) {
                // A right answer the learner was unsure of is retrieved with effort: hard, not good.
                const PassGrade grade = answer.unsure ? GRADE::hard : GRADE::good;
                memory = creditPass(ctx, memory, answer.topic, grade, at, params.quizWeight);
            } else {
                memory = creditFail(ctx, memory, answer.topic, at, params.quizWeight);
                owe(next.followUps, answer.topic, at, tasks);
            }
        }
        next.memory = peeled(ctx, memory, belief);
        next.belief = belief;
        next.workSinceQuiz = 0;
        return next;
    }

    const int topic = outcome.topic;
    // A confident error is owed a re-test, if there is a memory to test.
    const auto oweSureMisses = [&](LearnerState &out) {
        for (const int missed : outcome.sureMisses)
            if (out.memory[missed])
                owe(out.followUps, missed, at, tasks);
    };
    if (outcome.kind == PlanTaskKind::Review) {
        next.reviewsSinceLesson = state.reviewsSinceLesson + 1;
        next.workSinceQuiz = state.workSinceQuiz + REVIEW_MINUTES;
        forgive(next.followUps, topic);
        MemoryStates memory = outcome.passed ? creditPass(ctx, state.memory, topic, outcome.grade, at)
                                             : creditFail(ctx, state.memory, topic, at);
        Belief belief = seen(state.belief, topic, outcome.passed ? Response::Correct : Response::Incorrect, outcome.guess);
        // A contrast review: the partner's questions show the partner topic, but only in part.
        // Older records did not judge them apart; then a passed review counts for both.
        const std::optional<bool> mateShown = outcome.mixedPassed ? outcome.mixedPassed
                                              : outcome.passed    ? std::optional<bool>(true)
                                                                  : std::nullopt;
        if (outcome.mixedWith && state.memory[*outcome.mixedWith] && mateShown) {
            const int mate = *outcome.mixedWith;
            memory = *mateShown ? creditPass(ctx, memory, mate, GRADE::good, at, ctx.credit.contrastWeight)
                                : creditFail(ctx, memory, mate, at, ctx.credit.contrastWeight);
            belief = seen(belief, mate, *mateShown ? Response::Correct : Response::Incorrect, outcome.mixedGuess);
        }
        next.belief = belief;
        // A wrong verdict lowers belief, which may peel back what was taken as known.
        next.memory = outcome.passed && mateShown != false ? memory : peeled(ctx, memory, belief);
        oweSureMisses(next);
        if (!outcome.passed) {
            // Successive relearning: a lapse is re-tested soon, not left to the ladder alone.
            if (next.memory[topic])
                owe(next.followUps, topic, at, tasks);
            return next;
        }
        next.trouble = remediated(state.trouble, topic);
        return next;
    }

    const double lessonMinutes = ctx.graph.topics[topic].lessonMinutes;
    if (!outcome.passed) {
        const std::optional<LessonTrouble> &before = state.trouble[topic];
        const int stuckRepeats = before && before->stuckAt == outcome.stuckAt ? before->stuckRepeats + 1 : 1;
        const std::vector<KnowledgePointDef> &points = ctx.graph.topics[topic].knowledgePoints;
        // A stuck point outside the lesson has no key prerequisites to fall back on.
        const std::vector<TopicId> keys = outcome.stuckAt >= 0 && outcome.stuckAt < std::ssize(points)
            ? points[outcome.stuckAt].keyPrerequisites
            : std::vector<TopicId>();
        LessonTrouble trouble;
        trouble.failures = (before ? before->failures : 0) + 1;
        trouble.stuckAt = outcome.stuckAt;
        trouble.stuckRepeats = stuckRepeats;
        trouble.failedAt = at;
        trouble.failedAtTask = tasks;
        if (stuckRepeats >= params.remediateAfterRepeats) {
            for (const TopicId &id : keys) {
                const std::optional<int> key = ctx.graph.find(id);
                if (key && state.memory[std::size_t(*key)])
                    trouble.remediation.push_back(*key);
            }
        }
        next.trouble[topic] = trouble;
        // The part of the lesson that was worked through still counts as work done.
        const double done = (outcome.stuckAt + 0.5) / double(points.size());
        next.reviewsSinceLesson = 0;
        next.workSinceQuiz = state.workSinceQuiz + lessonMinutes * done;
        return next;
    }

    next.trouble = remediated(state.trouble, topic);
    next.trouble[topic].reset();
    const bool firstTime = !state.memory[topic];
    if (firstTime) {
        next.recentlyLearned.push_back({topic, at});
        // A limit of zero is no limit.
        if (params.recentlyLearnedKept > 0 && std::ssize(next.recentlyLearned) > params.recentlyLearnedKept)
            next.recentlyLearned.erase(next.recentlyLearned.begin(),
                                       next.recentlyLearned.end() - params.recentlyLearnedKept);
    }
    // Passing a lesson shows the topic is known, and with it what the topic rests on.
    Belief belief = seen(state.belief, topic, Response::Correct, outcome.guess);
    belief[topic] = std::max(belief[topic], ctx.beliefParams.learnedBelief);
    next.memory = creditPass(ctx, state.memory, topic, outcome.grade, at);
    next.belief = belief;
    next.reviewsSinceLesson = 0;
    next.workSinceQuiz = state.workSinceQuiz + lessonMinutes;
    // Relearned after being peeled back: what was owed to the old memory is settled.
    forgive(next.followUps, topic);
    oweSureMisses(next);
    return next;
}

double predictCorrect(const LearnerContext &ctx, const LearnerState &state, int topic, Day now, double guess)
{
    const std::optional<MemoryState> &memory = state.memory[topic];
    const double retrievable = memory ? ctx.memory.retrievability(*memory, now) : 0;
    const double floor = std::max(ctx.learner.guess, guess);
    return floor + (1 - ctx.beliefParams.slip - floor) * state.belief[topic] * retrievable;
}

std::vector<int> frontier(const Graph &graph, const Course &course, const Ladder &memory, const LearnerState &state,
                          Day now, double retained)
{
    std::vector<int> ready;
    for (int i = 0; i < graph.size(); i++) {
        if (!course.teachable[i] || state.memory[i])
            continue;
        bool all = true;
        for (const Link &link : graph.prerequisites[i]) {
            const std::optional<MemoryState> &m = state.memory[link.topic];
            if (!m || memory.retrievability(*m, now) < retained) {
                all = false;
                break;
            }
        }
        if (all)
            ready.push_back(i);
    }
    return ready;
}

} // namespace omalearn
