// Golden snapshots of the method's pure modules (schedule, flow, speed, xp, taskrun): fixed or
// seeded input tables whose every output is kept in tests/golden/engine.json, so any change in
// what these modules compute shows up as a diff. The conformance tests say what is right; these
// only say what changed. Each case names the statements whose functions it snapshots.
#include "golden.h"
#include "method_support.h"

#include <omalearn/flow.h>
#include <omalearn/rng.h>
#include <omalearn/schedule.h>
#include <omalearn/speed.h>
#include <omalearn/taskrun.h>
#include <omalearn/xp.h>

#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <vector>

using namespace omalearn;
using namespace method;
using testing::golden;
using testing::json;

namespace {

json toJson(const Schedule &s) { return {s.reps, s.memory, s.last}; }

json toJson(const std::optional<Schedule> &s) { return s ? toJson(*s) : json(nullptr); }

json toJson(const std::optional<RepetitionEvent> &e)
{
    return e ? json{e->time, e->passed, e->q} : json(nullptr);
}

json toJson(const Schedules &schedules)
{
    json out = json::array();
    for (const std::optional<Schedule> &s : schedules)
        out.push_back(toJson(s));
    return out;
}

json toJson(const Accuracy &a) { return {a.assessment, a.practice}; }

json toJson(const SpeedState &state)
{
    json topics = json::array();
    for (const std::optional<Accuracy> &a : state.topics)
        topics.push_back(a ? toJson(*a) : json(nullptr));
    return {{"topics", topics}, {"overall", toJson(state.overall)}};
}

const char *verdictName(RunVerdict v)
{
    return v == RunVerdict::Pass ? "pass" : v == RunVerdict::Fail ? "fail" : "continue";
}

/** Answers drawn with `rng`, each right with probability `p`. */
std::vector<bool> drawAnswers(Rng &rng, int count, double p)
{
    std::vector<bool> answers;
    for (int i = 0; i < count; i++)
        answers.push_back(rng.next() < p);
    return answers;
}

/**
 * The graph the flow and speed snapshots run on: a chain e <- d <- c <- b <- a with mixed weights,
 * a second prerequisite of a, a module shared by b and c, and an encompassing link a -> d.
 */
std::vector<TopicDef> goldenTopics()
{
    return {topic("e"),
            topic("d", {w("e", 1)}),
            topic("c", {w("d", 0.6)}, "m"),
            topic("b", {w("c", 1)}, "m"),
            topic("f"),
            topic("a", {w("b", 0.8), w("f", 0.4)}, "", {w("d", 0.5)})};
}

} // namespace

TEST_CASE("golden schedule: REP.8 REP.9 REP.10 REP.14-21 REP.6 PLACE.22 REP.27")
{
    json intervals = json::array();
    for (double reps : {0.0, 0.5, 1.0, 1.7, 2.0, 3.0, 4.0, 4.5, 5.0, 6.0, 7.3})
        intervals.push_back({reps, repetitionInterval(reps)});

    json discounts = json::array();
    for (double m : {0.0, 0.25, 0.5, 0.6, 0.75, 0.9, 1.0})
        discounts.push_back({m, earlyDiscount(m)});

    // One topic's life: a lesson, then events at fixed times with mixed pass, q and speed.
    struct Step
    {
        RepetitionEvent event;
        double speed;
    };
    const std::vector<Step> steps = {{{3, true, 1}, 1},       {{9, true, 0.75}, 1.3},  {{14, false, 0.4}, 1},
                                     {{15, true, 1}, 0.7},    {{40, true, 0.8}, 1},    {{41, true, 1}, 2},
                                     {{200, false, 0}, 0.5},  {{201, true, 0.6}, 1}};
    const RepetitionEvent lesson{0, true, 0.9};
    Schedule s = *lessonSchedule(lesson, 1.1);
    json life = json::array({{{"event", "lesson"}, {"schedule", toJson(s)}, {"due", dueAt(s)}}});
    for (const Step &step : steps) {
        const double now = step.event.time;
        json row = {{"memoryBefore", currentMemory(s, now)},
                    {"dueBefore", isDue(s, now)},
                    {"overdue", overdueDecay(s, now)},
                    {"raw", rawCredit(step.event)}};
        s = applyEvent(s, step.event, step.speed);
        row["schedule"] = toJson(s);
        row["due"] = dueAt(s);
        row["progress"] = masteryProgress(s.reps);
        life.push_back(row);
    }

    json credited = json::array();
    for (double raw : {-0.5, 0.0, 0.3, 1.0})
        credited.push_back(toJson(applyCredit({2, 0.7, 10}, 12, raw >= 0, raw, 1.2)));

    json placed = json::array();
    for (double b : {0.0, 1.0, 2.5, 4.0})
        placed.push_back(toJson(placedSchedule(b, 30)));

    golden("method.schedule", {{"intervals", intervals},
                               {"discounts", discounts},
                               {"life", life},
                               {"failedLesson", toJson(lessonSchedule({0, false, 0.2}, 1))},
                               {"credited", credited},
                               {"placed", placed},
                               {"profile", {profileProgress(std::nullopt, false), profileProgress(s, false),
                                            profileProgress(s, true)}}});
}

