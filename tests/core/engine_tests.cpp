// Tests of the learning engine.
//
// Two kinds of test live here. The first kind is the port of the TypeScript unit tests
// (packages/engine/test): the property tests that ran under fast-check are loops over
// inputs drawn from the engine's own seeded Rng, so a failure can be reproduced. The
// second kind replays the scenarios of the TypeScript golden generator and compares every
// value with what the TypeScript reference produced (tests/golden/engine.json): integers
// and strings exactly, other numbers to within 1e-12 relative.
#include "support.h"

#include <omalearn/belief.h>
#include <omalearn/credit.h>
#include <omalearn/engine.h>
#include <omalearn/fsrs.h>
#include <omalearn/graph.h>
#include <omalearn/jsnumber.h>
#include <omalearn/ladder.h>
#include <omalearn/learner.h>
#include <omalearn/mastery.h>
#include <omalearn/memory.h>
#include <omalearn/planner.h>
#include <omalearn/rng.h>

#include <cmath>
#include <fstream>
#include <limits>
#include <stdexcept>

using namespace omalearn;
using namespace testing;

namespace {

const double INF = std::numeric_limits<double>::infinity();
const double NOT_A_NUMBER = std::numeric_limits<double>::quiet_NaN();
const double SECOND = 1.0 / 86400;
// How many random cases each property is tried on (fast-check's default).
const int RUNS = 100;

// ----------------------------------------------------------------------------------------
// Small helpers
// ----------------------------------------------------------------------------------------

/** vitest's toBeCloseTo: equal when rounded to `digits` decimals. */
bool closeTo(double actual, double expected, int digits = 2)
{
    return std::abs(actual - expected) < 0.5 * std::pow(10.0, -digits);
}

double uniform(Rng &rng, double low, double high)
{
    return low + rng.next() * (high - low);
}

int below(Rng &rng, int n)
{
    return int(rng.intBelow(n));
}

std::vector<double> draws(Rng &rng, int count)
{
    std::vector<double> out;
    for (int i = 0; i < count; i++)
        out.push_back(rng.next());
    return out;
}

using Links = std::vector<std::pair<std::string, double>>;

std::vector<WeightedLink> links(const Links &record)
{
    std::vector<WeightedLink> out;
    for (const auto &[topic, weight] : record)
        out.push_back(WeightedLink{topic, weight});
    return out;
}

/** The topic every test file builds: one knowledge point, level 1, ten minutes. */
TopicDef topic(const std::string &id, const Links &prerequisites = {}, const std::string &module = std::string("m"))
{
    TopicDef def;
    def.id = id;
    def.strand = std::string("s");
    def.module = module;
    def.level = 1;
    def.core = true;
    def.lessonMinutes = 10;
    def.prerequisites = links(prerequisites);
    def.knowledgePoints = {KnowledgePointDef{std::string("kp1"), {}}};
    return def;
}

/** The planner tests' topic: its own module, and its first prerequisite as key prerequisite. */
TopicDef plannerTopic(const std::string &id, const Links &prerequisites = {})
{
    TopicDef def = topic(id, prerequisites, id);
    if (!prerequisites.empty())
        def.knowledgePoints[0].keyPrerequisites = {prerequisites.front().first};
    return def;
}

template <typename Change>
TopicDef with(TopicDef def, Change change)
{
    change(def);
    return def;
}

std::vector<std::string> codes(const std::vector<TopicDef> &defs)
{
    std::vector<std::string> out;
    for (const GraphProblem &problem : validateTopics(defs))
        out.push_back(problem.code);
    return out;
}

/** The reach of one topic as { id: weight }. */
std::map<std::string, double> reach(const Graph &graph, const std::string &id, bool upward = false)
{
    const auto &row = (upward ? graph.encompassing : graph.encompassed)[graph.indexOf.at(id)];
    std::map<std::string, double> out;
    for (const Link &link : row)
        out.insert_or_assign(graph.topics[std::size_t(link.topic)].id, link.weight);
    return out;
}

using Reach = std::map<std::string, double>;

// ----------------------------------------------------------------------------------------
// JSON: building what the port produced in the shape the reference wrote it
// ----------------------------------------------------------------------------------------

json toJson(const std::vector<double> &values)
{
    json out = json::array();
    for (double v : values)
        out.push_back(v);
    return out;
}

json toJson(const std::vector<int> &values)
{
    json out = json::array();
    for (int v : values)
        out.push_back(v);
    return out;
}

json toJson(const std::vector<bool> &values)
{
    json out = json::array();
    for (bool v : values)
        out.push_back(v);
    return out;
}

json toJson(const std::vector<std::vector<Link>> &rows)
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

json toJson(const MemoryStates &states)
{
    json out = json::array();
    for (const auto &state : states)
        out.push_back(state ? json(memoryStateToJson(*state)) : json(nullptr));
    return out;
}

json toJson(const RankedTask &task)
{
    json out = task.toJson();
    out["score"] = task.score;
    out["minutes"] = task.minutes;
    out["cleared"] = task.cleared;
    out["progress"] = task.progress;
    out["remedial"] = task.remedial;
    return out;
}

json toJson(const std::vector<RankedTask> &menu)
{
    json out = json::array();
    for (const RankedTask &task : menu)
        out.push_back(toJson(task));
    return out;
}

bool sameState(const MemoryState &a, const MemoryState &b)
{
    return memoryStateToJson(a) == memoryStateToJson(b);
}

bool sameState(const std::optional<MemoryState> &a, const std::optional<MemoryState> &b)
{
    if (!a || !b)
        return !a && !b;
    return sameState(*a, *b);
}

/**
 * Compares what the reference wrote with what the port produced. Numbers that are equal
 * pass; otherwise they must agree to 1e-12 relative, which leaves room for the last bit
 * of exp, log and pow (the C library and V8 round them differently) and nothing else.
 * On a mismatch `why` says where.
 */
bool sameJson(const json &expected, const json &actual, const std::string &path, std::string *why)
{
    const auto fail = [&](const std::string &what) {
        *why = path + ": " + what;
        return false;
    };
    if (expected.is_number() && actual.is_number()) {
        const double e = expected.get<double>();
        const double a = actual.get<double>();
        if (e == a)
            return true;
        if (std::abs(e - a) <= 1e-12 * std::max(std::abs(e), std::abs(a)))
            return true;
        return fail("expected " + jsNumber(e) + ", got " + jsNumber(a));
    }
    // JSON has no way to write a number that is not finite; the reference wrote null.
    if (expected.is_null() && actual.is_number() && !std::isfinite(actual.get<double>()))
        return true;
    if (expected.type() != actual.type())
        return fail(std::string("expected type ") + expected.type_name() + ", got type " + actual.type_name());
    if (expected.is_array()) {
        if (expected.size() != actual.size())
            return fail("expected " + std::to_string(expected.size()) + " items, got " + std::to_string(actual.size()));
        for (std::size_t i = 0; i < expected.size(); i++) {
            if (!sameJson(expected[i], actual[i], path + "[" + std::to_string(i) + "]", why))
                return false;
        }
        return true;
    }
    if (expected.is_object()) {
        // nlohmann's objects keep their keys sorted, as QJsonObject::keys() returns them.
        std::string ek, ak;
        for (const auto &[key, value] : expected.items())
            ek += (ek.empty() ? "" : ",") + key;
        for (const auto &[key, value] : actual.items())
            ak += (ak.empty() ? "" : ",") + key;
        if (ek != ak)
            return fail("expected keys {" + ek + "}, got {" + ak + "}");
        for (const auto &[key, value] : expected.items()) {
            if (!sameJson(value, actual.at(key), path + "." + key, why))
                return false;
        }
        return true;
    }
    if (expected != actual)
        return fail("expected " + expected.dump() + ", got " + actual.dump());
    return true;
}

/** A golden comparison, reporting where the first difference is. Counted for the report. */
int goldenChecks = 0;
#define SAME_JSON(expected, actual, path)                                                                             \
    do {                                                                                                              \
        std::string why;                                                                                              \
        ++goldenChecks;                                                                                               \
        const bool same = sameJson((expected), (actual), (path), &why);                                               \
        REQUIRE_MESSAGE(same, why);                                                                                   \
    } while (false)

std::vector<TopicDef> defsFromJson(const json &array)
{
    std::vector<TopicDef> defs;
    for (const json &value : array) {
        const json o = value;
        TopicDef def;
        def.id = jstr(jget(o, "id"));
        def.strand = jstr(jget(o, "strand"));
        def.module = jstr(jget(o, "module"));
        def.level = jnum(jget(o, "level"));
        def.core = jbool(jget(o, "core"));
        def.lessonMinutes = jnum(jget(o, "lessonMinutes"));
        const auto readLinks = [](const json &list) {
            std::vector<WeightedLink> out;
            for (const json &l : list)
                out.push_back(WeightedLink{jstr(jget(l, "topic")), jnum(jget(l, "weight"))});
            return out;
        };
        def.prerequisites = readLinks(jget(o, "prerequisites"));
        def.encompasses = readLinks(jget(o, "encompasses"));
        for (const json &kp : jget(o, "knowledgePoints")) {
            KnowledgePointDef point;
            point.id = jstr(jget(kp, "id"));
            for (const json &key : jget(kp, "keyPrerequisites"))
                point.keyPrerequisites.push_back(jstr(key));
            def.knowledgePoints.push_back(point);
        }
        for (const json &other : jget(o, "interferesWith"))
            def.interferesWith.push_back(jstr(other));
        defs.push_back(def);
    }
    return defs;
}

CourseDef courseDefFromJson(const json &o)
{
    CourseDef def;
    def.id = jstr(jget(o, "id"));
    for (const json &t : jget(o, "topics"))
        def.topics.push_back(jstr(t));
    for (const json &t : jget(o, "masteryFloor"))
        def.masteryFloor.push_back(jstr(t));
    return def;
}

// ----------------------------------------------------------------------------------------
// Memory: random situations
// ----------------------------------------------------------------------------------------

const PassGrade PASS_GRADES[] = {GRADE::hard, GRADE::good, GRADE::easy};

PassGrade passGrade(Rng &rng)
{
    return PASS_GRADES[below(rng, 3)];
}

struct Situation
{
    MemoryState state;
    Day now = 0;
};

/** A state reached by a plausible history, and a later moment at which to act on it. */
Situation situation(const MemoryModel &memory, Rng &rng, double minGap, double maxGap, double lapseChance)
{
    Day now = 0;
    MemoryState state = memory.initial(passGrade(rng), now);
    const int steps = below(rng, 7);
    for (int i = 0; i < steps; i++) {
        now += uniform(rng, minGap, maxGap);
        const PassGrade grade = passGrade(rng);
        state = rng.next() < lapseChance ? memory.lapse(state, now) : memory.review(state, now, grade, 1);
    }
    return {state, now + uniform(rng, minGap, maxGap)};
}

// ----------------------------------------------------------------------------------------
// Belief: a small world
// ----------------------------------------------------------------------------------------

struct BeliefSetup
{
    Graph graph;
    Course course;
    std::shared_ptr<const BeliefModel> model;

    int at(const std::string &id) const { return graph.indexOf.at(id); }
    Observation answer(const std::string &id, Response response) const
    {
        Observation o;
        o.topic = at(id);
        o.response = response;
        o.guess = 0.03;
        o.mayDecline = true;
        o.retrievability = 1;
        o.pace = 1;
        return o;
    }
};

BeliefSetup setupBelief(const std::vector<TopicDef> &defs, const BeliefParams &params = BELIEF_DEFAULTS,
                        const std::vector<std::string> &floor = {})
{
    BeliefSetup s;
    s.graph = buildGraph(defs);
    CourseDef course;
    course.id = std::string("c");
    for (const TopicDef &def : defs) {
        if (!contains(floor, def.id))
            course.topics.push_back(def.id);
    }
    course.masteryFloor = floor;
    s.course = compileCourse(s.graph, course);
    s.model = createBelief(s.graph, s.course, params);
    return s;
}

/** a <- b <- c in a chain of full weights, with d resting on b as well. */
std::vector<TopicDef> beliefChain()
{
    const auto level = [](double value) { return [value](TopicDef &t) { t.level = value; }; };
    return {topic("a", {}, "a"), with(topic("b", {{"a", 1}}, "b"), level(2)), with(topic("c", {{"b", 1}}, "c"), level(3)),
            with(topic("d", {{"b", 1}}, "d"), level(3))};
}

// ----------------------------------------------------------------------------------------
// Planner: a small world to plan in
// ----------------------------------------------------------------------------------------

EngineConfig noQuiz()
{
    EngineConfig config;
    config.planner.quizEvery = INF;
    return config;
}

struct World
{
    Graph graph;
    Course course;
    Engine ctx;

    template <typename Change>
    World(const std::vector<TopicDef> &defs, Change change)
        : graph(buildGraph(defs)), course(compileCourse(graph, everything(defs))), ctx(createEngine(graph, course, changed(change)))
    {
    }
    explicit World(const std::vector<TopicDef> &defs) : World(defs, [](EngineConfig &) {}) {}

    static CourseDef everything(const std::vector<TopicDef> &defs)
    {
        CourseDef def;
        def.id = std::string("c");
        for (const TopicDef &t : defs)
            def.topics.push_back(t.id);
        return def;
    }
    template <typename Change>
    static EngineConfig changed(Change change)
    {
        EngineConfig config = noQuiz();
        change(config);
        return config;
    }

