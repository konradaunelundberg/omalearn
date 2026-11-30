// The study flow: enrolling, the placement test, the menu, lessons, reviews and quizzes.
//
// Every change to what is known about the learner goes through a record event: the live
// path emits the event and applies it with the same function replay uses, so replaying
// the record always rebuilds the same learner.
#include "omalearn/runtime.h"

#include "check.h"
#include "omalearn/calibration.h"
#include "omalearn/course.h"
#include "omalearn/engine.h"
#include "omalearn/rng.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <stdexcept>

namespace omalearn {

using json = nlohmann::json;
using detail::Checked;

namespace {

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

const char *const RATINGS[] = {"again", "hard", "good", "easy"};
const char *const CONFIDENCE[] = {"sure", "unsure", "guessing"};

std::invalid_argument misuse(const std::string &message) { return std::invalid_argument(message); }

int ratingOf(const json &v)
{
    for (int i = 0; i < 4; ++i)
        if (v == RATINGS[i])
            return i + 1;
    if (v.is_number_integer() && v.get<int>() >= 1 && v.get<int>() <= 4)
        return v.get<int>();
    return 0;
}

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
    std::map<std::string, std::pair<int, int>> confidence;
    /** The engine's predictions on review and quiz questions, against how they went. */
    Calibration predictions;
};

/** The answer on screen, between the learner giving it and it counting. */
struct Pending
{
    bool correct = false;
    std::string response;
    std::string misconception;
    std::string confidence;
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

    json toJson() const
    {
        return {{"correct", correct},       {"response", response}, {"misconception", misconception},
                {"confidence", confidence}, {"seconds", seconds},   {"selfRating", selfRating},
                {"secondOpinion", secondOpinion}, {"reason", reason}, {"kept", kept}, {"committed", committed}};
    }
    static Pending fromJson(const json &j)
    {
        Pending p;
        p.correct = j.at("correct");
        p.response = j.at("response");
        p.misconception = j.at("misconception");
        p.confidence = j.at("confidence");
        p.seconds = j.at("seconds");
        p.selfRating = j.at("selfRating");
        p.secondOpinion = j.at("secondOpinion");
        p.reason = j.at("reason");
        p.kept = j.at("kept");
        p.committed = j.at("committed");
        return p;
    }
};

/** One topic of a mixed review: its own review, and the verdict once there is one. */
struct Part
{
    ReviewProgress progress;
    std::optional<bool> passed;
    PassGrade grade = GRADE::good;

    json toJson() const
    {
        return {{"progress", progress.toJson()}, {"passed", passed ? json(*passed) : json(nullptr)}, {"grade", grade}};
    }
    static Part fromJson(const json &j)
    {
        Part p;
        p.progress = ReviewProgress::fromJson(j.at("progress"));
        if (j.at("passed").is_boolean())
            p.passed = j["passed"].get<bool>();
        p.grade = j.at("grade");
        return p;
    }
};

/** The open task. `stage` names the screen it is on. */
struct Active
{
    std::string kind; // placement, lesson, review, quiz
    Task task;
    std::string stage; // placement-question, placed, lesson-intro, example, question, selfrate, feedback, summary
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

    json toJson() const
    {
        const auto list = [](const std::vector<QuizAnswer> &from) {
            json out = json::array();
            for (const QuizAnswer &a : from)
                out.push_back({{"topic", a.topic}, {"correct", a.correct}, {"guess", a.guess}, {"unsure", a.unsure}});
            return out;
        };
        const json quiz = list(answers);
        json j = {{"kind", kind},     {"task", task.toJson()}, {"stage", stage},         {"point", point},
                  {"item", item},     {"itemTopic", itemTopic}, {"order", order},       {"seen", seen},
                  {"shownAt", shownAt}, {"answers", quiz},     {"quizLog", quizLog},     {"deadline", deadline},
                  {"timeUp", timeUp}, {"tryFirst", tryFirst},  {"passed", passed},       {"xp", xp},
                  {"finished", finished}, {"marks", list(marks)}, {"sureMisses", sureMisses}};
        if (!parts.empty()) {
            j["parts"] = json::array();
            for (const Part &part : parts)
                j["parts"].push_back(part.toJson());
        }
        if (lesson)
            j["lesson"] = lesson->toJson();
        if (review)
            j["review"] = review->toJson();
        if (exampleFor)
            j["exampleFor"] = *exampleFor;
        if (pending)
            j["pending"] = pending->toJson();
        return j;
    }
    static Active fromJson(const json &j)
    {
        Active a;
        a.kind = j.at("kind");
        a.task = Task::fromJson(j.at("task"));
        a.stage = j.at("stage");
        a.point = j.at("point");
        a.item = j.at("item");
        a.itemTopic = j.at("itemTopic");
        a.order = j.at("order").get<std::vector<int>>();
        a.seen = j.at("seen").get<std::vector<std::string>>();
        a.shownAt = j.at("shownAt");
        const auto list = [](const json &from) {
            std::vector<QuizAnswer> out;
            for (const json &q : from)
                out.push_back({q.at("topic"), q.at("correct"), q.value("guess", 0.0), q.value("unsure", false)});
            return out;
        };
        a.answers = list(j.at("answers"));
        a.marks = list(j.value("marks", json::array()));
        a.sureMisses = j.value("sureMisses", std::vector<int>{});
        for (const json &part : j.value("parts", json::array()))
            a.parts.push_back(Part::fromJson(part));
        a.quizLog = j.at("quizLog");
        a.deadline = j.at("deadline");
        a.timeUp = j.at("timeUp");
        a.tryFirst = j.at("tryFirst");
        a.passed = j.at("passed");
        a.xp = j.at("xp");
        a.finished = j.at("finished");
        if (j.contains("lesson"))
            a.lesson = LessonProgress::fromJson(j["lesson"]);
        if (j.contains("review"))
            a.review = ReviewProgress::fromJson(j["review"]);
        if (j.contains("exampleFor"))
            a.exampleFor = j["exampleFor"].get<int>();
        if (j.contains("pending"))
            a.pending = Pending::fromJson(j["pending"]);
        return a;
    }
};

} // namespace

struct Runtime::State
{
    LoadedCourse course;
    EngineConfig config;
    Engine engine;
    bool comma = false;
    double learnerSeed = 0;
    std::optional<double> learnerLevel;