TEST_CASE("golden flow: FIRE.6 FIRE.10-28 REP.6")
{
    const Weighted g(goldenTopics());
    json weights = json::array();
    for (int a = 0; a < g.graph.size(); a++) {
        json row = json::array();
        for (int b = 0; b < g.graph.size(); b++)
            row.push_back(effectiveWeight(g.weights, a, b));
        weights.push_back(row);
    }

    // Lessons on every topic in prerequisite order, then reviews and assessment answers over
    // the weeks; topic a learns at speed 0.8, too slow to receive pass credit (FIRE.18), every other one at 1.1.
    Schedules schedules(std::size_t(g.graph.size()));
    const SpeedOf speedOf = [&](int t) { return t == g.at("a") ? 0.8 : 1.1; };
    struct Source
    {
        const char *topic;
        TaskKind source;
        RepetitionEvent event;
    };
    const std::vector<Source> sources = {
        {"e", TaskKind::Lesson, {0, true, 1}},     {"d", TaskKind::Lesson, {0.1, true, 0.8}},
        {"f", TaskKind::Lesson, {0.2, true, 1}},   {"c", TaskKind::Lesson, {1, false, 0.3}},
        {"c", TaskKind::Lesson, {1.2, true, 0.75}}, {"b", TaskKind::Lesson, {2, true, 1}},
        {"a", TaskKind::Lesson, {3, true, 0.9}},   {"e", TaskKind::Review, {4, true, 1}},
        {"a", TaskKind::Quiz, {8, false, 0}},      {"b", TaskKind::Review, {10, true, 0.6}},
        {"a", TaskKind::Multistep, {20, true, 1}}, {"d", TaskKind::Review, {60, false, 0.4}},
        {"a", TaskKind::Review, {61, true, 1}},
    };
    json steps = json::array();
    for (const Source &src : sources) {
        json implicit = json::array();
        for (const ImplicitEvent &e : applySourceEvent(g.weights, schedules, {g.at(src.topic), src.source, src.event}, speedOf))
            implicit.push_back({e.topic, e.weight, e.rawCredit, e.knockedOut});
        steps.push_back({{"implicit", implicit}, {"schedules", toJson(schedules)}});
    }
    golden("method.flow", {{"weights", weights}, {"steps", steps}});
}