    const MemoryModel &memory() const { return *ctx.memory; }
    int at(const std::string &id) const { return graph.indexOf.at(id); }
    std::string name(int index) const { return graph.topics[index].id; }
    LearnerState start() const { return startLearner(ctx, 0); }
    LearnerState apply(LearnerState state, const std::vector<Outcome> &outcomes) const
    {
        for (const Outcome &outcome : outcomes)
            state = applyOutcome(ctx, state, outcome);
        return state;
    }
    Outcome pass(const std::string &id, Day day) const { return Outcome::lessonPassed(at(id), day, GRADE::good); }
    Outcome fail(const std::string &id, Day day, int stuckAt = 0) const { return Outcome::lessonFailed(at(id), day, stuckAt); }
    Outcome review(const std::string &id, Day day, bool passed = true) const
    {
        return passed ? Outcome::reviewPassed(at(id), day, GRADE::good) : Outcome::reviewFailed(at(id), day);
    }
    std::vector<RankedTask> plan(const LearnerState &state, Day now) const { return ctx.plan(state, now); }
    /** The menu as readable strings, e.g. "lesson b". */
    std::vector<std::string> menu(const LearnerState &state, Day now) const
    {
        std::vector<std::string> out;
        for (const RankedTask &t : plan(state, now)) {
            out.push_back(t.kind == TaskKind::Quiz ? "quiz " + std::to_string(t.topics.size())
                                                : taskKindName(t.kind) + ' ' + name(t.topic));
        }
        return out;
    }
};

std::vector<std::string> sorted(std::vector<std::string> list)
{
    std::sort(list.begin(), list.end());
    return list;
}

// ----------------------------------------------------------------------------------------
// Mastery: answers written as strings of C (correct) and X (wrong)
// ----------------------------------------------------------------------------------------

Answer answerOf(char letter, double guess = 0.02, double pace = 1)
{
    return Answer{letter == 'C', guess, pace};
}

struct PointRun
{
    Verdict verdict = Verdict::Continue;
    int used = 0;
};

PointRun runPoint(const std::string &letters, double guess, const MasteryParams &params = MASTERY_DEFAULTS)
{
    PointProgress progress = POINT_START;
    PointRun run;
    for (const char letter : letters) {
        const PointStep step = pointAnswer(progress, answerOf(letter, guess), params);
        progress = step.progress;
        run.used++;
        run.verdict = step.verdict;
        if (step.verdict != Verdict::Continue)
            break;
    }
    return run;
}

LessonStep runLesson(int points, const std::string &letters, const MasteryParams &params = MASTERY_DEFAULTS, double pace = 1)
{
    LessonProgress progress = lessonStart(points);
    LessonStep step;
    step.progress = progress;
    for (const char letter : letters) {
        step = lessonAnswer(progress, answerOf(letter, 0.02, pace), params);
        if (step.verdict != Verdict::Continue)
            break;
        progress = step.progress;
    }
    return step;
}

ReviewStep runReview(const std::string &letters, const MasteryParams &params = MASTERY_DEFAULTS, double pace = 1)
{
    ReviewProgress progress = REVIEW_START;
    ReviewStep step;
    for (const char letter : letters) {
        step = reviewAnswer(progress, answerOf(letter, 0.02, pace), params);
        if (step.verdict != Verdict::Continue)
            break;
        progress = step.progress;
    }
    return step;
}

json toJson(const PointStep &step)
{
    return {{"progress", step.progress.toJson()}, {"verdict", verdictName(step.verdict)}};
}

/** The reference's steps are unions: each verdict carries only its own fields. */
json toJson(const LessonStep &step)
{
    json out{{"verdict", verdictName(step.verdict)}};
    if (step.verdict == Verdict::Continue)
        out["progress"] = step.progress.toJson();
    else if (step.verdict == Verdict::Pass)
        out["grade"] = step.grade;
    else
        out["stuckAt"] = step.stuckAt;
    return out;
}

json toJson(const ReviewStep &step)
{
    json out{{"verdict", verdictName(step.verdict)}};
    if (step.verdict == Verdict::Continue)
        out["progress"] = step.progress.toJson();
    else if (step.verdict == Verdict::Pass)
        out["grade"] = step.grade;
    return out;
}

// ----------------------------------------------------------------------------------------
// The configurations the golden scenarios use
// ----------------------------------------------------------------------------------------

PlannerParams simulationPlanner()
{
    PlannerParams planner;
    planner.quizEvery = 60;
    planner.quizMinTopics = 3;
    planner.quizQuestions = 3;
    planner.menuSize = 5;
    return planner;
}

EngineConfig simulationConfig(const std::string &name)
{
    EngineConfig config;
    if (startsWith(name, "ladder")) {
        config.planner = simulationPlanner();
    } else {
        config.planner.quizEvery = INF;
        config.planner.jitter = 0;
        config.planner.reviewsPerLesson = 1;
        config.learner.recentlyLearnedKept = 2;
        config.learner.remediateAfterRepeats = 1;
        config.credit = CreditParams{0.5, 0.25};
    }
    return config;
}

std::shared_ptr<const MemoryModel> memoryNamed(const std::string &name)
{
    if (name == "ladder-odd")
        return createLadderMemory(LadderParams{1.5, 2.5, 0.3});
    return createLadderMemory();
}

Response responseAt(int index)
{
    static const Response all[] = {Response::Correct, Response::Incorrect, Response::Declined};
    return all[index];
}

} // namespace

/** The golden values, read once, and the graph and course they were made on. */
struct Golden
{
    json golden;
    Graph goldenGraph;
    CourseDef goldenCourse;

    Golden()
    {
        std::ifstream file(GOLDEN_DIR "/engine.json");
        if (!file)
            throw std::runtime_error("tests/golden/engine.json is missing: it holds values from the TypeScript engine");
        golden = json::parse(file);
        goldenGraph = buildGraph(defsFromJson(jget(jget(golden, "graph"), "defs")));
        goldenCourse = courseDefFromJson(jget(jget(golden, "graph"), "courseDef"));
    }
};

const Golden &goldenData()
{
    static const Golden data;
    return data;
}

struct EngineTests
{
    const json &golden = goldenData().golden;
    const Graph &goldenGraph = goldenData().goldenGraph;
    const CourseDef &goldenCourse = goldenData().goldenCourse;
};

// ========================================================================================
// Random numbers
// ========================================================================================

TEST_CASE_FIXTURE(EngineTests, "rngSameSeedSameSequence")
{
    Rng seeds = createRng(1);
    for (int run = 0; run < RUNS; run++) {
        const std::uint32_t seed = std::uint32_t(seeds.intBelow(4294967296LL));
        Rng a = createRng(seed);
        Rng b = createRng(seed);
        COMPARE(draws(a, 20), draws(b, 20));
    }
}

TEST_CASE_FIXTURE(EngineTests, "rngDifferentSeedsDiffer")
{
    Rng seeds = createRng(2);
    for (int run = 0; run < RUNS; run++) {
        const std::uint32_t one = std::uint32_t(seeds.intBelow(4294967296LL));
        const std::uint32_t two = std::uint32_t(seeds.intBelow(4294967296LL));
        if (one == two)
            continue;
        Rng a = createRng(one);
        Rng b = createRng(two);
        VERIFY(draws(a, 8) != draws(b, 8));
    }
}

TEST_CASE_FIXTURE(EngineTests, "rngUniform")
{
    Rng seeds = createRng(3);
    for (int run = 0; run < RUNS; run++) {
        Rng rng = createRng(std::uint32_t(seeds.intBelow(4294967296LL)));
        for (int i = 0; i < 200; i++) {
            const double x = rng.next();
            VERIFY(x >= 0 && x < 1);
        }
    }

    Rng rng = createRng(12345);
    const int n = 100000;
    std::vector<int> buckets(10, 0);
    double sum = 0;
    for (int i = 0; i < n; i++) {
        const double x = rng.next();
        sum += x;
        buckets[int(std::floor(x * 10))]++;
    }
    VERIFY(closeTo(sum / n, 0.5, 2));
    for (int count : buckets)
        VERIFY(count > 9500 && count < 10500);
}

TEST_CASE_FIXTURE(EngineTests, "rngIntBelow")
{
    for (int n = 1; n <= 50; n++) {
        Rng rng = createRng(std::uint32_t(1000 + n));
        std::set<std::int64_t> seen;
        for (int i = 0; i < n * 60; i++) {
            const std::int64_t value = rng.intBelow(n);
            VERIFY(value >= 0 && value < n);
            seen.insert(value);
        }
        COMPARE(int(seen.size()), n);
    }
    Rng rng = createRng(1);
    REQUIRE_THROWS_AS(rng.intBelow(0), std::range_error);
    REQUIRE_THROWS_AS(rng.intBelow(-1), std::range_error);
    REQUIRE_THROWS_AS(rng.intBelow(4294967297LL), std::range_error);
    // The largest allowed bound still works.
    VERIFY(rng.intBelow(4294967296LL) >= 0);
}

TEST_CASE_FIXTURE(EngineTests, "rngFork")
{
    // A fork is independent of how much the parent has drawn.
    Rng inputs = createRng(4);
    for (int run = 0; run < RUNS; run++) {
        const std::uint32_t seed = std::uint32_t(inputs.intBelow(4294967296LL));
        const int drawn = below(inputs, 51);
        std::string key;
        const int length = below(inputs, 12);
        for (int i = 0; i < length; i++)
            appendUtf16Unit(key, unsigned(32 + below(inputs, 2000)));
        Rng fresh = createRng(seed);
        Rng used = createRng(seed);
        draws(used, drawn);
        Rng a = fresh.fork(key);
        Rng b = used.fork(key);
        COMPARE(draws(a, 8), draws(b, 8));
    }

    // Forking does not advance the parent.
    Rng plain = createRng(7);
    Rng forked = createRng(7);
    forked.fork("learner-1").next();
    COMPARE(draws(forked, 8), draws(plain, 8));

    // Different keys give different streams, and none is the parent's.
    const Rng root = createRng(99);
    Rng one = root.fork("one");
    Rng two = root.fork("two");
    Rng numeric = root.fork(1);
    Rng parent = root;
    const std::vector<std::vector<double>> streams = {draws(one, 8), draws(two, 8), draws(numeric, 8), draws(parent, 8)};
    for (int i = 0; i < std::ssize(streams); i++) {
        for (int j = i + 1; j < std::ssize(streams); j++)
            VERIFY(streams[i] != streams[j]);
    }
    // A number forks as its decimal text does.
    Rng text = root.fork("1");
    Rng number = root.fork(1);
    COMPARE(draws(number, 4), draws(text, 4));
}

// ========================================================================================
// Graph
// ========================================================================================

TEST_CASE_FIXTURE(EngineTests, "graphValidation")
{
    VERIFY(validateTopics({topic("a"), topic("b", {{"a", 1}}), topic("c", {{"b", 0.5}})}).empty());

    // Each kind of problem is reported.
    VERIFY(contains(codes({topic("a"), topic("a")}), "duplicate-id"));
    VERIFY(contains(codes({topic("a", {{"missing", 1}})}), "unknown-topic"));
    VERIFY(contains(codes({topic("a", {{"a", 1}})}), "self-link"));
    VERIFY(contains(codes({topic("a"), topic("b", {{"a", 1.2}})}), "weight-out-of-range"));
    VERIFY(contains(codes({topic("a"), topic("b", {{"a", -0.1}})}), "weight-out-of-range"));
    VERIFY(contains(codes({topic("a"), topic("b", {{"a", NOT_A_NUMBER}})}), "weight-out-of-range"));
    VERIFY(contains(codes({with(topic("a"), [](TopicDef &t) { t.level = NOT_A_NUMBER; })}), "bad-number"));
    VERIFY(contains(codes({with(topic("a"), [](TopicDef &t) { t.lessonMinutes = 0; })}), "bad-number"));
    VERIFY(contains(codes({with(topic("a"), [](TopicDef &t) { t.knowledgePoints.clear(); })}), "no-knowledge-points"));
    VERIFY(contains(codes({with(topic("a"), [](TopicDef &t) { t.knowledgePoints.push_back(KnowledgePointDef{"kp1", {}}); })}),
                     "duplicate-knowledge-point"));
    VERIFY(contains(codes({with(topic("a"), [](TopicDef &t) { t.interferesWith = {"nowhere"}; })}), "unknown-topic"));
    VERIFY(contains(codes({with(topic("a"), [](TopicDef &t) { t.interferesWith = {"a"}; })}), "self-link"));

    // A topic linked both as prerequisite and as extra encompassing.
    VERIFY(contains(codes({topic("a"), with(topic("b", {{"a", 1}}), [](TopicDef &t) { t.encompasses = links({{"a", 0.5}}); })}),
                     "duplicate-link"));

    // Cycles, including ones closed by an encompassing link.
    COMPARE(codes({topic("a", {{"b", 1}}), topic("b", {{"a", 1}})}), std::vector<std::string>{"cycle"});
    COMPARE(codes({topic("a", {{"c", 1}}), topic("b", {{"a", 1}}), topic("c", {{"b", 1}})}), std::vector<std::string>{"cycle"});
    COMPARE(codes({with(topic("a"), [](TopicDef &t) { t.encompasses = links({{"b", 1}}); }), topic("b", {{"a", 1}})}),
             std::vector<std::string>{"cycle"});

    // Key prerequisites must be prerequisites, directly or indirectly.
    const auto withKey = [](const std::string &key) {
        return with(topic("c", {{"b", 1}}), [&](TopicDef &t) { t.knowledgePoints[0].keyPrerequisites = {key}; });
    };
    const std::vector<TopicDef> base = {topic("a"), topic("b", {{"a", 1}}), topic("other")};
    COMPARE(codes(base + std::vector<TopicDef>{withKey("b")}), std::vector<std::string>{});
    COMPARE(codes(base + std::vector<TopicDef>{withKey("a")}), std::vector<std::string>{});
    COMPARE(codes(base + std::vector<TopicDef>{withKey("other")}), std::vector<std::string>{"key-prerequisite-not-ancestor"});

    // buildGraph throws with every problem listed.
    const std::vector<TopicDef> broken = {topic("a", {{"missing", 1}}), topic("b", {{"a", 2}})};
    REQUIRE_THROWS_AS(buildGraph(broken), GraphError);
    try {
        buildGraph(broken);
    } catch (const GraphError &error) {
        std::vector<std::string> found;
        for (const GraphProblem &p : error.problems)
            found.push_back(p.code);
        COMPARE(sorted(found), (std::vector<std::string>{"unknown-topic", "weight-out-of-range"}));
        VERIFY(contains(std::string(error.what()), "missing"));
    }
}