    Profile profile;
    std::optional<Active> active;
    /** Record lines known: replayed or emitted. */
    size_t lines = 0;
    std::vector<std::string> pending;

    State(const json &pack, const json &learner)
        : course(loadPack(pack)),
          engine(createEngine(course.graph, compileCourse(course.graph, course.course), config))
    {
        comma = detail::decimalComma(pack.value("language", "en"));
        learnerSeed = learner.is_object() ? learner.value("seed", 0.0) : 0.0;
        if (learner.is_object() && learner.contains("level") && learner["level"].is_number())
            learnerLevel = learner["level"].get<double>();
    }

    // --- Course lookups ------------------------------------------------------------------

    const Graph &graph() const { return course.graph; }
    const json &topicJson(int topic) const { return course.topics[size_t(topic)]; }
    std::string idOf(int topic) const { return graph().topics[size_t(topic)].id; }
    std::string titleOf(int topic) const { return topicJson(topic).value("title", idOf(topic)); }
    int points(int topic) const { return int(topicJson(topic)["knowledgePoints"].size()); }
    const json &pointJson(int topic, int point) const { return topicJson(topic)["knowledgePoints"][size_t(point)]; }

    int indexOf(const std::string &id) const
    {
        const auto i = graph().find(id);
        if (!i)
            throw std::runtime_error("the record names topic \"" + id + "\", which this course does not have");
        return *i;
    }

    const json &itemJson(int topic, const std::string &id) const
    {
        for (const json &kp : topicJson(topic)["knowledgePoints"])
            for (const json &item : kp["items"])
                if (item["id"] == id)
                    return item;
        throw std::runtime_error("no item \"" + id + "\" in topic \"" + idOf(topic) + "\"");
    }

    Rng rng(const std::string &key) const { return Rng(toUint32(profile.seed)).fork(key); }

    // --- The record ----------------------------------------------------------------------

    void emit(json event, Day at)
    {
        if (lines == 0) {
            pending.push_back(json{{"record", "omalearn"}, {"version", RECORD_VERSION}}.dump());
            ++lines;
        }
        event["at"] = at;
        apply(event);
        pending.push_back(event.dump());
        ++lines;
    }

    void apply(const json &e)
    {
        const std::string type = e.at("type");
        const Day at = e.at("at");
        if (type == "enrolled") {
            if (e.at("course") != course.course.id)
                throw std::runtime_error("the record is for course \"" + e["course"].get<std::string>() + "\", not \"" +
                                         course.course.id + "\"");
            profile = Profile();
            profile.enrolled = true;
            profile.seed = e.at("seed");
            profile.xpDay = std::floor(at);
            if (e.value("placement", false))
                profile.placement = Placement{engine.belief->prior(e.at("level").get<double>()), {}};
            else
                profile.learner = startLearner(engine, at, std::nullopt, profile.seed);
            return;
        }
        if (!profile.enrolled)
            throw std::runtime_error("the record has \"" + type + "\" before enrolling");
        if (type == "placement-answered") {
            if (!profile.placement)
                throw std::runtime_error("the record has a placement answer after placement");
            Observation o;
            o.topic = indexOf(e.at("topic"));
            o.response = responseFromName(e.at("response"));
            o.guess = e.at("guess");
            o.mayDecline = true;
            o.retrievability = 1;
            profile.placement->belief = engine.belief->observe(profile.placement->belief, o);
            profile.placement->asked.push_back(o.topic);
        } else if (type == "placed") {
            if (profile.placement) {
                profile.learner = startLearner(engine, at, profile.placement->belief, profile.seed);
                profile.placement.reset();
            }
        } else if (type == "answered") {
            if (e.contains("confidence")) {
                auto &[answers, wrong] = profile.confidence[e["confidence"].get<std::string>()];
                ++answers;
                wrong += e.at("correct").get<bool>() ? 0 : 1;
            }
            // Lessons teach as they ask, so only reviews and quizzes test the prediction.
            const std::string task = e.value("task", "");
            if (e.contains("predicted") && (task == "review" || task == "quiz"))
                profile.predictions.add(e["predicted"].get<double>(), e.at("correct").get<bool>());
        } else if (type == "finished") {
            if (!profile.learner)
                throw std::runtime_error("the record has a finished task before placement");
            profile.learner = applyOutcome(engine, *profile.learner, outcomeOf(e.at("outcome"), at));
            const int xp = e.at("xp");
            const double day = std::floor(at);
            profile.xpToday = (day == profile.xpDay ? profile.xpToday : 0) + xp;
            profile.xpDay = day;
            profile.xp += xp;
        }
        // Other types are for reading, not for rebuilding the learner.
    }

    json logged(const Outcome &o) const
    {
        if (o.kind == TaskKind::Quiz) {
            json answers = json::array();
            for (const QuizAnswer &a : o.answers) {
                json answer = {{"topic", idOf(a.topic)}, {"correct", a.correct}};
                if (a.guess > 0)
                    answer["guess"] = a.guess;
                if (a.unsure)
                    answer["unsure"] = true;
                answers.push_back(answer);
            }
            return {{"kind", "quiz"}, {"answers", answers}};
        }
        json j = {{"kind", taskKindName(o.kind)}, {"topic", idOf(o.topic)}, {"passed", o.passed}};
        if (o.passed)
            j["grade"] = o.grade;
        else if (o.kind == TaskKind::Lesson)
            j["stuckAt"] = o.stuckAt;
        if (o.guess > 0)
            j["guess"] = o.guess;
        if (!o.sureMisses.empty()) {
            j["sureMisses"] = json::array();
            for (const int t : o.sureMisses)
                j["sureMisses"].push_back(idOf(t));
        }
        if (o.kind == TaskKind::Review && o.mixedWith) {
            j["mixedWith"] = idOf(*o.mixedWith);
            if (o.mixedPassed)
                j["mixedPassed"] = *o.mixedPassed;
            if (o.mixedGuess > 0)
                j["mixedGuess"] = o.mixedGuess;
        }
        return j;
    }

