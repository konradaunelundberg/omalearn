#include "omalearn/learner.h"

#include "omalearn/jsnumber.h"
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

const json &array(const json &object, const char *key)
{
    static const json empty = json::array();
    const json &v = field(object, key);
    return v.is_array() ? v : empty;
}

} // namespace

// --- JSON -------------------------------------------------------------------------------

std::string taskKindName(TaskKind kind)
{
    switch (kind) {
    case TaskKind::Lesson: return "lesson";
    case TaskKind::Review: return "review";
    case TaskKind::Quiz: return "quiz";
    }
    return std::string();
}

TaskKind taskKindFromName(const std::string &name)
{
    for (const TaskKind k : {TaskKind::Lesson, TaskKind::Review, TaskKind::Quiz})
        if (taskKindName(k) == name)
            return k;
    throw std::range_error("unknown task kind \"" + name + "\"");
}

json LessonTrouble::toJson() const
{
    return {{"failures", failures},         {"stuckAt", stuckAt},
            {"stuckRepeats", stuckRepeats}, {"failedAt", failedAt},
            {"failedAtTask", failedAtTask}, {"remediation", detail::intsToJson(remediation)}};
}

LessonTrouble LessonTrouble::fromJson(const json &in)
{
    LessonTrouble t;
    t.failures = detail::toInt(field(in, "failures"));
    t.stuckAt = detail::toInt(field(in, "stuckAt"));
    t.stuckRepeats = detail::toInt(field(in, "stuckRepeats"));
    t.failedAt = detail::toDouble(field(in, "failedAt"));
    t.failedAtTask = detail::toInt(field(in, "failedAtTask"));
    t.remediation = detail::intsFromJson(field(in, "remediation"));
    return t;
}

json LearnerState::toJson() const
{
    json memoryJson = json::array();
    for (const std::optional<MemoryState> &m : memory)
        memoryJson.push_back(m ? memoryStateToJson(*m) : json(nullptr));
    json beliefJson = json::array();
    for (const double p : belief)
        beliefJson.push_back(p);
    json troubleJson = json::array();
    for (const std::optional<LessonTrouble> &t : trouble)
        troubleJson.push_back(t ? t->toJson() : json(nullptr));
    json recentJson = json::array();
    for (const RecentlyLearned &r : recentlyLearned)
        recentJson.push_back(json{{"topic", r.topic}, {"at", r.at}});

    json out{{"memory", memoryJson},
             {"belief", beliefJson},
             {"trouble", troubleJson},
             {"tasks", tasks},
             {"reviewsSinceLesson", reviewsSinceLesson},
             {"recentlyLearned", recentJson},
             {"workSinceQuiz", workSinceQuiz},
             {"followUps", detail::intsToJson(followUps)}};
    if (seed)
        out["seed"] = *seed;
    return out;
}

LearnerState LearnerState::fromJson(const json &in)
{
    LearnerState state;
    for (const json &v : array(in, "memory")) {
        if (v.is_object())
            state.memory.push_back(memoryStateFromJson(v));
        else
            state.memory.push_back(std::nullopt);
    }
    for (const json &v : array(in, "belief"))
        state.belief.push_back(detail::toDouble(v));
    for (const json &v : array(in, "trouble")) {
        if (v.is_object())
            state.trouble.push_back(LessonTrouble::fromJson(v));
        else
            state.trouble.push_back(std::nullopt);
    }
    state.tasks = detail::toInt(field(in, "tasks"));
    state.reviewsSinceLesson = detail::toInt(field(in, "reviewsSinceLesson"));
    for (const json &o : array(in, "recentlyLearned"))
        state.recentlyLearned.push_back({detail::toInt(field(o, "topic")), detail::toDouble(field(o, "at"))});
    state.workSinceQuiz = detail::toDouble(field(in, "workSinceQuiz"));
    state.followUps = detail::intsFromJson(field(in, "followUps"));
    if (field(in, "seed").is_number())
        state.seed = detail::toDouble(field(in, "seed"));
    return state;
}

Outcome Outcome::lessonPassed(int topic, Day at, PassGrade grade)
{
    Outcome o;
    o.kind = TaskKind::Lesson;
    o.topic = topic;
    o.at = at;
    o.passed = true;
    o.grade = grade;
    return o;
}