TEST_CASE_FIXTURE(EngineTests, "graphCreditReach")
{
    // Full credit passes down a trunk of full encompassings.
    Graph g = buildGraph({topic("a"), topic("b", {{"a", 1}}), topic("c", {{"b", 1}}), topic("d", {{"c", 1}})});
    COMPARE(reach(g, "d"), (Reach{{"a", 1}, {"b", 1}, {"c", 1}}));
    COMPARE(reach(g, "a"), Reach{});
    COMPARE(reach(g, "a", true), (Reach{{"b", 1}, {"c", 1}, {"d", 1}}));

    // It fades along partial encompassings by multiplying weights.
    g = buildGraph({topic("a"), topic("b", {{"a", 0.5}}), topic("c", {{"b", 0.5}})});
    COMPARE(reach(g, "c"), (Reach{{"b", 0.5}, {"a", 0.25}}));

    // The strongest of several paths counts; they are not added up.
    g = buildGraph({topic("a"), topic("left", {{"a", 0.9}}), topic("right", {{"a", 0.4}}),
                    topic("top", {{"left", 0.5}, {"right", 1}})});
    VERIFY(closeTo(reach(g, "top").at("a"), 0.45));

    // No credit passes through a weight-0 prerequisite.
    g = buildGraph({topic("a"), topic("b", {{"a", 1}}), topic("c", {{"b", 0}})});
    COMPARE(reach(g, "c"), Reach{});
    const std::vector<Link> direct = g.prerequisites[g.indexOf.at("c")];
    COMPARE(direct.size(), 1);
    COMPARE(direct[0].topic, g.indexOf.at("b"));
    COMPARE(direct[0].weight, 0.0);

    // Credit below the cutoff is dropped, and the cutoff is configurable.
    const std::vector<TopicDef> faint = {topic("a"), topic("b", {{"a", 0.2}}), topic("c", {{"b", 0.2}})};
    COMPARE(reach(buildGraph(faint), "c"), (Reach{{"b", 0.2}}));
    GraphOptions options;
    options.reachCutoff = 0.01;
    VERIFY(closeTo(reach(buildGraph(faint, options), "c").at("a"), 0.04));

    // An author can link a topic that is not a prerequisite.
    g = buildGraph({topic("basics"), topic("simple", {{"basics", 1}}),
                    with(topic("advanced"), [](TopicDef &t) { t.encompasses = links({{"simple", 1}}); }),
                    topic("beyond", {{"advanced", 0.5}})});
    COMPARE(reach(g, "advanced"), (Reach{{"simple", 1}, {"basics", 1}}));
    COMPARE(reach(g, "beyond"), (Reach{{"advanced", 0.5}, {"simple", 0.5}, {"basics", 0.5}}));
    // It is not a prerequisite, so it does not appear as one.
    VERIFY(g.prerequisites[g.indexOf.at("advanced")].empty());

    // An author can correct an inferred weight, up or down.
    const auto chain = [](double override) {
        return buildGraph({topic("a"), topic("b", {{"a", 0.5}}),
                           with(topic("c", {{"b", 0.5}}), [&](TopicDef &t) { t.encompasses = links({{"a", override}}); }),
                           topic("d", {{"c", 1}})});
    };
    COMPARE(reach(chain(0.9), "c"), (Reach{{"a", 0.9}, {"b", 0.5}}));
    COMPARE(reach(chain(0.9), "d"), (Reach{{"a", 0.9}, {"b", 0.5}, {"c", 1}}));
    COMPARE(reach(chain(0.1), "c"), (Reach{{"a", 0.1}, {"b", 0.5}}));
    COMPARE(reach(chain(0), "c"), (Reach{{"b", 0.5}}));
}

namespace {

/** A random acyclic graph: topic i may only depend on topics before it. */
std::vector<TopicDef> randomDefs(Rng &rng)
{
    static const double weights[] = {0, 0.03, 0.2, 0.5, 0.8, 1};
    std::vector<TopicDef> defs;
    const int count = 1 + below(rng, 9);
    for (int i = 0; i < count; i++) {
        Links prerequisites;
        const int picks = below(rng, 4);
        for (int k = 0; k < picks; k++) {
            const int pick = below(rng, 1000);
            const double weight = weights[below(rng, 6)];
            if (i == 0)
                continue;
            // As with an object's keys: a repeated topic keeps its place and takes the later weight.
            const std::string id = "t" + std::to_string(pick % i);
            bool found = false;
            for (auto &entry : prerequisites) {
                if (entry.first == id) {
                    entry.second = weight;
                    found = true;
                }
            }
            if (!found)
                prerequisites.push_back({id, weight});
        }
        defs.push_back(with(topic("t" + std::to_string(i), prerequisites), [i](TopicDef &t) { t.level = i; }));
    }
    return defs;
}

/** Strongest path from one topic down to another, by trying every path. */
double strongestPath(const std::unordered_map<std::string, TopicDef> &byId, const std::string &from, const std::string &to)
{
    double best = 0;
    for (const WeightedLink &link : byId.at(from).prerequisites) {
        const double rest = link.topic == to ? 1 : strongestPath(byId, link.topic, to);
        best = std::max(best, link.weight * rest);
    }
    return best;
}

int countLinks(const std::vector<std::vector<Link>> &rows)
{
    int n = 0;
    for (const auto &row : rows)
        n += row.size();
    return n;
}

} // namespace

TEST_CASE_FIXTURE(EngineTests, "graphProperties")
{
    Rng rng = createRng(5);
    for (int run = 0; run < RUNS; run++) {
        const std::vector<TopicDef> defs = randomDefs(rng);
        const Graph g = buildGraph(defs);

        // Topics are ordered so prerequisites come first.
        for (int i = 0; i < std::ssize(g.topics); i++) {
            for (const Link &l : g.prerequisites[i])
                VERIFY(l.topic < i);
            for (const Link &l : g.encompassed[i])
                VERIFY(l.topic < i);
        }

        // The reach matches a brute-force search for the strongest path.
        std::unordered_map<std::string, TopicDef> byId;
        for (const TopicDef &def : defs)
            byId.insert_or_assign(def.id, def);
        for (const TopicDef &from : defs) {
            const Reach found = reach(g, from.id);
            for (const TopicDef &to : defs) {
                if (to.id == from.id)
                    continue;
                const double expected = strongestPath(byId, from.id, to.id);
                if (expected >= 0.05 + 1e-9) {
                    VERIFY(contains(found, to.id));
                    VERIFY(closeTo(found.at(to.id), expected, 10));
                } else if (expected < 0.05 - 1e-9) {
                    VERIFY(!contains(found, to.id));
                }
            }
        }

        // The upward reach is the exact mirror of the downward reach.
        for (const TopicDef &def : defs) {
            const Reach down = reach(g, def.id);
            for (auto it = down.begin(); it != down.end(); ++it) {
                const Reach up = reach(g, it->first, true);
                VERIFY(contains(up, def.id));
                COMPARE(up.at(def.id), it->second);
            }
        }
        COMPARE(countLinks(g.encompassing), countLinks(g.encompassed));
        COMPARE(countLinks(g.dependents), countLinks(g.prerequisites));

        // The result does not depend on the order the topics are given in.
        const double seed = double(rng.intBelow(2000001)) - 1000000;
        std::vector<TopicDef> shuffled = defs;
        std::stable_sort(shuffled.begin(), shuffled.end(), [seed](const TopicDef &a, const TopicDef &b) {
            return std::sin(seed + a.level) < std::sin(seed + b.level);
        });
        const Graph other = buildGraph(shuffled);
        std::vector<std::string> ids, otherIds;
        for (const TopicDef &t : g.topics)
            ids.push_back(t.id);
        for (const TopicDef &t : other.topics)
            otherIds.push_back(t.id);
        COMPARE(otherIds, ids);
        COMPARE(toJson(other.encompassed), toJson(g.encompassed));
    }
}

// ========================================================================================
// Memory
// ========================================================================================

// What every memory model must do, whatever is inside it.
TEST_CASE_FIXTURE(EngineTests, "memoryContract")
{
    // Every memory model keeps the contract: the ladder (the default) and FSRS-6.
    for (const std::string kind : {"ladder", "fsrs"}) {
    CAPTURE(kind);
    const auto memory = kind == "ladder" ? createLadderMemory() : createFsrsMemory();
    Rng rng = createRng(9).fork(kind);

    for (int run = 0; run < RUNS; run++) {
        // Fully retrievable right after learning, and fading from there.
        {
            const double later = uniform(rng, 0.01, 300);
            const MemoryState state = memory->initial(passGrade(rng), 5);
            VERIFY(closeTo(memory->retrievability(state, 5), 1, 10));
            const double r1 = memory->retrievability(state, 5 + later);
            const double r2 = memory->retrievability(state, 5 + later * 2);
            VERIFY(r1 < 1);
            VERIFY(r2 < r1);
            VERIFY(r2 > 0);
        }

        const Situation sit = situation(*memory, rng, 0.01, 300, 0.5);
        const MemoryState &state = sit.state;
        const Day now = sit.now;
        const PassGrade grade = passGrade(rng);
        const double a = rng.next();
        const double b = rng.next();
        const double low = std::min(a, b);
        const double high = std::max(a, b);

        // dueAt reports when retrievability will reach a target.
        const double target = uniform(rng, 0.5, 0.99);
        VERIFY(closeTo(memory->retrievability(state, memory->dueAt(state, target)), target, 8));

        // A review of weight 0 changes nothing; of weight w it refreshes the share w of what was forgotten.
        VERIFY(sameState(memory->review(state, now, grade, 0), state));
        const double before = memory->retrievability(state, now);
        const double after = memory->retrievability(memory->review(state, now, grade, a), now);
        VERIFY(closeTo(1 - after, (1 - a) * (1 - before), 8));

        // A passed review never makes a topic due sooner, and more weight never does worse.
        // Within a second: far past due, retrievability is so small that rounding shows.
        const auto due = [&](double w) { return memory->dueAt(memory->review(state, now, grade, w), 0.9); };
        VERIFY(due(low) >= memory->dueAt(state, 0.9) - SECOND);
        VERIFY(due(high) >= due(low) - SECOND);
        VERIFY(due(1) >= due(high) - SECOND);

        // A lapse restarts the clock with a shorter life than before.
        const MemoryState lapsed = memory->lapse(state, now);
        VERIFY(closeTo(memory->retrievability(lapsed, now), 1, 10));
        // "Life": the time from fully fresh to due.
        const double lifeBefore = memory->dueAt(state, 0.9) - memory->dueAt(state, 1 - 1e-9);
        const double lifeAfter = memory->dueAt(lapsed, 0.9) - now;
        VERIFY(lifeAfter <= lifeBefore * (1 + 1e-6) + SECOND);

        // Weakening by 0 changes nothing; by more, the topic comes due sooner, without any refresh.
        VERIFY(sameState(memory->weaken(state, now, 0), state));
        const MemoryState lower = memory->weaken(state, now, low);
        const MemoryState higher = memory->weaken(state, now, high);
        VERIFY(memory->dueAt(lower, 0.9) <= memory->dueAt(state, 0.9) + SECOND);
        VERIFY(memory->dueAt(higher, 0.9) <= memory->dueAt(lower, 0.9) + SECOND);
        VERIFY(memory->retrievability(higher, now) <= memory->retrievability(state, now) + 1e-12);

        // The implicit share lies between none and all.
        const double share = memory->implicitShare(state);
        VERIFY(share >= 0 && share <= 1);
    }

    // An established topic is trusted for the time the model is told to.
    const MemoryState established = memory->established(10, 80);
    VERIFY(closeTo(memory->dueAt(established, 0.9), 90, 6));
    VERIFY(closeTo(memory->retrievability(established, 10), 1, 10));

    // An early review counts for less than a late one.
    const MemoryState base = memory->review(memory->initial(GRADE::good, 0), 3, GRADE::good, 1);
    const double interval = memory->dueAt(base, 0.9) - 3;
    const auto gained = [&](double wait) {
        return memory->dueAt(memory->review(base, 3 + wait, GRADE::good, 1), 0.9) - (3 + wait);
    };
    VERIFY(gained(interval * 0.05) < gained(interval));
    }
}

TEST_CASE_FIXTURE(EngineTests, "ladderLapses")
{
    const auto cut = createLadderMemory(LadderParams{2, 3, 0.5});
    const MemoryState start = cut->initial(GRADE::good, 0);

    // A topic loses implicit share with each recent lapse, down to none, and regains it on clean passes.
    const MemoryState once = cut->lapse(start, 1);
    const MemoryState twice = cut->lapse(once, 2);
    COMPARE(cut->implicitShare(start), 1.0);
    COMPARE(cut->implicitShare(once), 0.5);
    COMPARE(cut->implicitShare(twice), 0.0);
    COMPARE(cut->implicitShare(cut->lapse(twice, 3)), 0.0);
    COMPARE(cut->implicitShare(cut->review(twice, 5, GRADE::good, 1)), 0.5);

    // With lapseCut 0, implicit credit is left alone.
    const auto plain = createLadderMemory(LadderParams{2, 3, 0});
    COMPARE(plain->implicitShare(plain->lapse(plain->lapse(start, 1), 2)), 1.0);
}

// ========================================================================================
// Mastery
// ========================================================================================

TEST_CASE_FIXTURE(EngineTests, "masteryPoint")
{
    // The point rule as a decision table: every sequence of typed answers, up to its verdict.
    std::map<std::string, std::string> table;
    for (int mask = 0; mask < 32; mask++) {
        std::string letters;
        for (int i = 0; i < 5; i++)
            letters.push_back(mask & (1 << i) ? 'X' : 'C');
        const PointRun run = runPoint(letters, 0.02);
        VERIFY(run.verdict != Verdict::Continue);
        table.insert_or_assign(letters.substr(0, std::size_t(run.used)), verdictName(run.verdict));
    }
    const std::map<std::string, std::string> expected = {
        {"CC", "pass"},    {"CXCC", "pass"},  {"CXCXC", "fail"}, {"CXCXX", "fail"}, {"CXXCC", "pass"},
        {"CXXCX", "fail"}, {"CXXX", "fail"},  {"XCC", "pass"},   {"XCXCC", "pass"}, {"XCXCX", "fail"},
        {"XCXX", "fail"},  {"XXCC", "pass"},  {"XXCX", "fail"},  {"XXX", "fail"},
    };
    COMPARE(table, expected);

    // Guessable questions need a longer run before the run is believed.
    COMPARE(runPoint("CC", 0.25).verdict, Verdict::Continue);
    COMPARE(runPoint("CCC", 0.25).verdict, Verdict::Pass);
    COMPARE(runPoint("CCC", 0.25).used, 3);
    COMPARE(runPoint("XCCC", 0.25).verdict, Verdict::Pass);
    COMPARE(runPoint("CCCCC", 0.5).verdict, Verdict::Pass);
    COMPARE(runPoint("XCCCC", 0.5).verdict, Verdict::Fail);
}

TEST_CASE_FIXTURE(EngineTests, "masteryLesson")
{
    LessonStep step = runLesson(3, "CC");
    COMPARE(step.verdict, Verdict::Continue);
    COMPARE(step.progress.point, 1);
    COMPARE(step.progress.questions, 2);

    step = runLesson(3, "CCCCCC");
    COMPARE(step.verdict, Verdict::Pass);
    COMPARE(step.grade, GRADE::good);

    step = runLesson(3, "CCXXX");
    COMPARE(step.verdict, Verdict::Fail);
    COMPARE(step.stuckAt, 1);

    step = runLesson(3, "XXX");
    COMPARE(step.verdict, Verdict::Fail);
    COMPARE(step.stuckAt, 0);

    // Pace changes the grade only when it is switched on.
    MasteryParams paced;
    paced.usePace = true;
    COMPARE(runLesson(2, "CCCC", paced, 0.5).grade, GRADE::easy);
    COMPARE(runLesson(2, "CCCC", paced, 2).grade, GRADE::hard);
    COMPARE(runLesson(2, "CCCC", MASTERY_DEFAULTS, 0.5).grade, GRADE::good);
    COMPARE(runLesson(2, "CCCC", MASTERY_DEFAULTS, 2).grade, GRADE::good);

    // One miss is still a clean lesson; more is a hard one.
    step = runLesson(2, "XCCCC");
    COMPARE(step.verdict, Verdict::Pass);
    COMPARE(step.grade, GRADE::good);
    step = runLesson(2, "XCCXCC");
    COMPARE(step.verdict, Verdict::Pass);
    COMPARE(step.grade, GRADE::hard);

    REQUIRE_THROWS_AS(lessonStart(0), std::range_error);
}