    Outcome outcomeOf(const json &o, Day at) const
    {
        const std::string kind = o.at("kind");
        if (kind == "quiz") {
            std::vector<QuizAnswer> answers;
            for (const json &a : o.at("answers"))
                answers.push_back({indexOf(a.at("topic")), a.at("correct"), a.value("guess", 0.0), a.value("unsure", false)});
            return Outcome::quiz(at, answers);
        }
        const int topic = indexOf(o.at("topic"));
        const bool passed = o.at("passed");
        Outcome out;
        if (kind == "lesson") {
            out = passed ? Outcome::lessonPassed(topic, at, o.at("grade")) : Outcome::lessonFailed(topic, at, o.at("stuckAt"));
        } else {
            std::optional<int> mixed;
            if (o.contains("mixedWith"))
                mixed = indexOf(o["mixedWith"]);
            out = passed ? Outcome::reviewPassed(topic, at, o.at("grade"), mixed) : Outcome::reviewFailed(topic, at, mixed);
            if (o.contains("mixedPassed"))
                out.mixedPassed = o["mixedPassed"].get<bool>();
            out.mixedGuess = o.value("mixedGuess", 0.0);
        }
        out.guess = o.value("guess", 0.0);
        for (const json &t : o.value("sureMisses", json::array()))
            out.sureMisses.push_back(indexOf(t));
        return out;
    }

    /** XP is minutes of focused work for a typical learner; a failed task earns none, its work comes back. */
    int earned(const Outcome &o) const
    {
        if (o.kind == TaskKind::Quiz) {
            int right = 0;
            for (const QuizAnswer &a : o.answers)
                right += a.correct ? 1 : 0;
            return int(std::round(right * QUIZ_QUESTION_MINUTES));
        }
        if (!o.passed)
            return 0;
        return int(std::round(o.kind == TaskKind::Lesson ? graph().topics[size_t(o.topic)].lessonMinutes : REVIEW_MINUTES));
    }

    // --- Tasks ---------------------------------------------------------------------------

    bool learned(int topic) const { return profile.learner && profile.learner->memory[size_t(topic)].has_value(); }

    std::vector<int> learnedTaught() const
    {
        std::vector<int> out;
        for (int t = 0; t < graph().size(); ++t)
            if (engine.course.taught[size_t(t)] && learned(t))
                out.push_back(t);
        return out;
    }

    json taskJson(const Task &t, double minutes) const
    {
        json j = {{"kind", taskKindName(t.kind)}, {"minutes", minutes}};
        if (t.kind == TaskKind::Quiz) {
            j["topics"] = json::array();
            for (int topic : t.topics)
                j["topics"].push_back(idOf(topic));
            j["questions"] = t.topics.size();
            j["title"] = "Quiz";
        } else if (t.mixedReview()) {
            j["topics"] = json::array();
            j["topicTitles"] = json::array();
            for (int topic : t.topics) {
                j["topics"].push_back(idOf(topic));
                j["topicTitles"].push_back(titleOf(topic));
            }
            j["title"] = mixedTitle(t);
        } else {
            j["topic"] = idOf(t.topic);
            j["topicTitle"] = titleOf(t.topic);
            j["title"] = titleOf(t.topic);
            if (t.mixWith) {
                j["mixWith"] = idOf(*t.mixWith);
                j["mixWithTitle"] = titleOf(*t.mixWith);
                j["title"] = titleOf(t.topic) + ", mixed with " + titleOf(*t.mixWith);
            }
        }
        return j;
    }

    /** A mixed review's topics, as one title. Its questions do not say which topic they are on. */
    std::string mixedTitle(const Task &t) const
    {
        std::string title;
        for (int topic : t.topics)
            title += (title.empty() ? "" : ", ") + titleOf(topic);
        return title;
    }

    double quizMinutes(size_t questions) const { return double(questions) * QUIZ_QUESTION_MINUTES; }

    std::optional<Task> practiceQuiz() const
    {
        std::vector<int> pool = learnedTaught();
        if (int(pool.size()) < PRACTICE_QUIZ_MIN_TOPICS)
            return std::nullopt;
        Rng r = rng("practice-quiz:" + std::to_string(profile.learner->tasks));
        for (size_t i = pool.size(); i > 1; --i)
            std::swap(pool[i - 1], pool[size_t(r.intBelow(std::int64_t(i)))]);
        pool.resize(std::min<size_t>(pool.size(), PRACTICE_QUIZ_QUESTIONS));
        Task quiz;
        quiz.kind = TaskKind::Quiz;
        quiz.topics = pool;
        return quiz;
    }

    json menu(Day now) const
    {
        json tasks = json::array();
        if (!profile.enrolled) {
            tasks.push_back({{"kind", "placement"}, {"title", "Placement test"}});
            tasks.push_back({{"kind", "start"}, {"title", "Start from the beginning"}});
            return tasks;
        }
        if (profile.placement) {
            tasks.push_back({{"kind", "placement"}, {"title", "Placement test"}});
            return tasks;
        }
        bool quiz = false;
        for (const RankedTask &t : engine.plan(*profile.learner, now)) {
            quiz = quiz || t.kind == TaskKind::Quiz;
            tasks.push_back(taskJson(t, t.kind == TaskKind::Quiz ? quizMinutes(t.topics.size()) : t.minutes));
        }
        if (!quiz)
            if (const auto practice = practiceQuiz()) {
                json j = taskJson(*practice, quizMinutes(practice->topics.size()));
                j.erase("topics");
                j["title"] = "Practice quiz";
                j["practice"] = true;
                tasks.push_back(j);
            }
        return tasks;
    }

