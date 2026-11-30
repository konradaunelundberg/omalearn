// The runtime's state, shared by its parts: runtime.cpp (the public calls and course lookups),
// record.cpp (record events and the saved open task), placement.cpp, tasks.cpp (lessons,
// reviews and quizzes) and screens.cpp (screens and status).
//
// Every change to what is known about the learner goes through a record event: the live
// path emits the event and applies it with the same function replay uses, so replaying
// the record always rebuilds the same learner.
#pragma once

#include "omalearn/runtime.h"

#include "omalearn/calibration.h"
#include "omalearn/course.h"
#include "omalearn/engine.h"
#include "omalearn/rng.h"

#include <cstdlib>
#include <map>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

namespace omalearn {

namespace detail {

using json = nlohmann::json;

constexpr int RECORD_VERSION = 1;
constexpr double SECONDS_PER_DAY = 86400;
/** A learner this likely to know a topic already tries its questions before seeing the examples. */
constexpr double TRY_FIRST_BELIEF = 0.7;
/** A practice quiz, taken when none is due: at most this many questions. */
constexpr int PRACTICE_QUIZ_QUESTIONS = 8;
/** A practice quiz is offered once this many topics are learned. */
constexpr int PRACTICE_QUIZ_MIN_TOPICS = 2;
/** A second opinion this many rating steps from the learner's replaces it, unless they keep theirs. */
constexpr int OPINION_STEPS = 2;
/** A topic is mastered once its memory is trusted to hold this many days between reviews. */
constexpr double MASTERED_DAYS = 30;

// --- Names -------------------------------------------------------------------------------
// Each enum has one table of the names it is written with, in enumerator order. The names
// are contract: active.json, the record and the screens use them (spec/screens.md,
// spec/record-format.md).

/** What the open task is. */
enum class ActiveKind { Placement, Lesson, Review, Quiz };
/** The screen the open task is on. */
enum class Stage { PlacementQuestion, Placed, LessonIntro, Example, Question, Selfrate, Feedback, Summary };
/** How sure the learner said they were. None for "I don't know". */
enum class Confidence { None, Sure, Unsure, Guessing };

constexpr const char *ACTIVE_KINDS[] = {"placement", "lesson", "review", "quiz"};
constexpr const char *STAGES[] = {"placement-question", "placed", "lesson-intro", "example",
                                  "question",           "selfrate", "feedback",   "summary"};
constexpr const char *CONFIDENCES[] = {"", "sure", "unsure", "guessing"};
/** Self-ratings 1 to 4. */
constexpr const char *RATINGS[] = {"again", "hard", "good", "easy"};

constexpr std::span<const char *const> names(ActiveKind) { return ACTIVE_KINDS; }
constexpr std::span<const char *const> names(Stage) { return STAGES; }
constexpr std::span<const char *const> names(Confidence) { return CONFIDENCES; }

template <class E> const char *nameOf(E e) { return names(e)[size_t(e)]; }

template <class E> std::optional<E> parseName(const std::string &name)
{
    const auto list = names(E{});
    for (size_t i = 0; i < list.size(); ++i)
        if (name == list[i])
            return E(i);
    return std::nullopt;
}

template <class E> E fromName(const std::string &name)
{
    if (const auto e = parseName<E>(name))
        return *e;
    throw std::runtime_error("unknown name \"" + name + "\"");
}

inline void to_json(json &j, ActiveKind e) { j = nameOf(e); }
inline void to_json(json &j, Stage e) { j = nameOf(e); }
inline void to_json(json &j, Confidence e) { j = nameOf(e); }
inline void from_json(const json &j, ActiveKind &e) { e = fromName<ActiveKind>(j.get<std::string>()); }
inline void from_json(const json &j, Stage &e) { e = fromName<Stage>(j.get<std::string>()); }
inline void from_json(const json &j, Confidence &e) { e = fromName<Confidence>(j.get<std::string>()); }

inline ActiveKind activeKindOf(TaskKind kind)
{
    return kind == TaskKind::Lesson ? ActiveKind::Lesson : kind == TaskKind::Review ? ActiveKind::Review : ActiveKind::Quiz;
}

/** A rating by name or as 1 to 4; 0 if it is neither. */
int ratingOf(const json &v);

inline std::invalid_argument misuse(const std::string &message) { return std::invalid_argument(message); }

// --- State -------------------------------------------------------------------------------

struct Placement
{
    Belief belief;
    std::vector<int> asked;
};

struct Profile
{
    bool enrolled = false;
    double seed = 0;
    std::optional<Placement> placement;
    std::optional<LearnerState> learner;
    int xp = 0;
    double xpDay = 0;
    int xpToday = 0;
    /** Per confidence: answers given with it, and how many of those were wrong. */
    std::map<Confidence, std::pair<int, int>> confidence;
    /** The engine's predictions on review and quiz questions, against how they went. */
    Calibration predictions;
};

/** The answer on screen, between the learner giving it and it counting. */
struct Pending
{
    bool correct = false;
    std::string response;
    std::string misconception;
    Confidence confidence = Confidence::None;
    double seconds = 0;
    int selfRating = 0;
    int secondOpinion = 0;
    std::string reason;
    bool kept = false;
    bool committed = false;

