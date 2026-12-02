#include "omalearn/menu.h"

#include <algorithm>
#include <functional>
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

bool isReviewOffer(Offer offer)
{
    return offer == Offer::Review || offer == Offer::RemedialReview || offer == Offer::EarlyReview; // REV.3
}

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
    const std::vector<bool> foundations = widenedFoundations(graph, state.course, state.masteryFloor, state.holistic); // GRAPH.34, GRAPH.40
    std::vector<bool> inCourse(std::size_t(graph.size()), false);
    for (int t : state.course)
        inCourse[std::size_t(t)] = true;
    const std::vector<int> remedial = remedialLessons(graph, state.remediation, learned); // REM.17

    std::vector<int> out;
    if (state.noLessons)
        return out; // SEL.31: reviews only during the review period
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
    const auto onMenu = [&](int t) { return contains(menu.lessons, MenuTask{Offer::Lesson, 0, t}); };

    // SEL.14, SEL.26: added lessons and added reviews count as already knocking out their topics;
    // reviews of this area do not (SEL.14).
    Flags byLessons = b.none(), byAdded = b.none();
    for (const MenuTask &t : menu.added)
        b.mark(isLessonOffer(t.offer) ? byLessons : byAdded, t, true);
    // SEL.15, SEL.26: the backlog is the due set minus what lessons on the menu and added reviews knock out.
    const auto backlogWith = [&](const Flags &lessons) { return b.minus(b.minus(b.due, lessons), byAdded); };
    // SEL.18: a review stretch is a backlog with fewer than 3 reviews since the last lesson.
    const auto stretch = [&](const Flags &backlog) {
        return Builder::any(backlog) && state.reviewsSinceLesson < REVIEW_STRETCH;
    };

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

    // SEL.24: close to a lesson on the menu (any kind) or one passed less than 3 days ago.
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
    // SEL.18, SEL.28: takes lessons from `pool` one at a time by SEL.17, close ones last (SEL.24),
    // while lesson places remain; each one taken counts for the next.
    const auto takeRanked = [&](const std::vector<int> &pool) {
        while (int(menu.lessons.size()) < MENU_LESSONS) {
            std::optional<int> best;
            bool bestClose = false;
            for (int t : pool) {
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
            b.mark(byLessons, menu.lessons.back(), true);
        }
    };

    // SEL.22: kept lessons. Whether a stretch holds is judged with every still-valid kept lesson
    // (SEL.18), since a lesson that knocks out nothing does not change the backlog.
    std::vector<MenuTask> withdrawn;
    bool stretchBefore = false;
    {
        Flags covered = byLessons;
        for (const MenuTask &t : previous.lessons)
            if (t.offer == Offer::Lesson && isCandidate(t.topic))
                b.mark(covered, t, true);
        stretchBefore = stretch(backlogWith(covered));
        for (const MenuTask &t : previous.lessons) {
            if (int(menu.lessons.size()) >= MENU_LESSONS || t.offer != Offer::Lesson || !isCandidate(t.topic) ||
                contains(menu.lessons, t))
                continue;
            if (stretchBefore && b.knockOuts(t).empty()) {
                withdrawn.push_back(t); // G-SEL.8: a non-covering lesson steps aside during a review stretch
                continue;
            }
            menu.lessons.push_back(t);
            b.mark(byLessons, t, true);
        }
    }

    // SEL.28: pulled lessons, candidates that are an unlearned gravity topic or an unlearned
    // ancestor of one, before covering lessons; during the stretch only those knocking out a due topic.
    std::vector<int> unlearnedGravity;
    {
        const std::vector<bool> learned = learnedFlags(state);
        for (int g : state.gravity)
            if (g >= 0 && g < graph.size() && !learned[std::size_t(g)])
                unlearnedGravity.push_back(g);
    }
    std::vector<int> pulled, skipped;
    if (!unlearnedGravity.empty()) {
        const std::vector<bool> pulls = withFoundations(graph, unlearnedGravity);
        for (int t : candidates) {
            if (!pulls[std::size_t(t)])
                continue;
            if (stretchBefore && b.knockOuts({Offer::Lesson, 0, t}).empty())
                skipped.push_back(t);
            else
                pulled.push_back(t);
        }
    }
    takeRanked(pulled);

    // SEL.14: covering lessons, most new knock-outs first, ties by SEL.17. Lessons on the menu and
    // added reviews count as already knocking out; kept reviews do not.
    while (int(menu.lessons.size()) < MENU_LESSONS) {
        const Flags open = backlogWith(byLessons);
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

    // SEL.15: the backlog once every lesson of this working-out but the fill is chosen.
    const Flags backlog = backlogWith(byLessons);

    // SEL.22: kept reviews, judged on that backlog, while they knock out a backlog topic that no
    // added review and no kept review before them already does.
    Flags targets = backlog;
    for (const MenuTask &t : previous.reviews) {
        if (int(menu.reviews.size()) >= MENU_REVIEWS || t.offer != Offer::Review || contains(menu.reviews, t) ||
            t.graph < 0 || std::size_t(t.graph) >= state.graphs.size() || !isReviewCandidate(state, t.graph, t.topic, now))
            continue;
        if (b.countIn(t, targets) == 0)
            continue; // SEL.22: withdrawn once its due topics are knocked out
        menu.reviews.push_back(t);
        b.mark(targets, t, false);
    }

    // SEL.16, SEL.21: reviews on the rest of the backlog, greedy.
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

    // SEL.30: while test-prep mode is on, the review places SEL.16 left free take early reviews:
    // review candidates of the enrolled course, not due, with no review or added task on them.
    if (state.earlyReviews) {
        std::vector<bool> inCourseOnly(std::size_t(graph.size()), false);
        for (int t : state.course)
            inCourseOnly[std::size_t(t)] = true;
        const auto isEarlyCandidate = [&](int t) {
            if (t < 0 || t >= graph.size() || !inCourseOnly[std::size_t(t)] || !isReviewCandidate(state, 0, t, now) ||
                b.due[0][std::size_t(t)])
                return false;
            const auto onIt = [&](const MenuTask &m) {
                return m.graph == 0 && m.topic == t && (isLessonOffer(m.offer) || isReviewOffer(m.offer));
            };
            return std::none_of(menu.reviews.begin(), menu.reviews.end(), onIt) &&
                   std::none_of(menu.added.begin(), menu.added.end(), onIt);
        };
        // SEL.22: kept early reviews first, in the previous menu's order, while still candidates.
        for (const MenuTask &t : previous.reviews)
            if (int(menu.reviews.size()) < MENU_REVIEWS && t.offer == Offer::EarlyReview && t.graph == 0 &&
                isEarlyCandidate(t.topic))
                menu.reviews.push_back(t);
        // SEL.30: then the lowest current memory (REP.9) first, then the smaller topic id.
        std::vector<int> early;
        for (int t = 0; t < graph.size(); t++)
            if (isEarlyCandidate(t))
                early.push_back(t);
        const auto memory = [&](int t) { return currentMemory(*state.graphs[0].schedules[std::size_t(t)], now); };
        std::sort(early.begin(), early.end(), [&](int x, int y) {
            return std::make_tuple(memory(x), std::cref(graph.topics[std::size_t(x)].id)) <
                   std::make_tuple(memory(y), std::cref(graph.topics[std::size_t(y)].id));
        });
        for (int t : early)
            if (int(menu.reviews.size()) < MENU_REVIEWS)
                menu.reviews.push_back({Offer::EarlyReview, 0, t});
    }

    // SEL.18: the free lesson places, unless in a review stretch. If the stretch is over, the
    // lessons set aside for it come first: kept lessons in the previous menu's order (SEL.22), then
    // skipped pulled lessons by SEL.28's order; then the other candidates by SEL.17, close last (SEL.24).
    if (!stretch(backlog)) {
        for (const MenuTask &t : withdrawn)
            if (int(menu.lessons.size()) < MENU_LESSONS && !contains(menu.lessons, t))
                menu.lessons.push_back(t);
        takeRanked(skipped);
        takeRanked(candidates);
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