    json begin(const json &request, Day now)
    {
        if (active && !active->finished && active->stage != "placed")
            throw misuse("a task is open; finish it first");
        active.reset();
        const std::string kind = request.value("kind", "");
        if (kind == "placement" || kind == "start") {
            if (!profile.enrolled) {
                json e = {{"type", "enrolled"}, {"course", course.course.id}, {"contentVersion", course.pack["contentVersion"]},
                          {"seed", learnerSeed}, {"placement", kind == "placement"}};
                if (kind == "placement")
                    e["level"] = request.contains("level") ? request["level"].get<double>() : learnerLevel.value_or(lowestLevel());
                emit(e, now);
            } else if (!profile.placement) {
                throw misuse("the learner is already placed");
            }
            if (!profile.placement)
                return screen(now);
            active = Active();
            active->kind = "placement";
            return placementNext(now);
        }
        if (!profile.learner)
            throw misuse("enrol first: begin a placement or start");
        const TaskKind taskKind = taskKindFromName(kind);
        std::optional<Task> task;
        std::vector<std::string> requested;
        for (const json &id : request.value("topics", json::array()))
            requested.push_back(id.is_string() ? id.get<std::string>() : "");
        for (const RankedTask &t : engine.plan(*profile.learner, now)) {
            std::vector<std::string> ids;
            if (t.mixedReview())
                for (int topic : t.topics)
                    ids.push_back(idOf(topic));
            const bool same = t.kind == taskKind
                && (taskKind == TaskKind::Quiz
                    || (t.mixedReview() ? ids == requested : requested.empty() && idOf(t.topic) == request.value("topic", "")));
            if (same && !task)
                task = t;
        }
        if (!task && taskKind == TaskKind::Quiz)
            task = practiceQuiz();
        if (!task)
            throw misuse("that task is not on the menu");

        active = Active();
        active->kind = kind;
        active->task = *task;
        active->shownAt = now;
        if (taskKind == TaskKind::Lesson) {
            active->lesson = lessonStart(points(task->topic));
            active->tryFirst = profile.learner->belief[size_t(task->topic)] >= TRY_FIRST_BELIEF;
            active->stage = "lesson-intro";
            return screen(now);
        }
        if (task->mixedReview())
            active->parts = std::vector<Part>(task->topics.size());
        else if (taskKind == TaskKind::Review)
            active->review = REVIEW_START;
        else
            active->deadline = now + quizMinutes(task->topics.size()) / (24 * 60);
        return question(now);
    }

    double lowestLevel() const
    {
        double low = 0;
        bool any = false;
        for (int t = 0; t < graph().size(); ++t)
            if (engine.course.taught[size_t(t)]) {
                low = any ? std::min(low, graph().topics[size_t(t)].level) : graph().topics[size_t(t)].level;
                any = true;
            }
        return low;
    }

    // --- Placement -----------------------------------------------------------------------

    struct Candidate
    {
        int point;
        const json *item;
    };

    /**
     * The next item of `topic`: one not yet shown in this task, from knowledge point `point`
     * if it has one, else (unless `keepPoint`) from any of the topic's points; checkable items
     * before self-rated ones if `checkableFirst`. When every candidate has been shown, the one
     * shown longest ago, so an item never comes twice in a row while the topic has another.
     * In authored order if `inOrder`, else at random.
     */
    Candidate pick(int topic, int point, bool keepPoint, bool checkableFirst, bool inOrder, Rng &r) const
    {
        const std::vector<std::string> &seen = active->seen;
        auto lastShown = [&](const json &item) {
            const auto at = std::find(seen.rbegin(), seen.rend(), item["id"].get<std::string>());
            return at == seen.rend() ? -1 : int(seen.rend() - at) - 1;
        };
        std::vector<Candidate> scope;
        for (int k = 0; k < points(topic); ++k)
            if (k == point || !keepPoint)
                for (const json &item : pointJson(topic, k)["items"])
                    scope.push_back({k, &item});
        auto choose = [&](const std::vector<Candidate> &pool) {
            return inOrder ? pool.front() : pool[size_t(r.intBelow(std::int64_t(pool.size())))];
        };
        // Tiers of fresh items, best first: the point's checkable, the point's, the topic's checkable, the topic's.
        for (const bool samePoint : {true, false})
            for (const bool checkableOnly : {checkableFirst, false}) {
                std::vector<Candidate> pool;
                for (const Candidate &c : scope)
                    if ((!samePoint || c.point == point) && (!checkableOnly || (*c.item)["kind"] != "selfrated") &&
                        lastShown(*c.item) < 0)
                        pool.push_back(c);
                if (!pool.empty())
                    return choose(pool);
            }
        Candidate oldest = scope.front();
        for (const Candidate &c : scope)
            if (lastShown(*c.item) < lastShown(*oldest.item))
                oldest = c;
        return oldest;
    }

    void show(const json &item, int topic, int point, Day now, const std::string &key)
    {
        active->item = item["id"];
        active->itemTopic = topic;
        active->point = point;
        active->seen.push_back(active->item);
        active->shownAt = now;
        active->pending.reset();
        active->order.clear();
        if (item["kind"] == "choice") {
            for (int i = 0; i < int(item["options"].size()); ++i)
                active->order.push_back(i);
            if (item.value("shuffle", true)) {
                Rng r = rng("order:" + key);
                for (size_t i = active->order.size(); i > 1; --i)
                    std::swap(active->order[i - 1], active->order[size_t(r.intBelow(std::int64_t(i)))]);
            }
        }
    }

    json placementNext(Day now)
    {
        const Placement &p = *profile.placement;
        const auto topic = engine.belief->nextQuestion(p.belief, p.asked);
        if (!topic)
            return placementDone(now);
        // The most advanced case of the topic: answering it shows the whole topic is known.
        const std::string key = "placement:" + std::to_string(p.asked.size()) + ":" + idOf(*topic);
        Rng r = rng(key);
        const Candidate c = pick(*topic, points(*topic) - 1, false, true, false, r);
        show(*c.item, *topic, c.point, now, key);
        active->stage = "placement-question";
        return screen(now);
    }

    json placementDone(Day now)
    {
        emit({{"type", "placed"}}, now);
        active->stage = "placed";
        active->item.clear();
        return screen(now);
    }

    json placementAnswer(const json &input, Day now)
    {
        if (input.value("stop", false))
            return placementDone(now);
        const json &item = itemJson(active->itemTopic, active->item);
        Response response = Response::Declined;
        if (!input.value("dontKnow", false)) {
            if (item["kind"] == "selfrated") {
                const int rating = ratingOf(input.value("rating", json()));
                if (!rating)
                    return withIssue(screen(now), "rate your answer: again, hard, good or easy");
                response = rating >= 2 ? Response::Correct : Response::Incorrect;
            } else {
                const Checked c = detail::checkAnswer(item, input.value("answer", json()), active->order, comma);
                if (!c.readable)
                    return withIssue(screen(now), c.issue);
                response = c.correct ? Response::Correct : Response::Incorrect;
            }
        }
        emit({{"type", "placement-answered"}, {"topic", idOf(active->itemTopic)}, {"item", active->item},
              {"response", responseName(response)}, {"pace", 1.0}, {"guess", detail::guessChance(item)}},
             now);
        return placementNext(now);
    }

    // --- Lessons, reviews, quizzes ---------------------------------------------------------

    int ownTopic() const
    {
        return active->task.kind == TaskKind::Quiz ? active->task.topics[active->answers.size()] : active->task.topic;
    }

