// A seeded whole-course simulation through the runtime (I5.20): simulated learners who answer each
// question right with probability p study a course for a number of days with a fixed daily XP
// budget, always taking the menu's first task. Everything the engine decides comes from the real
// runtime, through its JSON boundary; the harness only answers and counts.
//
// What it counts, and the statements behind each count:
// - lesson attempts per topic: first-try pass rate, pass within two attempts, second attempts
//   passed after a first failure (LES.25);
// - reviews per lesson and per learned topic, with authored weights and with all weights removed
//   (FIRE.27); reviews done per day and topics due at the start of each day (storms);
// - each review's cause: what last pulled its topic towards due (see `Cause`);
// - FIRE.18 at each implicit credit a receiver is offered: blocked (speed < 1) or not, how often
//   that flips per topic, and how many offers fall near speed 1. Speeds are read with the core's
//   own speed module, fed the same answers in the same order as the runtime feeds it (SPEED.7,
//   SPEED.18, FIRE.24), because the runtime does not show speeds.
#pragma once

#include <omalearn/course.h>
#include <omalearn/graph.h>
#include <omalearn/runtime.h>
#include <omalearn/speed.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <regex>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace sim {

using nlohmann::json;

/** Why a review was served: what last pulled its topic towards due before it. */
enum class Cause {
    /** Plain forgetting: the topic's last own event passed (REP.9, REP.10). */
    Natural,
    /** Its schedule is still the diagnostic's: no own event since it was placed (PLACE.22). */
    Placed,
    /** An implicit penalty from a failed review or lesson on another topic made it due or nearer (FIRE.9). */
    Penalty,
    /** A quiz miss: the topic's own failed quiz event, or an implicit penalty from one (QUIZ.33, REP.14). */
    QuizMiss,
    /** The remedial review a quiz miss adds (REV.27). */
    Remedial,
    /** Its own failed review left it due (REP.22). */
    OwnFail,
};
constexpr int CAUSES = 6;
inline const char *causeName(Cause c)
{
    constexpr std::array<const char *, CAUSES> names{"natural", "placed", "penalty", "quiz-miss", "remedial", "own-fail"};
    return names[std::size_t(c)];
}

struct Config
{
    /** The chance of answering any question right. */
    double p = 0.8;
    std::uint64_t seed = 1;
    int days = 60;
    /** The learner stops for the day once this much XP is earned (or nothing is on the menu). */
    int dailyXp = 40;
    /** Answers the diagnostic at `p` (a learner who knows the course); otherwise "I don't know" throughout. */
    bool diagnostic = false;
    /** Stop on the first day that begins with the course complete (GRAPH.37), for study-time estimates. */
    bool untilComplete = false;
};

struct Result
{
    // LES.25
    int lessonAttempts = 0;
    int lessonsPassed = 0;
    int firstTries = 0, firstTryPasses = 0;
    int passedWithinTwo = 0;
    int firstFailures = 0, secondAfterFailPasses = 0;
    // FIRE.27 and storms
    int topicsLearned = 0;
    int placed = 0;
    int reviews = 0, reviewsFailed = 0;
    std::array<int, CAUSES> reviewsBy{};
    int peakReviewsPerDay = 0;
    int peakDue = 0;
    double dueDays = 0; // sum over days of topics due at the start of the day
    int days = 0;
    /** Topics an implicit penalty took from not due to due (FIRE.9), and the most by one task. */
    int madeDueByPenalty = 0, madeDueByQuiz = 0, mostMadeDueByOneTask = 0;
    int quizzes = 0, quizQuestions = 0, quizMisses = 0, mostRemedialFromOneQuiz = 0;
    /** Reviews done by the time the last lesson passed (FIRE.27 while lessons still come). */
    int reviewsWhileLearning = 0;
    /** Topics due at the start of each of the first 14 days, summed over learners (PLACE.22's backlog). */
    std::array<int, 14> dueByDay{};
    // FIRE.18
    int creditOffers = 0, creditBlocked = 0, nearOne = 0, nearOneBlocked = 0, flips = 0;
    double receiverSpeeds = 0; // summed over credit offers
    // Study time: XP earned (one XP is about a minute of focused work, XP.1), by task kind
    // (lesson, review, quiz, multistep), and the learners who completed the course with their days.
    int xp = 0;
    std::array<int, 4> xpBy{};
    int completed = 0, daysToComplete = 0;

