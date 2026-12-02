// A learner's state and how finished tasks change it. The state holds only estimates
// and bookkeeping derived from what the learner has done; it can always be rebuilt by
// applying the same outcomes again in order.
#pragma once

#include "omalearn/belief.h"
#include "omalearn/credit.h"
#include "omalearn/graph.h"
#include "omalearn/memory.h"


#include <functional>
#include <memory>
#include <optional>

namespace omalearn {

// --- Courses ----------------------------------------------------------------------------

struct CourseDef
{
    std::string id;
    /** The topics the course takes a learner through. */
    std::vector<TopicId> topics;
    /** Topics assumed mastered by anyone taking the course, with all they depend on. */
    std::vector<TopicId> masteryFloor;
};

/** A course resolved against a graph. All lists are indexed by topic. */
struct Course
{
    std::string id;
    /** The course's own topics. */
    std::vector<bool> taught;
    /** Under the mastery floor: taken as known, never taught or tested. */
    std::vector<bool> assumed;
    /**
     * Everything a learner on this course may be given a lesson on: the course's topics
     * and any foundations they rest on that are not assumed.
     */
    std::vector<bool> teachable;
};

/**
 * Throws std::range_error if the course names an unknown topic, or one that is both
 * taught and under the mastery floor.
 */
Course compileCourse(const Graph &graph, const CourseDef &def);

// --- Learner state ----------------------------------------------------------------------

/** What is remembered about failed attempts at a lesson not yet passed. */
struct LessonTrouble
{
    int failures = 0;
    /** The knowledge point the last attempt got stuck at. */
    int stuckAt = 0;
    /** How many attempts in a row got stuck at that same point. */
    int stuckRepeats = 0;
    Day failedAt = 0;
    /** The learner's task count when it last failed, to tell how much work has come since. */
    int failedAtTask = 0;
    /**
     * Topics to review before the lesson is tried again: the key prerequisites of the
     * knowledge point the learner keeps getting stuck at. Empty until that has happened
     * often enough, and again once they have all been reviewed successfully.
     */
    std::vector<int> remediation;
};

/** A topic learned at a time; an entry of `LearnerState::recentlyLearned`. */
struct RecentlyLearned
{
    int topic = 0;
    Day at = 0;
};

/**
 * A topic owed a short re-test: a quiz question on it was missed, its review failed, or
 * it was answered wrongly while the learner was sure. The planner holds it back until a
 * little other work has come between (PlannerParams::retestAfterTasks).
 */
struct FollowUp
{
    int topic = 0;
    Day at = 0;
    /** The learner's task count when it was owed. */
    int atTask = 0;
};

struct LearnerState
{
    /** Memory per topic; empty for topics the learner does not count as knowing. */
    MemoryStates memory;
    /** Per topic: the probability that the learner has acquired it at all. */
    Belief belief;
    /** Per topic: trouble with its lesson, if any. */
    std::vector<std::optional<LessonTrouble>> trouble;
    /** Tasks finished so far. */
    int tasks = 0;
    /** Reviews finished since the last lesson attempt. */
    int reviewsSinceLesson = 0;
    /** The most recently learned topics, newest last. */
    std::vector<RecentlyLearned> recentlyLearned;
    /** Minutes of benchmark work done since the last quiz. */
    double workSinceQuiz = 0;
    /** Topics owed a short re-test, oldest first; one entry per topic. */
    std::vector<FollowUp> followUps;
    /**
     * Per-learner seed for the planner's interval jitter and contrast draws. Absent: 0.
     * A double because seeds are JSON numbers; it is cut to 32 bits where it is used.
     */
    std::optional<double> seed;
};

/** The old planner's task kinds, renamed beside the method's `TaskKind` (task.h) until the old models go. */
enum class PlanTaskKind { Lesson, Review, Quiz };

/** Their names: "lesson", "review", "quiz". */
std::string taskKindName(PlanTaskKind kind);
/** The kind with that name; std::range_error if there is none. */
PlanTaskKind taskKindFromName(const std::string &name);

/** One quiz question: a single timed question on one topic, without reference material. */
struct QuizAnswer
{
    int topic = 0;
    bool correct = false;
    /** The question's chance of being answered right by luck (spec/course-format.md, "Item"). */
    double guess = 0;
    /** The learner said they were unsure or guessing. A right answer then counts as hard. */
    bool unsure = false;
};

/**
 * A task the learner has finished, with the verdict the mastery rules gave. Which
 * fields mean something depends on `kind` and `passed`, as with a tagged union;
 * the named constructors below fill in exactly the right ones.
 */
struct Outcome
{
    PlanTaskKind kind = PlanTaskKind::Lesson;
    /** Lessons and reviews. */
    int topic = 0;
    Day at = 0;
    /** Lessons and reviews. */
    bool passed = false;
    /** Passed lessons and reviews. */
    PassGrade grade = GRADE::good;
    /** Failed lessons: the knowledge point the learner got stuck at. */
    int stuckAt = 0;
    /** Lessons and reviews: the mean chance of a lucky right answer over the topic's questions. */
    double guess = 0;
    /** Reviews: the confusable topic whose questions were mixed in (a contrast review), if any. */
    std::optional<int> mixedWith;
    /**
     * Contrast reviews: whether the partner's own questions passed, by the review rule's
     * miss limit, and their mean guess chance. Absent in records from before it was kept:
     * the partner then shares a passed review's credit and is left alone by a failed one.
     */
    std::optional<bool> mixedPassed;
    double mixedGuess = 0;
    /**
     * Lessons and reviews: topics answered wrongly while the learner was sure. Each is
     * owed a short re-test: a confident error, once corrected, is remembered unusually
     * well if it is retrieved again (hypercorrection; Butterfield & Metcalfe 2001).
     */
    std::vector<int> sureMisses;
    /** Quizzes. */
    std::vector<QuizAnswer> answers;