    /** Puts the next question in front of the learner: an unused item of the right topic and knowledge point. */
    json question(Day now)
    {
        const int own = active->task.mixedReview() ? nextMixedTopic() : ownTopic();
        // A contrast review (with a confusable partner) alternates: own topic first, then the partner.
        const std::optional<int> mate = active->task.kind == TaskKind::Review ? active->task.mixWith : std::nullopt;
        const int topic = mate && active->seen.size() % 2 == 1 ? *mate : own;
        const std::string key = std::to_string(profile.learner->tasks) + ":" + std::to_string(active->seen.size()) + ":" + idOf(topic);
        Rng r = rng("item:" + key);
        // A lesson asks about the knowledge point it has reached, in the authored order; reviews and quizzes mix them.
        const bool lesson = active->task.kind == TaskKind::Lesson;
        const int point = lesson ? active->lesson->point : int(r.intBelow(points(topic)));
        const Candidate c = pick(topic, point, lesson, active->task.kind == TaskKind::Quiz, lesson, r);
        show(*c.item, topic, c.point, now, key);
        active->stage = "question";
        return screen(now);
    }

    /**
     * A mixed review's next topic: drawn from those still undecided, never the one just
     * asked while another is left, so the learner cannot tell the topic from the order.
     */
    int nextMixedTopic() const
    {
        std::vector<int> open;
        for (size_t i = 0; i < active->parts.size(); ++i)
            if (!active->parts[i].passed)
                open.push_back(active->task.topics[i]);
        if (open.size() > 1 && !active->seen.empty())
            std::erase(open, active->itemTopic);
        Rng r = rng("mixed:" + std::to_string(profile.learner->tasks) + ":" + std::to_string(active->seen.size()));
        return open[size_t(r.intBelow(std::int64_t(open.size())))];
    }

    json example(int point, Day now)
    {
        active->stage = "example";
        active->point = point;
        active->item.clear();
        active->shownAt = now;
        active->exampleFor = point;
        return screen(now);
    }

    bool hasExample(int point) const
    {
        const json &kp = pointJson(active->task.topic, point);
        return kp.contains("example") || kp.contains("explanation");
    }

    json answer(const json &input, Day now)
    {
        if (!active)
            throw misuse("no task is open");
        if (active->stage == "placement-question")
            return placementAnswer(input, now);
        if (active->task.kind == TaskKind::Quiz && !active->finished && now > active->deadline)
            return quizTimeUp(now);
        if (active->stage == "feedback") {
            if (!input.value("keep", false) || !active->pending || active->pending->committed)
                throw misuse("nothing to answer on this screen; proceed");
            active->pending->kept = true;
            active->pending->correct = active->pending->rating() >= 2;
            return screen(now);
        }
        if (active->stage == "selfrate") {
            const int rating = ratingOf(input.value("rating", json()));
            if (!rating)
                return withIssue(screen(now), "rate your answer: again, hard, good or easy");
            active->pending->selfRating = rating;
            active->pending->correct = rating >= 2;
            if (active->task.kind == TaskKind::Quiz)
                return commit(now);
            active->stage = "feedback";
            return screen(now);
        }
        if (active->stage != "question")
            throw misuse("nothing to answer on this screen; proceed");
        if (input.value("showExample", false)) {
            if (active->task.kind != TaskKind::Lesson || !hasExample(active->point))
                throw misuse("this question has no example to show");
            return example(active->point, now);
        }

        const json &item = itemJson(active->itemTopic, active->item);
        Pending p;
        p.seconds = std::max(0.0, (now - active->shownAt) * SECONDS_PER_DAY);
        if (!input.value("dontKnow", false)) {
            p.confidence = input.value("confidence", "");
            if (std::find(std::begin(CONFIDENCE), std::end(CONFIDENCE), p.confidence) == std::end(CONFIDENCE))
                return withIssue(screen(now), "say how sure you are: sure, unsure or guessing");
            if (item["kind"] == "selfrated") {
                const json typed = input.value("answer", json());
                if (!typed.is_string() || typed.get<std::string>().find_first_not_of(" \t\n") == std::string::npos)
                    return withIssue(screen(now), "write your answer first");
                p.response = typed;
                active->pending = p;
                active->stage = "selfrate";
                return screen(now);
            }
            const Checked c = detail::checkAnswer(item, input.value("answer", json()), active->order, comma);
            if (!c.readable)
                return withIssue(screen(now), c.issue);
            p.correct = c.correct;
            p.response = c.response;
            p.misconception = c.misconception;
        }
        active->pending = p;
        if (active->task.kind == TaskKind::Quiz)
            return commit(now);
        active->stage = "feedback";
        commit(now);
        return screen(now);
    }

