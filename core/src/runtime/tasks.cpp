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
bool isReviewOffer(Offer o) { return o == Offer::Review || o == Offer::RemedialReview || o == Offer::EarlyReview; } // REV.3

json placementTask(bool refresher = false)
{
    if (refresher) // PLACE.36: one the learner asked for
        return {{"kind", "placement"}, {"title", "Refresher"}, {"refresher", true}};
    return {{"kind", "placement"}, {"title", "Placement test"}};
}

bool isExamOffer(Offer o)
{
    return o == Offer::Midterm || o == Offer::Final || o == Offer::MidtermRetake || o == Offer::FinalRetake;
}

ExamKind examKindOf(Offer o) { return o == Offer::Midterm || o == Offer::MidtermRetake ? ExamKind::Midterm : ExamKind::Final; }

bool isExamRetake(Offer o) { return o == Offer::MidtermRetake || o == Offer::FinalRetake; }

} // namespace

namespace detail {

const char *examName(ExamKind kind) { return kind == ExamKind::Midterm ? "midterm" : "final"; }

json windowJson(const std::optional<ExamWindow> &w)
{
    return w ? json{{"from", w->from}, {"until", w->until}} : json(nullptr);
}

} // namespace detail

namespace {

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
    if (p.diagnostic || p.diagnosticDue) // PLACE.5, PLACE.36, SEL.26: an added task
        tasks.push_back(placementTask(p.diagnostic && p.diagnostic->kind == DiagnosticKind::Refresher));
    const std::vector<QuizGraph> graphs = {QuizGraph{&graph(), p.scheduledAt, enrolledCourse(learner()).masteryFloor}};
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
            json j = {{"kind", "quiz"}, {"title", "Quiz"}, {"questions", questions}, {"minutes", seconds / 60},
                      {"xp", questions > 0 ? quizNominalXp(questions) : 0}}; // XP.7
            if (t.offer == Offer::Retake)
                j["retake"] = true;
            tasks.push_back(j);
            continue;
        }
        if (isExamOffer(t.offer)) {
            // QUIZ.40, QUIZ.41, QUIZ.45: its number of questions and time limit, never its topics
            // (QUIZ.42); QUIZ.43: shown outside its start window, but not startable there.
            const CourseExams &x = p.exams[size_t(t.topic)];
            const ExamKind kind = examKindOf(t.offer);
            int questions = 0;
            double perQuestion = p.quiz.secondsPerQuestion;
            if (isExamRetake(t.offer)) {
                const std::optional<PendingRetake> &r = kind == ExamKind::Midterm ? x.midtermRetake : x.finalRetake;
                questions = r ? int(retakeTopics(*r, graphs, now).size()) : 0; // QUIZ.27
                perQuestion = r ? r->secondsPerQuestion : perQuestion;
            } else {
                questions = examQuestionCount(graphs, examTopics(graphs, method->courses[size_t(t.topic)].topics, now));
            }
            const double seconds = questions * perQuestion; // QUIZ.42
            json j = {{"kind", "exam"},
                      {"exam", examName(kind)},
                      {"title", kind == ExamKind::Midterm ? "Midterm exam" : "Final exam"},
                      {"questions", questions},
                      {"minutes", seconds / 60},
                      {"xp", questions > 0 ? quizNominalXp(questions) : 0}, // XP.7
                      {"startable", examStartable(x, now)},
                      {"window", windowJson(x.settings.window)}};
            if (isExamRetake(t.offer))
                j["retake"] = true;
            tasks.push_back(j);
            continue;
        }
        if (t.offer == Offer::PracticeTest) {
            // QUIZ.48, QUIZ.49: its number of questions and time limit, never its topics; XP.7.
            const PracticeMark &mark = *method->courses[size_t(t.topic)].practice;
            const int questions =
                practiceQuestionCount(mark, int(practiceTopics(graphs, method->courses, t.topic, now).size()));
            tasks.push_back({{"kind", "practice"},
                             {"title", "Practice test"},
                             {"questions", questions},
                             {"minutes", practiceLimitSeconds(mark, questions) / 60},
                             {"xp", questions > 0 ? quizNominalXp(questions) : 0}});
            continue;
        }
        if (t.offer == Offer::Multistep) {
            // CONT.43, SEL.26: the one multistep on the menu, waiting or under way; XP.7: its nominal XP.
            const json &ms = multistepJson(t.topic);
            const int questions = int(ms["questions"].size());
            json j = {{"kind", "multistep"}, {"id", ms["id"]}, {"title", ms.value("title", "")},
                      {"questions", questions}, {"xp", quizNominalXp(questions)}, {"required", ms.value("required", false)}};
            if (p.multisteps.current && p.multisteps.current->started)
                j["answered"] = p.multisteps.current->answers.size(); // CONT.44: under way
            tasks.push_back(j);
            continue;
        }
        if (t.graph > 0) {
            // REP.7, SEL.8: a review of another graph, named with its course.
            const Other &o = others[size_t(t.graph - 1)];
            const State &b = *o.runtime->m;
            tasks.push_back({{"kind", "review"}, {"topic", b.idOf(t.topic)}, {"topicTitle", b.titleOf(t.topic)},
                             {"title", b.titleOf(t.topic)}, {"xp", REVIEW_NOMINAL_XP}, {"course", o.id},
                             {"courseTitle", o.title}}); // XP.6
            continue;
        }
        const bool lesson = isLessonOffer(t.offer);
        json j = {{"kind", lesson ? "lesson" : "review"}, {"topic", idOf(t.topic)}, {"topicTitle", titleOf(t.topic)},
                  {"title", titleOf(t.topic)},
                  {"xp", lesson ? lessonNominalXp(points(t.topic)) : REVIEW_NOMINAL_XP}}; // XP.4-6: the nominal XP
        if (t.offer == Offer::RemedialReview || t.offer == Offer::RemedialLesson)
            j["remedial"] = true; // REM.13, REM.17
        if (t.offer == Offer::EarlyReview)
            j["early"] = true; // SEL.30, REV.3
        tasks.push_back(j);
    }
    return tasks;
}