    static Outcome lessonPassed(int topic, Day at, PassGrade grade);
    static Outcome lessonFailed(int topic, Day at, int stuckAt);
    static Outcome reviewPassed(int topic, Day at, PassGrade grade, std::optional<int> mixedWith = std::nullopt);
    static Outcome reviewFailed(int topic, Day at, std::optional<int> mixedWith = std::nullopt);
    static Outcome quiz(Day at, const std::vector<QuizAnswer> &answers);
};

/**
 * Expected minutes of one review: what the planner counts a review as costing, and the
 * benchmark work it adds towards the next quiz. A lesson counts its own minutes.
 */
inline constexpr double REVIEW_MINUTES = 3.5;

/**
 * Minutes per quiz question: the quiz's time limit (15 minutes for 8 questions), what the
 * menu and planner count it as costing, and the XP a right answer earns.
 */
inline constexpr double QUIZ_QUESTION_MINUTES = 15.0 / 8.0;

struct LearnerParams
{
    /** How long, in days, an assumed topic's memory is trusted to last. */
    double assumedStability = 3650;
    /** How many recently learned topics to keep track of. */
    int recentlyLearnedKept = 12;
    /** Getting stuck at the same knowledge point this many times in a row calls for remediation. */
    int remediateAfterRepeats = 2;
    /**
     * How much of a review one quiz question counts as. A single question touches part
     * of a topic, and the learner is then shown the solution.
     */
    double quizWeight = 0.5;
    /**
     * The least chance of a right answer by luck, for answers given outside a diagnostic:
     * an outcome's own guess chance counts when it is higher (a choice question).
     */
    double guess = 0.03;
};

inline constexpr LearnerParams LEARNER_DEFAULTS{};

/** Everything the learner functions need: the models and their settings for one course. */
struct LearnerContext : CreditContext
{
    Course course;
    std::shared_ptr<const BeliefModel> belief;
    BeliefParams beliefParams;
    LearnerParams learner;
};

/**
 * The state of a learner starting a course. `belief` is where a diagnostic left off;
 * without one, the learner is taken to know only what the course assumes. Topics
 * believed known get a memory that is trusted for longer the surer the belief.
 */
LearnerState startLearner(const LearnerContext &ctx, Day now, const std::optional<Belief> &belief = std::nullopt,
                          double seed = 0);

LearnerState applyOutcome(const LearnerContext &ctx, const LearnerState &state, const Outcome &outcome);

/**
 * The system's one prediction: the probability that the learner answers a question on
 * `topic` correctly at `now`, unaided. `guess` is the question's own chance of a lucky
 * right answer; the learner floor (LearnerParams::guess) counts when it is higher. Every
 * model exists to make this number right, and it is what models are scored and fitted on.
 */
double predictCorrect(const LearnerContext &ctx, const LearnerState &state, int topic, Day now, double guess = 0);

/**
 * The knowledge frontier: teachable topics not yet learned whose prerequisites have all
 * been learned and are still retained, with retrievability at `now` of at least
 * `retained`. These are the topics a learner is ready for. A prerequisite below it has
 * review debt, so the planner offers its review and the lesson opens again after.
 */
std::vector<int> frontier(const Graph &graph, const Course &course, const Ladder &memory, const LearnerState &state,
                          Day now, double retained);

/** A task the learner can be offered. */
struct Task
{
    PlanTaskKind kind = PlanTaskKind::Lesson;
    /** Lessons and reviews. */
    int topic = 0;
    /** Reviews: a confusable, learned topic whose questions are mixed in (a contrast review). */
    std::optional<int> mixWith;
    /**
     * Quizzes: one timed question on each of these topics, without reference material.
     * Mixed reviews: the two or more topics reviewed, their questions shuffled together;
     * each topic is judged by its own review rule. `topic` is then the first of them.
     */
    std::vector<int> topics;

    bool mixedReview() const { return kind == PlanTaskKind::Review && topics.size() >= 2; }
    /** Only the fields this kind of task has. */
    json toJson() const;
    static Task fromJson(const json &in);
};

/** Chooses what to offer next, best first. An empty list means there is nothing to do now. */
using Planner = std::function<std::vector<Task>(const LearnerState &state, Day now)>;

} // namespace omalearn