    /** Makes the answer on screen count: records it and moves the task's progress on. */
    json commit(Day now)
    {
        Pending &p = *active->pending;
        p.committed = true;
        const json &item = itemJson(active->itemTopic, active->item);
        const double guess = detail::guessChance(item);
        json e = {{"type", "answered"}, {"task", active->kind}, {"topic", idOf(active->itemTopic)},
                  {"item", active->item}, {"correct", p.correct}, {"seconds", p.seconds}, {"response", p.response},
                  {"predicted", predictCorrect(engine, *profile.learner, active->itemTopic, now, guess)}};
        if (!p.confidence.empty())
            e["confidence"] = p.confidence;
        if (!p.misconception.empty())
            e["misconception"] = p.misconception;
        if (p.selfRating) {
            e["selfRating"] = RATINGS[p.selfRating - 1];
            e["rating"] = RATINGS[p.rating() - 1];
        }
        if (p.secondOpinion) {
            e["secondOpinion"] = RATINGS[p.secondOpinion - 1];
            e["kept"] = p.kept;
        }
        emit(e, now);

        Answer marked;
        marked.correct = p.correct;
        marked.guess = guess;
        marked.unsure = p.confidence == "unsure" || p.confidence == "guessing";
        const int topic = active->task.mixedReview() ? active->itemTopic : ownTopic();
        if (active->task.kind != TaskKind::Quiz) {
            active->marks.push_back({active->itemTopic, p.correct, marked.guess, marked.unsure});
            if (!p.correct && p.confidence == "sure" && std::find(active->sureMisses.begin(), active->sureMisses.end(), active->itemTopic) == active->sureMisses.end())
                active->sureMisses.push_back(active->itemTopic);
        }
        std::optional<Outcome> outcome;
        if (active->task.mixedReview()) {
            const auto at = std::find(active->task.topics.begin(), active->task.topics.end(), topic);
            Part &part = active->parts[size_t(at - active->task.topics.begin())];
            const ReviewStep step = reviewAnswer(part.progress, marked, engine.mastery);
            part.progress = step.progress;
            if (step.verdict != Verdict::Continue) {
                part.passed = step.verdict == Verdict::Pass;
                part.grade = step.grade;
            }
            if (std::any_of(active->parts.begin(), active->parts.end(), [](const Part &x) { return !x.passed; }))
                return screen(now);
            // Every topic is judged: each gets its own review outcome, as if reviewed alone.
            std::vector<Outcome> outcomes;
            for (size_t i = 0; i < active->parts.size(); ++i) {
                const Part &done = active->parts[i];
                const int t = active->task.topics[i];
                outcomes.push_back(*done.passed ? Outcome::reviewPassed(t, now, done.grade) : Outcome::reviewFailed(t, now));
                judgeMarks(outcomes.back());
            }
            finish(outcomes, now);
            return screen(now);
        } else if (active->task.kind == TaskKind::Review && active->itemTopic != topic) {
            // A contrast review's partner question: it counts for the partner, at the end.
            return screen(now);
        } else if (active->task.kind == TaskKind::Lesson) {
            const LessonStep step = lessonAnswer(*active->lesson, marked, engine.mastery);
            if (step.verdict == Verdict::Continue)
                active->lesson = step.progress;
            else if (step.verdict == Verdict::Pass)
                outcome = Outcome::lessonPassed(topic, now, step.grade);
            else
                outcome = Outcome::lessonFailed(topic, now, step.stuckAt);
        } else if (active->task.kind == TaskKind::Review) {
            const ReviewStep step = reviewAnswer(*active->review, marked, engine.mastery);
            if (step.verdict == Verdict::Continue)
                active->review = step.progress;
            else if (step.verdict == Verdict::Pass)
                outcome = Outcome::reviewPassed(topic, now, step.grade, active->task.mixWith);
            else
                outcome = Outcome::reviewFailed(topic, now, active->task.mixWith);
        } else {
            // No feedback in a quiz: straight on, and the answers with their solutions at the end.
            active->quizLog.push_back({{"topic", active->itemTopic}, {"item", active->item}, {"response", p.response},
                                       {"correct", p.correct}});
            active->answers.push_back({topic, p.correct, marked.guess, marked.unsure});
            if (active->answers.size() < active->task.topics.size())
                return question(now);
            outcome = Outcome::quiz(now, active->answers);
        }
        if (outcome) {
            judgeMarks(*outcome);
            finish(*outcome, now);
        }
        return screen(now);
    }

    /** Fills in what a lesson's or review's answers say beyond the verdict: guessing, confident errors, a contrast partner. */
    void judgeMarks(Outcome &outcome) const
    {
        if (outcome.kind == TaskKind::Quiz)
            return;
        for (const int t : active->sureMisses)
            if (t == outcome.topic || t == outcome.mixedWith)
                outcome.sureMisses.push_back(t);
        const auto meanGuess = [&](int topic, int &count, int &misses) {
            double sum = 0;
            for (const QuizAnswer &m : active->marks)
                if (m.topic == topic) {
                    sum += m.guess;
                    ++count;
                    misses += m.correct ? 0 : 1;
                }
            return count ? sum / count : 0.0;
        };
        int count = 0, misses = 0;
        outcome.guess = meanGuess(outcome.topic, count, misses);
        if (outcome.mixedWith) {
            count = misses = 0;
            outcome.mixedGuess = meanGuess(*outcome.mixedWith, count, misses);
            if (count)
                outcome.mixedPassed = misses < engine.mastery.reviewFailMisses;
        }
    }

    void finish(const Outcome &outcome, Day now) { finish(std::vector<Outcome>{outcome}, now); }

    /** Records the task's outcomes: one, or one per topic of a mixed review. */
    void finish(const std::vector<Outcome> &outcomes, Day now)
    {
        active->finished = true;
        active->passed = true;
        active->xp = 0;
        for (const Outcome &outcome : outcomes) {
            const int xp = earned(outcome);
            emit({{"type", "finished"}, {"outcome", logged(outcome)}, {"xp", xp}}, now);
            active->passed = active->passed && (outcome.kind == TaskKind::Quiz || outcome.passed);
            active->xp += xp;
        }
        if (active->task.kind == TaskKind::Quiz) {
            active->stage = "summary";
            active->item.clear();
        }
    }

    json quizTimeUp(Day now)
    {
        active->timeUp = true;
        while (active->answers.size() < active->task.topics.size()) {
            const int topic = ownTopic();
            active->quizLog.push_back({{"topic", topic}, {"item", active->item}, {"response", ""}, {"correct", false}});
            active->answers.push_back({topic, false});
            active->item.clear();
        }
        finish(Outcome::quiz(now, active->answers), now);
        return screen(now);
    }

    json proceed(Day now)
    {
        if (!active || active->stage == "summary" || active->stage == "placed") {
            active.reset();
            return screen(now);
        }
        const std::string stage = active->stage;
        if (stage == "question" || stage == "selfrate" || stage == "placement-question") {
            if (active->task.kind == TaskKind::Quiz && now > active->deadline && active->kind == "quiz")
                return quizTimeUp(now);
            throw misuse("answer the question first");
        }
        if (stage == "lesson-intro") {
            if (!active->tryFirst && hasExample(0))
                return example(0, now);
            return question(now);
        }
        if (stage == "example")
            return question(now);
        // Feedback.
        if (!active->pending->committed)
            commit(now);
        if (active->finished) {
            active->stage = "summary";
            active->item.clear();
            return screen(now);
        }
        if (active->task.kind == TaskKind::Lesson) {
            const LessonProgress &lesson = *active->lesson;
            if (lesson.point != active->point) {
                // A learner doing well without the examples is not made to read the next one.
                if ((active->tryFirst && lesson.misses == 0) || !hasExample(lesson.point)) {
                    active->point = lesson.point;
                    return question(now);
                }
                return example(lesson.point, now);
            }
            // A miss on a problem tried first: now the worked example.
            if (active->tryFirst && !active->pending->correct && active->exampleFor != active->point && hasExample(active->point))
                return example(active->point, now);
        }
        return question(now);
    }

