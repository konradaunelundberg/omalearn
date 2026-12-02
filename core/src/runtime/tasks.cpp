// The menu, and lessons, reviews and quizzes from beginning to summary, on the learner reducer.
#include "state.h"

#include "check.h"

#include <algorithm>

namespace omalearn {

using json = nlohmann::json;
using namespace detail;

namespace {

bool sameMenu(const Menu &a, const Menu &b)
{
    return a.added == b.added && a.lessons == b.lessons && a.reviews == b.reviews && a.quizOnly == b.quizOnly;
}

bool isLessonOffer(Offer o) { return o == Offer::Lesson || o == Offer::ReturnedLesson || o == Offer::RemedialLesson; }
bool isReviewOffer(Offer o) { return o == Offer::Review || o == Offer::RemedialReview; }

json placementTask() { return {{"kind", "placement"}, {"title", "Placement test"}}; }

} // namespace

/** The learner as the menu sees them at `now` (SEL.3): the reducer asked, nothing recorded. */
Profile Runtime::State::menuProfile(Day now) const { return apply(learner(), MenuAsked{now}); }

json Runtime::State::menuJson(const Profile &p, Day now) const
{
    json tasks = json::array();
    if (!enrolled) {
        tasks.push_back(placementTask()); // PLACE.5: the first diagnostic is the first task
        return tasks;
    }
    if (p.diagnostic || p.diagnosticDue)
        tasks.push_back(placementTask()); // PLACE.5, SEL.26: an added task
    const std::vector<QuizGraph> graphs = {QuizGraph{&graph(), p.scheduledAt, method->masteryFloor}};
    for (const MenuTask &t : shownTasks(p.menu)) { // SEL.2, QUIZ.8
        if (t.offer == Offer::Quiz || t.offer == Offer::Retake) {
            int questions = 0;
            double seconds = 0;
            if (t.offer == Offer::Quiz) {
                const auto offer = quizOffer(p.quiz, int(eligibleTopics(graphs, now).size())); // QUIZ.7
                questions = offer ? offer->questions : 0;
                seconds = offer ? offer->limitSeconds : 0;
            } else if (p.quiz.retake) {
                questions = int(retakeTopics(*p.quiz.retake, graphs, now).size()); // QUIZ.27
                seconds = questions * p.quiz.retake->secondsPerQuestion;
            }
            json j = {{"kind", "quiz"}, {"title", "Quiz"}, {"questions", questions}, {"minutes", seconds / 60}};
            if (t.offer == Offer::Retake)
                j["retake"] = true;
            tasks.push_back(j);
            continue;
        }
        const bool lesson = isLessonOffer(t.offer);
        json j = {{"kind", lesson ? "lesson" : "review"}, {"topic", idOf(t.topic)}, {"topicTitle", titleOf(t.topic)},
                  {"title", titleOf(t.topic)},
                  {"minutes", lesson ? graph().topics[size_t(t.topic)].lessonMinutes : REVIEW_MENU_MINUTES}};
        if (t.offer == Offer::RemedialReview)
            j["remedial"] = true;
        tasks.push_back(j);
    }
    return tasks;
}

/** Records the menu when what it offers has changed since it was last recorded (SEL.22, SEL.26). */
void Runtime::State::offerMenu(Day now)
{
    if (!enrolled || (active && !active->finished))
        return;
    const Profile p = menuProfile(now);
    if (!sameMenu(p.menu, learner().menu))
        emit({{"type", "menu"}, {"tasks", menuJson(p, now)}}, now);
}

json Runtime::State::begin(const json &request, Day now)
{
    if (active && !active->finished && active->stage != Stage::Placed)
        throw misuse("a task is open; finish it first");
    if (!request.is_object())
        throw misuse("begin takes a task from the menu");
    active.reset();
    const std::string kind = request.value("kind", "");
    if (kind == "placement" || kind == "start") {
        // `start` is the version-1 way in without the test; under PLACE.5 it leads to the
        // first diagnostic too.
        if (!enrolled)
            emit({{"type", "enrolled"}, {"course", course.course.id}, {"contentVersion", course.pack["contentVersion"]},
                  {"seed", learnerSeed}},
                 now);
        if (!learner().diagnostic) {
            if (!learner().diagnosticDue)
                throw misuse("the learner is already placed");
            emit({{"type", "diagnostic-started"}}, now); // PLACE.4, PLACE.5
        }
        active = Active();
        active->kind = ActiveKind::Placement;
        active->answered = learner().diagnostic ? int(learner().diagnostic->answers.size()) : 0;
        return placementNext(now); // PLACE.33: a paused one goes on where it stopped
    }
    if (!enrolled)
        throw misuse("enrol first: begin the placement test");
    offerMenu(now);
    std::optional<MenuTask> chosen;
    for (const MenuTask &t : shownTasks(learner().menu)) {
        const bool match = kind == "quiz" ? (t.offer == Offer::Quiz || t.offer == Offer::Retake)
                         : kind == "lesson" ? isLessonOffer(t.offer) && idOf(t.topic) == request.value("topic", "")
                         : kind == "review" ? isReviewOffer(t.offer) && idOf(t.topic) == request.value("topic", "")
                                            : false;
        if (match && !chosen)
            chosen = t;
    }
    if (!chosen)
        throw misuse("that task is not on the menu");

    active = Active();
    active->shownAt = now;
    if (kind == "lesson") {
        const Profile &p = learner();
        // LES.22: an unfinished attempt on the same lesson goes on; anything else starts one.
        if (!(p.task && p.task->kind == TaskKind::Lesson && p.task->topic == chosen->topic))
            emit({{"type", "started"}, {"task", "lesson"}, {"topic", idOf(chosen->topic)}}, now);
        active->kind = ActiveKind::Lesson;
        active->topic = chosen->topic;
        active->answered = int(learner().task->answers.size());
        active->point = lessonPoint();
        active->stage = Stage::LessonIntro;
        return screen(now);
    }
    if (kind == "review") {
        active->kind = ActiveKind::Review;
        active->topic = chosen->topic;
        active->remedial = chosen->offer == Offer::RemedialReview;
        emit({{"type", "started"}, {"task", "review"}, {"topic", idOf(chosen->topic)}, {"remedial", active->remedial}}, now);
        return question(now);
    }
    // QUIZ.9, QUIZ.27: the quiz's topics are drawn from the seed in its `started` event.
    const bool retake = chosen->offer == Offer::Retake;
    const std::uint32_t quizSeed = std::uint32_t(rng("quiz:" + std::to_string(learner().xp.size())).intBelow(std::int64_t(1) << 32));
    emit({{"type", "started"}, {"task", "quiz"}, {"retake", retake}, {"seed", quizSeed}}, now);
    if (!learner().quiz.open) {
        active.reset(); // QUIZ.52: nothing to ask, so it left the menu unrun
        return screen(now);
    }
    active->kind = ActiveKind::Quiz;
    active->retake = retake;
    active->questions = int(learner().quiz.open->topics.size());
    active->deadline = quizEndsAt(*learner().quiz.open); // QUIZ.17
    return question(now);
}

/** The KP the open lesson attempt is on (LES.11-15, LES.22), from its answers so far. */
int Runtime::State::lessonPoint() const
{
    const Profile &p = learner();
    if (!p.task || p.task->kind != TaskKind::Lesson || p.task->topic != active->topic)
        return active->point;
    return replayLessonAttempt(points(active->topic), p.task->answers).kp;
}

/** Puts the next question in front of the learner, and records it (LES.26). */
json Runtime::State::question(Day now)
{
    Rng r = rng("item:" + std::to_string(learner().history.size()));
    int topic = active->topic;
    int point = 0;
    bool checkableFirst = false;
    if (active->kind == ActiveKind::Lesson) {
        point = lessonPoint(); // LES.10: from the KP being run
    } else if (active->kind == ActiveKind::Review) {
        point = pickReviewKp(points(topic), active->kps, r); // REV.8
        active->kps.push_back(point);
    } else {
        topic = learner().quiz.open->topics[learner().quiz.open->answers.size()].topic; // QUIZ.19
        point = pickQuizKp(points(topic), r);                                              // QUIZ.15
        checkableFirst = true;
    }
    show(pickItem(topic, point, checkableFirst, r), topic, point, now);
    emit({{"type", "asked"}, {"task", nameOf(active->kind)}, {"topic", idOf(topic)}, {"item", active->item}}, now);
    active->stage = Stage::Question;
    return screen(now);
}

json Runtime::State::example(int point, Day now)
{
    active->stage = Stage::Example;
    active->point = point;
    active->item.clear();
    active->shownAt = now;
    return screen(now);
}

bool Runtime::State::hasExample(int point) const
{
    const json &kp = pointJson(active->topic, point);
    return kp.contains("example") || kp.contains("explanation");
}

json Runtime::State::answer(const json &input, Day now)
{
    if (!active)
        throw misuse("no task is open");
    if (active->stage == Stage::PlacementQuestion)
        return placementAnswer(input, now);
    if (active->kind == ActiveKind::Quiz && !active->finished && now >= active->deadline)
        return quizTimeUp(now); // QUIZ.23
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
        if (active->kind == ActiveKind::Quiz)
            return commit(now);
        active->stage = Stage::Feedback;
        return screen(now);
    }
    if (active->stage != Stage::Question)
        throw misuse("nothing to answer on this screen; proceed");
    if (input.value("showExample", false)) {
        if (active->kind != ActiveKind::Lesson || !hasExample(active->point))
            throw misuse("this question has no example to show");
        return example(active->point, now);
    }

