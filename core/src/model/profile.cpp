#include "omalearn/profile.h"

#include "omalearn/rng.h"

#include <algorithm>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>

namespace omalearn {
namespace {

using Index = std::size_t;

void checkTopic(const Profile &s, int topic)
{
    if (topic < 0 || topic >= s.course->graph.size())
        throw std::invalid_argument("apply: no such topic");
}

/** The learner's speed now, read after the task's answers are counted (SPEED.17, SPEED.18). */
SpeedOf speedOf(Profile &s)
{
    return [&s](int t) { return topicSpeed(s.course->graph, s.speed, t, std::nullopt); };
}

/** The same without changing the learner, for predictions (SEL.10): each read on a copy. */
SpeedOf predictedSpeedOf(const Profile &s)
{
    return [course = s.course, speed = s.speed](int t) {
        SpeedState copy = speed;
        return topicSpeed(course->graph, copy, t, std::nullopt);
    };
}

std::vector<QuizGraph> quizGraphs(const Profile &s)
{
    return {QuizGraph{&s.course->graph, s.scheduledAt, enrolledCourse(s).masteryFloor}};
}

/** Course `course`'s topics off its mastery floor, each once, in topic order (XP.27, GRAPH.33). */
std::vector<int> taughtTopics(const Profile &s, int course)
{
    const Graph &graph = s.course->graph;
    const GraphCourse &c = s.course->courses[Index(course)];
    const std::vector<bool> floor = learnedTopics(graph, std::vector<bool>(Index(graph.size()), false), c.masteryFloor);
    std::vector<bool> in(Index(graph.size()), false);
    for (int t : c.topics)
        in[Index(t)] = !floor[Index(t)];
    std::vector<int> out;
    for (int t = 0; t < graph.size(); t++)
        if (in[Index(t)])
            out.push_back(t);
    return out;
}

/** Course `course`'s required multisteps: the first course's (CONT.49), none for the others. */
std::pair<int, int> requiredMultistepCounts(const Profile &s, int course)
{
    if (course != 0)
        return {0, 0};
    return {passedRequiredMultisteps(s.course->multisteps, s.multisteps), requiredMultisteps(s.course->multisteps)};
}

/** Every topic of course `course` learned and every required multistep passed (GRAPH.37, CONT.49). */
bool courseDone(const Profile &s, int course)
{
    const std::vector<bool> learned =
        learnedTopics(s.course->graph, creditedTopics(s), s.course->courses[Index(course)].masteryFloor);
    const auto [passed, required] = requiredMultistepCounts(s, course);
    return passed >= required && isCourseComplete(s.course->courses[Index(course)], learned);
}

/** `topics` had a passed repetition event (REP.13): counted by every course whose review period runs (QUIZ.41). */
void notePassedEvents(Profile &s, const std::vector<int> &topics)
{
    for (CourseExams &x : s.exams)
        notePassed(x, topics);
}

/** A passed source event on `topic` and the implicit events it sent, passed too (FIRE.14). */
std::vector<int> passedTopics(int topic, const std::vector<ImplicitEvent> &implicit)
{
    std::vector<int> out = {topic};
    for (const ImplicitEvent &e : implicit)
        out.push_back(e.topic);
    return out;
}

/** Whether an exam of `kind` of `course` is in progress (QUIZ.40, QUIZ.41). */
bool examOpen(const Profile &s, int course, ExamKind kind)
{
    return s.quiz.open && s.quiz.open->exam == kind && s.quiz.open->course == course;
}

/**
 * Course exams at `at`: the enrolled course's progress spends the markers it reaches and may make
 * a midterm due (QUIZ.40); every course's review period is kept in step and its final may become
 * due (SEL.31, QUIZ.41, QUIZ.46).
 */
void syncExams(Profile &s, Day at)
{
    for (int c = 0; c < int(s.exams.size()); c++) {
        CourseExams &x = s.exams[Index(c)];
        if (c == s.enrolled && !x.settings.midterms.empty())
            reachMarkers(x, courseProgressOf(s, c), examOpen(s, c, ExamKind::Midterm));
        if (!x.settings.finalOn && !x.reviewStart && !x.finalWaiting && !x.finalRetake)
            continue;
        syncReviewPeriod(x, courseDone(s, c), taughtTopics(s, c), examOpen(s, c, ExamKind::Final), s.course->graph.size(),
                         at);
    }
}

/** Counts one task's answers on its topic for speed, before its event (SPEED.7, SPEED.18). */
void countAnswers(Profile &s, int topic, TaskKind kind, const std::vector<TaskAnswer> &answers)
{
    for (const TaskAnswer &a : answers)
        countAnswer(s.course->graph, s.course->weights, s.speed, topic, kind, a.correct);
}

/** Settles a finished task's XP (XP.3) and counts it on the quiz clocks (QUIZ.6, QUIZ.8). */
void earnXp(Profile &s, const FinishedTask &task, Day at)
{
    const TaskXp xp = settleTaskXp(s.penalty, task);
    s.xp.push_back({at, xp.award, task.kind == TaskKind::Lesson});
    countQuizXp(s.quiz, task.kind, xp.award);
    countMultistepXp(s.multisteps, xp.award); // CONT.35, XP.23
    countPracticeXp(s.practice, task.kind, xp.award); // QUIZ.48, XP.23
}

/** Keeps a version-1 task's recorded XP award (XP.22) and counts it on the quiz clocks (QUIZ.6, QUIZ.8). */
void keepXp(Profile &s, TaskKind kind, int award, Day at)
{
    s.xp.push_back({at, award, kind == TaskKind::Lesson});
    countQuizXp(s.quiz, kind, award);
    countMultistepXp(s.multisteps, award); // CONT.35, XP.23
    countPracticeXp(s.practice, kind, award); // QUIZ.48, XP.23
}

/** Right answers and questions over a recorded task's answers, which must not be empty (REP.12). */
std::pair<int, int> recordedCounts(const std::vector<TaskAnswer> &answers)
{
    if (answers.empty())
        throw std::invalid_argument("apply: a recorded task needs its answers");
    int correct = 0;
    for (const TaskAnswer &a : answers)
        correct += a.correct ? 1 : 0;
    return {correct, int(answers.size())};
}

/** Ends the open task when a finished task is on its kind and topic. */
void closeTask(Profile &s, TaskKind kind, int topic)
{
    if (s.task && s.task->kind == kind && s.task->topic == topic)
        s.task.reset();
}

/** Takes the finished or started task off the kept menu (SEL.22); `graph` 0 is this graph, others as `MenuTask::graph`. */
void takeOffMenu(Menu &menu, const std::vector<Offer> &offers, std::optional<int> topic, int graph = 0)
{
    const auto done = [&](const MenuTask &t) {
        return std::find(offers.begin(), offers.end(), t.offer) != offers.end() && (!topic || t.topic == *topic) &&
               t.graph == graph;
    };
    std::erase_if(menu.added, done);
    std::erase_if(menu.lessons, done);
    std::erase_if(menu.reviews, done);
}

/**
 * Brings the schedule start times in line with the schedules after an event at `at`: a schedule
 * made now began now (REP.5, QUIZ.10); a topic that lost its schedule drops its open remedial
 * review, which no longer holds back a waiting lesson or the retake (REM.31, REM.15, QUIZ.28).
 */
void syncSchedules(Profile &s, Day at)
{
    for (int t = 0; t < s.course->graph.size(); t++) {
        std::optional<Day> &began = s.scheduledAt[Index(t)];
        const bool has = s.schedules[Index(t)].has_value();
        if (has && !began)
            began = at;
        if (!has && began) {
            began.reset();
            dropRemedialReview(s.remediation, t);
            remedialReviewDone(s.quiz, {0, t});
            for (CourseExams &x : s.exams)
                examReviewDone(x, {0, t}); // QUIZ.45 by QUIZ.28
        }
    }
}

/**
 * Ends the exam in progress at `end` (QUIZ.22, QUIZ.23, QUIZ.43): its answers feed the learner as
 * a quiz's do (QUIZ.51), its misses get remedial reviews (QUIZ.44, REV.27), and it is priced as a
 * quiz (XP.7) and banded on its own pass line (XP.10). It is no review for SEL.19 (QUIZ.51).
 */
void endExam(Profile &s, Day end)
{
    const ProfileCourse &c = *s.course;
    const OpenQuiz &open = *s.quiz.open;
    const std::vector<GradedQuestion> graded = gradeQuiz(open);
    std::vector<TaskAnswer> answers;
    for (Index i = 0; i < open.answers.size(); i++)
        answers.push_back({open.answers[i].correct, i < s.quizSeconds.size() ? s.quizSeconds[i] : 0});
    const int unanswered = int(open.topics.size() - open.answers.size());
    const int nominal = quizNominalXp(int(open.topics.size()));
    const Index course = Index(open.course);

    countQuizAnswers(c.graph, c.weights, s.speed, graded, 0); // QUIZ.51, SPEED.7
    const QuizEvents events = applyQuizEvents(c.graph, c.weights, s.schedules, s.conditional, graded, 0, speedOf(s));
    notePassedEvents(s, events.passed); // QUIZ.41
    std::vector<QuizTopic> remedial;
    for (int t : events.remedial)
        remedial.push_back({0, t});
    const QuizResult result = finishExam(s.quiz, s.exams[course], end, remedial);
    for (int t : events.remedial)
        addRemedialReview(s.remediation, t, false); // QUIZ.44, REV.27, REM.13
    s.quizSeconds.clear();
    earnXp(s, {TaskKind::Exam, nominal, result.passed, answers, unanswered}, end);
    syncSchedules(s, end);
}

/**
 * Ends the practice test in progress at `end` (QUIZ.22, QUIZ.23, QUIZ.49): its answers feed the
 * learner as a quiz's do (QUIZ.51), its misses get remedial reviews (QUIZ.50, REV.27), its
 * estimated score becomes the course's latest (QUIZ.50), and it is priced as a quiz (XP.7) and
 * banded as passed at the quiz line (XP.10). It is no review for SEL.19 (QUIZ.51).
 */
void endPractice(Profile &s, Day end)
{
    const ProfileCourse &c = *s.course;
    const OpenQuiz &open = *s.quiz.open;
    const std::vector<GradedQuestion> graded = gradeQuiz(open);
    std::vector<TaskAnswer> answers;
    for (Index i = 0; i < open.answers.size(); i++)
        answers.push_back({open.answers[i].correct, i < s.quizSeconds.size() ? s.quizSeconds[i] : 0});
    const int unanswered = int(open.topics.size() - open.answers.size());
    const int nominal = quizNominalXp(int(open.topics.size()));
    const Index course = Index(open.course);

    countQuizAnswers(c.graph, c.weights, s.speed, graded, 0); // QUIZ.51, SPEED.7
    const QuizEvents events = applyQuizEvents(c.graph, c.weights, s.schedules, s.conditional, graded, 0, speedOf(s));
    notePassedEvents(s, events.passed); // QUIZ.41
    const QuizResult result = finishPracticeTest(s.quiz, s.practice, c.courses[course].practice);
    for (int t : events.remedial)
        addRemedialReview(s.remediation, t, false); // QUIZ.50, REV.27, REM.13
    s.quizSeconds.clear();
    earnXp(s, {TaskKind::PracticeTest, nominal, result.passed, answers, unanswered}, end);
    syncSchedules(s, end);
}

/** Ends the open quiz at `end` (QUIZ.22, QUIZ.23) and applies what its answers feed (QUIZ.26-34). */
void endQuiz(Profile &s, Day end, std::optional<int> recordedXp = std::nullopt)
{
    if (s.quiz.open->exam) {
        endExam(s, end);
        return;
    }
    if (s.quiz.open->practice) {
        endPractice(s, end);
        return;
    }
    const ProfileCourse &c = *s.course;
    const OpenQuiz &open = *s.quiz.open;
    const std::vector<GradedQuestion> graded = gradeQuiz(open);
    std::vector<TaskAnswer> answers;
    for (Index i = 0; i < open.answers.size(); i++)
        answers.push_back({open.answers[i].correct, i < s.quizSeconds.size() ? s.quizSeconds[i] : 0});
    const int unanswered = int(open.topics.size() - open.answers.size());
    const int nominal = quizNominalXp(int(open.topics.size()));

    // QUIZ.31, QUIZ.34: every answer counted for speed before any event; then the events in
    // answer order with their flow and conditional credit (QUIZ.32, QUIZ.33).
    countQuizAnswers(c.graph, c.weights, s.speed, graded, 0);
    const QuizEvents events = applyQuizEvents(c.graph, c.weights, s.schedules, s.conditional, graded, 0, speedOf(s));
    notePassedEvents(s, events.passed); // QUIZ.41
    std::vector<QuizTopic> remedial;
    for (int t : events.remedial)
        remedial.push_back({0, t});
    const QuizResult result = finishQuiz(s.quiz, end, remedial);
    for (int t : events.remedial)
        addRemedialReview(s.remediation, t, false); // QUIZ.26, REV.27, REM.13
    s.quizSeconds.clear();

    if (recordedXp) {
        keepXp(s, TaskKind::Quiz, *recordedXp, end);
    } else {
        FinishedTask task{TaskKind::Quiz, nominal, result.passed, answers, unanswered};
        earnXp(s, task, end);
    }
    s.reviewsSinceLesson = reviewsSinceLesson(s.reviewsSinceLesson, TaskKind::Quiz);
    syncSchedules(s, end);
}

/**
 * What the engine does whenever it is asked about the learner at `now`: an open quiz past its
 * limit ends as of the limit (QUIZ.23); a due quiz is added at once (QUIZ.6, QUIZ.7, QUIZ.29); a
 * waiting quiz or offered retake with nothing to ask leaves the menu (QUIZ.52).
 */
void settle(Profile &s, Day now)
{
    if (s.quiz.open)
        if (const std::optional<Day> end = quizEnd(*s.quiz.open, now))
            endQuiz(s, *end);
    const std::vector<QuizGraph> graphs = quizGraphs(s);
    if (isQuizDue(s.quiz, int(eligibleTopics(graphs, now).size())))
        addQuiz(s.quiz);
    withdrawUnaskable(s.quiz, graphs, now);
    addDueMultistep(s.course->multisteps, s.multisteps, learnedNow(s)); // CONT.35, CONT.43
    syncExams(s, now); // QUIZ.40, QUIZ.41, SEL.31
    // QUIZ.47, QUIZ.48: the enrolled course's practice test, one at a time.
    addDuePracticeTest(s.practice, enrolledCourse(s).practice.has_value(), s.quiz.open && s.quiz.open->practice);
}

void finishLessonEvent(Profile &s, const LessonFinished &e)
{
    checkTopic(s, e.topic);
    const ProfileCourse &c = *s.course;
    const int kpCount = int(c.graph.topics[Index(e.topic)].knowledgePoints.size());
    LessonAttempt attempt;
    if (e.recorded) {
        // A version-1 attempt keeps its recorded pass or fail and the KP it stopped at (its reach,
        // LES.19); q is still right answers over questions (REP.12).
        std::tie(attempt.correct, attempt.asked) = recordedCounts(e.answers);
        attempt.verdict = e.recorded->passed ? RunVerdict::Pass : RunVerdict::Fail;
        attempt.kp = e.recorded->passed ? kpCount - 1 : std::clamp(e.recorded->stuckAt, 0, kpCount - 1);
    } else {
        attempt = replayLessonAttempt(kpCount, e.answers);
    }
    if (attempt.verdict == RunVerdict::Continue)
        throw std::invalid_argument("apply: the lesson attempt has not ended"); // LES.22
    const bool passed = attempt.verdict == RunVerdict::Pass;

    countAnswers(s, e.topic, TaskKind::Lesson, e.answers);
    // REM.4-20: a pass ends the wait; a failure waits, a plateau brings remedial reviews.
    finishLesson(c.graph, s.remediation, e.topic, attempt, e.at, s.schedules, enrolledCourse(s).masteryFloor);
    if (passed) {
        // REP.6, REM.19, FIRE.1-28: the event creates or moves the schedule and sends its flow.
        const std::vector<ImplicitEvent> implicit =
            applySourceEvent(c.weights, s.schedules, {e.topic, TaskKind::Lesson, *lessonEvent(attempt, e.at)}, speedOf(s));
        notePassedEvents(s, passedTopics(e.topic, implicit)); // QUIZ.41
        s.lessonPassedAt[Index(e.topic)] = e.at;
    } else {
        // PLACE.28, PLACE.29: a failure on each key prerequisite of the failed KP (FIRE.11: no event).
        for (int key : lessonFailureTopics(c.graph, e.topic, attempt.kp))
            conditionalOutcome(c.graph, s.schedules, s.conditional, key, false);
    }

    if (e.recorded)
        keepXp(s, TaskKind::Lesson, e.recorded->xp, e.at);
    else
        earnXp(s, {TaskKind::Lesson, lessonNominalXp(kpCount), passed, e.answers, 0}, e.at);
    s.reviewsSinceLesson = reviewsSinceLesson(s.reviewsSinceLesson, TaskKind::Lesson);
    closeTask(s, TaskKind::Lesson, e.topic);
    takeOffMenu(s.menu, {Offer::Lesson, Offer::ReturnedLesson, Offer::RemedialLesson}, e.topic);
    syncSchedules(s, e.at);
}

void finishReviewEvent(Profile &s, const ReviewFinished &e)
{
    checkTopic(s, e.topic);
    const ProfileCourse &c = *s.course;
    if (!s.schedules[Index(e.topic)]) {
        if (!e.recorded)
            throw std::invalid_argument("apply: a review needs a schedule"); // REV.1
        // A version-1 review on a topic the rebuilt schedules do not hold: nothing to review,
        // so only its answers (for speed) and its recorded award stay.
        recordedCounts(e.answers);
        countAnswers(s, e.topic, TaskKind::Review, e.answers);
        keepXp(s, TaskKind::Review, e.recorded->xp, e.at);
        s.reviewsSinceLesson = reviewsSinceLesson(s.reviewsSinceLesson, TaskKind::Review);
        closeTask(s, TaskKind::Review, e.topic);
        return;
    }
    ReviewRun run;
    if (e.recorded) {
        // A version-1 review keeps its recorded pass or fail; q from its answers (REV.19).
        std::tie(run.correct, run.asked) = recordedCounts(e.answers);
        run.verdict = e.recorded->passed ? RunVerdict::Pass : RunVerdict::Fail;
    } else {
        run = replayReview(e.answers);
    }
    if (run.verdict == RunVerdict::Continue)
        throw std::invalid_argument("apply: the review has not ended"); // REV.22
    const bool passed = run.verdict == RunVerdict::Pass;

    // REM.14, REV.19, SPEED.18: answers counted, then the one event with its flow.
    countAnswers(s, e.topic, TaskKind::Review, e.answers);
    const std::vector<ImplicitEvent> implicit =
        applySourceEvent(c.weights, s.schedules, {e.topic, TaskKind::Review, *reviewEvent(run, e.at)}, speedOf(s));
    if (passed)
        notePassedEvents(s, passedTopics(e.topic, implicit)); // QUIZ.41
    // PLACE.28-30: then its effect on conditional credit.
    conditionalOutcome(c.graph, s.schedules, s.conditional, e.topic, passed);
    if (!passed)
        s.reviewFailedAt[Index(e.topic)] = e.at; // SEL.9, REV.23
    // REM.13, REM.15, REM.16: any review on the topic ends its remedial review; a failed one that
    // serves a plateau then takes the credit. QUIZ.28: the retake no longer waits for it.
    if (finishReview(s.remediation, e.topic, passed)) {
        std::vector<bool> credited = creditedTopics(s);
        removeCredit(s.schedules, credited, e.topic);
    }
    remedialReviewDone(s.quiz, {0, e.topic});
    for (CourseExams &x : s.exams)
        examReviewDone(x, {0, e.topic}); // QUIZ.45 by QUIZ.28

    if (e.recorded)
        keepXp(s, TaskKind::Review, e.recorded->xp, e.at);
    else
        earnXp(s, {TaskKind::Review, REVIEW_NOMINAL_XP, passed, e.answers, 0}, e.at);
    s.reviewsSinceLesson = reviewsSinceLesson(s.reviewsSinceLesson, TaskKind::Review);
    closeTask(s, TaskKind::Review, e.topic);
    takeOffMenu(s.menu, {Offer::Review, Offer::RemedialReview, Offer::EarlyReview}, e.topic);
    syncSchedules(s, e.at);
}

/**
 * Ends the open diagnostic at `at` (PLACE.12): its credits (PLACE.21, PLACE.22; a refresher's by
 * PLACE.37) and its XP (XP.8).
 */
void endDiagnostic(Profile &s, Day at)
{
    const ProfileCourse &c = *s.course;
    const OpenDiagnostic &d = *s.diagnostic;
    const std::vector<double> balances = diagnosticBalances(c.graph, c.weights, d.scope, d.answers);
    if (d.kind == DiagnosticKind::Refresher) {
        // PLACE.37: each scope topic averaged with the reps it holds now; credit replaced, or
        // removed (schedule and mark, as PLACE.29) at 0 or below. No flow.
        for (const RefresherResult &r : refresherResults(d.scope, balances, s.schedules, at)) {
            s.schedules[Index(r.topic)] = r.credited ? std::optional<Schedule>(r.schedule) : std::nullopt;
            s.conditional[Index(r.topic)] = r.conditional;
        }
    } else {
        for (const PlacementCredit &credit : diagnosticCredits(d.scope, balances, at)) {
            s.schedules[Index(credit.topic)] = credit.schedule;
            s.conditional[Index(credit.topic)] = credit.conditional;
        }
    }
    FinishedTask task{TaskKind::Diagnostic, 0, false, {}, 0};
    for (const DiagnosticAnswer &a : d.answers) // XP.8: every answer given, a re-assessment's too
        task.answers.push_back({a.right && !a.dontKnow, a.seconds});
    earnXp(s, task, at);
    // PLACE.31: the standing answers (PLACE.35) are kept for later checks; a course's first
    // finished diagnostic marks where its answers begin.
    std::optional<std::size_t> &from = s.diagnosedFrom[Index(s.enrolled)];
    if (!from)
        from = s.diagnosticAnswers.size();
    const std::vector<DiagnosticAnswer> standing = standingAnswers(d.answers);
    s.diagnosticAnswers.insert(s.diagnosticAnswers.end(), standing.begin(), standing.end());
    s.diagnostic.reset();
    s.diagnosticDue = false;
    syncSchedules(s, at);
}

OpenDiagnostic newDiagnostic(const Profile &s, DiagnosticKind kind = DiagnosticKind::First);

void startDiagnostic(Profile &s, const DiagnosticStarted &e)
{
    // One diagnostic at a time. PLACE.5: the owed first diagnostic; PLACE.36: a refresher, only
    // while none is owed. Supplemental diagnostics (PLACE.32) are not run yet.
    if (s.diagnostic || e.kind == DiagnosticKind::Supplemental)
        return;
    if (e.kind == DiagnosticKind::First ? !s.diagnosticDue : s.diagnosticDue)
        return;
    s.diagnostic = newDiagnostic(s, e.kind);
    s.diagnostic->reassess = e.reassess;
    if (!nextDiagnosticQuestion(s))
        endDiagnostic(s, e.at); // PLACE.12: nothing to ask
}

/**
 * A diagnostic of `kind` on the enrolled course: its scope (PLACE.4; a refresher's holds the
 * learned topics too, PLACE.36) and its pool in the order of PLACE.6.
 */
OpenDiagnostic newDiagnostic(const Profile &s, DiagnosticKind kind)
{
    const ProfileCourse &c = *s.course;
    const GraphCourse &course = enrolledCourse(s);
    const std::vector<bool> holistic = activeHolisticTopics(s); // GRAPH.40: counted as foundations
    // PLACE.6, Q20: the course's topics as listed, then its foundations by topic id.
    const std::vector<bool> candidates = diagnosticCandidates(c.graph, course.topics, course.masteryFloor, holistic);
    std::vector<int> ordered;
    std::vector<bool> taken(candidates.size(), false);
    for (int t : course.topics)
        if (candidates[Index(t)] && !taken[Index(t)]) {
            ordered.push_back(t);
            taken[Index(t)] = true;
        }
    std::vector<int> foundations;
    for (int t = 0; t < c.graph.size(); t++)
        if (candidates[Index(t)] && !taken[Index(t)])
            foundations.push_back(t);
    std::sort(foundations.begin(), foundations.end(),
              [&](int a, int b) { return c.graph.topics[Index(a)].id < c.graph.topics[Index(b)].id; });
    ordered.insert(ordered.end(), foundations.begin(), foundations.end());

    OpenDiagnostic d;
    d.kind = kind;
    d.scope = kind == DiagnosticKind::Refresher ? candidates // PLACE.36: learned or not, never the floor
                                                : diagnosticScope(c.graph, course.topics, course.masteryFloor, creditedTopics(s), holistic);
    d.pool = diagnosticPool(c.graph, ordered);
    return d;
}

/** The clean slate the learner asked for at `at` (PLACE.38, G-PLACE.20). */
void cleanSlate(Profile &s, Day at)
{
    const Index n = Index(s.course->graph.size());
    // PLACE.38: every topic of the graph loses its schedule and marks and is unlearned (REP.5);
    // its outstanding remedial reviews drop with the schedules (REM.31, QUIZ.28).
    s.schedules.assign(n, std::nullopt);
    s.conditional.assign(n, false);
    syncSchedules(s, at);
    // G-PLACE.20: what other areas keep for those topics goes with them: waiting and remedial
    // lessons (REM.4, REM.17), and when a lesson last passed or a review failed (SEL.7, SEL.9, SEL.24).
    s.remediation = Remediation{};
    s.lessonPassedAt.assign(n, std::nullopt);
    s.reviewFailedAt.assign(n, std::nullopt);
    // G-PLACE.20: the unfinished tasks on the graph go, earning nothing; the kept menu was the
    // wiped profile's (SEL.22).
    s.task.reset();
    s.quiz.open.reset();
    s.quizSeconds.clear();
    if (s.multisteps.current && s.multisteps.current->started)
        s.multisteps.current.reset();
    s.menu = Menu{};
    // G-PLACE.20: the stored diagnostic answers go, with every course's open or owed diagnostic;
    // the slate's time is kept, from which a supplemental replay counts (PLACE.31).
    s.diagnostic.reset();
    std::fill(s.away.begin(), s.away.end(), std::nullopt);
    s.diagnosticAnswers.clear();
    std::fill(s.diagnosedFrom.begin(), s.diagnosedFrom.end(), std::nullopt);
    std::fill(s.supplementalDue.begin(), s.supplementalDue.end(), false);
    s.cleanSlateAt = at;
    s.diagnosticDue = true; // PLACE.5, PLACE.38: a first diagnostic places them afresh
}

void answerDiagnostic(Profile &s, const DiagnosticAnswered &e)
{
    if (!s.diagnostic)
        return;
    checkTopic(s, e.answer.topic);
    DiagnosticAnswer answer = e.answer;
    answer.replaces = pendingReassessment(s) == answer.topic; // PLACE.35: the new answer replaces the old
    s.diagnostic->answers.push_back(answer);                  // PLACE.15
    if (!nextDiagnosticQuestion(s))
        endDiagnostic(s, e.at); // PLACE.12
}

void startQuizEvent(Profile &s, const QuizStarted &e)
{
    Rng rng(e.seed);
    const std::vector<QuizGraph> graphs = quizGraphs(s);
    // QUIZ.9, QUIZ.27: started by the learner; refused or withdrawn by the quiz rules (QUIZ.52).
    const bool started = e.retake ? startRetake(s.quiz, graphs, e.at, rng) : startQuiz(s.quiz, graphs, e.at, rng);
    if (!started)
        return;
    s.quizSeconds.clear();
    takeOffMenu(s.menu, {e.retake ? Offer::Retake : Offer::Quiz}, std::nullopt);
}

void startExamEvent(Profile &s, const ExamStarted &e)
{
    Rng rng(e.seed);
    const std::vector<QuizGraph> graphs = quizGraphs(s);
    CourseExams &x = s.exams[Index(s.enrolled)];
    // QUIZ.43, QUIZ.45: started by the learner, inside the start window; QUIZ.51: one at a time.
    const bool started =
        e.retake ? startExamRetake(s.quiz, x, s.enrolled, e.exam, graphs, e.at, rng)
                 : startExam(s.quiz, x, s.enrolled, e.exam, graphs, examTopics(graphs, enrolledCourse(s).topics, e.at), e.at, rng);
    if (!started)
        return;
    s.quizSeconds.clear();
    const Offer offer = e.exam == ExamKind::Midterm ? (e.retake ? Offer::MidtermRetake : Offer::Midterm)
                                                     : (e.retake ? Offer::FinalRetake : Offer::Final);
    takeOffMenu(s.menu, {offer}, std::nullopt); // SEL.22
}

void startPracticeEvent(Profile &s, const PracticeStarted &e)
{
    const std::optional<PracticeMark> &mark = enrolledCourse(s).practice;
    if (!mark)
        return; // QUIZ.47: only a marked course has practice tests
    Rng rng(e.seed);
    const std::vector<QuizGraph> graphs = quizGraphs(s);
    // QUIZ.48: started by the learner; QUIZ.51: one assessment at a time.
    if (!startPracticeTest(s.quiz, s.practice, s.enrolled, *mark, graphs,
                           practiceTopics(graphs, s.course->courses, s.enrolled, e.at), e.at, rng))
        return;
    s.quizSeconds.clear();
    takeOffMenu(s.menu, {Offer::PracticeTest}, std::nullopt); // SEL.22
}

void answerQuizEvent(Profile &s, const QuizAnswered &e)
{
    if (!s.quiz.open || !answerQuiz(*s.quiz.open, e.correct, e.at))
        return; // QUIZ.22: not accepted
    s.quizSeconds.push_back(e.seconds);
    const OpenQuiz &open = *s.quiz.open;
    if (open.answers.size() >= open.topics.size())
        endQuiz(s, *quizEnd(open, e.at)); // QUIZ.22: every question answered
}

void startTask(Profile &s, const TaskStarted &e)
{
    checkTopic(s, e.topic);
    if (e.kind != TaskKind::Lesson && e.kind != TaskKind::Review)
        throw std::invalid_argument("apply: only a lesson or a review is started this way");
    s.task = OpenTask{e.kind, e.topic, e.at, {}}; // LES.22, REV.22: resumed from its answers
    if (e.kind == TaskKind::Lesson)
        takeOffMenu(s.menu, {Offer::Lesson, Offer::ReturnedLesson, Offer::RemedialLesson}, e.topic); // SEL.22
    else
        takeOffMenu(s.menu, {Offer::Review, Offer::RemedialReview, Offer::EarlyReview}, e.topic);
}

void recordedQuiz(Profile &s, const RecordedQuiz &e)
{
    if (s.quiz.open)
        return; // QUIZ.51: one quiz at a time
    if (e.answers.empty()) {
        keepXp(s, TaskKind::Quiz, e.xp, e.at); // nothing asked: only its award stays
        return;
    }
    OpenQuiz quiz;
    quiz.start = e.answers.front().at;
    quiz.secondsPerQuestion = s.quiz.secondsPerQuestion;
    s.quizSeconds.clear();
    for (const RecordedQuizAnswer &a : e.answers) {
        checkTopic(s, a.topic);
        quiz.topics.push_back({0, a.topic});
        quiz.answers.push_back({a.correct, a.at});
        s.quizSeconds.push_back(a.seconds);
    }
    // An original quiz (QUIZ.9): the waiting one if one waits; a pending retake goes (QUIZ.29).
    s.quiz.waitingXp.reset();
    s.quiz.retake.reset();
    s.quiz.open = std::move(quiz);
    endQuiz(s, e.at, e.xp);
    takeOffMenu(s.menu, {Offer::Quiz, Offer::Retake}, std::nullopt);
}

void startMultistepEvent(Profile &s)
{
    startMultistep(s.multisteps); // CONT.44: it stays on the menu until finished (CONT.43)
}

/**
 * Ends the multistep under way at its last answer `at` (CONT.45-47, CONT.52): its answers counted
 * for speed, then their events in answer order with flow and conditional credit, then its XP. It
 * creates no remedial review and leaves SEL.19's count alone.
 */
void endMultistep(Profile &s, Day at)
{
    const ProfileCourse &c = *s.course;
    const MultistepRun run = *s.multisteps.current;
    const MultistepDef &def = c.multisteps[Index(run.multistep)];
    countMultistepAnswers(c.graph, c.weights, s.speed, def, run.answers); // SPEED.7, SPEED.18
    const MultistepResult result =
        applyMultistepEvents(c.graph, c.weights, s.schedules, s.conditional, def, run.answers, speedOf(s));
    notePassedEvents(s, result.passedEvents); // QUIZ.41
    finishMultistep(c.multisteps, s.multisteps, result.passed);
    std::vector<TaskAnswer> answers;
    for (const MultistepAnswer &a : run.answers)
        answers.push_back({a.correct, a.seconds});
    // CONT.47: priced and banded as a quiz, pass and fail as CONT.46 says.
    earnXp(s, {TaskKind::Multistep, quizNominalXp(int(def.topics.size())), result.passed, answers, 0}, at);
    s.reviewsSinceLesson = reviewsSinceLesson(s.reviewsSinceLesson, TaskKind::Multistep); // SEL.19, CONT.52
    takeOffMenu(s.menu, {Offer::Multistep}, std::nullopt);
    syncSchedules(s, at);
}

void answerMultistepEvent(Profile &s, const MultistepAnswered &e)
{
    if (!answerMultistep(s.course->multisteps, s.multisteps, {e.correct, e.seconds, e.at}))
        return;
    if (multistepComplete(s.course->multisteps, s.multisteps))
        endMultistep(s, e.at); // CONT.45: applied when it is finished
}

/** The selection's view of the learner (SEL.3, SEL.25). */
MenuState menuState(const Profile &s)
{
    const ProfileCourse &c = *s.course;
    MenuState m;
    m.graphs.push_back(MenuGraph{&c.graph, &c.weights, s.schedules, predictedSpeedOf(s), s.reviewFailedAt});
    // REP.7, SEL.8: the learner's other graphs, each with its own schedules and speed; no links join them.
    for (const OtherGraph &o : s.others) {
        const SpeedOf speedOf = [course = o.course, speed = o.speed](int t) {
            SpeedState copy = speed;
            return topicSpeed(course->graph, copy, t, std::nullopt);
        };
        m.graphs.push_back(MenuGraph{&o.course->graph, &o.course->weights, o.schedules, speedOf, o.reviewFailedAt});
    }
    m.course = enrolledCourse(s).topics;
    m.masteryFloor = enrolledCourse(s).masteryFloor;
    m.holistic = activeHolisticTopics(s); // GRAPH.40
    m.credited = creditedTopics(s);
    m.lessonPassedAt = s.lessonPassedAt;
    m.remediation = s.remediation;
    m.diagnosticPending = s.diagnosticDue; // PLACE.5
    m.reviewsSinceLesson = s.reviewsSinceLesson;
    m.gravity = s.gravity[Index(s.enrolled)]; // SEL.27: only the enrolled course's marks pull
    // SEL.31: the review period offers no lessons, and reviews by SEL.16 and SEL.30.
    m.noLessons = inReviewPeriod(s, s.enrolled);
    m.earlyReviews = s.testPrep[Index(s.enrolled)] || m.noLessons; // SEL.29, SEL.30
    return m;
}

/**
 * The enrolled course's exams and practice test on the menu at `at` (QUIZ.40, QUIZ.41, QUIZ.45,
 * QUIZ.48, SEL.26), exams shown whether or not their start window is open (QUIZ.43); none while
 * an assessment is in progress (QUIZ.51), and none with nothing it could ask (QUIZ.42, QUIZ.27,
 * QUIZ.49).
 */
std::vector<MenuTask> examTasks(const Profile &s, Day at)
{
    std::vector<MenuTask> out;
    if (s.quiz.open)
        return out;
    const CourseExams &x = s.exams[Index(s.enrolled)];
    const std::vector<QuizGraph> graphs = quizGraphs(s);
    const bool askable = (x.midtermWaiting || x.finalWaiting) && !examTopics(graphs, enrolledCourse(s).topics, at).empty();
    if (x.midtermWaiting && askable)
        out.push_back({Offer::Midterm, 0, s.enrolled});
    if (x.finalWaiting && askable)
        out.push_back({Offer::Final, 0, s.enrolled});
    const auto offered = [&](const std::optional<PendingRetake> &r) {
        return r && retakeReady(*r, at) && !retakeTopics(*r, graphs, at).empty();
    };
    if (offered(x.midtermRetake))
        out.push_back({Offer::MidtermRetake, 0, s.enrolled});
    if (offered(x.finalRetake))
        out.push_back({Offer::FinalRetake, 0, s.enrolled});
    // QUIZ.48: the waiting practice test, never alone on the menu; shown once it has something to ask (QUIZ.49).
    if (s.practice.waiting && enrolledCourse(s).practice &&
        !practiceTopics(graphs, s.course->courses, s.enrolled, at).empty())
        out.push_back({Offer::PracticeTest, 0, s.enrolled});
    return out;
}

void workOutMenu(Profile &s, Day at)
{
    const MenuState m = menuState(s);
    std::vector<MenuTask> added = addedTasks(m, s.quiz, eligibleTopics(quizGraphs(s), at), at);
    for (const MenuTask &t : examTasks(s, at))
        added.push_back(t); // SEL.1, SEL.26: added by the exams
    // CONT.35, CONT.43, SEL.26: the multistep on the menu is an added task; it knocks out nothing.
    const auto withMultistep = [&] {
        std::vector<MenuTask> out = added;
        if (s.multisteps.current)
            out.push_back({Offer::Multistep, 0, s.multisteps.current->multistep});
        return out;
    };
    const Menu previous = s.menu;
    s.menu = buildMenu(m, withMultistep(), quizOnly(s.quiz), previous, at); // SEL.3, SEL.22, SEL.26, QUIZ.8
    // CONT.51, SEL.23: when selection offers nothing, a required multistep that can be taken comes at once.
    if (s.menu.lessons.empty() && s.menu.reviews.empty() &&
        addRequiredWhenIdle(s.course->multisteps, s.multisteps, learnedNow(s)))
        s.menu = buildMenu(m, withMultistep(), quizOnly(s.quiz), previous, at);
}

/**
 * Moves the learner into `course`. The enrolled course's first diagnostic, owed or paused, waits
 * there (PLACE.33); a paused one is taken up again on coming back. Otherwise the course owes its
 * first diagnostic while the learner holds no topic of the course itself, unless they were
 * promoted into it (PLACE.5) or it was owed before and has stopped being so. The kept menu was the
 * old course's (SEL.5), so it goes.
 */
void moveTo(Profile &s, int course, bool promoted)
{
    s.away[Index(s.enrolled)] = CourseDiagnostic{s.diagnosticDue, std::move(s.diagnostic)};
    s.diagnostic.reset();
    s.enrolled = course;
    restartPracticeClock(s.practice); // QUIZ.48: counted from when the course became the enrolled one
    const std::vector<int> &topics = s.course->courses[Index(course)].topics;
    const bool learnedOne = std::any_of(topics.begin(), topics.end(), [&](int t) { return s.schedules[Index(t)].has_value(); });
    if (std::optional<CourseDiagnostic> &back = s.away[Index(course)]) {
        s.diagnostic = std::move(back->diagnostic);
        // PLACE.5, PLACE.33: a started one resumes; an unstarted one is judged afresh, and
        // promotion starts none.
        s.diagnosticDue = back->due && (s.diagnostic || (!promoted && !learnedOne));
        back.reset();
    } else {
        s.diagnosticDue = !promoted && !learnedOne;
    }
    s.menu = Menu{};
}

/**
 * GRAPH.37: promotion along the sequence while the enrolled course is complete, held by test-prep
 * mode (SEL.29); review periods (SEL.31) are not built yet, and will flag their courses in `held`
 * too. A diagnostic open on the course stops it, as the course is still being placed.
 */
void promote(Profile &s)
{
    if (s.diagnostic || s.task || s.quiz.open)
        return;
    // GRAPH.37, CONT.49: the first course, whose multisteps they are, is complete only once its
    // required multisteps are passed too.
    const std::vector<MultistepDef> &defs = s.course->multisteps;
    if (s.enrolled == 0 && passedRequiredMultisteps(defs, s.multisteps) < requiredMultisteps(defs))
        return;
    std::vector<bool> held = s.testPrep; // SEL.29: no promotion while it is on
    for (Index c = 0; c < held.size(); c++)
        held[c] = held[c] || (s.exams[c].settings.finalOn && !s.exams[c].finalPassed); // SEL.31, QUIZ.46
    const std::vector<bool> learned = learnedTopics(s.course->graph, creditedTopics(s), enrolledCourse(s).masteryFloor);
    const int to = promotedCourse(s.course->courses, s.enrolled, learned, held);
    if (to != s.enrolled)
        moveTo(s, to, true); // PLACE.5: promotion starts no diagnostic; REP.7: the profile is kept
}

void chooseCourse(Profile &s, const CourseChosen &e)
{
    if (e.course < 0 || Index(e.course) >= s.course->courses.size())
        throw std::invalid_argument("apply: no such course");
    // GRAPH.38: a promotion-only course is never entered directly; an open task ties the learner
    // to the course it is in.
    if (e.course == s.enrolled || s.course->courses[Index(e.course)].promotionOnly || s.task || s.quiz.open)
        return;
    moveTo(s, e.course, false);
}

void setHolistic(Profile &s, const HolisticSet &e)
{
    if (e.course < 0 || Index(e.course) >= s.course->courses.size())
        throw std::invalid_argument("apply: no such course");
    const Index c = Index(e.course);
    if (e.on == s.holistic[c] || (e.on && !s.course->courses[c].holisticAllowed))
        return; // GRAPH.40: a course marked so never has the mode on
    s.holistic[c] = e.on;
    // GRAPH.40: off takes the holistic topics out of the scope again, so no supplemental diagnostic
    // waits on them; what was learned there stays (REP.7).
    s.supplementalDue[c] = false;
    if (!e.on || e.course != s.enrolled || !s.diagnosedFrom[c] || s.diagnosticDue || s.diagnostic)
        return;
    // PLACE.31: the answers since the course's first diagnostic, replayed over the widened scope.
    // Assessment answers (QUIZ.51) and clean slates (PLACE.38) are not kept yet.
    const OpenDiagnostic widened = newDiagnostic(s);
    const std::vector<DiagnosticAnswer> replayed(s.diagnosticAnswers.begin() + std::ptrdiff_t(*s.diagnosedFrom[c]),
                                                 s.diagnosticAnswers.end());
    s.supplementalDue[c] = supplementalNeeded(s.course->graph, s.course->weights, widened.scope, widened.pool, replayed);
}

void setGravity(Profile &s, const GravitySet &e)
{
    if (gravityChange(s, e.course, e.topic, e.on) != GravityChange::Changes)
        return; // SEL.27: refused, or already so
    std::vector<int> &marks = s.gravity[Index(e.course)];
    if (e.on)
        marks.push_back(e.topic);
    else
        std::erase(marks, e.topic);
}

void setTestPrep(Profile &s, const TestPrepSet &e)
{
    if (!testPrepSwitchable(s, e.course))
        return; // SEL.29, GRAPH.38: a promotion-only course the learner is not in
    s.testPrep[Index(e.course)] = e.on;
}

void setExamsEvent(Profile &s, const ExamsSet &e)
{
    if (e.course < 0 || Index(e.course) >= s.course->courses.size())
        throw std::invalid_argument("apply: no such course");
    if (!validMarkers(e.settings.midterms))
        return; // QUIZ.39: markers are progress values above 0 and below 1
    ExamSettings settings = e.settings;
    std::sort(settings.midterms.begin(), settings.midterms.end());
    settings.midterms.erase(std::unique(settings.midterms.begin(), settings.midterms.end()), settings.midterms.end());
    setExams(s.exams[Index(e.course)], std::move(settings), courseProgressOf(s, e.course));
    syncExams(s, e.at); // QUIZ.46: switched on for a complete course, a review period starts
}

} // namespace

std::shared_ptr<const ProfileCourse> profileCourse(Graph graph, std::vector<int> topics, std::vector<int> masteryFloor,
                                                   std::vector<MultistepDef> multisteps)
{
    GraphCourse course;
    course.topics = std::move(topics);
    course.masteryFloor = std::move(masteryFloor);
    return profileCourses(std::move(graph), std::vector<GraphCourse>{std::move(course)}, std::move(multisteps));
}

std::shared_ptr<const ProfileCourse> profileCourses(Graph graph, std::vector<GraphCourse> courses,
                                                   std::vector<MultistepDef> multisteps)
{
    if (courses.empty())
        throw std::invalid_argument("profileCourse: a graph needs at least one course");
    auto course = std::make_shared<ProfileCourse>();
    course->weights = effectiveWeights(graph);
    course->graph = std::move(graph);
    course->courses = std::move(courses);
    course->multisteps = std::move(multisteps);
    return course;
}

Profile newProfile(std::shared_ptr<const ProfileCourse> course)
{
    Profile s;
    const Index n = Index(course->graph.size());
    s.speed = newSpeedState(course->graph); // SPEED.27
    s.course = std::move(course);
    s.schedules.assign(n, std::nullopt); // REP.5
    s.scheduledAt.assign(n, std::nullopt);
    s.conditional.assign(n, false);
    s.lessonPassedAt.assign(n, std::nullopt);
    s.reviewFailedAt.assign(n, std::nullopt);
    s.multisteps = newMultistepState(int(s.course->multisteps.size()));
    const Index courses = s.course->courses.size();
    s.holistic.assign(courses, false); // GRAPH.40: off until switched on
    s.gravity.assign(courses, {});     // SEL.27: no marks until the learner puts them on
    s.testPrep.assign(courses, false); // SEL.29: off until the learner switches it on
    s.exams.assign(courses, {});       // QUIZ.39: final off, no midterm markers
    s.practice.estimate.assign(courses, std::nullopt); // QUIZ.50: no estimate yet
    s.away.assign(courses, std::nullopt);
    s.diagnosedFrom.assign(courses, std::nullopt);
    s.supplementalDue.assign(courses, false);
    return s;
}

OtherGraph otherGraph(const Profile &profile)
{
    return OtherGraph{profile.course, profile.schedules, profile.reviewFailedAt, profile.speed};
}

Profile apply(Profile state, const ProfileEvent &event)
{
    std::visit(
        [&](const auto &e) {
            using E = std::decay_t<decltype(e)>;
            if constexpr (std::is_same_v<E, QuestionAsked>) {
                state.history.push_back(e.question); // LES.26
                return;
            } else if constexpr (std::is_same_v<E, GoalSet>) {
                if (const auto goal = acceptDailyGoal(e.goal)) // XP.24: from 1 up, holding at once
                    state.dailyGoal = *goal;
                return; // XP.24: no teaching decision follows
            } else if constexpr (std::is_same_v<E, LeaguesChosen>) {
                state.league.optedOut = !e.takingPart; // XP.29: the tier is kept
                return;
            } else if constexpr (std::is_same_v<E, LeagueSettled>) {
                // XP.30: an opted-out learner is not settled; XP.32: each week once, in order.
                if (state.league.optedOut || (state.settledWeek && e.week <= *state.settledWeek))
                    return;
                std::vector<int> weekXp = {e.weekXp};
                weekXp.insert(weekXp.end(), e.others.begin(), e.others.end());
                state.league.tier = settleLeague(state.league.tier, weekXp).front();
                state.settledWeek = e.week;
                return; // XP.33: no award or teaching decision follows
            } else if constexpr (std::is_same_v<E, CourseChosen>) {
                chooseCourse(state, e);
                promote(state); // GRAPH.37: a complete course with a next course is left at once
                return;
            } else if constexpr (std::is_same_v<E, HolisticSet>) {
                setHolistic(state, e);
                return;
            } else if constexpr (std::is_same_v<E, GravitySet>) {
                setGravity(state, e); // SEL.27; the next menu worked out pulls by it (SEL.28)
                return;
            } else if constexpr (std::is_same_v<E, TestPrepSet>) {
                setTestPrep(state, e);
                promote(state); // GRAPH.37: switched off in a complete course, promotion follows
                return;
            } else if constexpr (std::is_same_v<E, ExamsSet>) {
                setExamsEvent(state, e);
                promote(state); // QUIZ.46: switched off in a complete course, promotion follows
                return;
            } else if constexpr (std::is_same_v<E, OtherGraphsSeen>) {
                state.others = e.graphs; // REP.7, SEL.8: read by the next menu worked out
                return;
            } else if constexpr (std::is_same_v<E, ReviewElsewhere>) {
                // REP.7: done in its own graph, which this graph's credit never reaches.
                takeOffMenu(state.menu, {Offer::Review}, e.topic, e.graph); // SEL.22
                if (e.finished)
                    state.reviewsSinceLesson = reviewsSinceLesson(state.reviewsSinceLesson, TaskKind::Review); // SEL.19
                return;
            } else {
                settle(state, e.at);
                if constexpr (std::is_same_v<E, LessonFinished>)
                    finishLessonEvent(state, e);
                else if constexpr (std::is_same_v<E, ReviewFinished>)
                    finishReviewEvent(state, e);
                else if constexpr (std::is_same_v<E, TaskStarted>)
                    startTask(state, e);
                else if constexpr (std::is_same_v<E, TaskAnswered>) {
                    if (state.task)
                        state.task->answers.push_back(e.answer);
                } else if constexpr (std::is_same_v<E, DiagnosticEnded>) {
                    if (state.diagnostic)
                        endDiagnostic(state, e.at);
                } else if constexpr (std::is_same_v<E, RecordedQuiz>)
                    recordedQuiz(state, e);
                else if constexpr (std::is_same_v<E, DiagnosticStarted>)
                    startDiagnostic(state, e);
                else if constexpr (std::is_same_v<E, DiagnosticAnswered>)
                    answerDiagnostic(state, e);
                else if constexpr (std::is_same_v<E, QuizStarted>)
                    startQuizEvent(state, e);
                else if constexpr (std::is_same_v<E, ExamStarted>)
                    startExamEvent(state, e);
                else if constexpr (std::is_same_v<E, PracticeStarted>)
                    startPracticeEvent(state, e);
                else if constexpr (std::is_same_v<E, QuizAnswered>)
                    answerQuizEvent(state, e);
                else if constexpr (std::is_same_v<E, MultistepStarted>)
                    startMultistepEvent(state);
                else if constexpr (std::is_same_v<E, MultistepAnswered>)
                    answerMultistepEvent(state, e);
                else if constexpr (std::is_same_v<E, CleanSlate>)
                    cleanSlate(state, e.at);
                settle(state, e.at);
                promote(state); // GRAPH.37
                if constexpr (std::is_same_v<E, MenuAsked>)
                    workOutMenu(state, e.at);
            }
        },
        event);
    return state;
}

std::optional<int> nextDiagnosticQuestion(const Profile &state)
{
    if (!state.diagnostic)
        return std::nullopt;
    const ProfileCourse &c = *state.course;
    return nextDiagnosticTopic(c.graph, c.weights, state.diagnostic->scope, state.diagnostic->pool,
                               state.diagnostic->answers, state.diagnostic->reassess);
}

std::optional<int> pendingReassessment(const Profile &state)
{
    if (!state.diagnostic || !state.diagnostic->reassess)
        return std::nullopt;
    return suspectTopic(state.course->graph, state.diagnostic->answers); // PLACE.35
}

const GraphCourse &enrolledCourse(const Profile &state) { return state.course->courses[Index(state.enrolled)]; }

double courseProgressOf(const Profile &state, int course)
{
    // XP.27: learned topics of the course, and required multisteps passed, over both.
    const std::vector<int> taught = taughtTopics(state, course);
    const std::vector<bool> learned =
        learnedTopics(state.course->graph, creditedTopics(state), state.course->courses[Index(course)].masteryFloor);
    const int learnedCount = int(std::count_if(taught.begin(), taught.end(), [&](int t) { return learned[Index(t)]; }));
    const auto [passed, required] = requiredMultistepCounts(state, course);
    return courseProgress(learnedCount, int(taught.size()), passed, required);
}

bool inReviewPeriod(const Profile &state, int course)
{
    return state.exams[Index(course)].reviewStart.has_value(); // SEL.31
}

bool testPrepSwitchable(const Profile &state, int course)
{
    if (course < 0 || Index(course) >= state.course->courses.size())
        throw std::invalid_argument("apply: no such course");
    return course == state.enrolled || !state.course->courses[Index(course)].promotionOnly; // GRAPH.38
}

GravityChange gravityChange(const Profile &state, int course, int topic, bool on)
{
    if (course < 0 || Index(course) >= state.course->courses.size())
        throw std::invalid_argument("apply: no such course");
    if (topic < 0 || topic >= state.course->graph.size())
        throw std::invalid_argument("apply: no such topic");
    const std::vector<int> &marks = state.gravity[Index(course)];
    const bool marked = std::find(marks.begin(), marks.end(), topic) != marks.end();
    if (on == marked)
        return GravityChange::Holds; // SEL.27: a mark may be taken off at any time
    if (!on)
        return GravityChange::Changes;
    const std::vector<int> &own = state.course->courses[Index(course)].topics;
    if (std::find(own.begin(), own.end(), topic) == own.end())
        return GravityChange::NotInCourse; // SEL.27: marks go on the course's own topics
    if (int(marks.size()) >= GRAVITY_MARKS)
        return GravityChange::Full; // SEL.27: refused until one is taken off
    return GravityChange::Changes;
}

std::vector<bool> activeHolisticTopics(const Profile &state)
{
    if (!state.holistic[Index(state.enrolled)])
        return {};
    return holisticTopics(state.course->graph, state.course->courses, state.enrolled); // GRAPH.40
}

std::vector<bool> creditedTopics(const Profile &state)
{
    std::vector<bool> out(state.schedules.size(), false);
    for (Index t = 0; t < out.size(); t++)
        out[t] = state.schedules[t].has_value();
    return out;
}

std::vector<bool> learnedNow(const Profile &state)
{
    return learnedTopics(state.course->graph, creditedTopics(state), enrolledCourse(state).masteryFloor);
}

int totalXp(const Profile &state) { return xpTotal(state.xp); }

} // namespace omalearn