    int rating() const
    {
        const bool replaced = secondOpinion && !kept && std::abs(secondOpinion - selfRating) >= OPINION_STEPS;
        return replaced ? secondOpinion : selfRating;
    }
    bool unsure() const { return confidence == Confidence::Unsure || confidence == Confidence::Guessing; }
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Pending, correct, response, misconception, confidence, seconds, selfRating,
                                   secondOpinion, reason, kept, committed)

/** One topic of a mixed review: its own review, and the verdict once there is one. */
struct Part
{
    ReviewProgress progress;
    std::optional<bool> passed;
    PassGrade grade = GRADE::good;
};

/** The open task, as saved to active.json (spec/record-format.md). `stage` names the screen it is on. */
struct Active
{
    ActiveKind kind = ActiveKind::Placement;
    Task task;
    Stage stage = Stage::PlacementQuestion;
    int point = 0;
    std::string item;
    int itemTopic = 0;
    std::vector<int> order;
    std::vector<std::string> seen;
    Day shownAt = 0;
    std::optional<LessonProgress> lesson;
    std::optional<ReviewProgress> review;
    std::vector<QuizAnswer> answers;
    /** Lessons and reviews: each counted answer, on the topic its question came from. */
    std::vector<QuizAnswer> marks;
    /** Lessons and reviews: topics of answers that were wrong while the learner was sure. */
    std::vector<int> sureMisses;
    /** Mixed reviews: one part per topic of `task.topics`. */
    std::vector<Part> parts;
    json quizLog = json::array();
    Day deadline = 0;
    bool timeUp = false;
    bool tryFirst = false;
    std::optional<int> exampleFor;
    std::optional<Pending> pending;
    bool passed = false;
    int xp = 0;
    bool finished = false;
};

void to_json(json &j, const Active &a);
void from_json(const json &j, Active &a);

} // namespace detail

struct Runtime::State
{
    using json = nlohmann::json;
    using Active = detail::Active;
    using Pending = detail::Pending;

    LoadedCourse course;
    EngineConfig config;
    Engine engine;
    bool comma = false;
    double learnerSeed = 0;
    std::optional<double> learnerLevel;

    detail::Profile profile;
    std::optional<Active> active;
    /** Record lines known: replayed or emitted. */
    size_t lines = 0;
    std::vector<std::string> pending;

    State(const json &pack, const json &learner);

    // Course lookups (runtime.cpp)
    const Graph &graph() const { return course.graph; }
    const json &topicJson(int topic) const { return course.topics[size_t(topic)]; }
    std::string idOf(int topic) const { return graph().topics[size_t(topic)].id; }
    std::string titleOf(int topic) const { return topicJson(topic).value("title", idOf(topic)); }
    int points(int topic) const { return int(topicJson(topic)["knowledgePoints"].size()); }
    const json &pointJson(int topic, int point) const { return topicJson(topic)["knowledgePoints"][size_t(point)]; }
    int indexOf(const std::string &id) const;
    const json &itemJson(int topic, const std::string &id) const;
    Rng rng(const std::string &key) const { return Rng(toUint32(profile.seed)).fork(key); }
    bool learned(int topic) const { return profile.learner && profile.learner->memory[size_t(topic)].has_value(); }
    std::vector<int> learnedTaught() const;
    double lowestLevel() const;

    // The record (record.cpp)
    void emit(json event, Day at);
    void apply(const json &e);
    json logged(const Outcome &o) const;
    Outcome outcomeOf(const json &o, Day at) const;
    int earned(const Outcome &o) const;

    // Showing items (placement.cpp)
    struct Candidate
    {
        int point;
        const json *item;
    };
    Candidate pick(int topic, int point, bool keepPoint, bool checkableFirst, bool inOrder, Rng &r) const;
    void show(const json &item, int topic, int point, Day now, const std::string &key);

    // Placement (placement.cpp)
    json placementNext(Day now);
    json placementDone(Day now);
    json placementAnswer(const json &input, Day now);

    // Lessons, reviews, quizzes (tasks.cpp)
    json taskJson(const Task &t, double minutes) const;
    std::string mixedTitle(const Task &t) const;
    double quizMinutes(size_t questions) const { return double(questions) * QUIZ_QUESTION_MINUTES; }
    std::optional<Task> practiceQuiz() const;
    json menu(Day now) const;
    json begin(const json &request, Day now);
    int ownTopic() const;
    json question(Day now);
    int nextMixedTopic() const;
    json example(int point, Day now);
    bool hasExample(int point) const;
    json answer(const json &input, Day now);
    json commit(Day now);
    void judgeMarks(Outcome &outcome) const;
    void finish(const Outcome &outcome, Day now) { finish(std::vector<Outcome>{outcome}, now); }
    void finish(const std::vector<Outcome> &outcomes, Day now);
    json quizTimeUp(Day now);
    json proceed(Day now);
    json secondOpinion(const json &opinion, Day now);

    // Screens and status (screens.cpp)
    static json withIssue(json screen, const std::string &issue)
    {
        screen["issue"] = issue;
        return screen;
    }
    json itemScreen(const json &item) const;
    json taskScreen() const;
    json screen(Day now) const;
    std::string topicState(int t) const;
    json status(Day now) const;
};

} // namespace omalearn
