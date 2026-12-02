#include "omalearn/planner.h"

#include "omalearn/rng.h"
#include "util.h"


#include <cmath>
#include <set>
#include <string>
#include <unordered_map>
#include <limits>
#include <memory>

namespace omalearn {

namespace {

/** A deterministic pseudo-random number in [0, 1) from three numbers, each cut to 32 bits. */
double unit(double a, double b, double c)
{
    std::uint32_t h = 0x9e3779b9u;
    for (const double x : {a, b, c}) {
        h = (h ^ toUint32(x)) * 0x85ebca6bu;
        h ^= h >> 13;
        h *= 0xc2b2ae35u;
        h ^= h >> 16;
    }
    return h / 4294967296.0;
}

/** For each topic, every topic it depends on, directly or indirectly. */
std::vector<std::set<int>> ancestorSets(const std::vector<std::vector<Link>> &prerequisites)
{
    std::vector<std::set<int>> sets;
    for (const std::vector<Link> &row : prerequisites) {
        std::set<int> mine;
        for (const Link &link : row) {
            mine.insert(link.topic);
            mine.insert(sets[std::size_t(link.topic)].begin(), sets[std::size_t(link.topic)].end());
        }
        sets.push_back(mine);
    }
    return sets;
}

/** Everything about a course that does not change from one call of the planner to the next. */
struct Fixed
{
    Graph graph;
    Ladder memory;
    CreditParams credit;
    Course course;
    PlannerParams params;
    int n = 0;
    /** What each topic's lesson is worth before the evenness and interference adjustments. */
    std::vector<double> baseValue;
    /** How easily each topic is confused with each other one; only ever looked up. */
    std::vector<std::unordered_map<int, double>> similar;
    /** Authored confusable pairs, both ways, in the order they were authored. */
    std::vector<std::vector<int>> partners;
};

double similarityOf(const Fixed &f, int a, int b)
{
    const auto &row = f.similar[std::size_t(a)];
    const auto it = row.find(b);
    return it == row.end() ? 0.0 : it->second;
}

struct Candidate
{
    Task task;
    double minutes = 0;
    double progress = 0;
    double remedial = 0;
    std::vector<Link> covered;
};

bool quizDue(const Fixed &f, const LearnerState &state)
{
    if (state.workSinceQuiz < f.params.quizEvery)
        return false;
    int learned = 0;
    for (int i = 0; i < f.n; i++)
        if (f.course.taught[i] && state.memory[i])
            learned++;
    return learned >= f.params.quizMinTopics;
}

/**
 * Draws the quiz's topics evenly from the course topics learned so far. An even draw
 * did as well in simulation as aiming at the topics checked least recently, and it
 * gives unbiased data for fitting. The draw depends only on the learner's state (its seed
 * included), so the same state always gives the same quiz.
 */
RankedTask composeQuiz(const Fixed &f, const LearnerState &state)
{
    std::vector<int> pool;
    for (int i = 0; i < f.n; i++)
        if (f.course.taught[i] && state.memory[i])
            pool.push_back(i);
    const int size = std::min<int>(f.params.quizQuestions, int(pool.size()));
    // Seeded by the learner too, so two learners at the same point do not get the same quiz.
    Rng rng = createRng(static_cast<std::uint32_t>(unit(state.seed.value_or(0), state.tasks, 0) * 4294967296.0));
    std::vector<int> topics;
    // Contrast: with a learned confusable pair available, one slot in `contrastShare` of
    // quizzes goes to a pair, drawn next to each other so the choice of method is the test.
    std::vector<std::pair<int, int>> pairs;
    for (const int i : pool)
        for (const int j : f.partners[i])
            if (i < j && detail::contains(pool, j))
                pairs.push_back({i, j});
    if (size >= 2 && !pairs.empty() && rng.next() < f.params.contrastShare) {
        const std::pair<int, int> pair = pairs[std::size_t(rng.intBelow(std::ssize(pairs)))];
        topics.push_back(pair.first);
        topics.push_back(pair.second);
        detail::removeOne(pool, pair.first);
        detail::removeOne(pool, pair.second);
    }
    while (std::ssize(topics) < size) {
        const auto at = pool.begin() + rng.intBelow(std::ssize(pool));
        topics.push_back(*at);
        pool.erase(at);
    }

    RankedTask quiz;
    quiz.kind = PlanTaskKind::Quiz;
    quiz.topics = topics;
    quiz.score = std::numeric_limits<double>::infinity();
    quiz.minutes = size * QUIZ_QUESTION_MINUTES;
    return quiz;
}

/**
 * Folds the plain reviews on the menu (up to `mixedReviewMax`) into one mixed review, in
 * the place of the first. Contrast reviews already mix and stay as they are.
 */
std::vector<RankedTask> mixReviews(const Fixed &f, const std::vector<RankedTask> &menu)
{
    std::vector<bool> fold(menu.size(), false);
    int count = 0;
    for (std::size_t i = 0; i < menu.size(); i++)
        if (menu[i].kind == PlanTaskKind::Review && !menu[i].mixWith && count < f.params.mixedReviewMax) {
            fold[i] = true;
            count++;
        }
    if (count < 2)
        return menu;
    std::vector<RankedTask> out;
    std::optional<std::size_t> mixed;
    for (std::size_t i = 0; i < menu.size(); i++) {
        const RankedTask &t = menu[i];
        if (!fold[i]) {
            out.push_back(t);
            continue;
        }
        if (!mixed) {
            mixed = out.size();
            out.push_back(t);
            out.back().minutes = out.back().cleared = out.back().remedial = 0;
        }
        RankedTask &m = out[*mixed];
        m.topics.push_back(t.topic);
        m.score = std::max(m.score, t.score);
        m.minutes += t.minutes;
        m.cleared += t.cleared;
        m.remedial += t.remedial;
    }
    return out;
}

std::vector<RankedTask> plan(const Fixed &f, const LearnerState &state, Day now, bool retestNow = false)
{
    const PlannerParams &params = f.params;
    const Graph &graph = f.graph;
    const int n = f.n;
    const double seed = state.seed.value_or(0);

    // Review debt per learned topic, and how much of an implicit review each absorbs.
    std::vector<double> debt(n, 0.0);
    // Retrievability per topic, updated as tasks are picked; debt is always recomputed from it.
    std::vector<double> retr(n, 1.0);
    // Each topic's own target: jitter stretches or shrinks the interval it is reviewed at.
    std::vector<double> targets(n, params.target);
    std::vector<double> share(n, 0.0);
    for (int i = 0; i < n; i++) {
        const std::optional<MemoryState> &m = state.memory[i];
        if (!m)
            continue;
        retr[i] = f.memory.retrievability(*m, now);
        targets[i] = reviewTarget(params, f.memory, *m, seed, i);
        debt[i] = reviewDebt(retr[i], targets[i]);
        share[i] = f.memory.implicitShare(*m);
    }

    // Reviews something else is waiting for: a stuck lesson, or a missed quiz question.
    std::set<int> awaited;
    bool waiting = false;
    for (const FollowUp &owed : state.followUps) {
        const bool ready = retestNow || followUpReady(params, owed, state, now);
        if (ready)
            awaited.insert(owed.topic);
        waiting = waiting || (!ready && state.memory[owed.topic]);
    }
    for (const std::optional<LessonTrouble> &trouble : state.trouble)
        if (trouble)
            for (const int key : trouble->remediation)
                awaited.insert(key);

    const bool hasQuiz = quizDue(f, state);
    RankedTask quiz;
    if (hasQuiz) {
        quiz = composeQuiz(f, state);
        if (state.workSinceQuiz >= params.quizEvery * params.quizOverdue)
            return {quiz};
    }

    std::vector<int> lessons;
    for (const int topic : frontier(graph, f.course, f.memory, state, now, params.retained)) {
        const std::optional<LessonTrouble> &trouble = state.trouble[topic];
        if (!trouble
            || (trouble->remediation.empty() && state.tasks - trouble->failedAtTask >= params.retryAfterTasks
                && now - trouble->failedAt >= params.retryAfterDays))
            lessons.push_back(topic);
    }
    double lowestLevel = std::numeric_limits<double>::infinity();
    for (const int topic : lessons)
        lowestLevel = std::min(lowestLevel, graph.topics[topic].level);

    const auto progressOf = [&](int topic) {
        const double value = f.baseValue[topic] * std::exp(-params.evenness * (graph.topics[topic].level - lowestLevel));
        double penalty = 0;
        for (const RecentlyLearned &recent : state.recentlyLearned) {
            const double similarity = similarityOf(f, topic, recent.topic);
            // A similarity of zero or not-a-number adds nothing.
            if (similarity != 0 && !std::isnan(similarity))
                penalty += similarity * std::exp(-(now - recent.at) / params.interferenceDays);
        }
        // A penalised lesson is postponed, never dropped.
        return std::max(value - params.interference * penalty, 0.05 * value);
    };

    /** The share of each topic's debt that passing the task would clear. */
    const auto coverage = [&](const Task &task) {
        std::vector<Link> covered;
        if (task.kind == PlanTaskKind::Review)
            covered.push_back({task.topic, 1.0});
        for (const Link &link : graph.encompassed[task.topic]) {
            const double weight = std::min(1.0, f.credit.downGain * link.weight) * share[link.topic];
            if (weight > 0)
                covered.push_back({link.topic, weight});
        }
        return covered;
    };

    std::vector<Candidate> candidates;
    for (const int topic : lessons) {
        Candidate c;
        c.task.kind = PlanTaskKind::Lesson;
        c.task.topic = topic;
        c.minutes = graph.topics[topic].lessonMinutes;
        c.progress = progressOf(topic);
        c.covered = coverage(c.task);
        candidates.push_back(c);
    }
    for (int topic = 0; topic < n; topic++) {
        if (!state.memory[topic])
            continue;
        std::vector<int> mate;
        for (const int other : f.partners[topic])
            if (state.memory[other])
                mate.push_back(other);
        Candidate c;
        c.task.kind = PlanTaskKind::Review;
        c.task.topic = topic;
        if (!mate.empty() && unit(seed, topic, state.tasks) < params.contrastShare)
            c.task.mixWith = mate[static_cast<int>(std::floor(unit(seed, topic + 7919, state.tasks) * double(mate.size())))];
        c.minutes = REVIEW_MINUTES;
        c.remedial = awaited.count(topic) ? params.remedialValue : 0;
        c.covered = coverage(c.task);
        if (c.task.mixWith) {
            bool has = false;
            for (const Link &link : c.covered)
                has = has || link.topic == *c.task.mixWith;
            if (!has)
                c.covered.push_back({*c.task.mixWith, f.credit.contrastWeight});
        }
        candidates.push_back(c);
    }

    // Greedy cover: take the best task, write off the debt it clears, repeat.
    // Clearing a share c of a topic refreshes that share of what has been forgotten:
    // R becomes 1 - (1 - c)(1 - R). The debt is capped, so it is recomputed from R
    // before and after rather than scaled (a capped topic stays capped after a partial review).
    const auto clearedDebt = [&](int topic, double c) {
        return debt[topic] - reviewDebt(1 - (1 - c) * (1 - retr[topic]), targets[topic]);
    };
    std::vector<RankedTask> menu;
    std::vector<Task> picked;
    std::vector<bool> taken(candidates.size(), false);
    const bool lessonFirst = state.reviewsSinceLesson >= params.reviewsPerLesson && !lessons.empty();
    while (std::ssize(picked) < params.menuSize - (hasQuiz ? 1 : 0)) {
        std::ptrdiff_t best = -1;
        double bestScore = 0;
        double bestCleared = 0;
        for (std::size_t k = 0; k < candidates.size(); k++) {
            const Candidate &candidate = candidates[k];
            if (taken[k])
                continue;
            if (picked.empty() && lessonFirst && candidate.task.kind != PlanTaskKind::Lesson)
                continue;
            double cleared = 0;
            for (const Link &link : candidate.covered)
                cleared += clearedDebt(link.topic, link.weight);
            // A review must be worth doing in itself, not merely the best of nothing.
            if (candidate.task.kind == PlanTaskKind::Review && cleared + candidate.remedial < params.minReviewValue)
                continue;
            // Value per minute. A lesson has to be done sooner or later anyway, so the
            // reviews it clears on the way cost no extra time: they are valued at the rate
            // of an explicit review and added to the lesson's own rate of progress. A
            // lesson that clears a due review therefore always outranks that review.
            const double rate =
                candidate.progress / candidate.minutes + (cleared + candidate.remedial) / REVIEW_MINUTES;
            const std::string &module = graph.topics[candidate.task.topic].module;
            int repeats = 0;
            for (const Task &earlier : picked)
                if (graph.topics[earlier.topic].module == module)
                    repeats++;
            const double score = rate * std::pow(1 - params.diversity, repeats);
            if (score > bestScore) {
                best = std::ptrdiff_t(k);
                bestScore = score;
                bestCleared = cleared;
            }
        }
        if (best < 0)
            break;
        const Candidate &chosen = candidates[std::size_t(best)];
        taken[std::size_t(best)] = true;
        picked.push_back(chosen.task);
        for (const Link &link : chosen.covered) {
            retr[link.topic] = 1 - (1 - link.weight) * (1 - retr[link.topic]);
            debt[link.topic] = reviewDebt(retr[link.topic], targets[link.topic]);
        }
        RankedTask ranked;
        static_cast<Task &>(ranked) = chosen.task;
        ranked.score = bestScore;
        ranked.minutes = chosen.minutes;
        ranked.cleared = bestCleared;
        ranked.progress = chosen.progress;
        ranked.remedial = chosen.remedial;
        menu.push_back(ranked);
    }
    // A learner always has something to do: with nothing else, a waiting re-test is offered.
    if (menu.empty() && waiting)
        return plan(f, state, now, true);
    menu = mixReviews(f, menu);
    if (hasQuiz)
        menu.insert(menu.begin(), quiz);
    return menu;
}

} // namespace

double reviewTarget(const PlannerParams &params, const Ladder &memory, const MemoryState &state, double seed, int topic)
{
    if (!(params.jitter > 0))
        return params.target;
    const double u = unit(seed, topic, std::round(memory.dueAt(state, params.target) * 1e4));
    return 1 - (1 - params.target) * (1 + params.jitter * (2 * u - 1));
}

bool followUpReady(const PlannerParams &params, const FollowUp &followUp, const LearnerState &state, Day now)
{
    return state.tasks - followUp.atTask >= params.retestAfterTasks || now - followUp.at >= params.retestAfterDays;
}

double reviewDebt(double retrievability, double target)
{
    const double ratio = std::min((1 - retrievability) / (1 - target), 2.0);
    return ratio * ratio;
}

RankingPlanner createPlanner(const CreditContext &ctx, const Course &course, const PlannerParams &params)
{
    auto fixed = std::make_shared<Fixed>();
    Fixed &f = *fixed;
    f.graph = ctx.graph;
    f.memory = ctx.memory;
    f.credit = ctx.credit;
    f.course = course;
    f.params = params;
    f.n = f.graph.size();
    const Graph &graph = f.graph;
    const int n = f.n;

    // Fixed for the course: what each topic's lesson is worth before the evenness and
    // interference adjustments, and which topics are easily confused with which.
    const std::vector<std::set<int>> ancestors = ancestorSets(graph.prerequisites);
    std::vector<int> unlocks(n, 0);
    for (int i = 0; i < n; i++)
        if (course.teachable[i])
            for (const int a : ancestors[i])
                unlocks[a]++;
    for (int i = 0; i < n; i++) {
        const TopicDef &topic = graph.topics[i];
        f.baseValue.push_back(params.lessonValue * (topic.core ? 1 : params.supplementalFactor)
                           * (1 + std::log(1 + unlocks[i])));
    }

    // Unrelated topics of one module count as somewhat similar; authored pairs as fully so.
    f.similar = std::vector<std::unordered_map<int, double>>(n);
    std::unordered_map<std::string, std::vector<int>> byModule;
    for (int i = 0; i < n; i++)
        byModule[graph.topics[i].module].push_back(i);
    for (const auto &[module, members] : byModule)
        for (const int a : members)
            for (const int b : members)
                if (a != b && !ancestors[a].count(b) && !ancestors[b].count(a))
                    f.similar[a].insert_or_assign(b, params.siblingSimilarity);
    // Authored confusable pairs, both ways.
    f.partners = std::vector<std::vector<int>>(n);
    for (int i = 0; i < n; i++) {
        for (const TopicId &id : graph.topics[i].interferesWith) {
            const int other = graph.indexOf.at(id);
            f.similar[i].insert_or_assign(other, 1.0);
            f.similar[other].insert_or_assign(i, 1.0);
            if (!detail::contains(f.partners[i], other))
                f.partners[i].push_back(other);
            if (!detail::contains(f.partners[other], i))
                f.partners[other].push_back(i);
        }
    }

    return [fixed](const LearnerState &state, Day now) { return plan(*fixed, state, now); };
}

} // namespace omalearn