    Result &operator+=(const Result &o)
    {
        lessonAttempts += o.lessonAttempts;
        lessonsPassed += o.lessonsPassed;
        firstTries += o.firstTries;
        firstTryPasses += o.firstTryPasses;
        passedWithinTwo += o.passedWithinTwo;
        firstFailures += o.firstFailures;
        secondAfterFailPasses += o.secondAfterFailPasses;
        topicsLearned += o.topicsLearned;
        placed += o.placed;
        reviews += o.reviews;
        reviewsFailed += o.reviewsFailed;
        for (int c = 0; c < CAUSES; ++c)
            reviewsBy[std::size_t(c)] += o.reviewsBy[std::size_t(c)];
        peakReviewsPerDay = std::max(peakReviewsPerDay, o.peakReviewsPerDay);
        peakDue = std::max(peakDue, o.peakDue);
        dueDays += o.dueDays;
        days += o.days;
        madeDueByPenalty += o.madeDueByPenalty;
        madeDueByQuiz += o.madeDueByQuiz;
        mostMadeDueByOneTask = std::max(mostMadeDueByOneTask, o.mostMadeDueByOneTask);
        quizzes += o.quizzes;
        quizQuestions += o.quizQuestions;
        quizMisses += o.quizMisses;
        mostRemedialFromOneQuiz = std::max(mostRemedialFromOneQuiz, o.mostRemedialFromOneQuiz);
        reviewsWhileLearning += o.reviewsWhileLearning;
        for (std::size_t d = 0; d < dueByDay.size(); ++d)
            dueByDay[d] += o.dueByDay[d];
        creditOffers += o.creditOffers;
        creditBlocked += o.creditBlocked;
        nearOne += o.nearOne;
        nearOneBlocked += o.nearOneBlocked;
        flips += o.flips;
        receiverSpeeds += o.receiverSpeeds;
        xp += o.xp;
        for (std::size_t k = 0; k < xpBy.size(); ++k)
            xpBy[k] += o.xpBy[k];
        completed += o.completed;
        daysToComplete += o.daysToComplete;
        return *this;
    }

    static double share(int a, int b) { return b ? double(a) / b : 0; }
    double firstTryRate() const { return share(firstTryPasses, firstTries); }
    double withinTwoRate() const { return share(passedWithinTwo, firstTries); }
    double secondAfterFailRate() const { return share(secondAfterFailPasses, firstFailures); }
    double reviewsPerLesson() const { return share(reviews, lessonsPassed); }
    double reviewsPerTopic() const { return share(reviews, topicsLearned); }
    double reviewsPerLessonWhileLearning() const { return share(reviewsWhileLearning, lessonsPassed); }
};

/** A course package read from a folder, as `buildPack` takes it. */
inline omalearn::PackageFiles packageFiles(const std::filesystem::path &dir)
{
    auto read = [](const std::filesystem::path &path) {
        std::ifstream in(path, std::ios::binary);
        std::ostringstream s;
        s << in.rdbuf();
        return s.str();
    };
    omalearn::PackageFiles files{{"course.yaml", read(dir / "course.yaml")}};
    for (const auto &entry : std::filesystem::directory_iterator(dir / "topics"))
        files["topics/" + entry.path().filename().string()] = read(entry.path());
    return files;
}

/**
 * The same package with no encompassing weights at all (FIRE.27): every prerequisite written
 * without a weight passes no credit (GRAPH.26), and `encompasses` lines are dropped.
 */
inline omalearn::PackageFiles withoutWeights(omalearn::PackageFiles files)
{
    const std::regex weighted(R"(\{topic: ([A-Za-z0-9_-]+), weight: [0-9.]+\})");
    const std::regex encompasses(R"((^|\n)encompasses:[^\n]*)");
    for (auto &[name, text] : files)
        if (name.rfind("topics/", 0) == 0)
            text = std::regex_replace(std::regex_replace(text, encompasses, ""), weighted, "$1");
    return files;
}

