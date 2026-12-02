#include "omalearn/menu.h"

#include <algorithm>
#include <map>
#include <tuple>

namespace omalearn {
namespace {

template <typename T> T valueAt(const std::vector<T> &v, int i, T fallback = T{})
{
    return i >= 0 && std::size_t(i) < v.size() ? v[std::size_t(i)] : fallback;
}

/** Flags, by topic of `graphs[0]`, for the mastery floor: each floor topic and its ancestors (GRAPH.33). */
std::vector<bool> floorFlags(const MenuState &state)
{
    return withFoundations(*state.graphs[0].graph, state.masteryFloor);
}

std::vector<bool> learnedFlags(const MenuState &state)
{
    std::vector<bool> credited = state.credited;
    credited.resize(std::size_t(state.graphs[0].graph->size()), false);
    return learnedTopics(*state.graphs[0].graph, credited, state.masteryFloor);
}

bool isLessonOffer(Offer offer)
{
    return offer == Offer::Lesson || offer == Offer::ReturnedLesson || offer == Offer::RemedialLesson;
}

bool isReviewOffer(Offer offer) { return offer == Offer::Review || offer == Offer::RemedialReview; }

bool contains(const std::vector<MenuTask> &tasks, const MenuTask &task)
{
    return std::find(tasks.begin(), tasks.end(), task) != tasks.end();
}

/** Topic flags per graph. */
using Flags = std::vector<std::vector<bool>>;

/** The work of one `buildMenu`: the state, the due set and predictions worked out once each. */
struct Builder
{
    const MenuState &state;
    Day now;
    /** Due topics per graph, off the mastery floor (SEL.6, SEL.8, REP.10). */
    Flags due;
    std::map<std::tuple<int, int, bool>, Prediction> predictions;

    Builder(const MenuState &s, Day t) : state(s), now(t)
    {
        const std::vector<bool> floor = floorFlags(state);
        for (std::size_t g = 0; g < state.graphs.size(); g++) {
            const MenuGraph &graph = state.graphs[g];
            std::vector<bool> d(std::size_t(graph.graph->size()), false);
            for (std::size_t i = 0; i < d.size() && i < graph.schedules.size(); i++)
                d[i] = graph.schedules[i] && isDue(*graph.schedules[i], now) && !(g == 0 && floor[i]);
            due.push_back(std::move(d));
        }
    }

    Flags none() const
    {
        Flags f;
        for (const std::vector<bool> &d : due)
            f.emplace_back(d.size(), false);
        return f;
    }

    const Prediction &predict(int graph, int topic, bool lesson)
    {
        const auto key = std::make_tuple(graph, topic, lesson);
        auto it = predictions.find(key);
        if (it == predictions.end())
            it = predictions
                     .emplace(key, predictPass(state.graphs[std::size_t(graph)], topic,
                                               lesson ? TaskKind::Lesson : TaskKind::Review, now))
                     .first;
        return it->second;
    }

    /** The due topics a task knocks out (SEL.11); none for a quiz or retake, or a review without a schedule. */
    std::vector<int> knockOuts(const MenuTask &task)
    {
        if (!isLessonOffer(task.offer) && !isReviewOffer(task.offer))
            return {};
        const MenuGraph &g = state.graphs[std::size_t(task.graph)];
        if (isReviewOffer(task.offer) && !valueAt(g.schedules, task.topic))
            return {};
        std::vector<int> out;
        for (int t : predict(task.graph, task.topic, isLessonOffer(task.offer)).knockedOut)
            if (due[std::size_t(task.graph)][std::size_t(t)])
                out.push_back(t);
        return out;
    }

    int countIn(const MenuTask &task, const Flags &targets)
    {
        int n = 0;
        for (int t : knockOuts(task))
            n += targets[std::size_t(task.graph)][std::size_t(t)] ? 1 : 0;
        return n;
    }