TEST_CASE("golden speed: SPEED.7-18 SPEED.27")
{
    const Weighted g(goldenTopics());
    json neighbourhoods = json::array();
    for (int t = 0; t < g.graph.size(); t++)
        neighbourhoods.push_back(speedNeighbourhood(g.graph, t));

    json curve = json::array();
    for (double a : {0.0, 0.3, 0.5, 0.8, 0.9, 0.97, 1.0})
        for (std::optional<double> d : {std::optional<double>(), std::optional<double>(0.2), std::optional<double>(0.5),
                                        std::optional<double>(0.8)})
            curve.push_back({a, d ? json(*d) : json(nullptr), speedup(a), slowdown(d), speedFrom(a, d)});

    // Seeded answers from every source on every topic; after each, the state and every speed.
    const std::vector<TaskKind> answerSources = {
        TaskKind::Lesson,       TaskKind::Review,     TaskKind::Multistep,
        TaskKind::Quiz,         TaskKind::Exam,       TaskKind::PracticeTest,
        TaskKind::Diagnostic,   TaskKind::SkipCheck,  TaskKind::FactDrill};
    SpeedState state = newSpeedState(g.graph);
    Rng rng(20260);
    json answers = json::array();
    for (int i = 0; i < 40; i++) {
        const int t = int(rng.intBelow(g.graph.size()));
        const TaskKind source = answerSources[std::size_t(rng.intBelow(std::int64_t(answerSources.size())))];
        const bool correct = rng.next() < 0.7;
        const double prediction = startingPrediction(g.graph, state, t);
        countAnswer(g.graph, g.weights, state, t, source, correct);
        answers.push_back({t, int(source), correct, prediction});
    }
    json speeds = json::array();
    for (int t = 0; t < g.graph.size(); t++)
        speeds.push_back({topicSpeed(g.graph, state, t, std::nullopt), topicSpeed(g.graph, state, t, 0.3)});

    golden("method.speed", {{"neighbourhoods", neighbourhoods},
                            {"curve", curve},
                            {"answers", answers},
                            {"state", toJson(state)},
                            {"speeds", speeds},
                            {"moved", {moveAccuracy(0.8, 1, 1), moveAccuracy(0.8, 0, 0.5), moveAccuracy(0.3, 1, 0.25)}}});
}

TEST_CASE("golden xp: XP.4-17 XP.22-27 XP.29-32 FACT.22")
{
    json nominal = json::array();
    for (int n : {1, 2, 3, 5, 7, 10})
        nominal.push_back({n, lessonNominalXp(n), quizNominalXp(n)});

    // Seeded finished tasks of every kind, settled in order against one penalty state.
    const std::vector<TaskKind> kinds = {TaskKind::Lesson,       TaskKind::Review,    TaskKind::Quiz,
                                         TaskKind::PracticeTest, TaskKind::Multistep, TaskKind::Diagnostic,
                                         TaskKind::FactDrill};
    PenaltyState penalties;
    Rng rng(4242);
    json tasks = json::array();
    std::vector<XpEntry> entries;
    for (int i = 0; i < 30; i++) {
        FinishedTask task;
        // The snapshot names a kind by its place in `kinds`.
        const int kindIndex = int(rng.intBelow(std::int64_t(kinds.size())));
        task.kind = kinds[std::size_t(kindIndex)];
        const int questions = 3 + int(rng.intBelow(5));
        task.nominal = task.kind == TaskKind::Lesson   ? lessonNominalXp(1 + int(rng.intBelow(3)))
                       : task.kind == TaskKind::Review ? REVIEW_NOMINAL_XP
                                                       : quizNominalXp(questions);
        const double p = rng.next();
        for (int q = 0; q < questions; q++)
            task.answers.push_back({rng.next() < p, 2 + rng.next() * 60});
        task.passed = rng.next() < p;
        task.unanswered = task.kind == TaskKind::Quiz ? int(rng.intBelow(2)) : 0;
        const TaskXp xp = settleTaskXp(penalties, task);
        tasks.push_back({kindIndex, xp.nominal, xp.band ? json(int(*xp.band)) : json(nullptr), xp.award,
                         xp.blownOff, xp.fullPenalty ? json(*xp.fullPenalty) : json(nullptr), penalties.blownOff,
                         penalties.run});
        // Finished across three weeks starting Thursday 1 January 2026, local time two hours ahead.
        entries.push_back({20454 + i * 0.7 + rng.next() * 0.3, xp.award, task.kind == TaskKind::Lesson});
    }

    const Day offset = 2.0 / 24;
    const Day now = 20454 + 30 * 0.7;
    const long long today = localDay(now, offset);
    json days = json::array();
    for (long long d = localDay(entries.front().at, offset); d <= today; d++)
        days.push_back({d, weekday(d), dayXp(entries, d, offset), goalMet(dayXp(entries, d, offset), dailyGoal(30))});
    const Pace p = pace(entries, now, offset);
    const int remaining = remainingNominalXp({1, 2, 3, 2}, {4, 6});
    const std::optional<long long> done = completionDay(entries, now, offset, remaining);

    json weeks = json::array();
    std::vector<int> weekTotals;
    for (long long monday = weekStart(localDay(entries.front().at, offset)); monday <= today; monday += 7) {
        weekTotals.push_back(weekXp(entries, monday, offset));
        weeks.push_back({monday, weekTotals.back(), weekEnded(monday, now, offset)});
    }
    const std::vector<int> league = {120, 40, 300, 40, 0, -8, 95, 300, 12, 60};
    json board = json::array();
    for (const LeaderboardRow &r : leaderboard(league))
        board.push_back({r.member, r.weekXp, r.rank});
    json settled = json::array();
    for (int tier : {1, 2, 5})
        settled.push_back(settleLeague(tier, league));

    json accepted = json::array();
    for (double requested : {-3.0, 0.0, 0.5, 1.0, 12.0, 12.5, 500.0}) {
        const std::optional<int> goal = acceptDailyGoal(requested);
        accepted.push_back({requested, goal ? json(*goal) : json(nullptr)});
    }

    golden("method.xp",
           {{"nominal", nominal},
            {"tasks", tasks},
            {"total", xpTotal(entries)},
            {"clock", clockXp({4, -6, 12, 0, 9})},
            {"goals", {dailyGoal(std::nullopt), dailyGoal(25)}},
            {"accepted", accepted},
            {"days", days},
            {"pace", {p.first, p.last, p.days, p.weekdays, p.xp, p.perWeekday}},
            {"remaining", remaining},
            {"completion", done ? json(*done) : json(nullptr)},
            {"progress", {courseProgress(0, 0), courseProgress(7, 20), courseProgress(7, 20, 1, 3)}},
            {"weeks", weeks},
            {"members", leagueMembers({{1, false}, {2, false}, {1, true}, {1, false}, {3, false}}, 1)},
            {"leaderboard", board},
            {"settled", settled}});
}