/** splitmix64: the same numbers on every platform, unlike the standard distributions. */
struct Rng
{
    std::uint64_t state;
    // Learner seeds 1, 2, 3... start far apart: the seed is mixed before it becomes the state.
    explicit Rng(std::uint64_t seed) : state(mix(seed ^ 0x5DEECE66Dull)) {}
    static std::uint64_t mix(std::uint64_t z)
    {
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }
    double uniform() { return double(mix(state += 0x9E3779B97F4A7C15ull) >> 11) * 0x1.0p-53; }
};

class Simulation
{
public:
    Simulation(const json &pack, Config config)
        : config_(config), pack_(pack), loaded_(omalearn::loadPack(pack)), weights_(omalearn::effectiveWeights(loaded_.graph)),
          speed_(omalearn::newSpeedState(loaded_.graph)), rt_(pack, json{{"seed", config.seed}}), rng_(config.seed)
    {
        for (const json &t : pack_["topics"])
            for (const json &kp : t["knowledgePoints"])
                for (const json &i : kp["items"])
                    items_[t["id"].get<std::string>() + "/" + i["id"].get<std::string>()] = i;
        for (const json &m : pack_.value("multisteps", json::array()))
            for (const json &q : m["questions"])
                items_[m["id"].get<std::string>() + "/" + q["id"].get<std::string>()] = q;
        cause_.assign(std::size_t(loaded_.graph.size()), Cause::Natural);
        blocked_.assign(std::size_t(loaded_.graph.size()), std::nullopt);
        attempts_.assign(std::size_t(loaded_.graph.size()), {});
    }

    Result run()
    {
        now_ = 100.75; // a learner who studies in the evening
        place();
        for (int day = 0; day < config_.days; ++day) {
            now_ = 100.75 + day;
            if (config_.untilComplete && rt_.status(now_).value("complete", false)) {
                ++r_.completed;
                r_.daysToComplete += day;
                break;
            }
            const int due = rt_.status(now_)["due"].get<int>();
            r_.peakDue = std::max(r_.peakDue, due);
            r_.dueDays += due;
            if (std::size_t(day) < r_.dueByDay.size())
                r_.dueByDay[std::size_t(day)] = due;
            ++r_.days;
            int xp = 0, reviews = 0;
            for (int task = 0; task < 40 && xp < config_.dailyXp; ++task) {
                const json next = pick();
                if (next.is_null())
                    break;
                const json summary = doTask(next);
                xp += summary.value("xp", 0);
                r_.xp += summary.value("xp", 0);
                const std::string k = next["kind"];
                r_.xpBy[k == "lesson" ? 0 : k == "review" ? 1 : k == "quiz" ? 2 : 3] += summary.value("xp", 0);
                reviews += next["kind"] == "review";
            }
            r_.peakReviewsPerDay = std::max(r_.peakReviewsPerDay, reviews);
        }
        // LES.25: per topic, from its attempts in order.
        for (const std::vector<bool> &a : attempts_) {
            if (a.empty())
                continue;
            ++r_.firstTries;
            r_.firstTryPasses += a[0];
            r_.passedWithinTwo += a[0] || (a.size() > 1 && a[1]);
            if (!a[0] && a.size() > 1) {
                ++r_.firstFailures;
                r_.secondAfterFailPasses += a[1];
            }
        }
        for (const json status = rt_.status(now_); const json &t : status["topics"])
            r_.topicsLearned += t.contains("dueAt");
        return r_;
    }

private:
    Config config_;
    json pack_;
    omalearn::LoadedCourse loaded_;
    omalearn::LinkRows weights_;
    omalearn::SpeedState speed_;
    omalearn::Runtime rt_;
    Rng rng_;
    double now_ = 0;
    json screen_;
    std::map<std::string, json> items_;
    std::vector<Cause> cause_;
    std::vector<std::optional<bool>> blocked_;
    std::vector<std::vector<bool>> attempts_;
    Result r_;

