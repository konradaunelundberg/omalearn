// The runtime's state, shared by its parts: runtime.cpp (the public calls and course lookups),
// record.cpp (the record and the saved open task), placement.cpp (showing items, and the
// diagnostic), tasks.cpp (the menu, lessons, reviews and quizzes) and screens.cpp (screens and
// status).
//
// The learner is the learner reducer's state (profile.h), read from the record by the record
// reader (record.h). Every change to it goes through a record event: the live path emits the
// event and reads it with the same reader replay uses, so replaying the record always rebuilds
// the same learner.
#pragma once

#include "omalearn/runtime.h"

#include "omalearn/calibration.h"
#include "omalearn/course.h"
#include "omalearn/record.h"
#include "omalearn/rng.h"

#include "check.h"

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

/** The record version the runtime writes (spec/record-format.md). */
constexpr int RECORD_VERSION = RECORD_FORMAT_VERSION;
/** The saved open task's layout (active.json); a save without it, or with another, is dropped. */
constexpr int ACTIVE_FORMAT = 2;
constexpr double SECONDS_PER_DAY = 86400;
/** Topic state `mastered`: a repetition interval (REP.8) of at least this many days. */
constexpr double MASTERED_DAYS = 30;
/** The menu's `minutes` for a review: a label for version-1 front ends only, which go with I5.18. */
constexpr double REVIEW_MENU_MINUTES = 3.5;

// --- Names -------------------------------------------------------------------------------
// Each enum has one table of the names it is written with, in enumerator order. The names
// are contract: active.json, the record and the screens use them (spec/screens.md,
// spec/record-format.md).

/** What the open task is. */
enum class ActiveKind { Placement, Lesson, Review, Quiz };
/**
 * The screen the open task is on. There is no `selfrate` screen: no self-rated item is served
 * (CONT.38), and a save on one does not read, so it is dropped. `Reference` is a review's topic
 * opened for reading (REV.10), over the question it goes back to.
 */
enum class Stage { PlacementQuestion, Placed, LessonIntro, Example, Question, Feedback, Summary, Reference };

constexpr const char *ACTIVE_KINDS[] = {"placement", "lesson", "review", "quiz"};
constexpr const char *STAGES[] = {"placement-question", "placed", "lesson-intro", "example",
                                  "question",           "feedback", "summary",     "reference"};
/** Confidences, as version-1 records hold them; read for `status().calibration` only. */
constexpr const char *CONFIDENCES[] = {"sure", "unsure", "guessing"};
/** XP bands (XP.10), in `XpBand` order. */
constexpr const char *XP_BANDS[] = {"bonus", "full", "most", "little", "zero", "penalty"};

constexpr std::span<const char *const> names(ActiveKind) { return ACTIVE_KINDS; }
constexpr std::span<const char *const> names(Stage) { return STAGES; }

template <class E> const char *nameOf(E e) { return names(e)[size_t(e)]; }

template <class E> E fromName(const std::string &name)
{
    const auto list = names(E{});
    for (size_t i = 0; i < list.size(); ++i)
        if (name == list[i])
            return E(i);
    throw std::runtime_error("unknown name \"" + name + "\"");
}

inline void to_json(json &j, ActiveKind e) { j = nameOf(e); }
inline void to_json(json &j, Stage e) { j = nameOf(e); }
inline void from_json(const json &j, ActiveKind &e) { e = fromName<ActiveKind>(j.get<std::string>()); }
inline void from_json(const json &j, Stage &e) { e = fromName<Stage>(j.get<std::string>()); }

inline std::invalid_argument misuse(const std::string &message) { return std::invalid_argument(message); }

// --- State -------------------------------------------------------------------------------

/** The answer on screen, between the learner giving it and it counting. */
struct Pending
{
    bool correct = false;
    std::string response;
    double seconds = 0;
    bool committed = false;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Pending, correct, response, seconds, committed)

/**
 * The open task, as saved to active.json. The record has the task too (its `started`, `asked`
 * and `answered` events); this adds only where on screen it is. `stage` names the screen.
 */
struct Active
{
    ActiveKind kind = ActiveKind::Placement;
    /** Lessons and reviews. */
    int topic = 0;
    /** Reviews: a remedial review (REM.13). Quizzes: a retake (QUIZ.27). */
    bool remedial = false;
    bool retake = false;
    Stage stage = Stage::PlacementQuestion;
    /** The KP on screen (index from 0). */
    int point = 0;
    std::string item;
    int itemTopic = 0;
    /** The order the options on screen are shown in (CONT.25): the item's, or its current part's. */
    std::vector<int> order;
    /** A stepped item (CONT.27): the part on screen (from 0), and the answers to the parts before it. */
    int part = 0;
    std::vector<std::string> partResponses;
    Day shownAt = 0;
    /** Answers recorded in this task; the record's open task has as many. */
    int answered = 0;
    /** Reviews: the KP of each question asked so far (REV.8). */
    std::vector<int> kps;
    /** Quizzes: `{topic, item, response, correct, seconds}` per question, for the summary. */
    json quizLog = json::array();
    int questions = 0;
    Day deadline = 0;
    bool timeUp = false;
    std::optional<Pending> pending;
    bool passed = false;
    int xp = 0;
    /** The finished task's XP band (XP.10), empty when it has none, and whether it was blown off (XP.17). */
    std::string band;
    bool blownOff = false;
    bool finished = false;
};