TEST_CASE("golden taskrun: LES.12-23 REV.13-19 LES.10 LES.24 REV.6-8 QUIZ.15 PLACE.13 CONT.12 CONT.25")
{
    // Seeded answer streams, each fed until its attempt or review ends.
    Rng rng(777);
    json lessons = json::array();
    for (int i = 0; i < 12; i++) {
        const int kps = 1 + int(rng.intBelow(3));
        const std::vector<bool> stream = drawAnswers(rng, 40, 0.3 + 0.06 * i);
        std::vector<bool> answers; // as snapshotted
        std::vector<TaskAnswer> given;
        LessonAttempt a;
        for (bool x : stream) {
            answers.push_back(x);
            given.push_back({x, 30});
            a = replayLessonAttempt(kps, given);
            if (a.verdict != RunVerdict::Continue)
                break;
        }
        lessons.push_back({kps, answers, verdictName(a.verdict), a.kp, a.kpAsked, a.kpCorrect, a.asked, a.correct,
                           a.verdict == RunVerdict::Fail ? json(attemptReach(a)) : json(nullptr),
                           madeFurtherProgress(1, a), toJson(lessonEvent(a, 5.5))});
    }
    json reviews = json::array();
    for (int i = 0; i < 12; i++) {
        const std::vector<bool> stream = drawAnswers(rng, 5, 0.3 + 0.06 * i);
        std::vector<bool> answers; // as snapshotted
        std::vector<TaskAnswer> given;
        ReviewRun r;
        for (bool x : stream) {
            answers.push_back(x);
            given.push_back({x, 30});
            r = replayReview(given);
            if (r.verdict != RunVerdict::Continue)
                break;
        }
        reviews.push_back({answers, verdictName(r.verdict), r.asked, r.correct, toJson(reviewEvent(r, 9.25))});
    }

    // Questions from two banks under one shared history, and the KPs of a review and a quiz.
    const std::vector<QuestionId> bankA = {"a1", "a2", "a3"};
    const std::vector<QuestionId> bankB = {"b1", "b2", "b3", "b4", "b5"};
    QuestionHistory history;
    Rng pick(31337);
    for (int i = 0; i < 16; i++)
        history.push_back(pickQuestion(i % 3 == 2 ? bankB : bankA, history, pick));
    std::vector<int> reviewKps;
    for (int i = 0; i < 5; i++)
        reviewKps.push_back(pickReviewKp(3, reviewKps, pick));
    std::vector<int> quizKps;
    for (int i = 0; i < 8; i++)
        quizKps.push_back(pickQuizKp(4, pick));

    json orders = json::array();
    for (const char *identity : {"q1", "q2", "topic/kp/q17", "topic/kp/q17#blank2"})
        for (int count : {2, 4, 6})
            orders.push_back(optionOrder(identity, count));

    golden("method.taskrun", {{"lessons", lessons},
                              {"reviews", reviews},
                              {"history", history},
                              {"reviewKps", reviewKps},
                              {"quizKps", quizKps},
                              {"diagnosticKp", {diagnosticKp(1), diagnosticKp(4)}},
                              {"optionOrders", orders}});
}