    void mark(Flags &flags, const MenuTask &task, bool value)
    {
        for (int t : knockOuts(task))
            flags[std::size_t(task.graph)][std::size_t(t)] = value;
    }

    /** `due` minus `covered`. */
    Flags minus(const Flags &a, const Flags &covered) const
    {
        Flags out = a;
        for (std::size_t g = 0; g < out.size(); g++)
            for (std::size_t i = 0; i < out[g].size(); i++)
                out[g][i] = out[g][i] && !covered[g][i];
        return out;
    }

    static bool any(const Flags &f)
    {
        for (const std::vector<bool> &v : f)
            if (std::find(v.begin(), v.end(), true) != v.end())
                return true;
        return false;
    }
};

/** The importance order of lesson candidates (SEL.17): true when `a` ranks before `b`. */
struct LessonRank
{
    int tier = 0;
    int knockOuts = 0;
    int descendants = 0;
    double gain = 0;
    const TopicId *id = nullptr;

    bool operator<(const LessonRank &o) const
    {
        if (tier != o.tier)
            return tier < o.tier;
        if (knockOuts != o.knockOuts)
            return knockOuts > o.knockOuts;
        if (descendants != o.descendants)
            return descendants > o.descendants;
        if (gain != o.gain)
            return gain > o.gain;
        return *id < *o.id;
    }
};

} // namespace

Prediction predictPass(const MenuGraph &graph, int topic, TaskKind kind, Day now)
{
    // SEL.10: a pass with every question right at `now`, through the repetition and fire rules.
    Prediction p;
    p.schedules = graph.schedules;
    p.schedules.resize(std::size_t(graph.graph->size()));
    applySourceEvent(*graph.weights, p.schedules, SourceEvent{topic, kind, RepetitionEvent{now, true, 1}},
                     graph.speedOf);
    for (std::size_t i = 0; i < p.schedules.size(); i++) {
        const std::optional<Schedule> before = i < graph.schedules.size() ? graph.schedules[i] : std::nullopt;
        const std::optional<Schedule> &after = p.schedules[i];
        // SEL.11: due before, not due after.
        if (before && isDue(*before, now) && after && !isDue(*after, now))
            p.knockedOut.push_back(int(i));
        // SEL.12: the rise in reps; no schedule counts as 0.
        p.gain += (after ? after->reps : 0) - (before ? before->reps : 0);
    }
    return p;
}

std::vector<int> lessonCandidates(const MenuState &state, Day now)
{
    const Graph &graph = *state.graphs[0].graph;
    const std::vector<bool> learned = learnedFlags(state);
    const std::vector<bool> frontier = knowledgeFrontier(graph, learned); // GRAPH.11
    const std::vector<bool> foundations = courseFoundations(graph, state.course, state.masteryFloor); // GRAPH.34
    std::vector<bool> inCourse(std::size_t(graph.size()), false);
    for (int t : state.course)
        inCourse[std::size_t(t)] = true;
    const std::vector<int> remedial = remedialLessons(graph, state.remediation, learned); // REM.17

    std::vector<int> out;
    for (int t = 0; t < graph.size(); t++) {
        const std::size_t i = std::size_t(t);
        if (!frontier[i] || !(inCourse[i] || foundations[i]))
            continue; // SEL.5: the frontier of the course and its foundations only
        if (inCourse[i] && state.diagnosticPending)
            continue; // SEL.5, PLACE.5
        if (isWaiting(state.remediation, t) || std::find(remedial.begin(), remedial.end(), t) != remedial.end())
            continue; // SEL.5: waiting and remedial lessons are offered by remediation
        // SEL.7: a direct prerequisite whose lesson was passed less than 24 hours ago holds it back.
        bool held = false;
        for (const Link &p : graph.prerequisites[i]) {
            const std::optional<Day> passed = valueAt(state.lessonPassedAt, p.topic);
            held = held || (passed && now - *passed < LESSON_SPACING_DAYS);
        }
        if (!held)
            out.push_back(t);
    }
    return out;
}

bool isReviewCandidate(const MenuState &state, int graph, int topic, Day now)
{
    const MenuGraph &g = state.graphs[std::size_t(graph)];
    if (!valueAt(g.schedules, topic))
        return false; // SEL.8: a schedule is needed
    if (graph == 0 && floorFlags(state)[std::size_t(topic)])
        return false; // SEL.6, SEL.8
    // SEL.9, REV.23: 24 hours after its own failed review.
    const std::optional<Day> failed = valueAt(g.reviewFailedAt, topic);
    return !(failed && now - *failed < FAILED_REVIEW_WAIT_DAYS);
}

std::vector<MenuTask> addedTasks(const MenuState &state, const QuizState &quiz, const std::vector<QuizTopic> &eligible,
                                 Day now)
{
    const Graph &graph = *state.graphs[0].graph;
    const std::vector<bool> learned = learnedFlags(state);
    std::vector<MenuTask> out;
    for (int t : remedialReviews(state.remediation))
        if (valueAt(state.graphs[0].schedules, t))
            out.push_back({Offer::RemedialReview, 0, t}); // REM.13; REM.31: none without a schedule
    for (int t : remedialLessons(graph, state.remediation, learned))
        out.push_back({Offer::RemedialLesson, 0, t}); // REM.17
    for (int t : returnedLessons(graph, state.remediation, learned, now))
        out.push_back({Offer::ReturnedLesson, 0, t}); // REM.7: REM.15 checked afresh every time
    if (quiz.open)
        return out; // QUIZ.51: one quiz at a time
    if (quizOffer(quiz, int(eligible.size())) && !eligible.empty())
        out.push_back({Offer::Quiz, 0, 0}); // QUIZ.7; QUIZ.52: not with nothing eligible
    if (retakeOffered(quiz, now) && std::any_of(quiz.retake->topics.begin(), quiz.retake->topics.end(), [&](const QuizTopic &t) {
            return std::find(eligible.begin(), eligible.end(), t) != eligible.end();
        }))
        out.push_back({Offer::Retake, 0, 0}); // QUIZ.28; QUIZ.27, QUIZ.52: some topic still eligible
    return out;
}

Menu buildMenu(const MenuState &state, const std::vector<MenuTask> &added, bool quizOnly, const Menu &previous, Day now)
{
    Builder b(state, now);
    const Graph &graph = *state.graphs[0].graph;
    Menu menu;

    // SEL.26: added tasks first, in the order added; those already on the menu keep their place.
    for (const MenuTask &t : previous.added)
        if (contains(added, t) && !contains(menu.added, t))
            menu.added.push_back(t);
    for (const MenuTask &t : added)
        if (!contains(menu.added, t))
            menu.added.push_back(t);
    // QUIZ.8, QUIZ.52: the hold lasts only while the quiz is on the menu.
    menu.quizOnly = quizOnly && std::any_of(menu.added.begin(), menu.added.end(),
                                            [](const MenuTask &t) { return t.offer == Offer::Quiz; });

    const std::vector<int> candidates = lessonCandidates(state, now);
    const auto isCandidate = [&](int t) { return std::find(candidates.begin(), candidates.end(), t) != candidates.end(); };

    // Knocked out by lessons on the menu (SEL.15) and by reviews on it (SEL.16); added tasks count (SEL.26).
    Flags byLessons = b.none(), byReviews = b.none();
    for (const MenuTask &t : menu.added)
        b.mark(isLessonOffer(t.offer) ? byLessons : byReviews, t, true);

    // SEL.18: a review stretch is a backlog with fewer than 3 reviews since the last lesson.
    const auto stretch = [&](const Flags &backlog) {
        return Builder::any(backlog) && state.reviewsSinceLesson < REVIEW_STRETCH;
    };

    // SEL.22: kept lessons. Whether a stretch holds is judged with every still-valid kept lesson,
    // since a lesson that knocks out nothing does not change the backlog.
    {
        Flags covered = byLessons;
        for (const MenuTask &t : previous.lessons)
            if (t.offer == Offer::Lesson && isCandidate(t.topic))
                b.mark(covered, t, true);
        const bool stretchNow = stretch(b.minus(b.due, covered));
        for (const MenuTask &t : previous.lessons) {
            if (int(menu.lessons.size()) >= MENU_LESSONS || t.offer != Offer::Lesson || !isCandidate(t.topic) ||
                contains(menu.lessons, t))
                continue;
            if (stretchNow && b.knockOuts(t).empty())
                continue; // G-SEL.8: a non-covering lesson steps aside during a review stretch
            menu.lessons.push_back(t);
            b.mark(byLessons, t, true);
        }
    }
    // SEL.22: kept reviews, while they knock out a backlog topic not already covered.
    for (const MenuTask &t : previous.reviews) {
        if (int(menu.reviews.size()) >= MENU_REVIEWS || t.offer != Offer::Review || contains(menu.reviews, t) ||
            t.graph < 0 || std::size_t(t.graph) >= state.graphs.size() || !isReviewCandidate(state, t.graph, t.topic, now))
            continue;
        if (b.countIn(t, b.minus(b.minus(b.due, byLessons), byReviews)) == 0)
            continue; // SEL.22: withdrawn once its due topics are knocked out
        menu.reviews.push_back(t);
        b.mark(byReviews, t, true);
    }

    // SEL.17: the ranking of a lesson candidate.
    std::vector<bool> inCourse(std::size_t(graph.size()), false);
    for (int t : state.course)
        inCourse[std::size_t(t)] = true;
    const auto rank = [&](int t) {
        LessonRank r;
        const TopicDef &def = graph.topics[std::size_t(t)];
        r.tier = inCourse[std::size_t(t)] ? (def.core ? 0 : 1) : 2;
        r.knockOuts = int(b.knockOuts({Offer::Lesson, 0, t}).size());
        const std::vector<int> down = linkDistances(graph, t, false);
        for (std::size_t i = 0; i < down.size(); i++)
            r.descendants += (down[i] >= 1 && inCourse[i]) ? 1 : 0;
        r.gain = b.predict(0, t, true).gain;
        r.id = &def.id;
        return r;
    };
    std::map<int, LessonRank> ranks;
    for (int t : candidates)
        ranks.emplace(t, rank(t));
    const auto onMenu = [&](int t) {
        return contains(menu.lessons, MenuTask{Offer::Lesson, 0, t});
    };

    // SEL.14: covering lessons, most new knock-outs first (kept reviews count, SEL.22), ties by SEL.17.
    while (int(menu.lessons.size()) < MENU_LESSONS) {
        const Flags open = b.minus(b.minus(b.due, byLessons), byReviews);
        std::optional<int> best;
        int bestCount = 0;
        for (int t : candidates) {
            if (onMenu(t))
                continue;
            const int n = b.countIn({Offer::Lesson, 0, t}, open);
            if (n > bestCount || (n == bestCount && n > 0 && ranks.at(t) < ranks.at(*best))) {
                best = t;
                bestCount = n;
            }
        }
        if (!best)
            break;
        menu.lessons.push_back({Offer::Lesson, 0, *best});
        b.mark(byLessons, menu.lessons.back(), true);
    }

    // SEL.15: the backlog; SEL.16, SEL.21: reviews on it, greedy.
    const Flags backlog = b.minus(b.due, byLessons);
    Flags targets = b.minus(backlog, byReviews);
    while (int(menu.reviews.size()) < MENU_REVIEWS && Builder::any(targets)) {
        std::optional<MenuTask> best;
        int bestCount = 0;
        double bestGain = 0;
        Day bestDue = 0;
        for (int g = 0; g < int(state.graphs.size()); g++) {
            const MenuGraph &mg = state.graphs[std::size_t(g)];
            for (int t = 0; t < mg.graph->size(); t++) {
                const MenuTask task{Offer::Review, g, t};
                if (!isReviewCandidate(state, g, t, now) || contains(menu.reviews, task))
                    continue;
                const int n = b.countIn(task, targets);
                if (n == 0)
                    continue;
                const double gain = b.predict(g, t, false).gain;
                const Day dueTime = dueAt(*mg.schedules[std::size_t(t)]);
                bool better = !best || n > bestCount;
                if (best && n == bestCount) {
                    // SEL.16: larger gain, earlier due time, smaller topic id (then graph).
                    const TopicId &id = mg.graph->topics[std::size_t(t)].id;
                    const TopicId &bestId = state.graphs[std::size_t(best->graph)].graph->topics[std::size_t(best->topic)].id;
                    better = std::make_tuple(-gain, dueTime, id, g) <
                             std::make_tuple(-bestGain, bestDue, bestId, best->graph);
                }
                if (better) {
                    best = task;
                    bestCount = n;
                    bestGain = gain;
                    bestDue = dueTime;
                }
            }
        }
        if (!best)
            break; // SEL.23: never a review that knocks out nothing
        menu.reviews.push_back(*best);
        b.mark(targets, *best, false);
    }

    // SEL.18: the free lesson places, unless in a review stretch; SEL.24: close lessons last.
    if (!stretch(backlog)) {
        const auto close = [&](int t) {
            const TopicDef &def = graph.topics[std::size_t(t)];
            const std::vector<int> mates = moduleOf(graph, t);
            const auto related = [&](int u) {
                if (u == t)
                    return false;
                const TopicDef &other = graph.topics[std::size_t(u)];
                const bool marked =
                    std::find(def.interferesWith.begin(), def.interferesWith.end(), other.id) != def.interferesWith.end() ||
                    std::find(other.interferesWith.begin(), other.interferesWith.end(), def.id) != other.interferesWith.end();
                return marked || std::find(mates.begin(), mates.end(), u) != mates.end();
            };
            for (const auto *list : {&menu.added, &menu.lessons})
                for (const MenuTask &m : *list)
                    if (isLessonOffer(m.offer) && m.graph == 0 && related(m.topic))
                        return true;
            for (int u = 0; u < graph.size(); u++) {
                const std::optional<Day> passed = valueAt(state.lessonPassedAt, u);
                if (passed && now - *passed < CLOSE_LESSON_DAYS && related(u))
                    return true;
            }
            return false;
        };
        while (int(menu.lessons.size()) < MENU_LESSONS) {
            std::optional<int> best;
            bool bestClose = false;
            for (int t : candidates) {
                if (onMenu(t))
                    continue;
                const bool c = close(t);
                if (!best || (bestClose && !c) || (c == bestClose && ranks.at(t) < ranks.at(*best))) {
                    best = t;
                    bestClose = c;
                }
            }
            if (!best)
                break;
            menu.lessons.push_back({Offer::Lesson, 0, *best});
        }
    }
    return menu;
}

std::vector<MenuTask> shownTasks(const Menu &menu)
{
    std::vector<MenuTask> out;
    if (menu.quizOnly) {
        // QUIZ.8: only the quiz; the rest stays, hidden (SEL.22).
        for (const MenuTask &t : menu.added)
            if (t.offer == Offer::Quiz)
                out.push_back(t);
        return out;
    }
    // SEL.2, SEL.26: added tasks, then lessons, then reviews.
    for (const auto *list : {&menu.added, &menu.lessons, &menu.reviews})
        out.insert(out.end(), list->begin(), list->end());
    return out;
}

int reviewsSinceLesson(int count, TaskKind kind)
{
    // SEL.19: reviews of any kind count, a lesson attempt resets, nothing else changes it.
    if (kind == TaskKind::Review)
        return count + 1;
    if (kind == TaskKind::Lesson)
        return 0;
    return count;
}

} // namespace omalearn