void to_json(json &j, const Active &a);
void from_json(const json &j, Active &a);

/** What `status()` reads of the record beside the learner: version-1 confidences and predictions, failed lessons. */
struct Tally
{
    /** Per confidence name: answers given with it, and how many of those were wrong. */
    std::map<std::string, std::pair<int, int>> confidence;
    /** The old engine's predictions on review and quiz answers, against how they went. */
    Calibration predictions;
    /** By topic: a lesson attempt on it failed (topic state `in-progress`). */
    std::vector<bool> failedLesson;
};

} // namespace detail

struct Runtime::State
{
    using json = nlohmann::json;
    using Active = detail::Active;
    using Pending = detail::Pending;

    LoadedCourse course;
    /** The course as the learner reducer reads it. */
    std::shared_ptr<const ProfileCourse> method;
    /** By topic: a topic of the course itself (GRAPH.31), and on the mastery floor (GRAPH.33). */
    std::vector<bool> taught;
    std::vector<bool> floor;
    bool comma = false;
    double learnerSeed = 0;

    /** The record as read so far, and the learner in it. */
    std::optional<RecordReader> reader;
    /** The record's version: 0 before its header. */
    int version = 0;
    bool enrolled = false;
    double seed = 0;
    detail::Tally tally;
    /** The open task's record events, from its `started` on (resume from the record). */
    std::vector<json> openEvents;

    std::optional<Active> active;
    std::vector<std::string> pending;

    State(const json &pack, const json &learner);

    // Course lookups (runtime.cpp)
    const Graph &graph() const { return course.graph; }
    const Profile &learner() const { return reader->profile(); }
    const json &topicJson(int topic) const { return course.topics[size_t(topic)]; }
    std::string idOf(int topic) const { return graph().topics[size_t(topic)].id; }
    std::string titleOf(int topic) const { return topicJson(topic).value("title", idOf(topic)); }
    int points(int topic) const { return int(topicJson(topic)["knowledgePoints"].size()); }
    const json &pointJson(int topic, int point) const { return topicJson(topic)["knowledgePoints"][size_t(point)]; }
    int indexOf(const std::string &id) const;
    const json &itemJson(int topic, const std::string &id) const;
    /** The KP (index from 0) of item `id` of `topic`. */
    int pointOf(int topic, const std::string &id) const;
    Rng rng(const std::string &key) const { return Rng(toUint32(seed)).fork(key); }
    bool learned(int topic) const { return learner().schedules[size_t(topic)].has_value(); }

    // The record (record.cpp)
    void startRecord();
    void read(const std::string &line);
    void emit(json event, Day at);
    void rebuildActive(Day now);
    bool fitsRecord(const Active &a) const;

    // Showing items, and the diagnostic (placement.cpp)
    const json &pickItem(int topic, int point, Rng &r) const;
    std::vector<int> orderOf(const json &item, int topic, int part) const;
    void show(const json &item, int topic, int point, Day now);
    /** How an answer to the question on screen was read: unreadable, a stepped item's part right with more to come, or the whole question. */
    enum class Reading { Issue, NextPart, Whole };
    Reading readAnswer(const json &input, detail::Checked &out);
    json placementNext(Day now);
    json placementDone(Day now);
    json placementAnswer(const json &input, Day now);

    // The menu, lessons, reviews, quizzes (tasks.cpp)
    Profile menuProfile(Day now) const;
    json menuJson(const Profile &p, Day now) const;
    json menu(Day now) const { return menuJson(menuProfile(now), now); }
    void offerMenu(Day now);
    json begin(const json &request, Day now);
    int lessonPoint() const;
    json question(Day now);
    void ask(int topic, int point, Rng &r, Day now);
    json example(int point, Day now);
    json reference(Day now);
    bool hasExample(int point) const;
    json answer(const json &input, Day now);
    json commit(Day now);
    void finishTask(Day now);
    void finishQuiz(const PenaltyState &before, Day now);
    json quizTimeUp(Day now);
    json proceed(Day now);

    // Screens and status (screens.cpp)
    static json withIssue(json screen, const std::string &issue)
    {
        screen["issue"] = issue;
        return screen;
    }
    json itemScreen(const json &item) const;
    json partScreen(const json &part, const std::vector<int> &order) const;
    json taskScreen() const;
    json screen(Day now) const;
    std::string topicState(int t) const;
    json status(Day now, Day utcOffset) const;
};

} // namespace omalearn