TEST_CASE("golden rng: CONT.12 CONT.25 QUIZ.37")
{
    const auto draws = [](Rng &rng, int count) {
        json out = json::array();
        for (int i = 0; i < count; i++)
            out.push_back(rng.next());
        return out;
    };
    json out = json::array();
    for (const std::uint32_t seed : {0u, 1u, 42u, 4294967295u}) {
        Rng rng = createRng(seed);
        json entry{{"seed", seed}, {"next", draws(rng, 6)}};
        json ints = json::array();
        for (const std::int64_t n : {std::int64_t(1), std::int64_t(6), std::int64_t(1000), std::int64_t(4294967296)})
            for (int i = 0; i < 3; i++)
                ints.push_back(rng.intBelow(n));
        entry["ints"] = ints;
        json forks = json::array();
        for (const std::string key : {"", "learner-1", "smörgås ✓ 😀"}) {
            Rng child = rng.fork(key);
            Rng nested = child.fork("inner").fork(3);
            forks.push_back(json{{"key", key}, {"next", draws(child, 3)}, {"nested", draws(nested, 3)}});
        }
        entry["forks"] = forks;
        entry["after"] = draws(rng, 3);
        out.push_back(entry);
    }
    golden("rng", out);
}

namespace {

/** The graph the graph snapshot is built from, as topic definitions in JSON. */
const char *const GOLDEN_DEFS = R"json([
{"id":"fractions","strand":"s","module":"m-f","level":3,"core":true,"lessonMinutes":14,"prerequisites":[{"topic":"divide","weight":1},{"topic":"multiply","weight":0.6}],"knowledgePoints":[{"id":"kp1","keyPrerequisites":["divide"]}],"interferesWith":["ratios"]},
{"id":"count","strand":"s","module":"m-c","level":0,"core":true,"lessonMinutes":10,"prerequisites":[],"knowledgePoints":[{"id":"kp1","keyPrerequisites":[]}]},
{"id":"add","strand":"s","module":"m-a","level":1,"core":true,"lessonMinutes":8,"prerequisites":[{"topic":"count","weight":1}],"knowledgePoints":[{"id":"kp1","keyPrerequisites":["count"]}]},
{"id":"subtract","strand":"s","module":"m-s","level":1,"core":true,"lessonMinutes":10,"prerequisites":[{"topic":"add","weight":0.5}],"knowledgePoints":[{"id":"kp1","keyPrerequisites":["add"]}],"interferesWith":["add"]},
{"id":"multiply","strand":"s","module":"m-m","level":2,"core":true,"lessonMinutes":12,"prerequisites":[{"topic":"add","weight":1}],"knowledgePoints":[{"id":"kp1","keyPrerequisites":["add"]}]},
{"id":"divide","strand":"s","module":"m-d","level":2,"core":true,"lessonMinutes":10,"prerequisites":[{"topic":"multiply","weight":0.8},{"topic":"subtract","weight":0.3}],"knowledgePoints":[{"id":"kp1","keyPrerequisites":["multiply"]}]},
{"id":"ratios","strand":"s","module":"m-r","level":3,"core":true,"lessonMinutes":10,"prerequisites":[{"topic":"divide","weight":0.2}],"knowledgePoints":[{"id":"kp1","keyPrerequisites":["divide"]}],"interferesWith":["fractions"],"encompasses":[{"topic":"multiply","weight":0.7}]},
{"id":"area","strand":"s","module":"m-geo","level":2.5,"core":false,"lessonMinutes":10,"prerequisites":[{"topic":"multiply","weight":0.4}],"knowledgePoints":[{"id":"kp1","keyPrerequisites":["multiply"]}]},
{"id":"angles","strand":"s","module":"m-geo","level":2.5,"core":false,"lessonMinutes":6,"prerequisites":[],"knowledgePoints":[{"id":"kp1","keyPrerequisites":[]}]},
{"id":"percent","strand":"s","module":"m-p","level":4,"core":true,"lessonMinutes":10,"prerequisites":[{"topic":"fractions","weight":1},{"topic":"ratios","weight":0.5}],"knowledgePoints":[{"id":"kp1","keyPrerequisites":["fractions"]},{"id":"kp2","keyPrerequisites":["ratios","divide"]}]},
{"id":"stray","strand":"s","module":"m-s","level":1,"core":true,"lessonMinutes":10,"prerequisites":[],"knowledgePoints":[{"id":"kp1","keyPrerequisites":[]}]}]
)json";

