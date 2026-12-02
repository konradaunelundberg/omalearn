// The runtime's state, shared by its parts: runtime.cpp (the public calls and course lookups),
// record.cpp (the record and the saved open task), placement.cpp (showing items, and the
// diagnostic), tasks.cpp (the menu, lessons, reviews and quizzes), aside.cpp (reference mode,
// look-back and flags), screens.cpp (screens and status) and settings.cpp (the daily goal and
// leagues).
//
// The learner is the learner reducer's state (profile.h), read from the record by the record
// reader (record.h). Every change to it goes through a record event: the live path emits the
// event and reads it with the same reader replay uses, so replaying the record always rebuilds
// the same learner.
#pragma once

#include "omalearn/runtime.h"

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

// --- Names -------------------------------------------------------------------------------
// Each enum has one table of the names it is written with, in enumerator order. The names
// are contract: active.json, the record and the screens use them (spec/screens.md,
// spec/record-format.md).

/** What the open task is. */
enum class ActiveKind { Placement, Lesson, Review, Quiz, Multistep };
/**
 * The screen the open task is on. There is no `selfrate` screen: no self-rated item is served
 * (CONT.38), and a save on one does not read, so it is dropped. Nor is there a `reference` stage:
 * reference mode is an aside (below), never saved, and an older save on one is dropped too.
 */
enum class Stage { PlacementQuestion, Placed, LessonIntro, Example, Question, Feedback, Summary, MultistepContext };

constexpr const char *ACTIVE_KINDS[] = {"placement", "lesson", "review", "quiz", "multistep"};
constexpr const char *STAGES[] = {"placement-question", "placed", "lesson-intro", "example", "question",
                                  "feedback",           "summary", "multistep-context"};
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
    /** CONT.41: the wrong-answer note the answer matched, or "". */
    std::string note;
};

// A save from before notes has no `note`.
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Pending, correct, response, seconds, committed, note)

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
    /** Reviews: an early review (SEL.30, REV.3). */
    bool early = false;
    bool retake = false;
    /** Quizzes: a course exam, `midterm` or `final` (QUIZ.42); empty for a quiz. */
    std::string exam;
    /** Quizzes: a practice test (QUIZ.49). */
    bool practice = false;
    /** The diagnostic: a refresher the learner asked for (PLACE.36). */
    bool refresher = false;
    Stage stage = Stage::PlacementQuestion;
    /** The KP on screen (index from 0); in a multistep, its question on screen (index from 0). */
    int point = 0;
    /** Multisteps: which one, an index into the course's list (CONT.30). */
    int multistep = 0;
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
    /** Quizzes and multisteps: `{topic, item, response, correct, seconds}` per question, for the summary. */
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
    /** The course the learner was promoted into as the task ended (GRAPH.37); empty for none. */
    std::string promoted;
};

/** A course exam's name in the record and on screens (spec/record-format.md, spec/screens.md). */
const char *examName(ExamKind kind);
/** A start window (QUIZ.43) as `{from, until}`, or null for none. */
json windowJson(const std::optional<ExamWindow> &w);

void to_json(json &j, const Active &a);
void from_json(const json &j, Active &a);

/**
 * Teaching material looked at beside the screen under it (spec/screens.md, Looking aside): a
 * topic in reference mode (LES.27, REV.10), a lesson's look-back (LES.9), or a KP's worked
 * example asked for again (LES.9). It is neither recorded nor saved, and changes nothing.
 */
struct Aside
{
    enum class Kind { Reference, LookBack, Example };
    Kind kind = Kind::Reference;
    /** Reference: the topic shown. Example: the KP (index from 0) of the open lesson. */
    int topic = 0;
    int point = 0;
};

/** What `status()` reads of the record beside the learner: failed lessons. */
struct Tally
{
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
    /**
     * By course of the package, then by topic: a topic of the course itself (GRAPH.31), and on
     * its mastery floor (GRAPH.33).
     */
    std::vector<std::vector<bool>> taughtBy;
    std::vector<std::vector<bool>> floorBy;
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
    /** What is open beside the screen, if anything; never saved (LES.9, LES.27). */
    std::optional<detail::Aside> aside;
    /** The `answered` events of the last lesson attempt started, for its look-back (LES.9). */
    std::vector<json> attemptAnswers;