Outcome Outcome::lessonFailed(int topic, Day at, int stuckAt)
{
    Outcome o;
    o.kind = TaskKind::Lesson;
    o.topic = topic;
    o.at = at;
    o.passed = false;
    o.stuckAt = stuckAt;
    return o;
}

Outcome Outcome::reviewPassed(int topic, Day at, PassGrade grade, std::optional<int> mixedWith)
{
    Outcome o;
    o.kind = TaskKind::Review;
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
    o.kind = TaskKind::Review;
    o.topic = topic;
    o.at = at;
    o.passed = false;
    o.mixedWith = mixedWith;
    return o;
}

Outcome Outcome::quiz(Day at, const std::vector<QuizAnswer> &answers)
{
    Outcome o;
    o.kind = TaskKind::Quiz;
    o.at = at;
    o.answers = answers;
    return o;
}

json Outcome::toJson() const
{
    json out{{"kind", taskKindName(kind)}, {"at", at}};
    if (kind == TaskKind::Quiz) {
        json list = json::array();
        for (const QuizAnswer &a : answers)
            list.push_back(json{{"topic", a.topic}, {"correct", a.correct}});
        out["answers"] = list;
        return out;
    }
    out["topic"] = topic;
    out["passed"] = passed;
    if (passed)
        out["grade"] = grade;
    else if (kind == TaskKind::Lesson)
        out["stuckAt"] = stuckAt;
    if (kind == TaskKind::Review && mixedWith)
        out["mixedWith"] = *mixedWith;
    return out;
}

Outcome Outcome::fromJson(const json &in)
{
    Outcome o;
    o.kind = taskKindFromName(detail::toString(field(in, "kind")));
    o.at = detail::toDouble(field(in, "at"));
    o.topic = detail::toInt(field(in, "topic"));
    o.passed = detail::toBool(field(in, "passed"));
    o.grade = detail::toInt(field(in, "grade"), GRADE::good);
    o.stuckAt = detail::toInt(field(in, "stuckAt"));
    if (field(in, "mixedWith").is_number())
        o.mixedWith = detail::toInt(field(in, "mixedWith"));
    for (const json &a : array(in, "answers"))
        o.answers.push_back({detail::toInt(field(a, "topic")), detail::toBool(field(a, "correct"))});
    return o;
}

json Task::toJson() const
{
    json out{{"kind", taskKindName(kind)}};
    if (kind == TaskKind::Quiz) {
        out["topics"] = detail::intsToJson(topics);
        return out;
    }
    out["topic"] = topic;
    if (kind == TaskKind::Review && mixWith)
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
    const auto below = [&](const std::vector<int> &start) {
        std::vector<bool> seen(n, false);
        std::vector<int> stack = start;
        while (!stack.empty()) {
            const int i = stack.back();
            stack.pop_back();
            if (seen[i])
                continue;
            seen[i] = true;
            for (const Link &link : graph.prerequisites[i])
                stack.push_back(link.topic);
        }
        return seen;
    };

    std::vector<int> floorList;
    for (const TopicId &id : def.masteryFloor)
        floorList.push_back(index(id));
    Course course;
    course.id = def.id;
    course.assumed = below(floorList);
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
    course.teachable = below(taughtList);
    for (int i = 0; i < n; i++)
        course.teachable[i] = course.teachable[i] && !course.assumed[i];
    return course;
}

// --- Learner state ----------------------------------------------------------------------

