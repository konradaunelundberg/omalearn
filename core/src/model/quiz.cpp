#include "omalearn/quiz.h"

#include "omalearn/placement.h"

#include <algorithm>
#include <map>
#include <stdexcept>
#include <utility>

namespace omalearn {
namespace {

constexpr double SECONDS_PER_DAY = 86400;

bool isAssessment(TaskKind kind)
{
    // QUIZ.51: quizzes and retakes, course exams and their retakes, practice tests.
    return kind == TaskKind::Quiz || kind == TaskKind::Exam || kind == TaskKind::PracticeTest;
}

/** A module across the learner's graphs: its graph, and its lowest topic (GRAPH.32, QUIZ.37). */
using ModuleKey = std::pair<int, int>;

ModuleKey moduleKey(const std::vector<QuizGraph> &graphs, const QuizTopic &topic)
{
    const std::vector<int> mates = moduleOf(*graphs[std::size_t(topic.graph)].graph, topic.topic);
    return {topic.graph, *std::min_element(mates.begin(), mates.end())};
}

int rightCount(const std::vector<GradedQuestion> &questions)
{
    return int(std::count_if(questions.begin(), questions.end(), [](const GradedQuestion &q) { return q.correct; }));
}

} // namespace

std::vector<QuizTopic> eligibleTopics(const std::vector<QuizGraph> &graphs, Day start)
{
    std::vector<QuizTopic> out;
    for (std::size_t g = 0; g < graphs.size(); g++) {
        const QuizGraph &qg = graphs[g];
        if (!qg.graph)
            continue; // QUIZ.10, G-QUIZ.6: a graph whose pack is missing is skipped
        // GRAPH.33: the floor is its topics and every ancestor of them.
        const std::vector<bool> floor = withFoundations(*qg.graph, qg.masteryFloor);
        for (int t = 0; t < qg.graph->size(); t++) {
            const std::optional<Day> &began = qg.scheduledAt[std::size_t(t)];
            // QUIZ.10, QUIZ.11: a schedule of at least 24 hours is enough, reviewed or not.
            if (began && start - *began >= QUIZ_TOPIC_AGE_DAYS && !floor[std::size_t(t)])
                out.push_back({int(g), t});
        }
    }
    return out;
}

std::vector<QuizTopic> drawTopics(const std::vector<QuizGraph> &graphs, const std::vector<QuizTopic> &available,
                                  int count, Rng &rng)
{
    // QUIZ.37: each draw uniform among the topics left whose module is least used so far; no
    // other property (age, QUIZ.12; confusion marks, QUIZ.38) enters.
    std::vector<QuizTopic> left = available;
    std::vector<ModuleKey> keys;
    for (const QuizTopic &t : left)
        keys.push_back(moduleKey(graphs, t));
    std::map<ModuleKey, int> used;
    std::vector<QuizTopic> drawn;
    while (int(drawn.size()) < count && !left.empty()) {
        int fewest = -1;
        for (const ModuleKey &k : keys)
            if (fewest < 0 || used[k] < fewest)
                fewest = used[k];
        std::vector<std::size_t> candidates;
        for (std::size_t i = 0; i < left.size(); i++)
            if (used[keys[i]] == fewest)
                candidates.push_back(i);
        const std::size_t pick = candidates[std::size_t(rng.intBelow(std::int64_t(candidates.size())))];
        drawn.push_back(left[pick]);
        used[keys[pick]]++;
        left.erase(left.begin() + std::ptrdiff_t(pick));
        keys.erase(keys.begin() + std::ptrdiff_t(pick));
    }
    return drawn;
}

int quizQuestionCount(int eligible)
{
    return std::min(QUIZ_QUESTIONS, eligible); // QUIZ.14
}

double quizLimitSeconds(int questions, double secondsPerQuestion)
{
    return questions * secondsPerQuestion; // QUIZ.17
}

Day quizEndsAt(const OpenQuiz &quiz)
{
    // QUIZ.17, QUIZ.18: one clock from the start, in real time.
    return quiz.start + quizLimitSeconds(int(quiz.topics.size()), quiz.secondsPerQuestion) / SECONDS_PER_DAY;
}

bool answerQuiz(OpenQuiz &quiz, bool correct, Day at)
{
    // QUIZ.19: the next question only, once; QUIZ.22: nothing at or after the limit.
    if (quiz.answers.size() >= quiz.topics.size() || at >= quizEndsAt(quiz))
        return false;
    if (!quiz.answers.empty() && at < quiz.answers.back().at)
        return false;
    quiz.answers.push_back({correct, at});
    return true;
}

std::optional<Day> quizEnd(const OpenQuiz &quiz, Day now)
{
    // QUIZ.22: every question answered, or the limit, whichever is first; QUIZ.23: ended as of
    // the limit when the engine is next asked after it.
    if (quiz.answers.size() >= quiz.topics.size())
        return quiz.answers.empty() ? quiz.start : quiz.answers.back().at;
    if (now >= quizEndsAt(quiz))
        return quizEndsAt(quiz);
    return std::nullopt;
}

std::vector<GradedQuestion> gradeQuiz(const OpenQuiz &quiz)
{
    // QUIZ.22, QUIZ.31: an unanswered question is wrong, at the time limit.
    std::vector<GradedQuestion> out;
    for (std::size_t i = 0; i < quiz.topics.size(); i++) {
        if (i < quiz.answers.size())
            out.push_back({quiz.topics[i], quiz.answers[i].correct, quiz.answers[i].at});
        else
            out.push_back({quiz.topics[i], false, quizEndsAt(quiz)});
    }
    return out;
}

double quizScore(const std::vector<GradedQuestion> &questions)
{
    // QUIZ.21: right over questions; no partial credit, no time.
    return questions.empty() ? 0 : double(rightCount(questions)) / double(questions.size());
}

bool quizPassed(int right, int questions)
{
    return 5 * right >= 4 * questions; // QUIZ.24: score >= 0.8
}

double recalibrate(double secondsPerQuestion, int right, int questions)
{
    // QUIZ.25: above 0.85 tougher, below 0.8 easier, within 60..120.
    double next = secondsPerQuestion;
    if (20 * right > 17 * questions)
        next -= SECONDS_PER_QUESTION_STEP;
    else if (!quizPassed(right, questions))
        next += SECONDS_PER_QUESTION_STEP;
    return std::clamp(next, MIN_SECONDS_PER_QUESTION, MAX_SECONDS_PER_QUESTION);
}

void countQuizAnswers(const Graph &graph, const LinkRows &weights, SpeedState &speed,
                      const std::vector<GradedQuestion> &questions, int graphIndex)
{
    // QUIZ.34: assessment answers for speed; an unanswered question is a wrong one.
    for (const GradedQuestion &q : questions)
        if (q.topic.graph == graphIndex)
            countAnswer(graph, weights, speed, q.topic.topic, TaskKind::Quiz, q.correct);
}

QuizEvents applyQuizEvents(const Graph &graph, const LinkRows &weights, Schedules &schedules,
                           std::vector<bool> &conditional, const std::vector<GradedQuestion> &questions,
                           int graphIndex, const SpeedOf &speedOf)
{
    QuizEvents out;
    for (const GradedQuestion &q : questions) {
        if (q.topic.graph != graphIndex)
            continue;
        const int t = q.topic.topic;
        // QUIZ.33: a topic that has lost its credit (so its schedule) gives no event.
        if (!schedules[std::size_t(t)])
            continue;
        // QUIZ.31, QUIZ.32: one event of quality 1 or 0 at its time, sent through the graph before
        // the next; then its effect on conditional credit (PLACE.28-30). QUIZ.33, PLACE.29: on a
        // conditionally placed topic answered wrong, the credit goes right after its failed event.
        const std::vector<ImplicitEvent> implicit =
            applySourceEvent(weights, schedules, {t, TaskKind::Quiz, {q.time, q.correct, q.correct ? 1.0 : 0.0}}, speedOf);
        out.applied.push_back(t);
        if (q.correct) {
            // REP.13: a pass flows down as passed implicit events (FIRE.14).
            out.passed.push_back(t);
            for (const ImplicitEvent &e : implicit)
                out.passed.push_back(e.topic);
        }
        const std::vector<int> lost = conditionalOutcome(graph, schedules, conditional, t, q.correct);
        out.lostCredit.insert(out.lostCredit.end(), lost.begin(), lost.end());
    }
    // REV.27: one remedial review per missed topic that still has a schedule at the end.
    for (const GradedQuestion &q : questions)
        if (q.topic.graph == graphIndex && !q.correct && schedules[std::size_t(q.topic.topic)])
            out.remedial.push_back(q.topic.topic);
    return out;
}

void countQuizXp(QuizState &state, TaskKind kind, int award)
{
    if (award <= 0)
        return; // XP.23: positive awards only
    if (!isAssessment(kind))
        state.clockXp += award; // QUIZ.6: diagnostic XP counts, assessment XP does not
    if (state.waitingXp)
        *state.waitingXp += award; // QUIZ.8: XP on other tasks since the quiz was added
}

bool isQuizDue(const QuizState &state, int eligible)
{
    // QUIZ.6: 100 XP, 5 eligible topics, and no original quiz on the menu or in progress.
    const bool originalOpen = state.open && !state.open->retake && !state.open->exam && !state.open->practice; // QUIZ.51
    return state.clockXp >= QUIZ_DUE_XP && eligible >= QUIZ_MIN_TOPICS && !state.waitingXp && !originalOpen;
}

void addQuiz(QuizState &state)
{
    state.waitingXp = 0; // QUIZ.7, QUIZ.8
    state.retake.reset(); // QUIZ.29
}

std::optional<QuizOffer> quizOffer(const QuizState &state, int eligible)
{
    if (!state.waitingXp)
        return std::nullopt;
    // QUIZ.7: length and limit only, never topics.
    const int questions = quizQuestionCount(eligible);
    return QuizOffer{questions, quizLimitSeconds(questions, state.secondsPerQuestion)};
}

bool quizOnly(const QuizState &state)
{
    return state.waitingXp && *state.waitingXp >= QUIZ_ONLY_XP; // QUIZ.8
}

bool startQuiz(QuizState &state, const std::vector<QuizGraph> &graphs, Day start, Rng &rng)
{
    if (!state.waitingXp || state.open)
        return false; // QUIZ.9: only a waiting quiz, started by the learner; QUIZ.51: one at a time
    // QUIZ.14: drawn when started, however few are eligible, with the session seed, by QUIZ.37.
    const std::vector<QuizTopic> eligible = eligibleTopics(graphs, start);
    if (eligible.empty()) {
        state.waitingXp.reset(); // QUIZ.52: nothing to ask, so it leaves the menu unrun
        return false;
    }
    OpenQuiz quiz;
    quiz.start = start;
    quiz.secondsPerQuestion = state.secondsPerQuestion;
    quiz.topics = drawTopics(graphs, eligible, quizQuestionCount(int(eligible.size())), rng);
    state.open = std::move(quiz);
    state.waitingXp.reset();
    return true;
}

std::vector<QuizTopic> retakeTopics(const PendingRetake &retake, const std::vector<QuizGraph> &graphs, Day start)
{
    // QUIZ.27: a topic no longer eligible (it lost its schedule since, PLACE.29, REM.16) is left out.
    const std::vector<QuizTopic> eligible = eligibleTopics(graphs, start);
    std::vector<QuizTopic> out;
    for (const QuizTopic &t : retake.topics)
        if (std::find(eligible.begin(), eligible.end(), t) != eligible.end())
            out.push_back(t);
    return out;
}

bool withdrawUnaskable(QuizState &state, const std::vector<QuizGraph> &graphs, Day now)
{
    // QUIZ.52: a waiting quiz or an offered retake with nothing it could ask leaves the menu unrun.
    // QUIZ.8's hold goes with the quiz; nothing else changes, and the QUIZ.6 count runs on.
    bool removed = false;
    if (state.waitingXp && eligibleTopics(graphs, now).empty()) {
        state.waitingXp.reset();
        removed = true;
    }
    if (retakeOffered(state, now) && retakeTopics(*state.retake, graphs, now).empty()) {
        state.retake.reset();
        removed = true;
    }
    return removed;
}

bool retakeOffered(const QuizState &state, Day now) { return state.retake && retakeReady(*state.retake, now); }

bool retakeReady(const PendingRetake &retake, Day now)
{
    // QUIZ.28: every remedial review finished or dropped (REM.31), and 24 hours since the quiz ended.
    return retake.pendingReviews.empty() && now - retake.endedAt >= RETAKE_WAIT_DAYS;
}

std::vector<QuizTopic> retakeOrder(const std::vector<QuizTopic> &asked, Rng &rng)
{
    // QUIZ.27: a new order.
    std::vector<QuizTopic> order;
    do {
        order = asked;
        for (std::size_t i = order.size(); i > 1; i--)
            std::swap(order[i - 1], order[std::size_t(rng.intBelow(std::int64_t(i)))]);
    } while (order.size() > 1 && order == asked);
    return order;
}

void remedialReviewDone(QuizState &state, QuizTopic topic)
{
    if (state.retake)
        std::erase(state.retake->pendingReviews, topic); // QUIZ.28, REM.31
}

bool startRetake(QuizState &state, const std::vector<QuizGraph> &graphs, Day start, Rng &rng)
{
    if (state.open || !retakeOffered(state, start))
        return false;
    // QUIZ.27: the original's topics still eligible now, in a new order, at the original's time
    // per question; QUIZ.52: with none, the retake leaves the menu unrun.
    const std::vector<QuizTopic> asked = retakeTopics(*state.retake, graphs, start);
    if (asked.empty()) {
        state.retake.reset();
        return false;
    }
    const PendingRetake &retake = *state.retake;
    std::vector<QuizTopic> order = retakeOrder(asked, rng);
    OpenQuiz quiz;
    quiz.retake = true;
    quiz.start = start;
    quiz.secondsPerQuestion = retake.secondsPerQuestion;
    quiz.topics = std::move(order);
    state.open = std::move(quiz);
    state.retake.reset();
    return true;
}

QuizResult finishQuiz(QuizState &state, Day endedAt, const std::vector<QuizTopic> &remedial)
{
    if (!state.open)
        throw std::logic_error("finishQuiz: no quiz in progress");
    const OpenQuiz quiz = std::move(*state.open);
    state.open.reset();
    const std::vector<GradedQuestion> graded = gradeQuiz(quiz);

    QuizResult result;
    result.right = rightCount(graded);
    result.questions = int(graded.size());
    result.score = quizScore(graded);
    result.passed = quizPassed(result.right, result.questions); // QUIZ.24
    if (quiz.retake)
        return result; // QUIZ.25, QUIZ.30: no recalibration, no further retake

    state.clockXp = 0; // QUIZ.6: counted from the end of the last original quiz
    state.secondsPerQuestion = recalibrate(state.secondsPerQuestion, result.right, result.questions); // QUIZ.25
    if (!result.passed) {
        // QUIZ.27, QUIZ.28: one retake, held back by the quiz's remedial reviews and 24 hours.
        result.retakeEarned = true;
        state.retake = PendingRetake{quiz.topics, quiz.secondsPerQuestion, endedAt, remedial};
    }
    return result;
}

} // namespace omalearn