    // LES.7: only right or wrong counts; a confidence, if sent, is accepted and ignored.
    const json &item = itemJson(active->itemTopic, active->item);
    Pending p;
    p.seconds = std::max(0.0, (now - active->shownAt) * SECONDS_PER_DAY); // XP.13
    if (!input.value("dontKnow", false)) {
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
    }
    active->pending = p;
    if (active->kind == ActiveKind::Quiz)
        return commit(now);
    active->stage = Stage::Feedback;
    return commit(now);
}

/** Makes the answer on screen count: records it, and ends the task when its rules say so. */
json Runtime::State::commit(Day now)
{
    Pending &p = *active->pending;
    p.committed = true;
    const PenaltyState before = learner().penalty;
    emit({{"type", "answered"}, {"task", nameOf(active->kind)}, {"topic", idOf(active->itemTopic)}, {"item", active->item},
          {"correct", p.correct}, {"seconds", p.seconds}, {"response", p.response}},
         now);
    ++active->answered;
    if (active->kind == ActiveKind::Quiz) {
        active->quizLog.push_back({{"topic", active->itemTopic}, {"item", active->item}, {"response", p.response},
                                   {"correct", p.correct}, {"seconds", p.seconds}});
        if (!learner().quiz.open) {
            finishQuiz(before, now); // QUIZ.22: ended at its last answer
            return screen(now);
        }
        return question(now);
    }
    const OpenTask &task = *learner().task;
    const bool ended = active->kind == ActiveKind::Lesson
                           ? replayLessonAttempt(points(active->topic), task.answers).verdict != RunVerdict::Continue
                           : replayReview(task.answers).verdict != RunVerdict::Continue;
    if (ended)
        finishTask(now);
    return screen(now);
}

