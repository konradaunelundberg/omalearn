#include "omalearn/practice.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace omalearn {

void countPracticeXp(PracticeTests &state, TaskKind kind, int award)
{
    // QUIZ.48, XP.23: positive awards only, of every task but a practice test.
    if (kind != TaskKind::PracticeTest && award > 0)
        state.clockXp += award;
}

void restartPracticeClock(PracticeTests &state)
{
    // QUIZ.48: counted from when the course became the enrolled course; a waiting test was the old course's.
    state.clockXp = 0;
    state.waiting = false;
}

bool addDuePracticeTest(PracticeTests &state, bool marked, bool open)
{
    // QUIZ.47, QUIZ.48: a marked course, 500 XP, and none on the menu or in progress.
    if (!marked || open || state.waiting || state.clockXp < PRACTICE_DUE_XP)
        return false;
    state.waiting = true;
    return true;
}

std::vector<QuizTopic> practiceTopics(const std::vector<QuizGraph> &graphs, const std::vector<GraphCourse> &courses,
                                      int course, Day start)
{
    // QUIZ.49: eligible by QUIZ.10, of the course or a lower course (GRAPH.39).
    std::vector<int> sequence = courses[std::size_t(course)].topics;
    for (int l : lowerCourses(courses, course))
        sequence.insert(sequence.end(), courses[std::size_t(l)].topics.begin(), courses[std::size_t(l)].topics.end());
    std::vector<QuizTopic> out;
    for (const QuizTopic &t : eligibleTopics(graphs, start))
        if (t.graph == 0 && std::find(sequence.begin(), sequence.end(), t.topic) != sequence.end())
            out.push_back(t);
    return out;
}

int practiceQuestionCount(const PracticeMark &mark, int available)
{
    return std::min(mark.questions, available); // QUIZ.49
}

double practiceLimitSeconds(const PracticeMark &mark, int questions)
{
    // QUIZ.49: the marked limit, scaled by the same fraction as the questions.
    return mark.minutes * 60 * questions / mark.questions;
}

double estimatedScore(const PracticeMark &mark, int right, int asked)
{
    // QUIZ.50: scaled to the full number, nearest whole number with halves up, then the table.
    const long long full = mark.questions;
    const long long scaled = asked == mark.questions ? right : (2LL * right * full + asked) / (2LL * asked);
    return mark.scores[std::size_t(std::clamp<long long>(scaled, 0, full))];
}

bool startPracticeTest(QuizState &quiz, PracticeTests &state, int course, const PracticeMark &mark,
                       const std::vector<QuizGraph> &graphs, const std::vector<QuizTopic> &available, Day start, Rng &rng)
{
    // QUIZ.51: one assessment at a time; QUIZ.48: started by the learner.
    if (!state.waiting || quiz.open || available.empty())
        return false;
    OpenQuiz test;
    test.practice = true;
    test.course = course;
    test.start = start;
    test.topics = drawTopics(graphs, available, practiceQuestionCount(mark, int(available.size())), rng); // QUIZ.37
    // QUIZ.49: the limit comes from the mark, never from the learner's time per question.
    test.secondsPerQuestion = practiceLimitSeconds(mark, 1);
    quiz.open = std::move(test);
    state.waiting = false;
    return true;
}

QuizResult finishPracticeTest(QuizState &quiz, PracticeTests &state, const std::optional<PracticeMark> &mark)
{
    if (!quiz.open || !quiz.open->practice)
        throw std::logic_error("finishPracticeTest: no practice test in progress");
    const OpenQuiz test = std::move(*quiz.open);
    quiz.open.reset();
    const std::vector<GradedQuestion> graded = gradeQuiz(test);

    QuizResult result;
    result.questions = int(graded.size());
    result.right = int(std::count_if(graded.begin(), graded.end(), [](const GradedQuestion &q) { return q.correct; }));
    result.score = quizScore(graded);
    result.passed = quizPassed(result.right, result.questions); // XP.10: read as passed at the quiz line
    // QUIZ.50: no retake; QUIZ.49: no recalibration; QUIZ.48: the clock starts again.
    if (state.estimate.size() <= std::size_t(test.course))
        state.estimate.resize(std::size_t(test.course) + 1);
    if (mark && result.questions > 0)
        state.estimate[std::size_t(test.course)] = estimatedScore(*mark, result.right, result.questions);
    state.clockXp = 0;
    return result;
}

} // namespace omalearn
