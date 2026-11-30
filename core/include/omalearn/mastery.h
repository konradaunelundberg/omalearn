// Mastery rules: when a learner has shown enough inside a task to pass it, and when
// to stop and fail it. Each rule is a small state machine fed one answer at a time.
// Specification: docs/models/mastery.md.
#pragma once

#include "omalearn/memory.h"

namespace omalearn {


struct Answer
{
    bool correct = false;
    /**
     * The chance that someone who cannot do the question gets it right anyway: about
     * 1/k for a choice among k options, near 0 for a typed answer.
     */
    double guess = 0;
    /**
     * The learner said they were unsure or guessing. A right answer then shows effortful,
     * fragile retrieval, so a review it is part of passes as hard, never good.
     */
    bool unsure = false;
};

struct MasteryParams
{
    /** A knowledge point is passed on a run of this many correct answers ... */
    int pointStreak = 2;
    /** ... whose combined chance of being pure guesswork is at most this. */
    double pointGuessBound = 0.05;
    /** A knowledge point is failed when this many questions are used up without passing ... */
    int pointMaxQuestions = 5;
    /** ... or at this many wrong answers. */
    int pointMaxMisses = 3;
    /** A review is passed at this many correct answers ... */
    int reviewPassCorrect = 3;
    /** ... once the chance that every one of them was guessed is at most this ... */
    double reviewGuessBound = 0.05;
    /** ... and failed at this many wrong ones. */
    int reviewFailMisses = 2;
    /** A lesson with at most this many wrong answers in total still counts as clean. */
    int lessonCleanMisses = 1;
};

inline constexpr MasteryParams MASTERY_DEFAULTS{};

// --- One knowledge point ---------------------------------------------------------------

struct PointProgress
{
    int questions = 0;
    int misses = 0;
    /** Length of the current run of correct answers. */
    int run = 0;
    /** The chance that the whole current run was guessed. */
    double runGuess = 1;

    json toJson() const;
    static PointProgress fromJson(const json &in);
};

enum class Verdict { Continue, Pass, Fail };

/** Their names: "continue", "pass", "fail". */
std::string verdictName(Verdict verdict);

inline constexpr PointProgress POINT_START{};

struct PointStep
{
    PointProgress progress;
    Verdict verdict = Verdict::Continue;
};

PointStep pointAnswer(const PointProgress &progress, const Answer &answer, const MasteryParams &params);

// --- A lesson: knowledge points in order ------------------------------------------------

struct LessonProgress
{
    int points = 0;
    /** Index of the knowledge point being worked on. */
    int point = 0;
    PointProgress current;
    int questions = 0;
    int misses = 0;

    json toJson() const;
    static LessonProgress fromJson(const json &in);
};

/** Which fields mean something depends on the verdict, as with a tagged union. */
struct LessonStep
{
    Verdict verdict = Verdict::Continue;
    /** Continue only. `progress.point` is the knowledge point the next question belongs to. */
    LessonProgress progress;
    /** Pass only. */
    PassGrade grade = GRADE::good;
    /** Fail only: the knowledge point the learner could not get past. */
    int stuckAt = 0;
};

/** Throws std::range_error unless there is at least one knowledge point. */
LessonProgress lessonStart(int points);

LessonStep lessonAnswer(const LessonProgress &progress, const Answer &answer, const MasteryParams &params);

// --- A review: mixed questions on one topic ---------------------------------------------

struct ReviewProgress
{
    int correct = 0;
    int misses = 0;
    /** The chance that all the correct answers so far were guessed. */
    double guess = 1;
    /** Some right answer was given unsure or guessing: the review passes as hard at best. */
    bool unsure = false;

    json toJson() const;
    static ReviewProgress fromJson(const json &in);
};

struct ReviewStep
{
    Verdict verdict = Verdict::Continue;
    /** Continue only. */
    ReviewProgress progress;
    /** Pass only. */
    PassGrade grade = GRADE::good;
};

inline constexpr ReviewProgress REVIEW_START{};

ReviewStep reviewAnswer(const ReviewProgress &progress, const Answer &answer, const MasteryParams &params);

} // namespace omalearn