/** Records the menu when what it offers has changed since it was last recorded (SEL.22, SEL.26). */
void Runtime::State::offerMenu(Day now)
{
    if (asOther || elsewhere || !enrolled || (active && !active->finished))
        return;
    const Profile p = menuProfile(now);
    if (!sameMenu(p.menu, learner().menu))
        emit({{"type", "menu"}, {"tasks", menuJson(p, now)}}, now);
}

json Runtime::State::begin(const json &request, Day now)
{
    if (aside)
        throw misuse("go back from what is open first");
    if (elsewhere || (active && !active->finished && active->stage != Stage::Placed))
        throw misuse("a task is open; finish it first");
    if (!request.is_object())
        throw misuse("begin takes a task from the menu");
    active.reset();
    const std::string kind = request.value("kind", "");
    // PLACE.5: the only way into a course is the first diagnostic; the version-1 `start` is
    // not on the menu, so it is refused like any task that is not.
    if (kind == "placement") {
        if (!enrolled)
            emit({{"type", "enrolled"}, {"course", course.course.id}, {"contentVersion", course.pack["contentVersion"]},
                  {"seed", learnerSeed}},
                 now);
        if (!learner().diagnostic) {
            if (!learner().diagnosticDue)
                throw misuse("the learner is already placed");
            emit({{"type", "diagnostic-started"}, {"kind", "first"}, {"reassess", true}}, now); // PLACE.4, PLACE.5, PLACE.35
        }
        active = Active();
        active->kind = ActiveKind::Placement;
        active->answered = learner().diagnostic ? int(learner().diagnostic->answers.size()) : 0;
        active->refresher = learner().diagnostic && learner().diagnostic->kind == DiagnosticKind::Refresher; // PLACE.36
        return placementNext(now); // PLACE.33: a paused one goes on where it stopped
    }
    if (!enrolled)
        throw misuse("enrol first: begin the placement test");
    offerMenu(now);
    // REP.7: a task of another graph names its course; one without names this one.
    const std::string from = request.contains("course") && request["course"].is_string() ? request["course"].get<std::string>()
                                                                                         : course.course.id;
    const auto topicMatches = [&](const MenuTask &t) {
        if (t.graph == 0)
            return from == course.course.id && idOf(t.topic) == request.value("topic", "");
        const Other &o = others[size_t(t.graph - 1)];
        return from == o.id && o.runtime->m->idOf(t.topic) == request.value("topic", "");
    };
    std::optional<MenuTask> chosen;
    for (const MenuTask &t : shownTasks(learner().menu)) {
        const bool examMatch = isExamOffer(t.offer) &&
                               request.value("exam", examName(examKindOf(t.offer))) == examName(examKindOf(t.offer)) &&
                               request.value("retake", isExamRetake(t.offer)) == isExamRetake(t.offer);
        const bool match = kind == "quiz" ? (t.offer == Offer::Quiz || t.offer == Offer::Retake)
                         : kind == "exam" ? examMatch
                         : kind == "practice" ? t.offer == Offer::PracticeTest
                         : kind == "lesson" ? isLessonOffer(t.offer) && topicMatches(t)
                         : kind == "review" ? isReviewOffer(t.offer) && topicMatches(t)
                         : kind == "multistep" ? t.offer == Offer::Multistep
                                            : false;
        if (match && !chosen)
            chosen = t;
    }
    if (!chosen)
        throw misuse("that task is not on the menu");
    if (chosen->graph > 0)
        return beginElsewhere(chosen->graph - 1, chosen->topic, now); // REP.7: run and recorded in its own graph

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
    if (kind == "multistep") {
        const MultistepRun &run = *learner().multisteps.current;
        if (run.started) {
            rebuildActive(now); // CONT.44: one under way goes on where it stopped
            return screen(now);
        }
        // CONT.44: begun on its context, then every question in order.
        emit({{"type", "started"}, {"task", "multistep"}, {"multistep", multistepJson(run.multistep)["id"]}}, now);
        active->kind = ActiveKind::Multistep;
        active->multistep = run.multistep;
        active->questions = int(multistepJson(run.multistep)["questions"].size());
        active->stage = Stage::MultistepContext;
        return screen(now);
    }
    if (kind == "review") {
        active->kind = ActiveKind::Review;
        active->topic = chosen->topic;
        active->remedial = chosen->offer == Offer::RemedialReview;
        active->early = chosen->offer == Offer::EarlyReview; // REV.3: run by the same rules (REV.4)
        json started = {{"type", "started"}, {"task", "review"}, {"topic", idOf(chosen->topic)}, {"remedial", active->remedial}};
        if (active->early)
            started["early"] = true;
        emit(started, now);
        return question(now);
    }
    // QUIZ.9, QUIZ.27, QUIZ.42, QUIZ.49: the topics are drawn from the seed in its `started` event.
    const bool exam = isExamOffer(chosen->offer);
    const bool practice = chosen->offer == Offer::PracticeTest;
    const bool retake = exam ? isExamRetake(chosen->offer) : chosen->offer == Offer::Retake;
    if (exam && !examStartable(learner().exams[size_t(chosen->topic)], now)) {
        active.reset();
        throw misuse("the exam cannot be started outside its start window"); // QUIZ.43
    }
    const std::uint32_t quizSeed = std::uint32_t(rng("quiz:" + std::to_string(learner().xp.size())).intBelow(std::int64_t(1) << 32));
    json started = {{"type", "started"}, {"task", "quiz"}, {"retake", retake}, {"seed", quizSeed}};
    if (exam)
        started["exam"] = examName(examKindOf(chosen->offer)); // QUIZ.51: run in the one assessment slot
    if (practice)
        started["practice"] = true; // QUIZ.49, QUIZ.51
    emit(started, now);
    if (!learner().quiz.open) {
        active.reset(); // QUIZ.52: nothing to ask, so it left the menu unrun
        return screen(now);
    }
    active->kind = ActiveKind::Quiz;
    active->retake = retake;
    if (exam)
        active->exam = examName(examKindOf(chosen->offer));
    active->practice = practice;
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
    if (active->kind == ActiveKind::Lesson) {
        point = lessonPoint(); // LES.10: from the KP being run
    } else if (active->kind == ActiveKind::Review) {
        point = pickReviewKp(points(topic), active->kps, r); // REV.8
        active->kps.push_back(point);
    } else {
        topic = learner().quiz.open->topics[learner().quiz.open->answers.size()].topic; // QUIZ.19
        point = pickQuizKp(points(topic), r);                                              // QUIZ.15
    }
    ask(topic, point, r, now);
    active->stage = Stage::Question;
    return screen(now);
}