    /**
     * One of the learner's other graphs (REP.7, SEL.8): its own runtime on its own record, which
     * this one asks only for reviews begun from its menu. `MenuTask::graph` g above 0 is
     * `others[g - 1]`.
     */
    struct Other
    {
        std::string id, title;
        std::unique_ptr<Runtime> runtime;
        /** Its record, as given and as written since; `next` is the first line not yet replayed. */
        std::vector<std::string> lines;
        std::size_t next = 0;
        /** Its open task is a review begun from this graph's menu. */
        bool openFromHere = false;
    };
    /** The other graphs that load, by course id (otherGraphs.cpp). */
    std::vector<Other> others;
    /** The other graphs skipped, as {id, title}: no pack, or a record that does not load with it (G-REP.11). */
    std::vector<json> skipped;
    /** The other graph whose review, begun here, is on screen. */
    std::optional<int> elsewhere;
    /** Lines for the other graphs' records, by course id, not yet taken. */
    json otherPending = json::object();
    /** This runtime is another graph's (REP.7): it records no menus of its own. */
    bool asOther = false;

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
    /** Multistep `m` of the pack (CONT.30). */
    const json &multistepJson(int m) const;
    /** The question on screen: a multistep's own, or a topic's item. */
    const json &shownItem() const;
    /** The identity of the question on screen, which its option orders come from (CONT.25). */
    QuestionId shownId(const json &item, int topic) const;
    Rng rng(const std::string &key) const { return Rng(toUint32(seed)).fork(key); }
    bool learned(int topic) const { return learner().schedules[size_t(topic)].has_value(); }
    /** The course the learner is enrolled in now (GRAPH.37, GRAPH.38), and its topics as above. */
    const CourseDef &enrolledDef() const { return course.courses[size_t(learner().enrolled)]; }
    const std::vector<bool> &taught() const { return taughtBy[size_t(learner().enrolled)]; }
    const std::vector<bool> &floor() const { return floorBy[size_t(learner().enrolled)]; }

    // The record (record.cpp)
    void startRecord();
    void read(const std::string &line);
    void emit(json event, Day at);
    void rebuildActive(Day now);
    bool fitsRecord(const Active &a) const;

    // Showing items, and the diagnostic (placement.cpp)
    const json &pickItem(int topic, int point, Rng &r) const;
    std::vector<int> orderOf(const json &item, int topic, int part) const;
    std::vector<std::vector<int>> blankOrdersOf(const json &item, int topic, int part) const;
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
    bool hasExample(int point) const;
    json answer(const json &input, Day now);
    json commit(Day now);
    void finishTask(Day now);
    void finishQuiz(const PenaltyState &before, Day now);
    json quizTimeUp(Day now);
    json proceed(Day now);
    json multistepQuestion(Day now);
    void finishMultistepRun(const PenaltyState &before, Day now);

    // Reference mode, look-back and flags (aside.cpp)
    static bool asksAside(const json &input);
    json lookAside(const json &input, Day now);
    bool lessonOpen() const;
    std::vector<int> lessonPrerequisites() const;
    json asideScreen(Day now) const;
    json pointsJson(int topic, int last, json &flags) const;
    json flagOf(int topic, const std::string &about, const std::string &id) const;
    // The learner's other graphs (others.cpp)
    void loadOthers(const json &graphs);
    void restartOthers();
    void advanceOthers(std::optional<Day> upTo);
    void otherLine(int g, const std::string &line, bool notify);
    void seeOthers();
    void forwardOther(int g);
    State &otherState(int g) const { return *others[size_t(g)].runtime->m; }
    json fromOther(json screen) const;
    json otherStep(json screen, Day now);
    json beginElsewhere(int g, int topic, Day now);
    json beginReviewFrom(int topic, const std::string &from, Day now);
    void rebuildElsewhere(Day now);
    json graphsJson(Day now) const;
    bool taskOpen() const { return elsewhere || (active && !active->finished && active->stage != detail::Stage::Placed); }

    // Screens and status (screens.cpp)
    static json withIssue(json screen, const std::string &issue)
    {
        screen["issue"] = issue;
        return screen;
    }
    json itemScreen(const json &item) const;
    json partScreen(const json &part, const std::vector<int> &order, const std::vector<std::vector<int>> &blankOrders) const;
    json taskScreen() const;
    json screen(Day now) const;
    std::string topicState(int t) const;
    std::optional<double> topicProgress(int t) const;
    json status(Day now, Day utcOffset, const json &others) const;

    // The daily goal and leagues (settings.cpp)
    json leagueJson(Day now, Day utcOffset, const json &others) const;
    json set(const json &input, Day now, Day utcOffset);
    json chooseCourse(const json &id, Day now, Day utcOffset);
    json setHolistic(const json &on, Day now, Day utcOffset);
    json setGravity(const json &mark, Day now, Day utcOffset);
    json setTestPrep(const json &mode, Day now, Day utcOffset);
    json askRefresher(const json &ask, Day now, Day utcOffset);
    json askCleanSlate(const json &ask, Day now, Day utcOffset);
    json setExams(const json &input, Day now, Day utcOffset);
    json coursesJson() const;
    json settle(const json &others, Day now, Day utcOffset);
};

} // namespace omalearn