    int index(const std::string &id) const { return loaded_.graph.indexOf.at(id); }

    json show(json s)
    {
        screen_ = std::move(s);
        return screen_;
    }

    /** The answer to the question on screen, right or wrong. */
    json input(bool right) const
    {
        const json &shown = screen_["item"];
        const json task = screen_.value("task", json::object());
        // A multistep's questions are kept under its id, a lesson's or review's under its topic.
        const std::string prefix = task.contains("required") ? task.value("id", "") : task.value("topic", "");
        const std::string id = shown["id"];
        // Item ids are unique only within a topic (spec/course-format.md) and a quiz or the
        // diagnostic names no topic, so among items with the id, take the one that is on screen.
        std::vector<const json *> found;
        for (const auto &[key, value] : items_)
            if ((prefix.empty() || key.rfind(prefix + "/", 0) == 0) && key.substr(key.find('/') + 1) == id)
                found.push_back(&value);
        if (found.size() > 1)
            std::erase_if(found, [&](const json *item) { return !isShown(*item, shown); });
        if (found.size() != 1)
            throw std::runtime_error("sim: " + std::string(found.empty() ? "no" : "more than one") + " item " + id);
        return {{"answer", answerOf(*found[0], shown, right)}};
    }

    /** Whether `item` is the one `shown`: the same prompt, and the same options in some order (CONT.25). */
    static bool isShown(const json &item, const json &shown)
    {
        const auto sorted = [](json list) {
            std::sort(list.begin(), list.end());
            return list;
        };
        if (item.value("prompt", "") != shown.value("prompt", ""))
            return false;
        if (shown.contains("options") && sorted(item.value("options", json::array())) != sorted(shown["options"]))
            return false;
        if (shown.contains("blanks")) {
            const json blanks = item.value("blanks", json::array());
            if (blanks.size() != shown["blanks"].size())
                return false;
            for (std::size_t b = 0; b < blanks.size(); ++b)
                if (sorted(blanks[b]["options"]) != sorted(shown["blanks"][b]["options"]))
                    return false;
        }
        return true;
    }

    /** An answer to `item` as `shown` (spec/screens.md, "Item"): an item, or a stepped item's part. */
    static json answerOf(const json &item, const json &shown, bool right)
    {
        const std::string kind = item["kind"];
        if (kind == "number") {
            const json &v = item["value"];
            return right ? (v.is_string() ? v.get<std::string>() : v.dump()) : "999999";
        }
        if (kind == "text")
            return right ? item["accept"][0].get<std::string>() : "no idea";
        if (kind == "expression")
            return right ? item["value"].get<std::string>() : "999999";
        if (kind == "choice")
            return shownIndex(item["options"], item["correct"], shown["options"], right);
        if (kind == "select") {
            json out = json::array();
            for (std::size_t b = 0; b < item["blanks"].size(); ++b)
                out.push_back(shownIndex(item["blanks"][b]["options"], item["blanks"][b]["correct"],
                                         shown["blanks"][b]["options"], right || b > 0));
            return out;
        }
        if (kind == "stepped") {
            const std::size_t part = shown["part"];
            return answerOf(item["parts"][part], shown["parts"][part], right);
        }
        throw std::runtime_error("sim: cannot answer an item of kind " + kind);
    }

    /** The shown index of the right option (a format-1 pack writes `correct` as a list), or of a wrong one. */
    static int shownIndex(const json &options, const json &correct, const json &shown, bool right)
    {
        const json &key = options[(correct.is_array() ? correct[0] : correct).get<std::size_t>()];
        for (std::size_t k = 0; k < shown.size(); ++k)
            if ((shown[k] == key) == right)
                return int(k);
        throw std::runtime_error("sim: no option to choose");
    }

    bool draw() { return rng_.uniform() < config_.p; }