TEST_CASE_FIXTURE(EngineTests, "masteryReview")
{
    COMPARE(runReview("CCC").verdict, Verdict::Pass);
    COMPARE(runReview("CCC").grade, GRADE::good);
    for (const char *letters : {"XX", "CXX", "CCXX"})
        COMPARE(runReview(letters).verdict, Verdict::Fail);
    for (const char *letters : {"XCCC", "CXCC", "CCXC"}) {
        COMPARE(runReview(letters).verdict, Verdict::Pass);
        COMPARE(runReview(letters).grade, GRADE::hard);
    }
    COMPARE(runReview("CC").verdict, Verdict::Continue);

    MasteryParams paced;
    paced.usePace = true;
    COMPARE(runReview("CCC", paced, 0.5).grade, GRADE::easy);
    COMPARE(runReview("CCC", paced, 2).grade, GRADE::hard);
    COMPARE(runReview("CCC", MASTERY_DEFAULTS, 0.5).grade, GRADE::good);
    COMPARE(runReview("CCC", MASTERY_DEFAULTS, 2).grade, GRADE::good);
}

// ========================================================================================
// Credit
// ========================================================================================

TEST_CASE_FIXTURE(EngineTests, "creditPassAndFail")
{
    // base <- middle (1) <- top (0.5), and side resting on base with no encompassing.
    const Graph graph = buildGraph({topic("base"), topic("middle", {{"base", 1}}), topic("top", {{"middle", 0.5}}),
                                    topic("side", {{"base", 0}})});
    const int BASE = graph.indexOf.at("base");
    const int MIDDLE = graph.indexOf.at("middle");
    const int TOP = graph.indexOf.at("top");
    const int SIDE = graph.indexOf.at("side");
    const auto memory = createLadderMemory();
    const CreditContext ctx{graph, memory, CREDIT_DEFAULTS};
    const MemoryState learned = memory->initial(GRADE::good, 0);
    const MemoryStates none(4);
    const MemoryStates learnedAll(4, learned);

    // A pass on a topic with no memory is its first learning.
    MemoryStates after = creditPass(ctx, none, BASE, GRADE::good, 4);
    VERIFY(sameState(after[BASE], memory->initial(GRADE::good, 4)));
    VERIFY(!after[MIDDLE] && !after[TOP] && !after[SIDE]);

    // A pass flows down by the encompassing weights.
    after = creditPass(ctx, learnedAll, TOP, GRADE::good, 10);
    VERIFY(sameState(after[TOP], memory->review(learned, 10, GRADE::good, 1)));
    VERIFY(sameState(after[MIDDLE], memory->review(learned, 10, GRADE::good, 0.5)));
    VERIFY(sameState(after[BASE], memory->review(learned, 10, GRADE::good, 0.5)));
    VERIFY(sameState(after[SIDE], learned));

    // A weight-0 prerequisite gets nothing.
    after = creditPass(ctx, learnedAll, SIDE, GRADE::good, 10);
    VERIFY(sameState(after[BASE], learned));
    VERIFY(sameState(after[MIDDLE], learned));
    VERIFY(sameState(after[TOP], learned));

    // Implicit credit never teaches: a never-learned topic stays that way.
    MemoryStates partial = learnedAll;
    partial[BASE].reset();
    VERIFY(!creditPass(ctx, partial, TOP, GRADE::good, 10)[BASE]);

    // A partial pass passes on its own weight.
    after = creditPass(ctx, learnedAll, MIDDLE, GRADE::good, 10, 0.5);
    VERIFY(sameState(after[MIDDLE], memory->review(learned, 10, GRADE::good, 0.5)));
    VERIFY(sameState(after[BASE], memory->review(learned, 10, GRADE::good, 0.5)));

    // The grade is the topic's own; what it encompasses is credited as good.
    after = creditPass(ctx, learnedAll, MIDDLE, GRADE::easy, 10);
    VERIFY(sameState(after[MIDDLE], memory->review(learned, 10, GRADE::easy, 1)));
    VERIFY(sameState(after[BASE], memory->review(learned, 10, GRADE::good, 1)));

    // A topic the learner finds hard (recent lapses) absorbs less implicit credit.
    MemoryStates hard = learnedAll;
    hard[BASE] = LadderState{std::get<LadderState>(learned).rung, std::get<LadderState>(learned).last, 2};
    VERIFY(sameState(creditPass(ctx, hard, MIDDLE, GRADE::good, 10)[BASE], hard[BASE]));
    hard[BASE] = LadderState{std::get<LadderState>(learned).rung, std::get<LadderState>(learned).last, 1};
    VERIFY(sameState(creditPass(ctx, hard, MIDDLE, GRADE::good, 10)[BASE],
                      memory->review(*hard[BASE], 10, GRADE::good, 0.5)));

    // With downGain 0 there is no implicit credit at all.
    const CreditContext off{graph, memory, CreditParams{0, 0.5}};
    after = creditPass(off, learnedAll, TOP, GRADE::good, 10);
    VERIFY(sameState(after[MIDDLE], learned));
    VERIFY(sameState(after[BASE], learned));

    // The input is left untouched.
    COMPARE(toJson(learnedAll), toJson(MemoryStates(4, learned)));

    // A failure lapses the topic itself and nothing else.
    after = creditFail(ctx, learnedAll, BASE, 10);
    VERIFY(sameState(after[BASE], memory->lapse(learned, 10)));
    VERIFY(sameState(after[MIDDLE], learned));
    VERIFY(sameState(after[TOP], learned));
    VERIFY(sameState(after[SIDE], learned));
    after = creditFail(ctx, learnedAll, BASE, 10, 0.5);
    VERIFY(sameState(after[BASE], memory->weaken(learned, 10, 0.5)));
    VERIFY(!creditFail(ctx, none, BASE, 10)[BASE]);
}

// ========================================================================================
// Belief
// ========================================================================================

TEST_CASE_FIXTURE(EngineTests, "beliefPrior")
{
    std::vector<TopicDef> defs = {with(topic("floor", {}, "floor"), [](TopicDef &t) { t.level = 0; })};
    defs += beliefChain();
    defs.push_back(topic("easy-on-hard", {{"c", 1}}, "easy-on-hard"));
    const BeliefSetup s = setupBelief(defs, BELIEF_DEFAULTS, {"floor"});
    const Belief belief = s.model->prior(2);
    COMPARE(belief[s.at("floor")], BELIEF_DEFAULTS.assumedBelief);
    VERIFY(closeTo(belief[s.at("b")], 0.5));
    VERIFY(belief[s.at("a")] > belief[s.at("b")]);
    VERIFY(belief[s.at("c")] < belief[s.at("b")]);
    // A low-level topic resting on a high-level one cannot be more likely known than it.
    COMPARE(belief[s.at("easy-on-hard")], belief[s.at("c")]);
    // However sure the learner sounds, the start is never certain either way.
    for (double p : s.model->prior(-50))
        VERIFY(p >= BELIEF_DEFAULTS.priorMargin);
    COMPARE(s.model->prior(50)[s.at("c")], 1 - BELIEF_DEFAULTS.priorMargin);
}

TEST_CASE_FIXTURE(EngineTests, "beliefObserve")
{
    const BeliefSetup s = setupBelief(beliefChain());
    const int A = s.at("a"), B = s.at("b"), C = s.at("c"), D = s.at("d");
    // The chain sorts as a, b, c, d, so beliefs can be written in that order.
    COMPARE((std::vector<int>{A, B, C, D}), (std::vector<int>{0, 1, 2, 3}));
    const Belief prior = {0.8, 0.5, 0.3, 0.3};

    // A correct answer raises the topic and what it rests on, and leaves the rest.
    Belief after = s.model->observe(prior, s.answer("b", Response::Correct));
    VERIFY(after[B] > 0.9);
    VERIFY(after[A] > after[B] - 1e-9);
    COMPARE(after[C], 0.3);
    COMPARE(after[D], 0.3);

    // A wrong answer lowers the topic and what builds on it, and leaves what it rests on.
    after = s.model->observe(prior, s.answer("b", Response::Incorrect));
    VERIFY(after[B] < 0.25);
    VERIFY(after[C] < 0.15);
    VERIFY(after[D] < 0.15);
    COMPARE(after[A], 0.8);

    // Declining is stronger evidence of not knowing than a wrong answer.
    VERIFY(s.model->observe(prior, s.answer("b", Response::Declined))[B] < after[B]);

    // A slow correct answer counts for less, down to a floor.
    const auto slow = [&](double pace) {
        Observation o = s.answer("b", Response::Correct);
        o.pace = pace;
        return s.model->observe(prior, o)[B];
    };
    COMPARE(slow(1), slow(0.3));
    VERIFY(slow(2) < slow(1));
    VERIFY(slow(3) < slow(2));
    COMPARE(slow(10), slow(3));
    VERIFY(slow(10) > 0.5);

    // A failure on a long-unreviewed topic is put down to forgetting.
    const auto fail = [&](const Belief &belief, double retrievability) {
        Observation o = s.answer("b", Response::Incorrect);
        o.retrievability = retrievability;
        o.mayDecline = false;
        return s.model->observe(belief, o);
    };
    const Belief sure = {0.97, 0.97, 0.97, 0.97};
    VERIFY(fail(sure, 0.95)[B] < 0.85);
    VERIFY(fail(sure, 0.5)[B] > 0.94);
    VERIFY(fail(sure, 0.1)[B] > 0.96);

    // A barely credited topic is peeled back at once and a well evidenced one slowly.
    VERIFY(fail({0.99, 0.82, 0.3, 0.3}, 0.95)[B] < BELIEF_DEFAULTS.unknownBelow);
    const Belief strong = fail({0.999, 0.995, 0.3, 0.3}, 0.95);
    VERIFY(strong[B] > BELIEF_DEFAULTS.knownAbove);
    VERIFY(fail(strong, 0.95)[B] > BELIEF_DEFAULTS.unknownBelow);

    // Evidence fades with weak links and stops at the cutoff.
    {
        BeliefParams params;
        params.prerequisiteFloor = 0.5;
        const BeliefSetup weak = setupBelief({topic("a", {}, "a"), topic("b", {{"a", 0}}, "b"), topic("c", {{"b", 0}}, "c"),
                                              topic("d", {{"c", 0}}, "d"), topic("e", {{"d", 0}}, "e")},
                                             params);
        const Belief flat(5, 0.5);
        const Belief moved = weak.model->observe(flat, weak.answer("e", Response::Correct));
        const auto shift = [&](const char *id) { return moved[weak.at(id)] - 0.5; };
        VERIFY(shift("d") > shift("c"));
        VERIFY(shift("c") > shift("b"));
        VERIFY(shift("b") > 0);
        // 0.5^4 is below the cutoff of 0.1.
        COMPARE(shift("a"), 0.0);
    }

    // With strict prerequisites, full certainty passes down however weak the link.
    {
        BeliefParams params;
        params.prerequisiteFloor = 1;
        const BeliefSetup strict = setupBelief({topic("a", {}, "a"), topic("b", {{"a", 0}}, "b")}, params);
        const Belief moved = strict.model->observe({0.5, 0.5}, strict.answer("b", Response::Correct));
        VERIFY(closeTo(moved[strict.at("a")], moved[strict.at("b")], 10));
    }

    const std::vector<std::string> ids = {"a", "b", "c", "d"};
    Rng rng = createRng(10);
    for (int run = 0; run < RUNS; run++) {
        // Every belief stays strictly between 0 and 1 whatever happens.
        Belief belief = s.model->prior(2);
        const int answers = below(rng, 41);
        for (int i = 0; i < answers; i++) {
            const std::string id = ids[below(rng, 4)];
            belief = s.model->observe(belief, s.answer(id, responseAt(below(rng, 3))));
        }
        for (double p : belief)
            VERIFY(p > 0 && p < 1);

        // A correct answer never lowers a belief; any other never raises one.
        Belief start;
        for (int i = 0; i < 4; i++)
            start.push_back(uniform(rng, 0.01, 0.99));
        const Response response = responseAt(below(rng, 3));
        const Belief moved = s.model->observe(start, s.answer(ids[below(rng, 4)], response));
        for (int i = 0; i < 4; i++) {
            if (response == Response::Correct)
                VERIFY(moved[i] >= start[i] - 1e-9);
            else
                VERIFY(moved[i] <= start[i] + 1e-9);
        }
    }
}

// Ground truth for a small graph: a topic is known only if all its prerequisites are, and
// then with its own probability. Every knowledge state can be listed, so the exact belief
// after an answer can be computed and compared.
TEST_CASE_FIXTURE(EngineTests, "beliefExact")
{
    const std::vector<TopicDef> defs = {topic("a", {}, "a"), topic("b", {{"a", 1}}, "b"), topic("c", {{"a", 1}}, "c"),
                                  topic("d", {{"b", 1}, {"c", 1}}, "d"), topic("e", {{"d", 1}}, "e")};
    const double own[] = {0.9, 0.7, 0.6, 0.5, 0.5};
    BeliefParams params;
    params.prerequisiteFloor = 1;
    const BeliefSetup s = setupBelief(defs, params);
    const int n = defs.size();

    struct KnowledgeState
    {
        std::vector<bool> known;
        double chance;
    };
    std::vector<KnowledgeState> states;
    for (int mask = 0; mask < (1 << n); mask++) {
        std::vector<bool> known;
        for (int i = 0; i < n; i++)
            known.push_back((mask & (1 << i)) != 0);
        double chance = 1;
        for (int i = 0; i < n; i++) {
            bool ready = true;
            for (const Link &l : s.graph.prerequisites[i])
                ready = ready && known[l.topic];
            chance *= ready ? (known[i] ? own[i] : 1 - own[i]) : (known[i] ? 0 : 1);
        }
        if (chance > 0)
            states.push_back({known, chance});
    }
    const auto marginals = [&](const std::vector<double> &weights) {
        double total = 0;
        for (double w : weights)
            total += w;
        Belief out;
        for (int i = 0; i < n; i++) {
            double sum = 0;
            for (int k = 0; k < std::ssize(states); k++)
                sum += states[k].known[i] ? weights[k] : 0;
            out.push_back(sum / total);
        }
        return out;
    };
    std::vector<double> chances;
    for (const KnowledgeState &st : states)
        chances.push_back(st.chance);
    const Belief prior = marginals(chances);

    const auto exactAfter = [&](int topicIndex, Response response) {
        const double slip = BELIEF_DEFAULTS.slip;
        const double right = 0.03 + (1 - slip - 0.03);
        const auto like = [&](bool known) {
            if (response == Response::Declined)
                return known ? BELIEF_DEFAULTS.declineKnown : BELIEF_DEFAULTS.declineUnknown;
            return known ? (1 - BELIEF_DEFAULTS.declineKnown) * (response == Response::Correct ? right : 1 - right)
                         : (1 - BELIEF_DEFAULTS.declineUnknown) * (response == Response::Correct ? 0.03 : 0.97);
        };
        std::vector<double> weights;
        for (const KnowledgeState &st : states)
            weights.push_back(st.chance * like(st.known[topicIndex]));
        return marginals(weights);
    };

    // It is exact for the asked topic and for the topics the answer speaks for.
    for (const char *id : {"a", "b", "d", "e"}) {
        for (int r = 0; r < 3; r++) {
            const Response response = responseAt(r);
            const int q = s.at(id);
            const Belief ours = s.model->observe(prior, s.answer(id, response));
            const Belief exact = exactAfter(q, response);
            // A correct answer speaks for everything below; any other for everything above.
            const auto &rows = response == Response::Correct ? s.graph.prerequisites : s.graph.dependents;
            std::set<int> related = {q};
            std::vector<int> pending = {q};
            while (!pending.empty()) {
                const int next = pending.back();
                pending.pop_back();
                for (const Link &l : rows[std::size_t(next)]) {
                    related.insert(l.topic);
                    pending.push_back(l.topic);
                }
            }
            for (int i : related)
                REQUIRE_MESSAGE(closeTo(ours[i], exact[i], 3), id);
        }
    }

    // What an answer only makes more or less likely is left alone, and little is lost by it:
    // b and c share a prerequisite but neither rests on the other.
    const Belief ours = s.model->observe(prior, s.answer("b", Response::Correct));
    const Belief exact = exactAfter(s.at("b"), Response::Correct);
    COMPARE(ours[s.at("c")], prior[s.at("c")]);
    VERIFY(std::abs(exact[s.at("c")] - prior[s.at("c")]) < 0.08);
}