std::vector<WeightedLink> linksOf(const json &list)
{
    std::vector<WeightedLink> out;
    for (const json &l : list)
        out.push_back(WeightedLink{l.at("topic").get<std::string>(), l.at("weight").get<double>()});
    return out;
}

std::vector<TopicDef> defsOf(const json &array)
{
    std::vector<TopicDef> defs;
    for (const json &o : array) {
        TopicDef def;
        def.id = o.at("id");
        def.strand = o.at("strand");
        def.module = o.at("module");
        def.level = o.at("level");
        def.core = o.at("core");
        def.lessonMinutes = o.at("lessonMinutes");
        def.prerequisites = linksOf(o.at("prerequisites"));
        def.encompasses = linksOf(o.value("encompasses", json::array()));
        for (const json &kp : o.at("knowledgePoints"))
            def.knowledgePoints.push_back(KnowledgePointDef{kp.at("id"), kp.at("keyPrerequisites")});
        def.interferesWith = o.value("interferesWith", std::vector<std::string>{});
        defs.push_back(def);
    }
    return defs;
}

json toJson(const LinkRows &rows)
{
    json out = json::array();
    for (const auto &row : rows) {
        json line = json::array();
        for (const Link &link : row)
            line.push_back(json::array({link.topic, link.weight}));
        out.push_back(line);
    }
    return out;
}

} // namespace

TEST_CASE("golden graph: GRAPH.9 GRAPH.30")
{
    const Graph g = buildGraph(defsOf(json::parse(GOLDEN_DEFS)));
    std::vector<std::string> order;
    for (const TopicDef &t : g.topics)
        order.push_back(t.id);
    for (int i = 0; i < g.size(); i++)
        CHECK(*g.find(g.topics[size_t(i)].id) == i);

    // Broken definitions, with their messages in order (GRAPH.30).
    const auto brokenTopic = [](const std::string &id, double level, const std::vector<WeightedLink> &prerequisites) {
        TopicDef def;
        def.id = id;
        def.strand = "s";
        def.module = "m-" + id.substr(0, 1);
        def.level = level;
        def.core = true;
        def.lessonMinutes = 10;
        def.prerequisites = prerequisites;
        def.knowledgePoints = {KnowledgePointDef{"kp1", {}}};
        if (!prerequisites.empty())
            def.knowledgePoints[0].keyPrerequisites = {prerequisites.front().topic};
        return def;
    };
    std::vector<TopicDef> bad = {
        brokenTopic("a", 1, {{"missing", 1}, {"a", 0.5}}),
        brokenTopic("a", 1, {}),
        brokenTopic("b", std::numeric_limits<double>::quiet_NaN(), {{"c", 1.5}}),
        brokenTopic("c", 1, {{"b", 1}}),
    };
    bad[2].knowledgePoints.clear();
    bad[3].lessonMinutes = 0;
    bad[3].interferesWith = {"c", "nowhere"};
    json problems = json::array();
    for (const GraphProblem &p : validateTopics(bad))
        problems.push_back(json{{"code", p.code}, {"topic", p.topic}, {"message", p.message}});

    golden("graph", json{{"order", order},
                         {"prerequisites", toJson(g.prerequisites)},
                         {"dependents", toJson(g.dependents)},
                         {"problems", problems}});
}