/** Shows a served item of `point` (CONT.38) and records it as asked (LES.26). */
void Runtime::State::ask(int topic, int point, Rng &r, Day now)
{
    show(pickItem(topic, point, r), topic, point, now);
    emit({{"type", "asked"}, {"task", nameOf(active->kind)}, {"topic", idOf(topic)}, {"item", active->item}}, now);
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
    if (elsewhere)
        return otherStep(otherState(*elsewhere).answer(input, now), now); // REP.7
    if (asksAside(input))
        return lookAside(input, now); // LES.9, LES.27, LES.28
    if (aside)
        throw misuse("go back from what is open beside the task first");
    if (!active)
        throw misuse("no task is open");
    if (active->stage == Stage::PlacementQuestion)
        return placementAnswer(input, now);
    if (active->kind == ActiveKind::Quiz && !active->finished && now >= active->deadline)
        return quizTimeUp(now); // QUIZ.23
    if (active->stage != Stage::Question)
        throw misuse("nothing to answer on this screen; proceed");
    // LES.9, REV.9, QUIZ.19: only the diagnostic has "I don't know"; nothing is marked.
    if (input.value("dontKnow", false))
        return withIssue(screen(now), "there is no \"I don't know\" here: give your best answer");

    // LES.7: only right or wrong counts; a confidence, if sent, is accepted and ignored.
    Pending p;
    p.seconds = std::max(0.0, (now - active->shownAt) * SECONDS_PER_DAY); // XP.13
    // CONT.38: every item served is graded by the engine, so the answer counts as given.
    Checked c;
    switch (readAnswer(input, c)) {
    case Reading::Issue:
        return withIssue(screen(now), c.issue);
    case Reading::NextPart:
        return screen(now); // CONT.27: the next part; nothing counts until the question ends
    case Reading::Whole:
        break;
    }
    p.correct = c.correct;
    p.response = c.response;
    p.note = c.correct ? "" : c.note; // CONT.41: only a wrong answer gets a note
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
    json answered = {{"type", "answered"}, {"task", nameOf(active->kind)}, {"topic", idOf(active->itemTopic)},
                     {"item", active->item},   {"correct", p.correct},      {"seconds", p.seconds},
                     {"response", p.response}};
    if (!p.note.empty())
        answered["misconception"] = p.note; // CONT.41: the note shown, for reading
    if (active->kind == ActiveKind::Multistep)
        answered["multistep"] = multistepJson(active->multistep)["id"];
    emit(answered, now);
    ++active->answered;
    if (active->kind == ActiveKind::Multistep) {
        active->quizLog.push_back({{"topic", active->itemTopic}, {"item", active->item}, {"response", p.response},
                                   {"correct", p.correct}, {"seconds", p.seconds}});
        if (!p.note.empty())
            active->quizLog.back()["misconception"] = p.note;
        if (!learner().multisteps.current)
            finishMultistepRun(before, now); // CONT.45: ended and applied at its last answer
        return screen(now);
    }
    if (active->kind == ActiveKind::Quiz) {
        active->quizLog.push_back({{"topic", active->itemTopic}, {"item", active->item}, {"response", p.response},
                                   {"correct", p.correct}, {"seconds", p.seconds}});
        if (!p.note.empty())
            active->quizLog.back()["misconception"] = p.note; // CONT.41: shown at the quiz's end (QUIZ.20)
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
        if (active->early)
            outcome["early"] = true; // REV.3, REV.21: priced as an early event by the schedule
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
    active->band = xp.band ? XP_BANDS[size_t(*xp.band)] : "";
    active->blownOff = xp.blownOff;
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
    const bool exam = !active->exam.empty();
    // QUIZ.24; QUIZ.44: an exam's own line; QUIZ.50: a practice test has none, and XP.10 reads it
    // as passed at the quiz line. XP.7, XP.10: priced and banded alike.
    const bool passed = exam ? examPassed(right, questions) : quizPassed(right, questions);
    const TaskKind kind = exam ? TaskKind::Exam : active->practice ? TaskKind::PracticeTest : TaskKind::Quiz;
    PenaltyState penalty = before;
    const TaskXp xp = settleTaskXp(penalty, {kind, quizNominalXp(questions), passed, answers, questions - int(answers.size())});
    json outcome = {{"kind", "quiz"}, {"answers", logged}, {"timeUp", active->timeUp}};
    if (active->retake)
        outcome["retake"] = true;
    if (exam)
        outcome["exam"] = active->exam;
    if (active->practice)
        outcome["practice"] = true; // QUIZ.49
    json e = {{"type", "finished"}, {"xp", xp.award}, {"nominal", xp.nominal}, {"blownOff", xp.blownOff}, {"outcome", outcome}};
    if (xp.band)
        e["band"] = XP_BANDS[size_t(*xp.band)];
    emit(e, now);
    active->finished = true;
    active->passed = passed || active->practice; // QUIZ.50: no pass or fail, nothing to take again
    active->xp = learner().xp.empty() ? 0 : learner().xp.back().award;
    active->band = xp.band ? XP_BANDS[size_t(*xp.band)] : "";
    active->blownOff = xp.blownOff;
    active->stage = Stage::Summary;
    active->item.clear();
}

/**
 * Records the end of the multistep (CONT.45-47, CONT.52), which the reducer ended at its last
 * answer: its result for reading, and its XP as a quiz's (CONT.47).
 */
void Runtime::State::finishMultistepRun(const PenaltyState &before, Day now)
{
    std::vector<TaskAnswer> answers;
    json logged = json::array();
    int right = 0;
    for (const json &q : active->quizLog) {
        logged.push_back({{"topic", idOf(q["topic"])}, {"item", q["item"]}, {"correct", q["correct"]}});
        answers.push_back({q["correct"], q.value("seconds", 0.0)});
        right += q["correct"].get<bool>() ? 1 : 0;
    }
    const int questions = active->questions;
    const bool passed = multistepPassed(right, questions); // CONT.46
    PenaltyState penalty = before;
    const TaskXp xp = settleTaskXp(penalty, {TaskKind::Multistep, quizNominalXp(questions), passed, answers, 0});
    const json &ms = multistepJson(active->multistep);
    json outcome = {{"kind", "multistep"}, {"multistep", ms["id"]}, {"passed", passed}, {"right", right},
                    {"questions", questions}, {"required", ms.value("required", false)}, {"answers", logged}};
    json e = {{"type", "finished"}, {"xp", xp.award}, {"nominal", xp.nominal}, {"blownOff", xp.blownOff}, {"outcome", outcome}};
    if (xp.band)
        e["band"] = XP_BANDS[size_t(*xp.band)];
    emit(e, now);
    active->finished = true;
    active->passed = passed;
    active->xp = learner().xp.empty() ? 0 : learner().xp.back().award;
    active->band = xp.band ? XP_BANDS[size_t(*xp.band)] : "";
    active->blownOff = xp.blownOff;
}

/** Puts the multistep's next question in front of the learner (CONT.44), and records it. */
json Runtime::State::multistepQuestion(Day now)
{
    const json &q = multistepJson(active->multistep)["questions"][size_t(active->answered)];
    const int topic = indexOf(q["topic"]);
    active->topic = topic; // the lesson it opens for reference (REV.10)
    show(q, topic, active->answered, now);
    emit({{"type", "asked"}, {"task", "multistep"}, {"multistep", multistepJson(active->multistep)["id"]},
          {"topic", idOf(topic)}, {"item", active->item}},
         now);
    active->stage = Stage::Question;
    return screen(now);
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
    if (elsewhere)
        return otherStep(otherState(*elsewhere).proceed(now), now); // REP.7
    if (aside) {
        aside.reset(); // back to the screen under it, as it was (LES.9, LES.27)
        return screen(now);
    }
    if (!active || active->stage == Stage::Summary || active->stage == Stage::Placed) {
        active.reset();
        offerMenu(now);
        return screen(now);
    }
    const Stage stage = active->stage;
    if (stage == Stage::Question || stage == Stage::PlacementQuestion) {
        if (active->kind == ActiveKind::Quiz && now >= active->deadline)
            return quizTimeUp(now);
        throw misuse("answer the question first");
    }
    // LES.2: each KP's worked example comes before its questions.
    if (stage == Stage::MultistepContext)
        return multistepQuestion(now); // CONT.44: from its context to its first question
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
    if (active->kind == ActiveKind::Multistep)
        return multistepQuestion(now);
    if (active->kind == ActiveKind::Lesson) {
        const int next = lessonPoint();
        if (next != active->point && hasExample(next))
            return example(next, now); // LES.15: the next KP, from its example
    }
    return question(now);
}

} // namespace omalearn