TEST_CASE_FIXTURE(EngineTests, "beliefNextQuestion")
{
    std::vector<TopicDef> defs;
    for (int i = 0; i < 12; i++) {
        const std::string id = "t" + std::to_string(i);
        const Links prerequisites = i > 0 ? Links{{"t" + std::to_string(i - 1), 1}} : Links{};
        defs.push_back(with(topic(id, prerequisites, id), [i](TopicDef &t) { t.level = i; }));
    }
    BeliefParams params;
    params.minQuestions = 2;
    params.maxQuestions = 10;

    // It starts where the answer tells the most: in the middle of the uncertainty.
    {
        const BeliefSetup s = setupBelief(defs, params);
        const std::optional<int> first = s.model->nextQuestion(s.model->prior(6), {});
        VERIFY(first.has_value());
        VERIFY(s.graph.topics[*first].level >= 4);
        VERIFY(s.graph.topics[*first].level <= 8);
    }

    // It finds a learner's level in a few questions and then stops.
    {
        const BeliefSetup s = setupBelief(defs, params);
        const double trueLevel = 7; // knows t0..t7
        Belief belief = s.model->prior(4);
        std::vector<int> asked;
        for (;;) {
            const std::optional<int> q = s.model->nextQuestion(belief, asked);
            if (!q)
                break;
            VERIFY(countOf(asked, *q) < BELIEF_DEFAULTS.maxAsksPerTopic);
            asked.push_back(*q);
            const Response response = s.graph.topics[*q].level <= trueLevel ? Response::Correct : Response::Declined;
            belief = s.model->observe(belief, s.answer(s.graph.topics[*q].id, response));
        }
        VERIFY(asked.size() <= 10);
        for (int i = 0; i < std::ssize(belief); i++) {
            if (s.graph.topics[i].level <= trueLevel)
                VERIFY(belief[i] > BELIEF_DEFAULTS.knownAbove);
            else
                VERIFY(belief[i] < 1 - BELIEF_DEFAULTS.knownAbove);
        }
    }

    // It keeps to its minimum and maximum number of questions.
    {
        BeliefParams picky;
        picky.minQuestions = 3;
        picky.maxQuestions = 4;
        picky.minGain = 1000;
        const BeliefSetup s = setupBelief(defs, picky);
        const Belief open = s.model->prior(6);
        // Below the minimum it keeps asking even though no question clears the bar ...
        VERIFY(s.model->nextQuestion(open, {0, 1}).has_value());
        // ... from the minimum on it stops when none does, and at the maximum regardless.
        VERIFY(!s.model->nextQuestion(open, {0, 1, 2}).has_value());
        BeliefParams keen = picky;
        keen.minGain = 0;
        const BeliefSetup eager = setupBelief(defs, keen);
        VERIFY(eager.model->nextQuestion(open, {0, 1, 2}).has_value());
        VERIFY(!eager.model->nextQuestion(open, {0, 1, 2, 3}).has_value());
        // With nothing left to find out, there is nothing to ask.
        VERIFY(!s.model->nextQuestion(Belief(defs.size(), 0.9999), {}).has_value());
    }

    // It only asks about topics the course can teach.
    {
        BeliefParams any;
        any.minQuestions = 0;
        const BeliefSetup s = setupBelief({topic("floor", {}, "floor"), topic("x", {{"floor", 1}}, "x"), topic("y", {{"x", 1}}, "y")},
                                          any, {"floor"});
        const std::optional<int> q = s.model->nextQuestion(s.model->prior(1), {});
        VERIFY(!q || *q != s.at("floor"));
    }
}

TEST_CASE_FIXTURE(EngineTests, "beliefPlacedStability")
{
    const BeliefSetup s = setupBelief(beliefChain());
    VERIFY(closeTo(s.model->placedStability(0.8), BELIEF_DEFAULTS.placedStabilityMin));
    VERIFY(closeTo(s.model->placedStability(0.5), BELIEF_DEFAULTS.placedStabilityMin));
    VERIFY(closeTo(s.model->placedStability(0.9999), BELIEF_DEFAULTS.placedStabilityMax));
    VERIFY(s.model->placedStability(0.95) > s.model->placedStability(0.85));
}

// ========================================================================================
// Learner
// ========================================================================================

namespace {

/** floor <- a <- b <- c, with `gap` a foundation of c that the course does not list. */
struct LearnerWorld
{
    Graph graph = buildGraph({topic("root"), topic("floor", {{"root", 1}}), topic("a", {{"floor", 1}}),
                              topic("gap", {{"floor", 0.5}}), topic("b", {{"a", 1}}), topic("c", {{"b", 1}, {"gap", 0.5}}),
                              topic("elsewhere")});
    Course course = compileCourse(graph, CourseDef{"course", {"a", "b", "c"}, {"floor"}});
    Engine ctx = createEngine(graph, course);

    int at(const std::string &id) const { return graph.indexOf.at(id); }
    std::vector<std::string> ids(const std::vector<bool> &flags) const
    {
        std::vector<std::string> out;
        for (int i = 0; i < std::ssize(flags); i++) {
            if (flags[i])
                out.push_back(graph.topics[i].id);
        }
        return sorted(out);
    }
    std::vector<std::string> names(const std::vector<int> &indices) const
    {
        std::vector<std::string> out;
        for (int i : indices)
            out.push_back(graph.topics[i].id);
        return sorted(out);
    }
    LearnerState after(const std::vector<Outcome> &outcomes) const
    {
        LearnerState state = startLearner(ctx, 0);
        for (const Outcome &outcome : outcomes)
            state = applyOutcome(ctx, state, outcome);
        return state;
    }
    std::vector<std::string> ready(const std::vector<Outcome> &outcomes) const { return names(frontier(graph, course, after(outcomes))); }
    Outcome passLesson(const std::string &id, Day day) const { return Outcome::lessonPassed(at(id), day, GRADE::good); }
    Outcome failLesson(const std::string &id, Day day, int stuckAt) const { return Outcome::lessonFailed(at(id), day, stuckAt); }
    Outcome review(const std::string &id, Day day, bool passed) const
    {
        return passed ? Outcome::reviewPassed(at(id), day, GRADE::good) : Outcome::reviewFailed(at(id), day);
    }
};

} // namespace

TEST_CASE_FIXTURE(EngineTests, "learnerCourseAndStart")
{
    const LearnerWorld w;
    // The course assumes the floor and all it rests on, and can teach missing foundations.
    COMPARE(w.ids(w.course.assumed), (std::vector<std::string>{"floor", "root"}));
    COMPARE(w.ids(w.course.taught), (std::vector<std::string>{"a", "b", "c"}));
    COMPARE(w.ids(w.course.teachable), (std::vector<std::string>{"a", "b", "c", "gap"}));

    // Unknown topics and topics both taught and assumed are rejected.
    REQUIRE_THROWS_AS(compileCourse(w.graph, CourseDef{"x", {"nowhere"}, {}}), std::range_error);
    REQUIRE_THROWS_AS(compileCourse(w.graph, CourseDef{"x", {"root"}, {"floor"}}), std::range_error);

    // A new learner knows exactly what the course assumes, durably.
    const LearnerState state = startLearner(w.ctx, 5);
    std::vector<int> known;
    for (int i = 0; i < std::ssize(state.memory); i++) {
        if (state.memory[i])
            known.push_back(i);
    }
    COMPARE(w.names(known), (std::vector<std::string>{"floor", "root"}));
    VERIFY(closeTo(w.ctx.memory->dueAt(*state.memory[w.at("floor")], 0.9), 5 + LEARNER_DEFAULTS.assumedStability));

    // The frontier offers teachable topics whose prerequisites are all learned.
    COMPARE(w.ready({}), (std::vector<std::string>{"a", "gap"}));
    COMPARE(w.ready({w.passLesson("a", 1)}), (std::vector<std::string>{"b", "gap"}));
    // c needs both b and the foundation.
    COMPARE(w.ready({w.passLesson("a", 1), w.passLesson("b", 2)}), (std::vector<std::string>{"gap"}));
    COMPARE(w.ready({w.passLesson("a", 1), w.passLesson("b", 2), w.passLesson("gap", 3)}), (std::vector<std::string>{"c"}));
    // It never offers topics outside the course's reach.
    COMPARE(w.ready({w.passLesson("a", 1), w.passLesson("b", 2), w.passLesson("gap", 3), w.passLesson("c", 4)}), std::vector<std::string>{});
}

TEST_CASE_FIXTURE(EngineTests, "learnerOutcomes")
{
    const LearnerWorld w;
    const MemoryModel &memory = *w.ctx.memory;
    const int A = w.at("a"), B = w.at("b");

    // A passed lesson is recorded as learned and credits what it encompasses.
    LearnerState state = w.after({w.passLesson("a", 1), w.passLesson("b", 6)});
    VERIFY(sameState(state.memory[B], memory.initial(GRADE::good, 6)));
    VERIFY(sameState(state.memory[A], memory.review(memory.initial(GRADE::good, 1), 6, GRADE::good, 1)));
    COMPARE(state.recentlyLearned.size(), 2);
    COMPARE(state.recentlyLearned[0].topic, A);
    COMPARE(state.recentlyLearned[0].at, 1.0);
    COMPARE(state.recentlyLearned[1].topic, B);
    COMPARE(state.recentlyLearned[1].at, 6.0);
    COMPARE(state.tasks, 2);

    // Where a failed lesson got stuck is kept, and how often in the same place.
    const LearnerState once = w.after({w.failLesson("a", 1, 2)});
    VERIFY(!once.memory[A]);
    VERIFY(once.trouble[A].has_value());
    COMPARE(once.trouble[A]->toJson(), (json{{"failures", 1},
                                                    {"stuckAt", 2},
                                                    {"stuckRepeats", 1},
                                                    {"failedAt", 1},
                                                    {"failedAtTask", 1},
                                                    {"remediation", json::array()}}));
    const LearnerState twiceSamePlace = w.after({w.failLesson("a", 1, 2), w.failLesson("a", 2, 2)});
    COMPARE(twiceSamePlace.trouble[A]->failures, 2);
    COMPARE(twiceSamePlace.trouble[A]->stuckAt, 2);
    COMPARE(twiceSamePlace.trouble[A]->stuckRepeats, 2);
    const LearnerState furtherAlong = w.after({w.failLesson("a", 1, 0), w.failLesson("a", 2, 1)});
    COMPARE(furtherAlong.trouble[A]->failures, 2);
    COMPARE(furtherAlong.trouble[A]->stuckAt, 1);
    COMPARE(furtherAlong.trouble[A]->stuckRepeats, 1);
    VERIFY(!w.after({w.failLesson("a", 1, 2), w.passLesson("a", 2)}).trouble[A]);

    // Reviews since the last lesson attempt are counted.
    state = w.after({w.passLesson("a", 1), w.review("a", 3, true), w.review("a", 9, false)});
    COMPARE(state.reviewsSinceLesson, 2);
    COMPARE(w.after({w.passLesson("a", 1), w.review("a", 3, true), w.failLesson("b", 4, 0)}).reviewsSinceLesson, 0);
    // A failed review is a lapse.
    const MemoryState beforeLapse = *w.after({w.passLesson("a", 1), w.review("a", 3, true)}).memory[A];
    VERIFY(sameState(state.memory[A], memory.lapse(beforeLapse, 9)));

    // Only the most recent learned topics are kept, and a re-learned one is not counted twice.
    EngineConfig config;
    config.learner.recentlyLearnedKept = 2;
    const Engine brief = createEngine(w.graph, w.course, config);
    state = startLearner(brief, 0);
    const std::vector<std::pair<std::string, double>> lessons = {{"a", 1}, {"b", 2}, {"gap", 3}, {"b", 4}};
    for (const auto &[id, day] : lessons)
        state = applyOutcome(brief, state, w.passLesson(id, day));
    std::vector<std::string> recent;
    for (const RecentlyLearned &r : state.recentlyLearned)
        recent.push_back(w.graph.topics[r.topic].id);
    COMPARE(recent, (std::vector<std::string>{"b", "gap"}));

    // The same outcomes rebuild the same state.
    const std::vector<Outcome> outcomes = {w.passLesson("a", 1), w.failLesson("b", 2, 0), w.passLesson("b", 3), w.passLesson("gap", 3.5)};
    COMPARE(w.after(outcomes).toJson(), w.after(outcomes).toJson());
}

