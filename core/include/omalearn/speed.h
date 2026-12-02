// A learner's learning speed per topic: the accuracy records it is computed from, how answers
// move them and travel through the graph, the starting prediction of a new record, and the
// speed itself. Specification: spec/method/speed.md (SPEED.1-22, SPEED.27).
//
// Pure functions on values. The effective weights W come from `effectiveWeights` (FIRE.6); a
// topic's difficulty figure (SPEED.15) arrives as an argument and is never computed here.
#pragma once

#include "omalearn/graph.h"

#include <optional>
#include <vector>

namespace omalearn {

/** The accuracy of a learner of average ability, and every accuracy's starting value (SPEED.14, SPEED.27). */
constexpr double BASELINE_ACCURACY = 0.8;

/** Alpha, the step of the recency-weighted average (SPEED.8). */
constexpr double ACCURACY_STEP = 0.1;

/** Speed is kept within these bounds (SPEED.16). */
constexpr double MIN_SPEED = 0.5;
constexpr double MAX_SPEED = 2;

/** Two accuracies, each in [0, 1]: from assessment answers and from practice answers (SPEED.6). */
struct Accuracy
{
    double assessment = BASELINE_ACCURACY;
    double practice = BASELINE_ACCURACY;
};

/** Where an answer was given (SPEED.7). A quiz retake is a `Quiz`; a course exam's retake an `Exam`. */
enum class AnswerSource { Lesson, Review, Multistep, Quiz, Exam, PracticeTest, Diagnostic, SkipCheck, FactDrill };

/** The kind of a counted answer (SPEED.6). */
enum class AnswerKind { Assessment, Practice };

/**
 * The kind an answer from `source` counts as, or nothing when it does not count (SPEED.7):
 * lessons, reviews and multisteps give practice answers; quizzes, exams and practice tests
 * assessment answers; diagnostic, skip-check and fact-drill answers do not count.
 */
std::optional<AnswerKind> answerKind(AnswerSource source);

/**
 * One learner's speed state. `topics` is indexed like `Graph::topics`; a topic without a record
 * holds nothing (SPEED.12). `overall` is the learner's overall accuracy (SPEED.27).
 */
struct SpeedState
{
    std::vector<std::optional<Accuracy>> topics;
    Accuracy overall;
};

/** A learner with no counted answer: no topic record, overall accuracy 0.8 (SPEED.27). */
SpeedState newSpeedState(const Graph &graph);

/** The plain mean of the two accuracies (SPEED.6, SPEED.27). */
double meanAccuracy(const Accuracy &accuracy);

/** `a` moved towards answer value `x` (1 right, 0 wrong) with weight `v` (SPEED.8). */
double moveAccuracy(double a, double x, double v);

/**
 * The topics whose records make up a topic's starting prediction (SPEED.13): its direct and key
 * prerequisites, the topics joined to it by an explicit encompassing weight above 0 in either
 * direction, and the other topics of its module. Each once, increasing, never the topic itself.
 */
std::vector<int> speedNeighbourhood(const Graph &graph, int topic);

/**
 * The starting prediction of a topic's accuracy (SPEED.13): the mean accuracy of its
 * neighbourhood's records, or the learner's overall accuracy when none has one.
 */
double startingPrediction(const Graph &graph, const SpeedState &state, int topic);

/** The topic's record, created at its starting prediction if it has none (SPEED.12). */
Accuracy &accuracyRecord(const Graph &graph, SpeedState &state, int topic);

/**
 * Counts one graded answer on `topic` (SPEED.7-11, SPEED.27). `correct` is false for a wrong or
 * unanswered question. A right answer also lands on every B with W(topic, B) > 0, a wrong one on
 * every A with W(A, topic) > 0, each with weight W. `weights` is `effectiveWeights(graph)`. An
 * answer from a source that does not count changes nothing.
 */
void countAnswer(const Graph &graph, const LinkRows &weights, SpeedState &state, int topic, AnswerSource source,
                 bool correct);

/** The speedup due to ability at accuracy `a` (SPEED.14): odds(a) / odds(0.8). */
double speedup(double a);

/** The slowdown due to the topic's difficulty figure `d` in (0, 1) (SPEED.15); 1 with no figure. */
double slowdown(std::optional<double> difficulty);

/** Speed at accuracy `a` and difficulty figure `d` (SPEED.16): speedup / slowdown within 0.5..2. */
double speedFrom(double a, std::optional<double> difficulty);

/**
 * The learner's speed on a topic now (SPEED.16-18), creating its record if it has none
 * (SPEED.12). Read it after the answers of the task causing the event are counted.
 */
double topicSpeed(const Graph &graph, SpeedState &state, int topic, std::optional<double> difficulty);

} // namespace omalearn