    /** The diagnostic (PLACE.5): answered at p, or "I don't know" throughout (PLACE.14). */
    void place()
    {
        show(rt_.begin({{"kind", "placement"}}, now_));
        for (int guard = 0; guard < 500 && screen_["kind"] == "placement-question"; ++guard) {
            now_ += 20.0 / 86400;
            show(rt_.answer(config_.diagnostic ? input(draw()) : json{{"dontKnow", true}}, now_));
        }
        if (screen_["kind"] != "placed")
            throw std::runtime_error("sim: the diagnostic did not end");
        show(rt_.proceed(now_));
        rt_.takeEvents();
        for (const json status = rt_.status(now_); const json &t : status["topics"])
            if (t.contains("dueAt")) {
                cause_[std::size_t(index(t["id"]))] = Cause::Placed; // PLACE.22
                ++r_.placed;
            }
    }

    json pick() const
    {
        for (const json &t : rt_.menu(now_)) {
            const std::string kind = t["kind"];
            if (kind == "lesson" || kind == "review" || kind == "quiz" || kind == "multistep")
                return t;
        }
        return nullptr;
    }

    /** Each scheduled topic's due time now (REP.10), by graph index. */
    std::vector<std::optional<double>> dueTimes() const
    {
        std::vector<std::optional<double>> out(std::size_t(loaded_.graph.size()));
        for (const json status = rt_.status(now_); const json &t : status["topics"])
            if (t.contains("dueAt"))
                out[std::size_t(index(t["id"]))] = t["dueAt"].get<double>();
        return out;
    }

    json doTask(const json &task)
    {
        const std::string kind = task["kind"];
        const auto before = dueTimes();
        const double startedAt = now_;
        if (kind == "review") {
            const int t = index(task["topic"]);
            ++r_.reviews;
            ++r_.reviewsBy[std::size_t(task.value("remedial", false) ? Cause::Remedial : cause_[std::size_t(t)])];
        }
        show(rt_.begin(task, now_));
        json summary;
        for (int guard = 0; guard < 500; ++guard) {
            const std::string k = screen_["kind"];
            if (k == "summary") {
                summary = screen_;
                show(rt_.proceed(now_));
                break;
            }
            if (k == "question" || k == "quiz-question") {
                now_ += 20.0 / 86400;
                show(rt_.answer(input(draw()), now_));
            } else
                show(rt_.proceed(now_));
        }
        if (summary.is_null())
            throw std::runtime_error("sim: a task did not end");
        const auto after = dueTimes();
        account(task, summary, before, after, startedAt);
        mirrorSpeed(before);
        return summary;
    }

    /** Lesson attempts, review outcomes and each topic's cause after a task. */
    void account(const json &task, const json &summary, const std::vector<std::optional<double>> &before,
                 const std::vector<std::optional<double>> &after, double startedAt)
    {
        const std::string kind = task["kind"];
        std::set<int> own;
        const bool passed = summary.value("passed", false);
        if (kind == "lesson") {
            const int t = index(task["topic"]);
            own.insert(t);
            ++r_.lessonAttempts;
            r_.lessonsPassed += passed;
            if (passed)
                r_.reviewsWhileLearning = r_.reviews;
            attempts_[std::size_t(t)].push_back(passed);
            if (passed)
                cause_[std::size_t(t)] = Cause::Natural;
        } else if (kind == "review") {
            const int t = index(task["topic"]);
            own.insert(t);
            r_.reviewsFailed += !passed;
            cause_[std::size_t(t)] = passed ? Cause::Natural : Cause::OwnFail; // REP.22
        } else if (kind == "quiz") {
            ++r_.quizzes;
            int missed = 0;
            for (const json &q : summary["questions"]) {
                const int t = index(q["topic"]);
                ++r_.quizQuestions;
                if (q["correct"]) {
                    cause_[std::size_t(t)] = Cause::Natural; // its own pass; a penalty from another miss shows below
                    continue;
                }
                own.insert(t);
                ++missed;
                cause_[std::size_t(t)] = Cause::QuizMiss; // QUIZ.31-33, REP.14; REV.27 adds its remedial review
            }
            r_.quizMisses += missed;
            r_.mostRemedialFromOneQuiz = std::max(r_.mostRemedialFromOneQuiz, missed);
        }
        // FIRE.9: a topic not the task's own whose due time came nearer was penalised implicitly.
        int madeDue = 0;
        for (std::size_t t = 0; t < after.size(); ++t) {
            if (own.count(int(t)) || !before[t] || !after[t])
                continue;
            const bool wasDue = *before[t] <= startedAt, isDue = *after[t] <= now_;
            if (!wasDue && *after[t] < *before[t] - 1e-9) {
                cause_[t] = kind == "quiz" ? Cause::QuizMiss : Cause::Penalty;
                if (isDue) {
                    ++madeDue;
                    (kind == "quiz" ? r_.madeDueByQuiz : r_.madeDueByPenalty)++;
                }
            }
        }
        r_.mostMadeDueByOneTask = std::max(r_.mostMadeDueByOneTask, madeDue);
    }