TEST_CASE_FIXTURE(EngineTests, "learnerPeelBack")
{
    const LearnerWorld w;
    const Engine &ctx = w.ctx;
    const MemoryModel &memory = *ctx.memory;
    const int A = w.at("a"), B = w.at("b"), C = w.at("c");

    // Without a diagnostic the learner starts from the course's assumptions.
    LearnerState state = startLearner(ctx, 0);
    COMPARE(state.belief[w.at("floor")], ctx.beliefParams.assumedBelief);
    COMPARE(state.belief[A], ctx.beliefParams.priorMargin);

    // A learner is placed past what a diagnostic showed they know, more durably the surer it is.
    Belief belief = startLearner(ctx, 0).belief;
    belief[A] = 0.99;
    belief[B] = 0.82;
    belief[C] = 0.6;
    state = startLearner(ctx, 0, belief);
    VERIFY(!state.memory[C]);
    const double sure = memory.dueAt(*state.memory[A], 0.9);
    const double barely = memory.dueAt(*state.memory[B], 0.9);
    VERIFY(barely >= ctx.beliefParams.placedStabilityMin);
    VERIFY(barely < ctx.beliefParams.placedStabilityMin * 1.5);
    VERIFY(sure > barely * 5);
    // Lessons resume where the knowledge ends.
    COMPARE(w.names(frontier(w.graph, w.course, state)), (std::vector<std::string>{"gap"}));

    // Once its lesson is passed the engine is sure of a topic, and surer of what it rests on.
    state = w.after({w.passLesson("a", 1)});
    VERIFY(state.belief[A] >= ctx.beliefParams.learnedBelief);
    COMPARE(state.belief[B], ctx.beliefParams.priorMargin);

    // A barely placed topic is peeled back after one failed review, and returns to the lessons.
    belief = startLearner(ctx, 0).belief;
    belief[A] = 0.82;
    const LearnerState placed = startLearner(ctx, 0, belief);
    VERIFY(placed.memory[A].has_value());
    const LearnerState failed = applyOutcome(ctx, placed, w.review("a", 0.5, false));
    VERIFY(failed.belief[A] < ctx.beliefParams.unknownBelow);
    VERIFY(!failed.memory[A]);
    VERIFY(contains(w.names(frontier(w.graph, w.course, failed)), "a"));

    // A taught topic is not peeled back for one failed review, nor one that had simply faded.
    VERIFY(w.after({w.passLesson("a", 1), w.review("a", 1.5, false)}).memory[A].has_value());
    VERIFY(w.after({w.passLesson("a", 1), w.review("a", 400, false), w.review("a", 800, false)}).memory[A].has_value());

    // What the course assumes is never peeled back.
    state = startLearner(ctx, 0);
    for (int day = 1; day <= 6; day++)
        state = applyOutcome(ctx, state, w.review("floor", day, false));
    VERIFY(state.memory[w.at("floor")].has_value());

    // Quiz answers are evidence too.
    const LearnerState missed = applyOutcome(ctx, placed, Outcome::quiz(0.5, {QuizAnswer{A, false}}));
    VERIFY(!missed.memory[A]);
    const LearnerState right = applyOutcome(ctx, placed, Outcome::quiz(0.5, {QuizAnswer{A, true}}));
    VERIFY(right.belief[A] > 0.82);
}

// ========================================================================================
// Planner
// ========================================================================================

TEST_CASE_FIXTURE(EngineTests, "plannerReviewDebt")
{
    COMPARE(reviewDebt(1, 0.9), 0.0);
    VERIFY(closeTo(reviewDebt(0.9, 0.9), 1));
    VERIFY(closeTo(reviewDebt(0.95, 0.9), 0.25));
    VERIFY(closeTo(reviewDebt(0.8, 0.9), 4));
    COMPARE(reviewDebt(0.1, 0.9), 4.0);
}

TEST_CASE_FIXTURE(EngineTests, "plannerOffers")
{
    const World w({plannerTopic("a"), plannerTopic("b", {{"a", 1}}), plannerTopic("c", {{"b", 1}}), plannerTopic("other")});

    // Only lessons the learner is ready for are offered, and no reviews of fresh memories.
    COMPARE(sorted(w.menu(w.start(), 0)), (std::vector<std::string>{"lesson a", "lesson other"}));
    COMPARE(sorted(w.menu(w.apply(w.start(), {w.pass("a", 0)}), 0.01)), (std::vector<std::string>{"lesson b", "lesson other"}));

    // A review is offered once a memory has faded enough.
    LearnerState state = w.apply(w.start(), {w.pass("other", 0)});
    VERIFY(!contains(w.menu(state, 0.5), "review other"));
    VERIFY(contains(w.menu(state, 3), "review other"));

    // There is nothing to offer when everything is learned and fresh.
    const LearnerState all = w.apply(w.start(), {w.pass("a", 0), w.pass("b", 0), w.pass("c", 0), w.pass("other", 0)});
    COMPARE(w.menu(all, 0.01), std::vector<std::string>{});

    // Each task is explained: minutes, debt cleared, progress.
    state = w.apply(w.start(), {w.pass("a", 0)});
    const std::vector<RankedTask> offered = w.plan(state, 3);
    VERIFY(!offered.empty());
    const RankedTask &first = offered.front();
    COMPARE(first.kind, TaskKind::Lesson);
    COMPARE(first.minutes, 10.0);
    VERIFY(first.cleared > 0);
    VERIFY(first.progress > 0);
    VERIFY(closeTo(first.score, first.progress / 10 + first.cleared / PLANNER_DEFAULTS.reviewMinutes));

    // The same state gives the same menu.
    state = w.apply(w.start(), {w.pass("a", 0), w.pass("other", 1)});
    COMPARE(toJson(w.plan(state, 5)), toJson(w.plan(state, 5)));
}

TEST_CASE_FIXTURE(EngineTests, "plannerCompression")
{
    // The lesson that clears a due review is preferred to doing that review.
    {
        const World w({plannerTopic("base"), plannerTopic("next", {{"base", 1}}), plannerTopic("unrelated")});
        const LearnerState state = w.apply(w.start(), {w.pass("base", 0)});
        const std::vector<std::string> offered = w.menu(state, 4);
        COMPARE(valueAt(offered, 0), std::string("lesson next"));
        // The lesson covers the review in full, so the review is not offered alongside it.
        VERIFY(!contains(offered, "review base"));
    }
    // The review is still offered when the lesson would only cover part of it.
    {
        const World w({plannerTopic("base"), plannerTopic("next", {{"base", 0.3}})});
        const LearnerState state = w.apply(w.start(), {w.pass("base", 0)});
        VERIFY(contains(w.menu(state, 6), "review base"));
    }
    // Without implicit credit, the lesson and the review are unrelated.
    {
        const World w({plannerTopic("base"), plannerTopic("next", {{"base", 1}})}, [](EngineConfig &c) { c.credit.downGain = 0; });
        const LearnerState state = w.apply(w.start(), {w.pass("base", 0)});
        COMPARE(sorted(w.menu(state, 6)), (std::vector<std::string>{"lesson next", "review base"}));
    }
}

TEST_CASE_FIXTURE(EngineTests, "plannerLessonValue")
{
    // Lower levels, core topics, and topics that unlock more are preferred.
    const World levels({plannerTopic("low"), with(plannerTopic("high"), [](TopicDef &t) { t.level = 5; })});
    COMPARE(valueAt(levels.menu(levels.start(), 0), 0), std::string("lesson low"));
    const World core({with(plannerTopic("extra"), [](TopicDef &t) { t.core = false; }), plannerTopic("main")});
    COMPARE(valueAt(core.menu(core.start(), 0), 0), std::string("lesson main"));
    const World unlocking({plannerTopic("leaf"), plannerTopic("root"), plannerTopic("x", {{"root", 1}}), plannerTopic("y", {{"x", 1}})});
    COMPARE(valueAt(unlocking.menu(unlocking.start(), 0), 0), std::string("lesson root"));

    // A topic easily confused with one just learned is postponed, but only for a while.
    {
        const World w({plannerTopic("one"), with(plannerTopic("confusable"), [](TopicDef &t) { t.interferesWith = {"one"}; }),
                       with(plannerTopic("neutral"), [](TopicDef &t) { t.level = 1.5; })});
        const LearnerState state = w.apply(w.start(), {w.pass("one", 0)});
        COMPARE(valueAt(w.menu(state, 0.01), 0), std::string("lesson neutral"));
        const std::vector<std::string> lessons = withPrefix(w.menu(state, 30), "lesson");
        COMPARE(valueAt(lessons, 0), std::string("lesson confusable"));
    }
    // Unrelated topics of one module are mildly confusable.
    {
        const auto inM = [](TopicDef &t) { t.module = "m"; };
        const World w({with(plannerTopic("one"), inM), with(plannerTopic("sibling"), inM),
                       with(plannerTopic("neutral"), [](TopicDef &t) { t.level = 1.1; })});
        const LearnerState state = w.apply(w.start(), {w.pass("one", 0)});
        COMPARE(valueAt(w.menu(state, 0.01), 0), std::string("lesson neutral"));
    }
}

TEST_CASE_FIXTURE(EngineTests, "plannerBalanceAndRemediation")
{
    // A lesson comes first after enough reviews in a row.
    {
        const World w({plannerTopic("a"), plannerTopic("b"), plannerTopic("c"), plannerTopic("d"),
                       with(plannerTopic("new"), [](TopicDef &t) { t.level = 9; })});
        LearnerState state = w.apply(w.start(), {w.pass("a", 0), w.pass("b", 0), w.pass("c", 0), w.pass("d", 0)});
        VERIFY(startsWith(valueAt(w.menu(state, 30), 0), "review"));
        state = w.apply(state, {w.review("a", 30), w.review("b", 30), w.review("c", 30)});
        COMPARE(valueAt(w.menu(state, 30), 0), std::string("lesson new"));
    }
    // A failed lesson rests for a couple of tasks and a while.
    {
        const World w({plannerTopic("hard"), plannerTopic("x"), plannerTopic("y"), plannerTopic("z")});
        const LearnerState failed = w.apply(w.start(), {w.fail("hard", 0)});
        VERIFY(!contains(w.menu(failed, 0.5), "lesson hard"));
        const LearnerState afterOne = w.apply(failed, {w.pass("x", 0.1)});
        VERIFY(!contains(w.menu(afterOne, 0.5), "lesson hard"));
        const LearnerState afterTwo = w.apply(afterOne, {w.pass("y", 0.2)});
        VERIFY(contains(w.menu(afterTwo, 0.2), "lesson hard"));
    }
    // After getting stuck twice in the same place, the key prerequisite is asked for first.
    {
        const World w({plannerTopic("key"), plannerTopic("hard", {{"key", 0}}), plannerTopic("x"), plannerTopic("y"),
                       plannerTopic("z"), plannerTopic("v")});
        const LearnerState stuck = w.apply(w.start(), {w.pass("key", 0), w.fail("hard", 0.1), w.pass("x", 0.2), w.pass("y", 0.3),
                                                       w.fail("hard", 0.4), w.pass("z", 0.5), w.pass("v", 0.6)});
        COMPARE(stuck.trouble[w.at("hard")]->remediation, (std::vector<int>{w.at("key")}));
        VERIFY(!contains(w.menu(stuck, 0.7), "lesson hard"));
        double remedial = 0;
        for (const RankedTask &t : w.plan(stuck, 0.7)) {
            if (t.kind == TaskKind::Review && t.topic == w.at("key"))
                remedial = t.remedial;
        }
        VERIFY(remedial > 0);

        // A failed remedial review leaves the lesson waiting; a passed one releases it.
        VERIFY(!contains(w.menu(w.apply(stuck, {w.review("key", 0.7, false)}), 0.8), "lesson hard"));
        VERIFY(contains(w.menu(w.apply(stuck, {w.review("key", 0.7)}), 0.8), "lesson hard"));
    }
}

TEST_CASE_FIXTURE(EngineTests, "plannerQuizzes")
{
    std::vector<TopicDef> defs;
    for (int i = 0; i < 14; i++)
        defs.push_back(plannerTopic("t" + std::to_string(i)));
    const auto quizzes = [](double every) {
        return [every](EngineConfig &c) {
            c.planner.quizEvery = every;
            c.planner.quizMinTopics = 10;
            c.planner.quizQuestions = 5;
        };
    };
    const World w(defs, quizzes(100));
    const auto learn = [&](int count) {
        LearnerState state = w.start();
        for (int i = 0; i < count; i++)
            state = w.apply(state, {w.pass(defs[i].id, i * 0.01)});
        return state;
    };

    // A quiz is offered first once enough work is done and enough is learned.
    VERIFY(!startsWith(valueAt(w.menu(learn(9), 1), 0), "quiz")); // 90 minutes of work
    const LearnerState ready = learn(10); // 100 minutes
    COMPARE(valueAt(w.menu(ready, 1), 0), std::string("quiz 5"));
    VERIFY(w.menu(ready, 1).size() <= PLANNER_DEFAULTS.menuSize);

    // It draws distinct learned topics, the same ones for the same state.
    {
        const LearnerState twelve = learn(12);
        const RankedTask quiz = valueAt(w.plan(twelve, 1), 0);
        COMPARE(quiz.kind, TaskKind::Quiz);
        COMPARE(std::set<int>(quiz.topics.begin(), quiz.topics.end()).size(), 5);
        for (int t : quiz.topics)
            VERIFY(twelve.memory[t].has_value());
        COMPARE(toJson(valueAt(w.plan(twelve, 1), 0)), toJson(quiz));
    }

    // Nothing but the quiz is offered once it is well overdue.
    {
        COMPARE(learn(14).workSinceQuiz, 140.0);
        const World late(defs, quizzes(90));
        LearnerState state = late.start();
        for (const TopicDef &d : defs)
            state = late.apply(state, {late.pass(d.id, 0)});
        COMPARE(late.menu(state, 1), (std::vector<std::string>{"quiz 5"}));
    }

    // A quiz resets the count, credits right answers and asks for a review of each missed topic.
    {
        const int T0 = w.at("t0"), T1 = w.at("t1");
        const LearnerState after = w.apply(ready, {Outcome::quiz(5, {QuizAnswer{T0, true}, QuizAnswer{T1, false}})});
        COMPARE(after.workSinceQuiz, 0.0);
        COMPARE(after.followUps, (std::vector<int>{T1}));
        VERIFY(sameState(after.memory[T0], w.memory().review(*ready.memory[T0], 5, GRADE::good, 0.5)));
        VERIFY(sameState(after.memory[T1], w.memory().weaken(*ready.memory[T1], 5, 0.5)));

        double remedial = 0;
        for (const RankedTask &t : w.plan(after, 5)) {
            if (t.kind == TaskKind::Review && t.topic == T1)
                remedial = t.remedial;
        }
        VERIFY(remedial > 0);
        VERIFY(w.apply(after, {w.review("t1", 5.1)}).followUps.empty());
        VERIFY(w.apply(after, {w.review("t1", 5.1, false)}).followUps.empty());
    }

    // Quizzes can be switched off.
    {
        const World off(defs);
        LearnerState state = off.start();
        for (const TopicDef &d : defs)
            state = off.apply(state, {off.pass(d.id, 0)});
        VERIFY(withPrefix(off.menu(state, 1), "quiz").empty());
    }
}