/** Records the end of the open lesson attempt (LES.16-19) or review (REV.16-19), with its XP (XP.3). */
void Runtime::State::finishTask(Day now)
{
    const OpenTask task = *learner().task;
    const bool lesson = active->kind == ActiveKind::Lesson;
    const int kpCount = points(active->topic);
    bool passed = false;
    json outcome = {{"kind", nameOf(active->kind)}, {"topic", idOf(active->topic)}};
    if (lesson) {
        const LessonAttempt attempt = replayLessonAttempt(kpCount, task.answers);
        passed = attempt.verdict == RunVerdict::Pass;
        outcome["reach"] = passed ? 0 : attemptReach(attempt); // LES.19
    } else {
        passed = replayReview(task.answers).verdict == RunVerdict::Pass;
        if (active->remedial)
            outcome["remedial"] = true;
    }
    outcome["passed"] = passed;
    PenaltyState penalty = learner().penalty;
    const TaskXp xp = settleTaskXp(penalty, {lesson ? TaskKind::Lesson : TaskKind::Review,
                                             lesson ? lessonNominalXp(kpCount) : REVIEW_NOMINAL_XP, passed, task.answers, 0});
    json e = {{"type", "finished"}, {"xp", xp.award}, {"nominal", xp.nominal}, {"blownOff", xp.blownOff}, {"outcome", outcome}};
    if (xp.band)
        e["band"] = XP_BANDS[size_t(*xp.band)];
    emit(e, now);
    active->finished = true;
    active->passed = passed;
    active->xp = learner().xp.back().award;
}