LearnerState startLearner(const LearnerContext &ctx, Day now, const std::optional<Belief> &belief, double seed)
{
    const Belief start = belief ? *belief : ctx.belief->prior(-std::numeric_limits<double>::infinity());
    const int n = ctx.graph.size();
    LearnerState state;
    for (int i = 0; i < n; i++) {
        if (ctx.course.assumed[i]) {
            state.memory.push_back(ctx.memory->established(now, ctx.learner.assumedStability));
        } else if (ctx.course.teachable[i] && start[i] >= ctx.beliefParams.knownAbove) {
            state.memory.push_back(ctx.memory->established(now, ctx.belief->placedStability(start[i])));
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
    const auto seen = [&](const Belief &belief, int topic, Response response) {
        const std::optional<MemoryState> &memory = state.memory[topic];
        Observation observation;
        observation.topic = topic;
        observation.response = response;
        observation.guess = params.guess;
        observation.mayDecline = false;
        observation.retrievability = memory ? ctx.memory->retrievability(*memory, at) : 1;
        observation.pace = 1;
        return ctx.belief->observe(belief, observation);
    };

    LearnerState next = state;
    next.tasks = tasks;

    if (outcome.kind == TaskKind::Quiz) {
        MemoryStates memory = state.memory;
        Belief belief = state.belief;
        // The reference removes duplicates from the whole list, old entries included.
        std::vector<int> unique;
        for (const int owed : state.followUps)
            if (!detail::contains(unique, owed))
                unique.push_back(owed);
        for (const QuizAnswer &answer : outcome.answers) {
            belief = seen(belief, answer.topic, answer.correct ? Response::Correct : Response::Incorrect);
            if (answer.correct) {
                memory = creditPass(ctx, memory, answer.topic, GRADE::good, at, params.quizWeight);
            } else {
                memory = creditFail(ctx, memory, answer.topic, at, params.quizWeight);
                if (!detail::contains(unique, answer.topic))
                    unique.push_back(answer.topic);
            }
        }
        next.memory = peeled(ctx, memory, belief);
        next.belief = belief;
        next.workSinceQuiz = 0;
        next.followUps = unique;
        return next;
    }

    const int topic = outcome.topic;
    if (outcome.kind == TaskKind::Review) {
        next.reviewsSinceLesson = state.reviewsSinceLesson + 1;
        next.workSinceQuiz = state.workSinceQuiz + params.reviewMinutes;
        detail::removeAll(next.followUps, topic);
        if (!outcome.passed) {
            next.belief = seen(state.belief, topic, Response::Incorrect);
            next.memory = peeled(ctx, creditFail(ctx, state.memory, topic, at), next.belief);
            return next;
        }
        MemoryStates memory = creditPass(ctx, state.memory, topic, outcome.grade, at);
        Belief belief = seen(state.belief, topic, Response::Correct);
        if (outcome.mixedWith && state.memory[*outcome.mixedWith]) {
            // A contrast review: passing it also shows the partner topic, but only in part.
            const int mate = *outcome.mixedWith;
            memory = creditPass(ctx, memory, mate, GRADE::good, at, ctx.credit.contrastWeight);
            belief = seen(belief, mate, Response::Correct);
        }
        next.memory = memory;
        next.belief = belief;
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
        // Keeping "the last 0" keeps everything in the reference (slice(-0) is the whole
        // list), so a limit of zero is treated as no limit here too.
        if (params.recentlyLearnedKept > 0 && std::ssize(next.recentlyLearned) > params.recentlyLearnedKept)
            next.recentlyLearned.erase(next.recentlyLearned.begin(),
                                       next.recentlyLearned.end() - params.recentlyLearnedKept);
    }
    // Passing a lesson shows the topic is known, and with it what the topic rests on.
    Belief belief = seen(state.belief, topic, Response::Correct);
    belief[topic] = jsMax(belief[topic], ctx.beliefParams.learnedBelief);
    next.memory = creditPass(ctx, state.memory, topic, outcome.grade, at);
    next.belief = belief;
    next.reviewsSinceLesson = 0;
    next.workSinceQuiz = state.workSinceQuiz + lessonMinutes;
    return next;
}

double predictCorrect(const LearnerContext &ctx, const LearnerState &state, int topic, Day now)
{
    const std::optional<MemoryState> &memory = state.memory[topic];
    const double retrievable = memory ? ctx.memory->retrievability(*memory, now) : 0;
    const double guess = ctx.learner.guess;
    return guess + (1 - ctx.beliefParams.slip - guess) * state.belief[topic] * retrievable;
}

std::vector<int> frontier(const Graph &graph, const Course &course, const LearnerState &state)
{
    std::vector<int> ready;
    for (int i = 0; i < graph.size(); i++) {
        if (!course.teachable[i] || state.memory[i])
            continue;
        bool all = true;
        for (const Link &link : graph.prerequisites[i]) {
            if (!state.memory[link.topic]) {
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