// A random but valid history: at each step, do one of the offered tasks somehow. Whatever
// happens, the planner only ever offers valid, distinct tasks, within the menu size.
TEST_CASE_FIXTURE(EngineTests, "plannerProperties")
{
    const World w({plannerTopic("a"), plannerTopic("b", {{"a", 1}}), plannerTopic("c", {{"a", 0.5}}),
                   plannerTopic("d", {{"b", 0.5}, {"c", 1}}), plannerTopic("e", {{"d", 0}}), plannerTopic("f"),
                   plannerTopic("g", {{"f", 1}})},
                  [](EngineConfig &c) {
                      c.planner.quizEvery = 40;
                      c.planner.quizMinTopics = 3;
                      c.planner.quizQuestions = 3;
                  });
    Rng rng = createRng(11);
    for (int run = 0; run < 200; run++) {
        LearnerState state = w.start();
        Day now = 0;
        const int steps = below(rng, 31);
        for (int step = 0; step < steps; step++) {
            const int pick = below(rng, 1000);
            const bool ok = below(rng, 2) == 0;
            now += uniform(rng, 0, 20);
            const std::vector<RankedTask> offered = w.plan(state, now);
            VERIFY(offered.size() <= PLANNER_DEFAULTS.menuSize);
            const std::vector<int> ready = frontier(w.graph, w.course, state);
            std::set<std::string> seen;
            for (int i = 0; i < std::ssize(offered); i++) {
                const RankedTask &task = offered[i];
                VERIFY(task.score > 0);
                if (task.kind == TaskKind::Quiz) {
                    COMPARE(i, 0);
                    for (int t : task.topics)
                        VERIFY(state.memory[t].has_value());
                    continue;
                }
                const std::string key = taskKindName(task.kind) + " " + std::to_string(task.topic);
                VERIFY(!contains(seen, key));
                seen.insert(key);
                if (task.kind == TaskKind::Lesson)
                    VERIFY(contains(ready, task.topic));
                else
                    VERIFY(state.memory[task.topic].has_value());
            }
            if (offered.empty())
                continue;
            const RankedTask &task = offered[pick % offered.size()];
            if (task.kind == TaskKind::Quiz) {
                std::vector<QuizAnswer> answers;
                for (int t : task.topics)
                    answers.push_back(QuizAnswer{t, ok});
                state = w.apply(state, {Outcome::quiz(now, answers)});
            } else if (task.kind == TaskKind::Lesson) {
                state = w.apply(state, {ok ? w.pass(w.name(task.topic), now) : w.fail(w.name(task.topic), now)});
            } else {
                state = w.apply(state, {w.review(w.name(task.topic), now, ok)});
            }
        }
    }
}

TEST_CASE_FIXTURE(EngineTests, "plannerPartialLesson")
{
    const World w({plannerTopic("a"), plannerTopic("b", {{"a", 0.5}})}, [](EngineConfig &c) {
        c.planner.menuSize = 1;
        c.planner.reviewsPerLesson = 0;
        c.planner.jitter = 0;
    });
    const int A = w.at("a"), B = w.at("b");
    const LearnerState state = w.apply(w.start(), {w.pass("a", 0)});

    // What a lesson clears is the debt before minus the debt after, computed from
    // retrievability (capped debts stay capped).
    Rng rng = createRng(12);
    for (int run = 0; run < RUNS; run++) {
        const double wait = uniform(rng, 0.01, 400);
        const std::vector<RankedTask> offered = w.plan(state, wait);
        COMPARE(offered.size(), 1);
        COMPARE(offered[0].kind, TaskKind::Lesson);
        double linkWeight = -1;
        for (const Link &l : w.graph.encompassed[B]) {
            if (l.topic == A)
                linkWeight = l.weight;
        }
        const double c = std::min(1.0, w.ctx.credit.downGain * linkWeight) * w.memory().implicitShare(*state.memory[A]);
        const double r = w.memory().retrievability(*state.memory[A], wait);
        const double target = PLANNER_DEFAULTS.target;
        const double expected = reviewDebt(r, target) - reviewDebt(1 - (1 - c) * (1 - r), target);
        VERIFY(closeTo(offered[0].cleared, expected, 9));
    }

    // A badly overdue topic is not written off by a half-reaching lesson: retrievability is
    // far below the cap, so half the forgetting refreshed still leaves debt 4.
    VERIFY(valueAt(w.plan(state, 300), 0).cleared < 0.75 * 4);
}

TEST_CASE_FIXTURE(EngineTests, "plannerJitter")
{
    const std::vector<TopicDef> defs = {plannerTopic("a"), plannerTopic("b"), plannerTopic("c"), plannerTopic("d")};
    const World plain(defs, [](EngineConfig &c) { c.planner.jitter = 0; });
    const World jittered(defs, [](EngineConfig &c) { c.planner.jitter = 0.2; });
    const auto learned = [&](const World &w) {
        LearnerState state = w.start();
        for (const TopicDef &d : defs)
            state = w.apply(state, {w.pass(d.id, 0)});
        return state;
    };
    const auto seeded = [](LearnerState state, double seed) {
        state.seed = seed;
        return state;
    };

    // Jitter does nothing at 0 and is deterministic given the learner's seed.
    const LearnerState a = learned(plain);
    COMPARE(toJson(plain.plan(a, 3)), toJson(plain.plan(seeded(a, 5), 3)));
    const LearnerState j = learned(jittered);
    COMPARE(toJson(jittered.plan(seeded(j, 5), 3)), toJson(jittered.plan(seeded(j, 5), 3)));

    // It moves when a topic falls due by about the stated fraction of the interval.
    const auto debtAt = [](const World &w, const LearnerState &s, Day at) {
        for (const RankedTask &t : w.plan(s, at)) {
            if (t.kind == TaskKind::Review)
                return t.cleared;
        }
        return 0.0;
    };
    Rng rng = createRng(13);
    for (int run = 0; run < RUNS; run++) {
        const LearnerState s = seeded(j, double(rng.intBelow(1000001)));
        const double due = jittered.memory().dueAt(*s.memory[0], PLANNER_DEFAULTS.target);
        // Whatever the draw, the debt at time t lies between the plain debt at t / 1.3 and at t / 0.7.
        const double t = due * 1.1;
        const double lo = debtAt(plain, a, t / 1.3);
        const double hi = debtAt(plain, a, t / 0.7);
        const double got = debtAt(jittered, s, t);
        VERIFY(got >= lo - 1e-9);
        VERIFY(got <= hi + 1e-9);
    }
}

TEST_CASE_FIXTURE(EngineTests, "plannerContrast")
{
    const World w({with(plannerTopic("a"), [](TopicDef &t) { t.interferesWith = {"b"}; }),
                   with(plannerTopic("b"), [](TopicDef &t) { t.interferesWith = {"a"}; }), plannerTopic("c")},
                  [](EngineConfig &c) {
                      c.planner.contrastShare = 1;
                      c.planner.menuSize = 6;
                  });

    // A learned confusable partner is mixed into a review, only once both are learned.
    const LearnerState one = w.apply(w.start(), {w.pass("a", 0), w.pass("c", 0)});
    int reviews = 0;
    for (const RankedTask &t : w.plan(one, 6)) {
        if (t.kind != TaskKind::Review)
            continue;
        reviews++;
        VERIFY(!t.mixWith.has_value());
    }
    VERIFY(reviews > 0);
    const LearnerState both = w.apply(w.start(), {w.pass("a", 0), w.pass("b", 0), w.pass("c", 0)});
    int mixed = 0;
    for (const RankedTask &t : w.plan(both, 6)) {
        if (t.kind != TaskKind::Review || t.topic == w.at("c"))
            continue;
        mixed++;
        VERIFY(t.mixWith.has_value());
    }
    VERIFY(mixed > 0);

    // A passed contrast review credits the partner in part.
    const LearnerState pair = w.apply(w.start(), {w.pass("a", 0), w.pass("b", 0)});
    const LearnerState after = w.apply(pair, {Outcome::reviewPassed(w.at("a"), 3, GRADE::good, w.at("b"))});
    const LearnerState plainAfter = w.apply(pair, {w.review("a", 3)});
    VERIFY(w.memory().retrievability(*after.memory[w.at("b")], 3.5) >
            w.memory().retrievability(*plainAfter.memory[w.at("b")], 3.5));
}

// ========================================================================================
// Stored state
// ========================================================================================

TEST_CASE_FIXTURE(EngineTests, "jsonRoundTrips")
{
    const LadderState ladder{1.25, 3.5, 2};
    COMPARE(memoryStateToJson(memoryStateFromJson(ladder.toJson())), ladder.toJson());
    VERIFY(!contains((LadderState{1, 2, std::nullopt}).toJson(), "lapses"));

    const std::vector<Outcome> outcomes = {Outcome::lessonPassed(2, 1.5, GRADE::easy), Outcome::lessonFailed(2, 1.5, 1),
                                     Outcome::reviewPassed(3, 2, GRADE::hard), Outcome::reviewPassed(3, 2, GRADE::good, 4),
                                     Outcome::reviewFailed(3, 2), Outcome::reviewFailed(3, 2, 4),
                                     Outcome::quiz(7, {QuizAnswer{1, true}, QuizAnswer{2, false}})};
    for (const Outcome &outcome : outcomes)
        COMPARE(Outcome::fromJson(outcome.toJson()).toJson(), outcome.toJson());
    COMPARE(outcomes[0].toJson(), (json{{"kind", "lesson"}, {"topic", 2}, {"at", 1.5}, {"passed", true}, {"grade", 4}}));
    COMPARE(outcomes[1].toJson(), (json{{"kind", "lesson"}, {"topic", 2}, {"at", 1.5}, {"passed", false}, {"stuckAt", 1}}));
    COMPARE(outcomes[5].toJson(), (json{{"kind", "review"}, {"topic", 3}, {"at", 2}, {"passed", false}, {"mixedWith", 4}}));

    Task quiz;
    quiz.kind = TaskKind::Quiz;
    quiz.topics = {1, 2, 3};
    COMPARE(quiz.toJson(), (json{{"kind", "quiz"}, {"topics", json::array({1, 2, 3})}}));
    COMPARE(Task::fromJson(quiz.toJson()).toJson(), quiz.toJson());
    Task review;
    review.kind = TaskKind::Review;
    review.topic = 4;
    review.mixWith = 2;
    COMPARE(review.toJson(), (json{{"kind", "review"}, {"topic", 4}, {"mixWith", 2}}));
    COMPARE(Task::fromJson(review.toJson()).toJson(), review.toJson());

    LessonProgress lesson = lessonStart(3);
    lesson = lessonAnswer(lesson, Answer{true, 0.25, 1.5}, MASTERY_DEFAULTS).progress;
    COMPARE(LessonProgress::fromJson(lesson.toJson()).toJson(), lesson.toJson());
    ReviewProgress reviewProgress = reviewAnswer(REVIEW_START, Answer{false, 0.25, 1.5}, MASTERY_DEFAULTS).progress;
    COMPARE(ReviewProgress::fromJson(reviewProgress.toJson()).toJson(), reviewProgress.toJson());
}

TEST_CASE_FIXTURE(EngineTests, "jsNumbers")
{
    COMPARE(jsNumber(0), std::string("0"));
    COMPARE(jsNumber(-0.0), std::string("0"));
    COMPARE(jsNumber(1), std::string("1"));
    COMPARE(jsNumber(-1.5), std::string("-1.5"));
    COMPARE(jsNumber(0.1 + 0.2), std::string("0.30000000000000004"));
    COMPARE(jsNumber(1e21), std::string("1e+21"));
    COMPARE(jsNumber(1e20), std::string("100000000000000000000"));
    COMPARE(jsNumber(0.000001), std::string("0.000001"));
    COMPARE(jsNumber(1e-7), std::string("1e-7"));
    COMPARE(jsNumber(1.5e-10), std::string("1.5e-10"));
    COMPARE(jsNumber(5e-324), std::string("5e-324"));
    COMPARE(jsNumber(INF), std::string("Infinity"));
    COMPARE(jsNumber(-INF), std::string("-Infinity"));
    COMPARE(jsNumber(NOT_A_NUMBER), std::string("NaN"));
    COMPARE(toUint32(-1), std::uint32_t(4294967295u));
    COMPARE(toUint32(4294967296.0 + 5), std::uint32_t(5));
    COMPARE(toUint32(NOT_A_NUMBER), std::uint32_t(0));
    COMPARE(jsRound(2.5), 3.0);
    COMPARE(jsRound(-2.5), -2.0);
    COMPARE(jsRound(-2.6), -3.0);
    VERIFY(std::isnan(jsMax(1, NOT_A_NUMBER)));
    VERIFY(std::isnan(jsMin(NOT_A_NUMBER, 1)));
}

// ========================================================================================
// Golden vectors
// ========================================================================================

TEST_CASE_FIXTURE(EngineTests, "goldenRng")
{
    const json expected = jget(golden, "rng");
    VERIFY(!expected.empty());
    json actual = json::array();
    for (const json &entry : expected) {
        const double seed = jnum(jget(entry, "seed"));
        Rng rng = createRng(std::uint32_t(seed));
        json out{{"seed", seed}};
        out["next"] = toJson(draws(rng, 10));
        json ints = json::array();
        for (const json &group : jget(entry, "ints")) {
            const std::int64_t n = std::int64_t(jnum(jget(group, "n")));
            json values = json::array();
            for (int i = 0; i < 5; i++)
                values.push_back(double(rng.intBelow(n)));
            ints.push_back(json{{"n", double(n)}, {"values", values}});
        }
        out["ints"] = ints;
        json forks = json::array();
        for (const json &fork : jget(entry, "forks")) {
            const std::string key = jstr(jget(fork, "key"));
            Rng child = rng.fork(key);
            const json next = toJson(draws(child, 6));
            const double first = double(child.intBelow(7));
            const double second = double(child.intBelow(100));
            Rng nested = child.fork("inner").fork(3);
            forks.push_back(json{{"key", key}, {"next", next}, {"ints", json::array({first, second})}, {"nested", toJson(draws(nested, 4))}});
        }
        out["forks"] = forks;
        json numberForks = json::array();
        for (const json &fork : jget(entry, "numberForks")) {
            const double key = jnum(jget(fork, "key"));
            Rng child = rng.fork(std::int64_t(key));
            numberForks.push_back(json{{"key", key}, {"next", toJson(draws(child, 6))}});
        }
        out["numberForks"] = numberForks;
        out["after"] = toJson(draws(rng, 4));
        actual.push_back(out);
    }
    // Random draws are exact: any difference at all is a different generator.
    COMPARE(actual, expected);
}

