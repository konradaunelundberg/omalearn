#include "omalearn/exam.h"

#include <algorithm>
#include <set>
#include <stdexcept>
#include <utility>

namespace omalearn {

std::vector<double> evenMarkers(int n)
{
    // QUIZ.39: k/(N+1) for k = 1..N.
    std::vector<double> out;
    for (int k = 1; k <= n; k++)
        out.push_back(double(k) / double(n + 1));
    return out;
}

bool validMarkers(const std::vector<double> &markers)
{
    return std::all_of(markers.begin(), markers.end(), [](double m) { return m > 0 && m < 1; }); // QUIZ.39
}

void setExams(CourseExams &exams, ExamSettings settings, double progress)
{
    // QUIZ.40: a marker counts only when progress first reaches it after it was set; one reached
    // already, or spent before, gives none.
    std::vector<bool> spent;
    for (double m : settings.midterms) {
        bool was = false;
        for (std::size_t i = 0; i < exams.settings.midterms.size(); i++)
            was = was || (exams.settings.midterms[i] == m && i < exams.spent.size() && exams.spent[i]);
        spent.push_back(was || m <= progress);
    }
    if (settings.finalOn && !exams.settings.finalOn)
        exams.finalPassed = false; // QUIZ.46: switched on again, the course ends in a final again
    if (!settings.finalOn) {
        // QUIZ.46: switched off, the review period ends at once and its final with it.
        exams.reviewStart.reset();
        exams.passedSince.clear();
        exams.finalWaiting = false;
        exams.finalRetake.reset();
    }
    exams.settings = std::move(settings);
    exams.spent = std::move(spent);
}

bool reachMarkers(CourseExams &exams, double progress, bool midtermOpen)
{
    bool reached = false;
    for (std::size_t i = 0; i < exams.settings.midterms.size(); i++)
        if (!exams.spent[i] && progress >= exams.settings.midterms[i]) {
            exams.spent[i] = true; // QUIZ.40: reached together, or meanwhile, they are spent
            reached = true;
        }
    if (!reached || midtermOpen || exams.midtermWaiting)
        return false;
    exams.midtermWaiting = true;  // QUIZ.40: one midterm
    exams.midtermRetake.reset(); // QUIZ.45: the next midterm removes a pending retake
    return true;
}

bool examStartable(const CourseExams &exams, Day now)
{
    const std::optional<ExamWindow> &w = exams.settings.window;
    return !w || (now >= w->from && now <= w->until); // QUIZ.43
}

int examQuestionCount(const std::vector<QuizGraph> &graphs, const std::vector<QuizTopic> &eligible)
{
    // QUIZ.42: one question per module holding an eligible topic (modules of different graphs
    // differ; GRAPH.32), and never fewer than a quiz from the same topics (QUIZ.14).
    std::set<std::pair<int, int>> modules;
    for (const QuizTopic &t : eligible) {
        const std::vector<int> mates = moduleOf(*graphs[std::size_t(t.graph)].graph, t.topic);
        modules.insert({t.graph, *std::min_element(mates.begin(), mates.end())});
    }
    return std::max(int(modules.size()), quizQuestionCount(int(eligible.size())));
}

std::vector<QuizTopic> examTopics(const std::vector<QuizGraph> &graphs, const std::vector<int> &course, Day start)
{
    // QUIZ.42: eligible by QUIZ.10, and the course's own.
    std::vector<QuizTopic> out;
    for (const QuizTopic &t : eligibleTopics(graphs, start))
        if (t.graph == 0 && std::find(course.begin(), course.end(), t.topic) != course.end())
            out.push_back(t);
    return out;
}

bool examPassed(int right, int questions)
{
    return 10 * right >= 9 * questions; // QUIZ.44: score >= 0.9
}

bool startExam(QuizState &quiz, CourseExams &exams, int course, ExamKind kind, const std::vector<QuizGraph> &graphs,
               const std::vector<QuizTopic> &eligible, Day start, Rng &rng)
{
    bool &waiting = kind == ExamKind::Midterm ? exams.midtermWaiting : exams.finalWaiting;
    // QUIZ.51: one assessment at a time; QUIZ.43: started by the learner, inside its window.
    if (!waiting || quiz.open || !examStartable(exams, start) || eligible.empty())
        return false;
    OpenQuiz exam;
    exam.exam = kind;
    exam.course = course;
    exam.start = start;
    exam.secondsPerQuestion = quiz.secondsPerQuestion; // QUIZ.42: the current time per question
    exam.topics = drawTopics(graphs, eligible, examQuestionCount(graphs, eligible), rng); // QUIZ.37, QUIZ.42
    quiz.open = std::move(exam);
    waiting = false;
    return true;
}

bool startExamRetake(QuizState &quiz, CourseExams &exams, int course, ExamKind kind,
                     const std::vector<QuizGraph> &graphs, Day start, Rng &rng)
{
    std::optional<PendingRetake> &retake = kind == ExamKind::Midterm ? exams.midtermRetake : exams.finalRetake;
    if (!retake || !retakeReady(*retake, start) || quiz.open || !examStartable(exams, start))
        return false;
    // QUIZ.45 by QUIZ.27: the original's topics still eligible, in a new order, at its time per question.
    const std::vector<QuizTopic> asked = retakeTopics(*retake, graphs, start);
    if (asked.empty())
        return false;
    OpenQuiz exam;
    exam.retake = true;
    exam.exam = kind;
    exam.course = course;
    exam.start = start;
    exam.secondsPerQuestion = retake->secondsPerQuestion;
    exam.topics = retakeOrder(asked, rng);
    quiz.open = std::move(exam);
    retake.reset();
    return true;
}

QuizResult finishExam(QuizState &quiz, CourseExams &exams, Day endedAt, const std::vector<QuizTopic> &remedial)
{
    if (!quiz.open || !quiz.open->exam)
        throw std::logic_error("finishExam: no exam in progress");
    const OpenQuiz exam = std::move(*quiz.open);
    quiz.open.reset();
    const std::vector<GradedQuestion> graded = gradeQuiz(exam);

    QuizResult result;
    result.questions = int(graded.size());
    result.right = int(std::count_if(graded.begin(), graded.end(), [](const GradedQuestion &q) { return q.correct; }));
    result.score = quizScore(graded);
    result.passed = examPassed(result.right, result.questions); // QUIZ.44
    // QUIZ.44: no recalibration; QUIZ.6: the quiz clock runs on.
    const PendingRetake next{exam.topics, exam.secondsPerQuestion, endedAt, remedial};
    if (*exam.exam == ExamKind::Midterm) {
        if (!result.passed && !exam.retake) {
            exams.midtermRetake = next; // QUIZ.45: one retake, by QUIZ.27, QUIZ.28 and QUIZ.30
            result.retakeEarned = true;
        }
        return result;
    }
    if (result.passed) {
        // QUIZ.46: the review period ends, and the course is complete.
        exams.finalPassed = true;
        exams.finalRetake.reset();
        exams.finalWaiting = false;
        exams.reviewStart.reset();
        exams.passedSince.clear();
    } else {
        exams.finalRetake = next; // QUIZ.45: every failed final earns another retake
        result.retakeEarned = true;
    }
    return result;
}

void examReviewDone(CourseExams &exams, QuizTopic topic)
{
    for (std::optional<PendingRetake> *r : {&exams.midtermRetake, &exams.finalRetake})
        if (*r)
            std::erase((*r)->pendingReviews, topic); // QUIZ.28, REM.31
}

void syncReviewPeriod(CourseExams &exams, bool complete, const std::vector<int> &taught, bool finalOpen, int topics,
                      Day at)
{
    // SEL.31: from completion while the final is on until it is passed.
    const bool runs = exams.settings.finalOn && !exams.finalPassed && complete;
    if (runs && !exams.reviewStart) {
        exams.reviewStart = at;
        exams.passedSince.assign(std::size_t(topics), false); // QUIZ.41: counted from the start
    }
    if (!runs) {
        if (exams.reviewStart || exams.finalWaiting || exams.finalRetake) {
            exams.reviewStart.reset();
            exams.passedSince.clear();
            exams.finalWaiting = false;
            exams.finalRetake.reset();
        }
        return;
    }
    if (exams.finalWaiting || exams.finalRetake || finalOpen)
        return;
    // QUIZ.41: every course topic passed since the period began.
    if (std::all_of(taught.begin(), taught.end(), [&](int t) { return exams.passedSince[std::size_t(t)]; }))
        exams.finalWaiting = true;
}

void notePassed(CourseExams &exams, const std::vector<int> &topics)
{
    if (!exams.reviewStart)
        return;
    for (int t : topics)
        exams.passedSince[std::size_t(t)] = true; // QUIZ.41, REP.13
}

} // namespace omalearn