    json secondOpinion(const json &opinion, Day now)
    {
        const int rating = ratingOf(opinion.value("rating", json()));
        if (active && active->stage == "feedback" && active->pending && !active->pending->committed &&
            active->pending->selfRating && opinion.value("item", "") == active->item && rating) {
            active->pending->secondOpinion = rating;
            active->pending->reason = opinion.value("reason", "");
            active->pending->correct = active->pending->rating() >= 2;
        }
        return screen(now);
    }

    // --- Screens -------------------------------------------------------------------------

    static json withIssue(json screen, const std::string &issue)
    {
        screen["issue"] = issue;
        return screen;
    }

    json itemScreen(const json &item) const
    {
        json j = {{"id", item["id"]}, {"kind", item["kind"]}, {"prompt", item["prompt"]}};
        if (item["kind"] == "choice") {
            j["options"] = json::array();
            for (int i : active->order)
                j["options"].push_back(item["options"][size_t(i)]);
            j["multiple"] = item["correct"].size() > 1;
        }
        if (item["kind"] == "number") {
            j["decimalMark"] = comma ? "," : ".";
            if (item.contains("unit"))
                j["unit"] = item["unit"];
        }
        return j;
    }

    json taskScreen() const
    {
        json j = {{"kind", active->kind}};
        if (active->task.mixedReview()) {
            j["topics"] = json::array();
            for (int t : active->task.topics)
                j["topics"].push_back(idOf(t));
            j["title"] = mixedTitle(active->task);
        } else if (active->kind == "lesson" || active->kind == "review") {
            j["topic"] = idOf(active->task.topic);
            j["title"] = titleOf(active->task.topic);
        }
        if (active->kind == "lesson") {
            j["point"] = active->point;
            j["points"] = points(active->task.topic);
        }
        if (active->kind == "quiz") {
            j["question"] = active->answers.size() + 1;
            j["questions"] = active->task.topics.size();
            j["deadline"] = active->deadline;
        }
        return j;
    }

    json screen(Day now) const
    {
        if (!active) {
            return {{"kind", "menu"}, {"tasks", menu(now)}};
        }
        const std::string &stage = active->stage;
        json s = {{"kind", stage}};
        if (active->kind != "placement")
            s["task"] = taskScreen();
        if (stage == "placement-question") {
            s["number"] = profile.placement->asked.size() + 1;
            const json &item = itemJson(active->itemTopic, active->item);
            s["item"] = itemScreen(item);
            if (item["kind"] == "selfrated") {
                s["answer"] = item["answer"];
                s["rubric"] = item["rubric"];
            }
        } else if (stage == "placed") {
            s["learned"] = learnedTaught().size();
            s["topics"] = int(std::count(engine.course.taught.begin(), engine.course.taught.end(), true));
            s["ready"] = json::array();
            for (int t : frontier(graph(), engine.course, engine.memory, *profile.learner, now, config.planner.retained))
                s["ready"].push_back({{"topic", idOf(t)}, {"title", titleOf(t)}});
        } else if (stage == "lesson-intro") {
            const json &t = topicJson(active->task.topic);
            s["intro"] = t.value("intro", "");
            s["points"] = json::array();
            for (const json &kp : t["knowledgePoints"])
                s["points"].push_back(kp["title"]);
        } else if (stage == "example") {
            const json &kp = pointJson(active->task.topic, active->point);
            s["title"] = kp["title"];
            s["explanation"] = kp.value("explanation", "");
            if (kp.contains("example"))
                s["example"] = kp["example"];
        } else if (stage == "question") {
            const json &item = itemJson(active->itemTopic, active->item);
            s["kind"] = active->kind == "quiz" ? "quiz-question" : "question";
            s["item"] = itemScreen(item);
            if (active->kind == "lesson")
                s["canShowExample"] = hasExample(active->point);
        } else if (stage == "selfrate") {
            const json &item = itemJson(active->itemTopic, active->item);
            s["item"] = itemScreen(item);
            s["response"] = active->pending->response;
            s["answer"] = item["answer"];
            s["rubric"] = item["rubric"];
        } else if (stage == "feedback") {
            const json &item = itemJson(active->itemTopic, active->item);
            const Pending &p = *active->pending;
            s["item"] = itemScreen(item);
            s["correct"] = p.correct;
            s["response"] = p.response;
            s["expected"] = detail::expectedText(item, comma);
            s["solution"] = item["solution"];
            if (!p.misconception.empty())
                s["misconception"] = p.misconception;
            if (p.selfRating) {
                s["selfRating"] = RATINGS[p.selfRating - 1];
                s["rating"] = RATINGS[p.rating() - 1];
            }
            if (p.secondOpinion)
                s["secondOpinion"] = {{"rating", RATINGS[p.secondOpinion - 1]}, {"reason", p.reason},
                                      {"used", p.rating() == p.secondOpinion && p.secondOpinion != p.selfRating}};
            s["canKeep"] = p.secondOpinion && !p.kept && !p.committed && p.rating() != p.selfRating;
        } else if (stage == "summary") {
            s["passed"] = active->passed;
            s["xp"] = active->xp;
            if (active->kind == "quiz") {
                int right = 0;
                s["questions"] = json::array();
                for (const json &q : active->quizLog) {
                    right += q["correct"].get<bool>() ? 1 : 0;
                    json row = {{"topic", idOf(q["topic"])}, {"response", q["response"]}, {"correct", q["correct"]}};
                    if (!q["item"].get<std::string>().empty()) {
                        const json &item = itemJson(q["topic"], q["item"]);
                        row["prompt"] = item["prompt"];
                        row["expected"] = detail::expectedText(item, comma);
                        row["solution"] = item["solution"];
                    }
                    s["questions"].push_back(row);
                }
                s["score"] = right;
                s["timeUp"] = active->timeUp;
            }
            if (active->task.mixedReview()) {
                s["results"] = json::array();
                for (size_t i = 0; i < active->parts.size(); ++i) {
                    const int t = active->task.topics[i];
                    s["results"].push_back({{"topic", idOf(t)}, {"title", titleOf(t)}, {"passed", active->parts[i].passed.value_or(false)}});
                }
            }
        }
        return s;
    }

    // --- Status --------------------------------------------------------------------------