TEST_CASE_FIXTURE(EngineTests, "goldenGraphValues")
{
    const json expected = jget(golden, "graph");
    const Graph &g = goldenGraph;
    std::vector<std::string> order;
    for (const TopicDef &t : g.topics)
        order.push_back(t.id);
    COMPARE(json(order), jget(expected, "order"));
    SAME_JSON(jget(expected, "prerequisites"), toJson(g.prerequisites), "prerequisites");
    SAME_JSON(jget(expected, "dependents"), toJson(g.dependents), "dependents");
    SAME_JSON(jget(expected, "encompassed"), toJson(g.encompassed), "encompassed");
    SAME_JSON(jget(expected, "encompassing"), toJson(g.encompassing), "encompassing");
    for (int i = 0; i < std::ssize(g.topics); i++)
        COMPARE(g.indexOf.at(g.topics[i].id), i);

    GraphOptions options;
    options.reachCutoff = 0.3;
    const Graph wide = buildGraph(defsFromJson(jget(expected, "defs")), options);
    SAME_JSON(jget(expected, "wideEncompassed"), toJson(wide.encompassed), "wideEncompassed");

    const Course course = compileCourse(g, goldenCourse);
    const json flags{{"taught", toJson(course.taught)}, {"assumed", toJson(course.assumed)}, {"teachable", toJson(course.teachable)}};
    SAME_JSON(jget(expected, "course"), flags, "course");

    // The same broken definitions as the generator's, with the same messages in the same order.
    const auto goldenTopic = [](const std::string &id, double level, const Links &prerequisites) {
        TopicDef def = plannerTopic(id, prerequisites);
        def.module = std::string("m-") + id.substr(0, 1);
        def.level = level;
        return def;
    };
    const std::vector<TopicDef> bad = {
        goldenTopic("a", 1, {{"missing", 1}, {"a", 0.5}}),
        goldenTopic("a", 1, {}),
        with(goldenTopic("b", NOT_A_NUMBER, {{"c", 1.5}}), [](TopicDef &t) { t.knowledgePoints.clear(); }),
        with(goldenTopic("c", 1, {{"b", 1}}), [](TopicDef &t) {
            t.lessonMinutes = 0;
            t.interferesWith = {"c", "nowhere"};
        }),
    };
    json problems = json::array();
    for (const GraphProblem &p : validateTopics(bad))
        problems.push_back(json{{"code", p.code}, {"topic", p.topic}, {"message", p.message}});
    SAME_JSON(jget(expected, "problems"), problems, "problems");
}

TEST_CASE_FIXTURE(EngineTests, "goldenMemory")
{
    const json expected = jget(golden, "memory");
    COMPARE(expected.size(), 2);
    for (const json &model : expected) {
        const std::string name = jstr(jget(model, "name"));
        const auto memory = memoryNamed(name);

        json histories = json::array();
        for (std::uint32_t seed : {1u, 2u, 3u}) {
            Rng rng = createRng(seed).fork(name);
            Day now = rng.next() * 10;
            MemoryState state = memory->initial(PASS_GRADES[below(rng, 3)], now);
            const auto probe = [&]() {
                const Day later = now + rng.next() * 40;
                const double target = 0.5 + rng.next() * 0.49;
                return json{{"state", memoryStateToJson(state)},
                                   {"now", now},
                                   {"retrievability", memory->retrievability(state, later)},
                                   {"dueAt", memory->dueAt(state, target)},
                                   {"implicitShare", memory->implicitShare(state)}};
            };
            json steps{probe()};
            for (int i = 0; i < 40; i++) {
                now += rng.next() * (i % 5 == 0 ? 0.01 : 30);
                const int op = below(rng, 5);
                const PassGrade grade = PASS_GRADES[below(rng, 3)];
                const double weight = rng.next();
                if (op == 0)
                    state = memory->review(state, now, grade, weight);
                else if (op == 1)
                    state = memory->lapse(state, now);
                else if (op == 2)
                    state = memory->weaken(state, now, weight);
                else
                    state = memory->review(state, now, grade, 1);
                steps.push_back(probe());
            }
            histories.push_back(json{{"seed", double(seed)}, {"steps", steps}});
        }

        json established = json::array();
        for (double days : {1.0, 7.0, 80.0, 365.25, 3650.0}) {
            const MemoryState state = memory->established(10, days);
            established.push_back(json{{"days", days},
                                           {"state", memoryStateToJson(state)},
                                           {"dueAt", memory->dueAt(state, 0.9)},
                                           {"retrievability", memory->retrievability(state, 10 + days / 2)}});
        }
        json initial = json::array();
        for (PassGrade grade : PASS_GRADES)
            initial.push_back(memoryStateToJson(memory->initial(grade, 2.5)));

        const json actual{{"name", name}, {"initial", initial}, {"established", established}, {"histories", histories}};
        SAME_JSON(model, actual, name);
    }
}

TEST_CASE_FIXTURE(EngineTests, "goldenBelief")
{
    const json expected = jget(golden, "belief");
    COMPARE(expected.size(), 2);
    const Graph &graph = goldenGraph;
    const Course course = compileCourse(graph, goldenCourse);
    const int n = graph.topics.size();
    for (const json &variant : expected) {
        const std::string name = jstr(jget(variant, "name"));
        BeliefParams params;
        if (name == "strict") {
            params.prerequisiteFloor = 1;
            params.minQuestions = 3;
            params.maxQuestions = 9;
            params.minGain = 0.01;
            params.slowWeight = 0.6;
        }
        const auto model = createBelief(graph, course, params);

        json priors = json::array();
        for (double level : {-50.0, 0.0, 1.0, 2.5, 4.0, 50.0})
            priors.push_back(json{{"level", level}, {"belief", toJson(model->prior(level))}});

        Rng rng = createRng(77).fork(name);
        Belief belief = model->prior(2);
        json observed = json::array();
        for (int i = 0; i < 40; i++) {
            Observation o;
            o.topic = below(rng, n);
            o.response = responseAt(below(rng, 3));
            static const double guesses[] = {0.03, 0.25, 0};
            o.guess = guesses[below(rng, 3)];
            o.mayDecline = o.response == Response::Declined || below(rng, 2) == 0;
            o.retrievability = below(rng, 2) == 0 ? 1 : rng.next();
            o.pace = rng.next() * 4;
            belief = model->observe(belief, o);
            observed.push_back(json{{"topic", o.topic}, {"response", responseName(o.response)}, {"belief", toJson(belief)}});
        }

        json diagnostics = json::array();
        for (double level : {1.0, 2.5, 9.0}) {
            Rng noise = createRng(5).fork(name + '-' + jsNumber(level));
            Belief current = model->prior(2);
            std::vector<int> asked;
            json questions = json::array();
            for (;;) {
                const std::optional<int> q = model->nextQuestion(current, asked);
                if (!q)
                    break;
                asked.push_back(*q);
                const bool knows = graph.topics[*q].level <= level;
                Observation o;
                o.topic = *q;
                o.response = knows ? (noise.next() < 0.9 ? Response::Correct : Response::Incorrect)
                                   : (noise.next() < 0.6 ? Response::Declined : Response::Incorrect);
                o.guess = 0.03;
                o.mayDecline = true;
                o.retrievability = 1;
                o.pace = 0.5 + noise.next() * 2;
                current = model->observe(current, o);
                questions.push_back(json{{"topic", *q}, {"response", responseName(o.response)}});
            }
            diagnostics.push_back(json{{"level", level}, {"questions", questions}, {"belief", toJson(current)}});
        }

        json placed = json::array();
        for (double p : {0.3, 0.5, 0.8, 0.85, 0.9, 0.95, 0.99, 0.9999, 1.0})
            placed.push_back(json{{"belief", p}, {"stability", model->placedStability(p)}});

        const json actual{{"name", name}, {"priors", priors}, {"observed", observed}, {"diagnostics", diagnostics}, {"placed", placed}};
        SAME_JSON(variant, actual, name);
    }
}

TEST_CASE_FIXTURE(EngineTests, "goldenMastery")
{
    const json expected = jget(golden, "mastery");
    COMPARE(expected.size(), 2);
    for (const json &variant : expected) {
        const std::string name = jstr(jget(variant, "name"));
        MasteryParams params;
        if (name == "paced") {
            params.usePace = true;
            params.pointStreak = 3;
            params.pointGuessBound = 0.1;
            params.lessonCleanMisses = 2;
        }
        Rng rng = createRng(31).fork(name);
        const auto answer = [&](double skill) {
            static const double guesses[] = {0.02, 0.25, 0.5};
            Answer a;
            a.correct = rng.next() < skill;
            a.guess = guesses[below(rng, 3)];
            a.pace = 0.3 + rng.next() * 2;
            return a;
        };

        json points = json::array();
        for (int k = 0; k < 12; k++) {
            const double skill = 0.4 + rng.next() * 0.6;
            PointProgress progress = POINT_START;
            json steps = json::array();
            for (int i = 0; i < 50; i++) {
                const PointStep step = pointAnswer(progress, answer(skill), params);
                progress = step.progress;
                steps.push_back(toJson(step));
                if (step.verdict != Verdict::Continue)
                    break;
            }
            points.push_back(steps);
        }
        json lessons = json::array();
        for (int k = 0; k < 16; k++) {
            const double skill = 0.5 + rng.next() * 0.5;
            LessonProgress progress = lessonStart(1 + below(rng, 4));
            json steps = json::array();
            for (int i = 0; i < 200; i++) {
                const LessonStep step = lessonAnswer(progress, answer(skill), params);
                steps.push_back(toJson(step));
                if (step.verdict != Verdict::Continue)
                    break;
                progress = step.progress;
            }
            lessons.push_back(steps);
        }
        json reviews = json::array();
        for (int k = 0; k < 16; k++) {
            const double skill = 0.4 + rng.next() * 0.6;
            ReviewProgress progress = REVIEW_START;
            json steps = json::array();
            for (int i = 0; i < 50; i++) {
                const ReviewStep step = reviewAnswer(progress, answer(skill), params);
                steps.push_back(toJson(step));
                if (step.verdict != Verdict::Continue)
                    break;
                progress = step.progress;
            }
            reviews.push_back(steps);
        }
        const json actual{{"name", name}, {"points", points}, {"lessons", lessons}, {"reviews", reviews}};
        SAME_JSON(variant, actual, name);
    }
}

TEST_CASE_FIXTURE(EngineTests, "goldenCredit")
{
    const json expected = jget(golden, "credit");
    COMPARE(expected.size(), 1);
    const Graph &graph = goldenGraph;
    const int n = graph.topics.size();
    for (const json &variant : expected) {
        const std::string name = jstr(jget(variant, "name"));
        COMPARE(name, std::string("ladder"));
        const CreditContext ctx{graph, createLadderMemory(), CREDIT_DEFAULTS};
        Rng rng = createRng(19).fork(name);
        MemoryStates states(n);
        Day now = 0;
        json steps = json::array();
        for (int i = 0; i < 60; i++) {
            now += rng.next() * 6;
            const int at = below(rng, n);
            const bool pass = rng.next() < 0.75;
            const PassGrade grade = PASS_GRADES[below(rng, 3)];
            const double weight = below(rng, 3) == 0 ? rng.next() : 1;
            states = pass ? creditPass(ctx, states, at, grade, now, weight) : creditFail(ctx, states, at, now, weight);
            steps.push_back(json{{"topic", at}, {"pass", pass}, {"states", toJson(states)}});
        }
        SAME_JSON(variant, (json{{"name", name}, {"steps", steps}}), name);
    }
}

TEST_CASE_FIXTURE(EngineTests, "goldenDebt")
{
    const json expected = jget(golden, "debt");
    VERIFY(!expected.empty());
    for (const json &entry : expected) {
        const double debt = reviewDebt(jnum(jget(entry, "retrievability")), jnum(jget(entry, "target")));
        SAME_JSON(jget(entry, "debt"), json(debt), "debt");
    }
}

// A learner, step by step: the planner's menu, the outcome chosen, and the state after it.
TEST_CASE_FIXTURE(EngineTests, "goldenSimulations")
{
    const json expected = jget(golden, "simulations");
    COMPARE(expected.size(), 3);
    const Graph &graph = goldenGraph;
    const Course course = compileCourse(graph, goldenCourse);
    const int n = graph.topics.size();

    for (const json &simulation : expected) {
        const std::string name = jstr(jget(simulation, "name"));
        const std::uint32_t seed = std::uint32_t(jint(jget(simulation, "seed")));
        const bool placed = jbool(jget(simulation, "placed"));
        const int steps = jget(simulation, "log").size();
        const Engine engine = createEngine(graph, course, simulationConfig(name));
        Rng rng = createRng(seed).fork("simulation");

        std::optional<Belief> belief;
        if (placed) {
            // A short diagnostic the learner answers perfectly up to level 2.
            Belief current = engine.belief->prior(2);
            std::vector<int> asked;
            for (int i = 0; i < 8; i++) {
                const std::optional<int> q = engine.belief->nextQuestion(current, asked);
                if (!q)
                    break;
                asked.push_back(*q);
                Observation o;
                o.topic = *q;
                o.response = graph.topics[*q].level <= 2 ? Response::Correct : Response::Declined;
                o.guess = 0.03;
                o.mayDecline = true;
                o.retrievability = 1;
                o.pace = 1;
                current = engine.belief->observe(current, o);
            }
            belief = current;
        }

        LearnerState state = startLearner(engine, 0, belief, seed);
        SAME_JSON(jget(simulation, "start"), state.toJson(), name + ".start");

        Day now = 0;
        const json log = jget(simulation, "log");
        for (int i = 0; i < steps; i++) {
            now += rng.next() * (i % 7 == 6 ? 25 : 4);
            const std::vector<RankedTask> menu = engine.plan(state, now);
            json entry{{"now", now}, {"menu", toJson(menu)}};
            if (!menu.empty()) {
                const RankedTask &task = menu[below(rng, menu.size())];
                const bool ok = rng.next() < (task.kind == TaskKind::Lesson ? 0.55 : 0.8);
                Outcome outcome;
                if (task.kind == TaskKind::Quiz) {
                    std::vector<QuizAnswer> answers;
                    for (int t : task.topics)
                        answers.push_back(QuizAnswer{t, rng.next() < 0.7});
                    outcome = Outcome::quiz(now, answers);
                } else if (task.kind == TaskKind::Lesson) {
                    outcome = ok ? Outcome::lessonPassed(task.topic, now, PASS_GRADES[below(rng, 3)])
                                 : Outcome::lessonFailed(task.topic, now, below(rng, 2));
                } else {
                    outcome = ok ? Outcome::reviewPassed(task.topic, now, PASS_GRADES[below(rng, 3)], task.mixWith)
                                 : Outcome::reviewFailed(task.topic, now, task.mixWith);
                }
                state = applyOutcome(engine, state, outcome);
                entry["outcome"] = outcome.toJson();
            }
            entry["state"] = state.toJson();
            entry["frontier"] = toJson(frontier(graph, course, state));
            std::vector<double> predicted;
            for (int t = 0; t < n; t++)
                predicted.push_back(predictCorrect(engine, state, t, now + 1));
            entry["predicted"] = toJson(predicted);
            SAME_JSON(jget(log, std::size_t(i)), entry, name + ".log[" + std::to_string(i) + "]");

            // Stored state reads back as it was written.
            COMPARE(LearnerState::fromJson(state.toJson()).toJson(), state.toJson());
            if (contains(entry, "outcome")) {
                const json written = jget(entry, "outcome");
                COMPARE(Outcome::fromJson(written).toJson(), written);
            }
        }
    }
}