    /** Reads a topic's speed as the runtime does at a source event (SPEED.18), noting FIRE.18 offers. */
    void read(int topic, bool creditOffer)
    {
        const double s = omalearn::topicSpeed(loaded_.graph, speed_, topic, std::nullopt);
        if (!creditOffer)
            return;
        const bool blocked = s < 1; // FIRE.18
        ++r_.creditOffers;
        r_.receiverSpeeds += s;
        r_.creditBlocked += blocked;
        if (s >= 0.9 && s < 1.1) {
            ++r_.nearOne;
            r_.nearOneBlocked += blocked;
        }
        std::optional<bool> &last = blocked_[std::size_t(topic)];
        r_.flips += last && *last != blocked;
        last = blocked;
    }

    /** One source event's speed reads, in flow's order: its own topic, then each scheduled receiver (FIRE.24). */
    void sourceEvent(int topic, bool passed, const std::vector<std::optional<double>> &scheduled)
    {
        read(topic, false);
        for (const omalearn::Link &to : omalearn::reachedTopics(weights_, topic, passed))
            if (scheduled[std::size_t(to.topic)])
                read(to.topic, passed);
    }

    /** Feeds the task's answers to the speed module, then its source events (SPEED.7, SPEED.18, QUIZ.34). */
    void mirrorSpeed(const std::vector<std::optional<double>> &scheduled)
    {
        using omalearn::TaskKind;
        std::vector<std::pair<int, bool>> answers;
        for (const std::string &line : rt_.takeEvents()) {
            const json e = json::parse(line);
            const std::string type = e.value("type", "");
            if (type == "answered" && e["task"] != "quiz")
                answers.emplace_back(index(e["topic"]), e["correct"].get<bool>());
            if (type != "finished")
                continue;
            const json &o = e["outcome"];
            const std::string kind = o["kind"];
            if (kind == "lesson" || kind == "review") {
                const TaskKind k = kind == "lesson" ? TaskKind::Lesson : TaskKind::Review;
                for (const auto &[t, right] : answers)
                    omalearn::countAnswer(loaded_.graph, weights_, speed_, t, k, right);
                // FIRE.11: a failed lesson sends nothing and reads no speed.
                if (kind == "review" || o["passed"].get<bool>())
                    sourceEvent(index(o["topic"]), o["passed"].get<bool>(), scheduled);
            } else if (kind == "quiz") {
                for (const json &a : o["answers"])
                    omalearn::countAnswer(loaded_.graph, weights_, speed_, index(a["topic"]), TaskKind::Quiz,
                                          a["correct"].get<bool>());
                for (const json &a : o["answers"])
                    if (scheduled[std::size_t(index(a["topic"]))])
                        sourceEvent(index(a["topic"]), a["correct"].get<bool>(), scheduled);
            }
            answers.clear();
        }
    }
};

inline Result simulate(const json &pack, const Config &config) { return Simulation(pack, config).run(); }

/** `learners` learners with seeds 1..learners, summed. */
inline Result simulateMany(const json &pack, Config config, int learners)
{
    Result total;
    for (int s = 1; s <= learners; ++s) {
        config.seed = std::uint64_t(s);
        total += simulate(pack, config);
    }
    return total;
}

} // namespace sim