    // See spec/screens.md, "Topic states".
    std::string topicState(int t) const
    {
        if (engine.course.assumed[size_t(t)])
            return "mastered";
        if (const auto &memory = profile.learner ? profile.learner->memory[size_t(t)] : std::nullopt) {
            return engine.memory.dueAt(*memory, config.planner.target) - memory->last >= MASTERED_DAYS ? "mastered" : "learned";
        }
        const bool begun = active && !active->finished && active->kind == "lesson" && active->task.topic == t;
        const bool failed = profile.learner && profile.learner->trouble[size_t(t)].has_value();
        return begun || failed ? "in-progress" : "not-started";
    }

    json status(Day now) const
    {
        json s;
        s["course"] = {{"id", course.course.id},
                       {"title", course.pack.value("title", "")},
                       {"version", course.pack.value("version", "")},
                       {"contentVersion", course.pack["contentVersion"]}};
        s["enrolled"] = profile.enrolled;
        s["placing"] = profile.placement.has_value();
        s["xp"] = {{"total", profile.xp}, {"today", std::floor(now) == profile.xpDay ? profile.xpToday : 0}};
        s["tasks"] = profile.learner ? profile.learner->tasks : 0;
        int learnedCount = 0, taught = 0, due = 0;
        s["topics"] = json::array();
        for (const json &tj : course.pack["topics"]) {
            const int t = *graph().find(tj["id"]);
            json row = {{"id", tj["id"]}, {"title", tj["title"]}, {"state", topicState(t)}};
            if (profile.learner) {
                row["belief"] = profile.learner->belief[size_t(t)];
                if (const auto &memory = profile.learner->memory[size_t(t)]) {
                    row["retrievability"] = engine.memory.retrievability(*memory, now);
                    // Due when the planner takes it to be: at the topic's own, jittered target.
                    const double target = reviewTarget(config.planner, engine.memory, *memory,
                                                       profile.learner->seed.value_or(0), t);
                    row["dueAt"] = engine.memory.dueAt(*memory, target);
                    if (engine.course.taught[size_t(t)] && row["dueAt"].get<double>() <= now)
                        ++due;
                }
            }
            if (engine.course.taught[size_t(t)]) {
                ++taught;
                learnedCount += learned(t) ? 1 : 0;
            }
            s["topics"].push_back(row);
        }
        s["learned"] = learnedCount;
        s["taught"] = taught;
        s["due"] = due;
        json calibration = json::object();
        for (const char *c : CONFIDENCE) {
            const auto found = profile.confidence.find(c);
            const auto [answers, wrong] = found == profile.confidence.end() ? std::pair<int, int>{0, 0} : found->second;
            calibration[c] = {{"answers", answers}, {"wrong", wrong}};
        }
        const auto &sure = calibration["sure"];
        calibration["sureWrongRate"] = sure["answers"].get<int>() > 0
                                           ? json(double(sure["wrong"].get<int>()) / sure["answers"].get<int>())
                                           : json(nullptr);
        s["calibration"] = calibration;
        s["prediction"] = profile.predictions.report();
        return s;
    }
};

Runtime::Runtime(const json &pack, const json &learner) : m(std::make_unique<State>(pack, learner)) {}

Runtime::~Runtime() = default;

json Runtime::replay(std::span<const std::string> recordLines, Day now)
{
    m->profile = Profile();
    m->active.reset();
    m->pending.clear();
    m->lines = 0;
    bool header = false;
    for (const std::string &line : recordLines) {
        ++m->lines;
        if (line.find_first_not_of(" \t\r") == std::string::npos)
            continue;
        const std::string where = "record line " + std::to_string(m->lines) + ": ";
        json e;
        try {
            e = json::parse(line);
        } catch (const json::exception &) {
            throw std::runtime_error(where + "not JSON");
        }
        if (!header) {
            header = true;
            if (e.value("record", "") != "omalearn" || !e.contains("version") || !e["version"].is_number_integer())
                throw std::runtime_error(where + "not an OmaLearn record header");
            if (e["version"].get<int>() > RECORD_VERSION)
                throw std::runtime_error(where + "the record is from a newer OmaLearn (version " + e["version"].dump() + ")");
            continue;
        }
        try {
            m->apply(e);
        } catch (const std::exception &x) {
            throw std::runtime_error(where + x.what());
        }
    }
    return m->status(now);
}

json Runtime::status(Day now) const { return m->status(now); }
json Runtime::menu(Day now) const { return m->menu(now); }
json Runtime::begin(const json &task, Day now) { return m->begin(task, now); }
json Runtime::answer(const json &input, Day now) { return m->answer(input, now); }
json Runtime::proceed(Day now) { return m->proceed(now); }
json Runtime::secondOpinion(const json &opinion, Day now) { return m->secondOpinion(opinion, now); }
json Runtime::screen(Day now) const { return m->screen(now); }

json Runtime::active() const
{
    if (!m->active)
        return nullptr;
    json j = m->active->toJson();
    j["contentVersion"] = m->course.pack["contentVersion"];
    return j;
}

json Runtime::resume(const json &saved, Day now)
{
    m->active.reset();
    if (saved.is_object() && saved.value("contentVersion", json()) == m->course.pack["contentVersion"] && m->profile.enrolled) {
        try {
            Active a = Active::fromJson(saved);
            // A placement belongs to a learner being placed, a task to one who is placed.
            if ((a.kind == "placement") == m->profile.placement.has_value())
                m->active = a;
        } catch (const std::exception &) {
            // A damaged save loses only the open task; the record has everything else.
        }
    }
    return m->screen(now);
}

json Runtime::graph() const
{
    json topics = json::array(), links = json::array();
    for (const json &t : m->course.pack["topics"]) {
        const int i = *m->graph().find(t["id"]);
        topics.push_back({{"id", t["id"]}, {"title", t["title"]}, {"strand", t.value("strand", "")},
                          {"module", t.value("module", "")}, {"level", t["level"]}, {"state", m->topicState(i)}});
        for (const json &p : t["prerequisites"])
            links.push_back({{"from", p["topic"]}, {"to", t["id"]}, {"weight", p["weight"]}});
    }
    return {{"topics", topics}, {"links", links}};
}

std::vector<std::string> Runtime::takeEvents()
{
    std::vector<std::string> out;
    out.swap(m->pending);
    return out;
}

} // namespace omalearn