/** Records the end of the quiz (QUIZ.22, QUIZ.23); the reducer ended it already or ends it now. */
void Runtime::State::finishQuiz(const PenaltyState &before, Day now)
{
    std::vector<TaskAnswer> answers;
    json logged = json::array();
    int right = 0;
    for (const json &q : active->quizLog) {
        logged.push_back({{"topic", idOf(q["topic"])}, {"correct", q["correct"]}});
        if (q.value("unanswered", false))
            continue;
        answers.push_back({q["correct"], q.value("seconds", 0.0)});
        right += q["correct"].get<bool>() ? 1 : 0;
    }
    const int questions = active->questions;
    PenaltyState penalty = before;
    const TaskXp xp = settleTaskXp(penalty, {TaskKind::Quiz, quizNominalXp(questions), quizPassed(right, questions), answers,
                                             questions - int(answers.size())});
    json outcome = {{"kind", "quiz"}, {"answers", logged}, {"timeUp", active->timeUp}};
    if (active->retake)
        outcome["retake"] = true;
    json e = {{"type", "finished"}, {"xp", xp.award}, {"nominal", xp.nominal}, {"blownOff", xp.blownOff}, {"outcome", outcome}};
    if (xp.band)
        e["band"] = XP_BANDS[size_t(*xp.band)];
    emit(e, now);
    active->finished = true;
    active->passed = true; // a quiz is never failed on screen; its score says how it went
    active->xp = learner().xp.empty() ? 0 : learner().xp.back().award;
    active->stage = Stage::Summary;
    active->item.clear();
}

/** The quiz's time is up (QUIZ.23): the questions not answered count as wrong. */
json Runtime::State::quizTimeUp(Day now)
{
    const PenaltyState before = learner().penalty;
    active->timeUp = true;
    if (const auto &open = learner().quiz.open)
        for (size_t first = active->quizLog.size(), i = first; i < open->topics.size(); ++i) {
            const bool onScreen = i == first && !active->item.empty();
            active->quizLog.push_back({{"topic", open->topics[i].topic}, {"item", onScreen ? active->item : ""},
                                       {"response", ""}, {"correct", false}, {"unanswered", true}});
        }
    finishQuiz(before, now);
    return screen(now);
}

json Runtime::State::proceed(Day now)
{
    if (!active || active->stage == Stage::Summary || active->stage == Stage::Placed) {
        active.reset();
        offerMenu(now);
        return screen(now);
    }
    const Stage stage = active->stage;
    if (stage == Stage::Question || stage == Stage::Selfrate || stage == Stage::PlacementQuestion) {
        if (active->kind == ActiveKind::Quiz && now >= active->deadline)
            return quizTimeUp(now);
        throw misuse("answer the question first");
    }
    // LES.2: each KP's worked example comes before its questions.
    if (stage == Stage::LessonIntro) {
        const int point = lessonPoint();
        return hasExample(point) ? example(point, now) : question(now);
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
    if (active->kind == ActiveKind::Lesson) {
        const int next = lessonPoint();
        if (next != active->point && hasExample(next))
            return example(next, now); // LES.15: the next KP, from its example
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
