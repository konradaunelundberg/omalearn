// The menu, and lessons, reviews and quizzes from beginning to summary.
#include "state.h"

#include "check.h"

#include <algorithm>

namespace omalearn {

using json = nlohmann::json;
using namespace detail;

json Runtime::State::taskJson(const Task &t, double minutes) const
{
    json j = {{"kind", taskKindName(t.kind)}, {"minutes", minutes}};
    if (t.kind == TaskKind::Quiz) {
        j["topics"] = json::array();
        for (int topic : t.topics)
            j["topics"].push_back(idOf(topic));
        j["questions"] = t.topics.size();
        j["title"] = "Quiz";
    } else if (t.mixedReview()) {
        j["topics"] = json::array();
        j["topicTitles"] = json::array();
        for (int topic : t.topics) {
            j["topics"].push_back(idOf(topic));
            j["topicTitles"].push_back(titleOf(topic));
        }
        j["title"] = mixedTitle(t);
    } else {
        j["topic"] = idOf(t.topic);
        j["topicTitle"] = titleOf(t.topic);
        j["title"] = titleOf(t.topic);
        if (t.mixWith) {
            j["mixWith"] = idOf(*t.mixWith);
            j["mixWithTitle"] = titleOf(*t.mixWith);
            j["title"] = titleOf(t.topic) + ", mixed with " + titleOf(*t.mixWith);
        }
    }
    return j;
}

/** A mixed review's topics, as one title. Its questions do not say which topic they are on. */
std::string Runtime::State::mixedTitle(const Task &t) const
{
    std::string title;
    for (int topic : t.topics)
        title += (title.empty() ? "" : ", ") + titleOf(topic);
    return title;
}

std::optional<Task> Runtime::State::practiceQuiz() const
{
    std::vector<int> pool = learnedTaught();
    if (int(pool.size()) < PRACTICE_QUIZ_MIN_TOPICS)
        return std::nullopt;
    Rng r = rng("practice-quiz:" + std::to_string(profile.learner->tasks));
    for (size_t i = pool.size(); i > 1; --i)
        std::swap(pool[i - 1], pool[size_t(r.intBelow(std::int64_t(i)))]);
    pool.resize(std::min<size_t>(pool.size(), PRACTICE_QUIZ_QUESTIONS));
    Task quiz;
    quiz.kind = TaskKind::Quiz;
    quiz.topics = pool;
    return quiz;
}

json Runtime::State::menu(Day now) const
{
    json tasks = json::array();
    if (!profile.enrolled) {
        tasks.push_back({{"kind", "placement"}, {"title", "Placement test"}});
        tasks.push_back({{"kind", "start"}, {"title", "Start from the beginning"}});
        return tasks;
    }
    if (profile.placement) {
        tasks.push_back({{"kind", "placement"}, {"title", "Placement test"}});
        return tasks;
    }
    bool quiz = false;
    for (const RankedTask &t : engine.plan(*profile.learner, now)) {
        quiz = quiz || t.kind == TaskKind::Quiz;
        tasks.push_back(taskJson(t, t.kind == TaskKind::Quiz ? quizMinutes(t.topics.size()) : t.minutes));
    }
    if (!quiz)
        if (const auto practice = practiceQuiz()) {
            json j = taskJson(*practice, quizMinutes(practice->topics.size()));
            j.erase("topics");
            j["title"] = "Practice quiz";
            j["practice"] = true;
            tasks.push_back(j);
        }
    return tasks;
}

json Runtime::State::begin(const json &request, Day now)
{
    if (active && !active->finished && active->stage != Stage::Placed)
        throw misuse("a task is open; finish it first");
    active.reset();
    const std::string kind = request.value("kind", "");
    if (kind == "placement" || kind == "start") {
        if (!profile.enrolled) {
            json e = {{"type", "enrolled"}, {"course", course.course.id}, {"contentVersion", course.pack["contentVersion"]},
                      {"seed", learnerSeed}, {"placement", kind == "placement"}};
            if (kind == "placement")
                e["level"] = request.contains("level") ? request["level"].get<double>() : learnerLevel.value_or(lowestLevel());
            emit(e, now);
        } else if (!profile.placement) {
            throw misuse("the learner is already placed");
        }
        if (!profile.placement)
            return screen(now);
        active = Active();
        active->kind = ActiveKind::Placement;
        return placementNext(now);
    }
    if (!profile.learner)
        throw misuse("enrol first: begin a placement or start");
    const TaskKind taskKind = taskKindFromName(kind);
    std::optional<Task> task;
    std::vector<std::string> requested;
    for (const json &id : request.value("topics", json::array()))
        requested.push_back(id.is_string() ? id.get<std::string>() : "");
    for (const RankedTask &t : engine.plan(*profile.learner, now)) {
        std::vector<std::string> ids;
        if (t.mixedReview())
            for (int topic : t.topics)
                ids.push_back(idOf(topic));
        const bool same = t.kind == taskKind
            && (taskKind == TaskKind::Quiz
                || (t.mixedReview() ? ids == requested : requested.empty() && idOf(t.topic) == request.value("topic", "")));
        if (same && !task)
            task = t;
    }
    if (!task && taskKind == TaskKind::Quiz)
        task = practiceQuiz();
    if (!task)
        throw misuse("that task is not on the menu");

    active = Active();
    active->kind = activeKindOf(taskKind);
    active->task = *task;
    active->shownAt = now;
    if (taskKind == TaskKind::Lesson) {
        active->lesson = lessonStart(points(task->topic));
        active->tryFirst = profile.learner->belief[size_t(task->topic)] >= TRY_FIRST_BELIEF;
        active->stage = Stage::LessonIntro;
        return screen(now);
    }
    if (task->mixedReview())
        active->parts = std::vector<Part>(task->topics.size());
    else if (taskKind == TaskKind::Review)
        active->review = REVIEW_START;
    else
        active->deadline = now + quizMinutes(task->topics.size()) / (24 * 60);
    return question(now);
}

int Runtime::State::ownTopic() const
{
    return active->task.kind == TaskKind::Quiz ? active->task.topics[active->answers.size()] : active->task.topic;
}

/** Puts the next question in front of the learner: an unused item of the right topic and knowledge point. */
json Runtime::State::question(Day now)
{
    const int own = active->task.mixedReview() ? nextMixedTopic() : ownTopic();
    // A contrast review (with a confusable partner) alternates: own topic first, then the partner.
    const std::optional<int> mate = active->task.kind == TaskKind::Review ? active->task.mixWith : std::nullopt;
    const int topic = mate && active->seen.size() % 2 == 1 ? *mate : own;
    const std::string key = std::to_string(profile.learner->tasks) + ":" + std::to_string(active->seen.size()) + ":" + idOf(topic);
    Rng r = rng("item:" + key);
    // A lesson asks about the knowledge point it has reached, in the authored order; reviews and quizzes mix them.
    const bool lesson = active->task.kind == TaskKind::Lesson;
    const int point = lesson ? active->lesson->point : int(r.intBelow(points(topic)));
    const Candidate c = pick(topic, point, lesson, active->task.kind == TaskKind::Quiz, lesson, r);
    show(*c.item, topic, c.point, now, key);
    active->stage = Stage::Question;
    return screen(now);
}

/**
 * A mixed review's next topic: drawn from those still undecided, never the one just
 * asked while another is left, so the learner cannot tell the topic from the order.
 */
int Runtime::State::nextMixedTopic() const
{
    std::vector<int> open;
    for (size_t i = 0; i < active->parts.size(); ++i)
        if (!active->parts[i].passed)
            open.push_back(active->task.topics[i]);
    if (open.size() > 1 && !active->seen.empty())
        std::erase(open, active->itemTopic);
    Rng r = rng("mixed:" + std::to_string(profile.learner->tasks) + ":" + std::to_string(active->seen.size()));
    return open[size_t(r.intBelow(std::int64_t(open.size())))];
}

json Runtime::State::example(int point, Day now)
{
    active->stage = Stage::Example;
    active->point = point;
    active->item.clear();
    active->shownAt = now;
    active->exampleFor = point;
    return screen(now);
}

bool Runtime::State::hasExample(int point) const
{
    const json &kp = pointJson(active->task.topic, point);
    return kp.contains("example") || kp.contains("explanation");
}

json Runtime::State::answer(const json &input, Day now)
{
    if (!active)
        throw misuse("no task is open");
    if (active->stage == Stage::PlacementQuestion)
        return placementAnswer(input, now);
    if (active->task.kind == TaskKind::Quiz && !active->finished && now > active->deadline)
        return quizTimeUp(now);
    if (active->stage == Stage::Feedback) {
        if (!input.value("keep", false) || !active->pending || active->pending->committed)
            throw misuse("nothing to answer on this screen; proceed");
        active->pending->kept = true;
        active->pending->correct = active->pending->rating() >= 2;
        return screen(now);
    }
    if (active->stage == Stage::Selfrate) {
        const int rating = ratingOf(input.value("rating", json()));
        if (!rating)
            return withIssue(screen(now), "rate your answer: again, hard, good or easy");
        active->pending->selfRating = rating;
        active->pending->correct = rating >= 2;
        if (active->task.kind == TaskKind::Quiz)
            return commit(now);
        active->stage = Stage::Feedback;
        return screen(now);
    }
    if (active->stage != Stage::Question)
        throw misuse("nothing to answer on this screen; proceed");
    if (input.value("showExample", false)) {
        if (active->task.kind != TaskKind::Lesson || !hasExample(active->point))
            throw misuse("this question has no example to show");
        return example(active->point, now);
    }

    const json &item = itemJson(active->itemTopic, active->item);
    Pending p;
    p.seconds = std::max(0.0, (now - active->shownAt) * SECONDS_PER_DAY);
    if (!input.value("dontKnow", false)) {
        const auto confidence = parseName<Confidence>(input.value("confidence", ""));
        if (!confidence || *confidence == Confidence::None)
            return withIssue(screen(now), "say how sure you are: sure, unsure or guessing");
        p.confidence = *confidence;
        if (item["kind"] == "selfrated") {
            const json typed = input.value("answer", json());
            if (!typed.is_string() || typed.get<std::string>().find_first_not_of(" \t\n") == std::string::npos)
                return withIssue(screen(now), "write your answer first");
            p.response = typed;
            active->pending = p;
            active->stage = Stage::Selfrate;
            return screen(now);
        }
        const Checked c = checkAnswer(item, input.value("answer", json()), active->order, comma);
        if (!c.readable)
            return withIssue(screen(now), c.issue);
        p.correct = c.correct;
        p.response = c.response;
        p.misconception = c.misconception;
    }
    active->pending = p;
    if (active->task.kind == TaskKind::Quiz)
        return commit(now);
    active->stage = Stage::Feedback;
    commit(now);
    return screen(now);
}

/** Makes the answer on screen count: records it and moves the task's progress on. */
json Runtime::State::commit(Day now)
{
    Pending &p = *active->pending;
    p.committed = true;
    const json &item = itemJson(active->itemTopic, active->item);
    const double guess = guessChance(item);
    json e = {{"type", "answered"}, {"task", nameOf(active->kind)}, {"topic", idOf(active->itemTopic)},
              {"item", active->item}, {"correct", p.correct}, {"seconds", p.seconds}, {"response", p.response},
              {"predicted", predictCorrect(engine, *profile.learner, active->itemTopic, now, guess)}};
    if (p.confidence != Confidence::None)
        e["confidence"] = nameOf(p.confidence);
    if (!p.misconception.empty())
        e["misconception"] = p.misconception;
    if (p.selfRating) {
        e["selfRating"] = RATINGS[p.selfRating - 1];
        e["rating"] = RATINGS[p.rating() - 1];
    }
    if (p.secondOpinion) {
        e["secondOpinion"] = RATINGS[p.secondOpinion - 1];
        e["kept"] = p.kept;
    }
    emit(e, now);

    Answer marked;
    marked.correct = p.correct;
    marked.guess = guess;
    marked.unsure = p.unsure();
    const int topic = active->task.mixedReview() ? active->itemTopic : ownTopic();
    if (active->task.kind != TaskKind::Quiz) {
        active->marks.push_back({active->itemTopic, p.correct, marked.guess, marked.unsure});
        if (!p.correct && p.confidence == Confidence::Sure && std::find(active->sureMisses.begin(), active->sureMisses.end(), active->itemTopic) == active->sureMisses.end())
            active->sureMisses.push_back(active->itemTopic);
    }
    std::optional<Outcome> outcome;
    if (active->task.mixedReview()) {
        const auto at = std::find(active->task.topics.begin(), active->task.topics.end(), topic);
        Part &part = active->parts[size_t(at - active->task.topics.begin())];
        const ReviewStep step = reviewAnswer(part.progress, marked, engine.mastery);
        part.progress = step.progress;
        if (step.verdict != Verdict::Continue) {
            part.passed = step.verdict == Verdict::Pass;
            part.grade = step.grade;
        }
        if (std::any_of(active->parts.begin(), active->parts.end(), [](const Part &x) { return !x.passed; }))
            return screen(now);
        // Every topic is judged: each gets its own review outcome, as if reviewed alone.
        std::vector<Outcome> outcomes;
        for (size_t i = 0; i < active->parts.size(); ++i) {
            const Part &done = active->parts[i];
            const int t = active->task.topics[i];
            outcomes.push_back(*done.passed ? Outcome::reviewPassed(t, now, done.grade) : Outcome::reviewFailed(t, now));
            judgeMarks(outcomes.back());
        }
        finish(outcomes, now);
        return screen(now);
    } else if (active->task.kind == TaskKind::Review && active->itemTopic != topic) {
        // A contrast review's partner question: it counts for the partner, at the end.
        return screen(now);
    } else if (active->task.kind == TaskKind::Lesson) {
        const LessonStep step = lessonAnswer(*active->lesson, marked, engine.mastery);
        if (step.verdict == Verdict::Continue)
            active->lesson = step.progress;
        else if (step.verdict == Verdict::Pass)
            outcome = Outcome::lessonPassed(topic, now, step.grade);
        else
            outcome = Outcome::lessonFailed(topic, now, step.stuckAt);
    } else if (active->task.kind == TaskKind::Review) {
        const ReviewStep step = reviewAnswer(*active->review, marked, engine.mastery);
        if (step.verdict == Verdict::Continue)
            active->review = step.progress;
        else if (step.verdict == Verdict::Pass)
            outcome = Outcome::reviewPassed(topic, now, step.grade, active->task.mixWith);
        else
            outcome = Outcome::reviewFailed(topic, now, active->task.mixWith);
    } else {
        // No feedback in a quiz: straight on, and the answers with their solutions at the end.
        active->quizLog.push_back({{"topic", active->itemTopic}, {"item", active->item}, {"response", p.response},
                                   {"correct", p.correct}});
        active->answers.push_back({topic, p.correct, marked.guess, marked.unsure});
        if (active->answers.size() < active->task.topics.size())
            return question(now);
        outcome = Outcome::quiz(now, active->answers);
    }
    if (outcome) {
        judgeMarks(*outcome);
        finish(*outcome, now);
    }
    return screen(now);
}

/** Fills in what a lesson's or review's answers say beyond the verdict: guessing, confident errors, a contrast partner. */
void Runtime::State::judgeMarks(Outcome &outcome) const
{
    if (outcome.kind == TaskKind::Quiz)
        return;
    for (const int t : active->sureMisses)
        if (t == outcome.topic || t == outcome.mixedWith)
            outcome.sureMisses.push_back(t);
    const auto meanGuess = [&](int topic, int &count, int &misses) {
        double sum = 0;
        for (const QuizAnswer &m : active->marks)
            if (m.topic == topic) {
                sum += m.guess;
                ++count;
                misses += m.correct ? 0 : 1;
            }
        return count ? sum / count : 0.0;
    };
    int count = 0, misses = 0;
    outcome.guess = meanGuess(outcome.topic, count, misses);
    if (outcome.mixedWith) {
        count = misses = 0;
        outcome.mixedGuess = meanGuess(*outcome.mixedWith, count, misses);
        if (count)
            outcome.mixedPassed = misses < engine.mastery.reviewFailMisses;
    }
}

/** Records the task's outcomes: one, or one per topic of a mixed review. */
void Runtime::State::finish(const std::vector<Outcome> &outcomes, Day now)
{
    active->finished = true;
    active->passed = true;
    active->xp = 0;
    for (const Outcome &outcome : outcomes) {
        const int xp = earned(outcome);
        emit({{"type", "finished"}, {"outcome", logged(outcome)}, {"xp", xp}}, now);
        active->passed = active->passed && (outcome.kind == TaskKind::Quiz || outcome.passed);
        active->xp += xp;
    }
    if (active->task.kind == TaskKind::Quiz) {
        active->stage = Stage::Summary;
        active->item.clear();
    }
}

json Runtime::State::quizTimeUp(Day now)
{
    active->timeUp = true;
    while (active->answers.size() < active->task.topics.size()) {
        const int topic = ownTopic();
        active->quizLog.push_back({{"topic", topic}, {"item", active->item}, {"response", ""}, {"correct", false}});
        active->answers.push_back({topic, false});
        active->item.clear();
    }
    finish(Outcome::quiz(now, active->answers), now);
    return screen(now);
}

json Runtime::State::proceed(Day now)
{
    if (!active || active->stage == Stage::Summary || active->stage == Stage::Placed) {
        active.reset();
        return screen(now);
    }
    const Stage stage = active->stage;
    if (stage == Stage::Question || stage == Stage::Selfrate || stage == Stage::PlacementQuestion) {
        if (active->kind == ActiveKind::Quiz && now > active->deadline)
            return quizTimeUp(now);
        throw misuse("answer the question first");
    }
    if (stage == Stage::LessonIntro) {
        if (!active->tryFirst && hasExample(0))
            return example(0, now);
        return question(now);
    }
    if (stage == Stage::Example)
        return question(now);
    // Feedback.
    if (!active->pending->committed)
        commit(now);
    if (active->finished) {
        active->stage = Stage::Summary;
        active->item.clear();
        return screen(now);
    }
    if (active->task.kind == TaskKind::Lesson) {
        const LessonProgress &lesson = *active->lesson;
        if (lesson.point != active->point) {
            // A learner doing well without the examples is not made to read the next one.
            if ((active->tryFirst && lesson.misses == 0) || !hasExample(lesson.point)) {
                active->point = lesson.point;
                return question(now);
            }
            return example(lesson.point, now);
        }
        // A miss on a problem tried first: now the worked example.
        if (active->tryFirst && !active->pending->correct && active->exampleFor != active->point && hasExample(active->point))
            return example(active->point, now);
    }
    return question(now);
}

json Runtime::State::secondOpinion(const json &opinion, Day now)
{
    const int rating = ratingOf(opinion.value("rating", json()));
    if (active && active->stage == Stage::Feedback && active->pending && !active->pending->committed &&
        active->pending->selfRating && opinion.value("item", "") == active->item && rating) {
        active->pending->secondOpinion = rating;
        active->pending->reason = opinion.value("reason", "");
        active->pending->correct = active->pending->rating() >= 2;
    }
    return screen(now);
}

} // namespace omalearn
