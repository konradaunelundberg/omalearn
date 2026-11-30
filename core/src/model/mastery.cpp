#include "omalearn/mastery.h"

#include "util.h"


#include <stdexcept>

namespace omalearn {

namespace {

/** How good passing work was: the grade the memory model is told. */
PassGrade gradeFor(bool clean, double meanPace, const MasteryParams &params)
{
    if (!clean)
        return GRADE::hard;
    if (!params.usePace)
        return GRADE::good;
    if (meanPace > params.slowPace)
        return GRADE::hard;
    return meanPace <= params.fastPace ? GRADE::easy : GRADE::good;
}

} // namespace

std::string verdictName(Verdict verdict)
{
    switch (verdict) {
    case Verdict::Continue: return "continue";
    case Verdict::Pass: return "pass";
    case Verdict::Fail: return "fail";
    }
    return std::string();
}

json PointProgress::toJson() const
{
    return {{"questions", questions},
            {"misses", misses},
            {"run", run},
            {"runGuess", runGuess}};
}

PointProgress PointProgress::fromJson(const json &in)
{
    PointProgress p;
    p.questions = detail::toInt(detail::field(in, "questions"));
    p.misses = detail::toInt(detail::field(in, "misses"));
    p.run = detail::toInt(detail::field(in, "run"));
    p.runGuess = detail::toDouble(detail::field(in, "runGuess"), 1);
    return p;
}

json LessonProgress::toJson() const
{
    return {{"points", points},     {"point", point},
            {"current", current.toJson()}, {"questions", questions},
            {"misses", misses},     {"paceSum", paceSum}};
}

LessonProgress LessonProgress::fromJson(const json &in)
{
    LessonProgress p;
    p.points = detail::toInt(detail::field(in, "points"));
    p.point = detail::toInt(detail::field(in, "point"));
    p.current = PointProgress::fromJson(detail::field(in, "current"));
    p.questions = detail::toInt(detail::field(in, "questions"));
    p.misses = detail::toInt(detail::field(in, "misses"));
    p.paceSum = detail::toDouble(detail::field(in, "paceSum"));
    return p;
}

json ReviewProgress::toJson() const
{
    return {{"correct", correct},
            {"misses", misses},
            {"paceSum", paceSum}};
}

ReviewProgress ReviewProgress::fromJson(const json &in)
{
    ReviewProgress p;
    p.correct = detail::toInt(detail::field(in, "correct"));
    p.misses = detail::toInt(detail::field(in, "misses"));
    p.paceSum = detail::toDouble(detail::field(in, "paceSum"));
    return p;
}

PointStep pointAnswer(const PointProgress &progress, const Answer &answer, const MasteryParams &params)
{
    PointProgress next;
    next.questions = progress.questions + 1;
    next.misses = progress.misses + (answer.correct ? 0 : 1);
    next.run = answer.correct ? progress.run + 1 : 0;
    next.runGuess = answer.correct ? progress.runGuess * answer.guess : 1;
    Verdict verdict = Verdict::Continue;
    if (next.run >= params.pointStreak && next.runGuess <= params.pointGuessBound)
        verdict = Verdict::Pass;
    else if (next.misses >= params.pointMaxMisses || next.questions >= params.pointMaxQuestions)
        verdict = Verdict::Fail;
    return {next, verdict};
}

LessonProgress lessonStart(int points)
{
    if (!(points > 0))
        throw std::range_error("a lesson needs at least one knowledge point");
    LessonProgress progress;
    progress.points = points;
    return progress;
}

LessonStep lessonAnswer(const LessonProgress &progress, const Answer &answer, const MasteryParams &params)
{
    const PointStep step = pointAnswer(progress.current, answer, params);
    const int questions = progress.questions + 1;
    const int misses = progress.misses + (answer.correct ? 0 : 1);
    const double paceSum = progress.paceSum + answer.pace;

    LessonStep out;
    if (step.verdict == Verdict::Fail) {
        out.verdict = Verdict::Fail;
        out.stuckAt = progress.point;
        return out;
    }
    if (step.verdict == Verdict::Continue) {
        out.progress = progress;
        out.progress.current = step.progress;
        out.progress.questions = questions;
        out.progress.misses = misses;
        out.progress.paceSum = paceSum;
        return out;
    }
    if (progress.point + 1 < progress.points) {
        out.progress = progress;
        out.progress.point = progress.point + 1;
        out.progress.current = POINT_START;
        out.progress.questions = questions;
        out.progress.misses = misses;
        out.progress.paceSum = paceSum;
        return out;
    }
    out.verdict = Verdict::Pass;
    out.grade = gradeFor(misses <= params.lessonCleanMisses, paceSum / questions, params);
    return out;
}

ReviewStep reviewAnswer(const ReviewProgress &progress, const Answer &answer, const MasteryParams &params)
{
    ReviewProgress next;
    next.correct = progress.correct + (answer.correct ? 1 : 0);
    next.misses = progress.misses + (answer.correct ? 0 : 1);
    next.paceSum = progress.paceSum + answer.pace;

    ReviewStep out;
    if (next.misses >= params.reviewFailMisses) {
        out.verdict = Verdict::Fail;
        return out;
    }
    if (next.correct >= params.reviewPassCorrect) {
        const int questions = next.correct + next.misses;
        out.verdict = Verdict::Pass;
        out.grade = gradeFor(next.misses == 0, next.paceSum / questions, params);
        return out;
    }
    out.progress = next;
    return out;
}

} // namespace omalearn
