// Conformance tests for the graph queries and effective weights of spec/method/graph.md
// (GRAPH.10-13, GRAPH.19, GRAPH.32-34) and spec/method/fire.md (FIRE.6-8). Most graphs are
// format-2 course packages, built and loaded as a pack; the validity and property cases at the
// end build topic definitions directly (GRAPH.30).
#include "doctest.h"

#include <omalearn/course.h>
#include <omalearn/rng.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <string>
#include <vector>

using namespace omalearn;

namespace {

/** One knowledge point keyed to `keys`, with three items. */
std::string kp(const std::string &id, const std::string &keys)
{
    std::string items;
    for (const char *n : {"1", "2", "3"})
        items += "      - {id: " + id + n + ", kind: text, prompt: P, accept: [x" + n + "], solution: S}\n";
    return "  - id: " + id + "\n    title: K\n    keyPrerequisites: " + keys + "\n    example: {problem: E, answer: A}\n    items:\n" + items;
}

/**
 * A topic file. `keys` defaults to `prerequisites` (fine when they are bare ids); `module`
 * empty leaves the topic in no module; `kps` replaces the single default knowledge point.
 */
std::string topic(const std::string &prerequisites, const std::string &module = "m", std::string keys = "",
                  const std::string &extra = "", const std::string &kps = "")
{
    if (keys.empty())
        keys = prerequisites;
    return "title: T\n" + (module.empty() ? "" : "module: " + module + "\n") + extra +
           "prerequisites: " + prerequisites + "\nknowledgePoints:\n" + (kps.empty() ? kp("k", keys) : kps) +
           "provenance: {draftedBy: human, sources: [], reviewedBy: [t]}\n";
}

/** A format-2 pack, built and loaded. */
LoadedCourse load(const std::string &course, const std::string &floor, const std::map<std::string, std::string> &topics)
{
    PackageFiles files{{"course.yaml", "format: 2\nid: t.g\nversion: 1.0.0\ntitle: G\nlanguage: en\nauthors: [t]\n"
                                       "licence: CC0-1.0\ntopics: " + course + "\nmasteryFloor: " + floor + "\n"}};
    for (const auto &[id, text] : topics)
        files["topics/" + id + ".yaml"] = text;
    return loadPack(buildPack(files));
}

struct Ids
{
    const Graph &graph;
    int operator()(const char *id) const { return *graph.find(id); }
    std::vector<int> operator()(std::initializer_list<const char *> ids) const
    {
        std::vector<int> out;
        for (const char *id : ids)
            out.push_back(*graph.find(id));
        std::sort(out.begin(), out.end());
        return out;
    }
    std::vector<bool> flags(std::initializer_list<const char *> ids) const
    {
        std::vector<bool> out(graph.topics.size(), false);
        for (const char *id : ids)
            out[size_t(*graph.find(id))] = true;
        return out;
    }
};

} // namespace

TEST_CASE("GRAPH.10 ready when every direct prerequisite is learned")
{
    const LoadedCourse c = load("[a, b, c]", "[]", {{"a", topic("[]")}, {"b", topic("[]")}, {"c", topic("[a, b]")}});
    const Ids at{c.graph};
    CHECK(!isReady(c.graph, at("c"), at.flags({"a"})));
    CHECK(isReady(c.graph, at("c"), at.flags({"a", "b"})));
    CHECK(isReady(c.graph, at("a"), at.flags({}))); // no prerequisites: always ready
}

TEST_CASE("GRAPH.11 the frontier is the ready topics not learned")
{
    const LoadedCourse c = load("[a, b, c]", "[]", {{"a", topic("[]")}, {"b", topic("[a]")}, {"c", topic("[b]")}});
    const Ids at{c.graph};
    CHECK(knowledgeFrontier(c.graph, at.flags({})) == at.flags({"a"}));
    // Passing A puts B on the frontier and takes A off it.
    CHECK(knowledgeFrontier(c.graph, at.flags({"a"})) == at.flags({"b"}));
}

TEST_CASE("GRAPH.12 learned: passed, placed or conditionally placed, or on the floor")
{
    const LoadedCourse c = load("[b]", "[e]", {{"e", topic("[]", "")}, {"a", topic("[e]", "")}, {"b", topic("[a]")}});
    const Ids at{c.graph};
    const std::vector<int> floor = at({"e"});
    // A conditionally placed (credited by the caller): B is ready.
    const std::vector<bool> placed = learnedTopics(c.graph, at.flags({"a"}), floor);
    CHECK(placed == at.flags({"a", "e"}));
    CHECK(isReady(c.graph, at("b"), placed));
    // GRAPH.33: a floor topic and its ancestors are learned for every learner of the course.
    const LoadedCourse f = load("[b]", "[a]", {{"e", topic("[]", "")}, {"a", topic("[e]", "")}, {"b", topic("[a]")}});
    const Ids fat{f.graph};
    const std::vector<bool> fresh = learnedTopics(f.graph, fat.flags({}), fat({"a"}));
    CHECK(fresh == fat.flags({"a", "e"}));
    CHECK(isReady(f.graph, fat("b"), fresh));
}

TEST_CASE("GRAPH.13 distance counts direct prerequisite links only")
{
    // A→B→C→D and a KP of D keyed to A.
    const LoadedCourse c = load("[a, b, c, d]", "[]",
                                {{"a", topic("[]")}, {"b", topic("[a]")}, {"c", topic("[b]")}, {"d", topic("[c]", "m", "[c, a]")},
                                 {"x", topic("[]", "")}});
    const Ids at{c.graph};
    CHECK(topicDistance(c.graph, at("a"), at("d")) == 3);
    CHECK(topicDistance(c.graph, at("d"), at("a")) == 3);
    CHECK(topicDistance(c.graph, at("b"), at("b")) == 0);
    CHECK(!topicDistance(c.graph, at("a"), at("x")).has_value());
}

TEST_CASE("GRAPH.19 a topic's key prerequisites are the union over its knowledge points")
{
    const LoadedCourse c = load("[a, b, t]", "[]",
                                {{"a", topic("[]")}, {"b", topic("[]")},
                                 {"t", topic("[a, b]", "m", "", "", kp("k1", "[a]") + kp("k2", "[a, b]"))}});
    const Ids at{c.graph};
    CHECK(topicKeyPrerequisites(c.graph, at("t")) == at({"a", "b"}));
    CHECK(topicKeyPrerequisites(c.graph, at("a")).empty());
}

TEST_CASE("GRAPH.32 modules and leaf topics")
{
    // Module {A, B, C} with A→B and A→C: B and C are leaf topics, A is not.
    const LoadedCourse c = load("[a, b, c]", "[]", {{"a", topic("[]")}, {"b", topic("[a]")}, {"c", topic("[a]")}});
    const Ids at{c.graph};
    CHECK(moduleOf(c.graph, at("a")) == at({"a", "b", "c"}));
    CHECK(!isLeaf(c.graph, at("a")));
    CHECK(isLeaf(c.graph, at("b")));
    CHECK(isLeaf(c.graph, at("c")));

    // Course {C} in module M; outside F→C with F in module N = {F, G}; E→F with no module.
    const LoadedCourse o = load("[c]", "[]",
                                {{"c", topic("[f]", "mm")}, {"f", topic("[e]", "n")}, {"g", topic("[]", "n")},
                                 {"e", topic("[]", "")}});
    const Ids oat{o.graph};
    CHECK(moduleOf(o.graph, oat("f")) == oat({"f", "g"}));
    CHECK(isLeaf(o.graph, oat("f")));
    CHECK(isLeaf(o.graph, oat("g")));
    CHECK(moduleOf(o.graph, oat("e")) == oat({"e"})); // a module on its own, no mates
    CHECK(isLeaf(o.graph, oat("e")));
    CHECK(moduleOf(o.graph, oat("c")) == oat({"c"}));
}

TEST_CASE("GRAPH.34 foundations are ancestors outside the course and off the floor")
{
    // Course {C}, outside E→F→C, floor {E}: foundations {F}.
    const LoadedCourse c = load("[c]", "[e]", {{"e", topic("[]", "")}, {"f", topic("[e]", "")}, {"c", topic("[f]")}});
    const Ids at{c.graph};
    CHECK(courseFoundations(c.graph, at({"c"}), at({"e"})) == at.flags({"f"}));
    // With no floor, both are foundations; a topic of the course never is.
    CHECK(courseFoundations(c.graph, at({"c"}), {}) == at.flags({"e", "f"}));
}

namespace {

/** "[{topic: x, weight: w}, ...]" from pairs. */
std::string weights(const std::vector<std::pair<std::string, std::string>> &links)
{
    std::string out = "[";
    for (const auto &[t, w] : links)
        out += (out.size() > 1 ? ", " : "") + std::string("{topic: ") + t + ", weight: " + w + "}";
    return out + "]";
}

/** FIRE.6's graph: w(A, C) = 1, w(C, B) = 0.5, w(A, D) = 0.4, w(D, B) = 1, plus `ab` on A. */
LoadedCourse fire6(const std::string &ab)
{
    const std::string extra = ab.empty() ? "" : "encompasses: " + weights({{"b", ab}}) + "\n";
    return load("[a, b, c, d]", "[]",
                {{"b", topic("[]")}, {"c", topic(weights({{"b", "0.5"}}), "m", "[b]")},
                 {"d", topic(weights({{"b", "1"}}), "m", "[b]")},
                 {"a", topic(weights({{"c", "1"}, {"d", "0.4"}}), "m", "[c, d]", extra)}});
}

} // namespace

TEST_CASE("FIRE.6 effective weights: strongest product, explicit weight takes precedence")
{
    {
        const LoadedCourse c = fire6("");
        const Ids at{c.graph};
        const LinkRows w = effectiveWeights(c.graph);
        CHECK(effectiveWeight(w, at("a"), at("b")) == doctest::Approx(0.5));
        CHECK(effectiveWeight(w, at("b"), at("a")) == 0); // no path
        CHECK(effectiveWeight(w, at("c"), at("d")) == 0);
    }
    {
        const LoadedCourse c = fire6("0.2");
        const Ids at{c.graph};
        CHECK(effectiveWeight(effectiveWeights(c.graph), at("a"), at("b")) == doctest::Approx(0.2));
    }
    {
        const LoadedCourse c = fire6("0");
        const Ids at{c.graph};
        CHECK(effectiveWeight(effectiveWeights(c.graph), at("a"), at("b")) == 0);
    }
    // GRAPH.26: a prerequisite with no explicit weight passes nothing.
    const LoadedCourse u = load("[a, b]", "[]", {{"a", topic("[]")}, {"b", topic("[a]")}});
    const Ids uat{u.graph};
    CHECK(effectiveWeight(effectiveWeights(u.graph), uat("b"), uat("a")) == 0);
}

TEST_CASE("FIRE.7 full chains keep credit, partial weights shrink it, paths never add, no cutoff")
{
    // w(A, B) = 1, w(B, C) = 1, w(C, D) = 0.5, w(D, E) = 0.5, w(E, F) = 0.1, w(F, G) = 0.1.
    const LoadedCourse c = load("[a, b, c, d, e, f, g]", "[]",
                                {{"g", topic("[]")}, {"f", topic(weights({{"g", "0.1"}}), "m", "[g]")},
                                 {"e", topic(weights({{"f", "0.1"}}), "m", "[f]")},
                                 {"d", topic(weights({{"e", "0.5"}}), "m", "[e]")},
                                 {"c", topic(weights({{"d", "0.5"}}), "m", "[d]")},
                                 {"b", topic(weights({{"c", "1"}}), "m", "[c]")},
                                 {"a", topic(weights({{"b", "1"}}), "m", "[b]")}});
    const Ids at{c.graph};
    const LinkRows w = effectiveWeights(c.graph);
    CHECK(effectiveWeight(w, at("a"), at("c")) == doctest::Approx(1));
    CHECK(effectiveWeight(w, at("a"), at("d")) == doctest::Approx(0.5));
    CHECK(effectiveWeight(w, at("a"), at("e")) == doctest::Approx(0.25));
    CHECK(effectiveWeight(w, at("a"), at("g")) == doctest::Approx(0.0025)); // below the old 0.05 cutoff

    // Two paths of 0.3 each give 0.3, not 0.6.
    const LoadedCourse p = load("[a, b, c, d]", "[]",
                                {{"b", topic("[]")}, {"c", topic(weights({{"b", "1"}}), "m", "[b]")},
                                 {"d", topic(weights({{"b", "1"}}), "m", "[b]")},
                                 {"a", topic(weights({{"c", "0.3"}, {"d", "0.3"}}), "m", "[c, d]")}});
    const Ids pat{p.graph};
    CHECK(effectiveWeight(effectiveWeights(p.graph), pat("a"), pat("b")) == doctest::Approx(0.3));
}

TEST_CASE("FIRE.8 effective weights depend only on the graph")
{
    // W takes no learner, so every learner of a graph reads the same value for every pair.
    const LoadedCourse one = fire6("");
    const LoadedCourse two = fire6("");
    const LinkRows a = effectiveWeights(one.graph);
    const LinkRows b = effectiveWeights(two.graph);
    for (int x = 0; x < one.graph.size(); x++)
        for (int y = 0; y < one.graph.size(); y++)
            CHECK(effectiveWeight(a, x, y) == effectiveWeight(b, x, y));
}

// --- Topic definitions built directly ----------------------------------------------------------

namespace {

using Links = std::vector<std::pair<std::string, double>>;
using Reach = std::map<std::string, double>;

std::vector<WeightedLink> links(const Links &record)
{
    std::vector<WeightedLink> out;
    for (const auto &[id, weight] : record)
        out.push_back(WeightedLink{id, weight});
    return out;
}

/** A topic definition with one knowledge point and explicit prerequisite weights. */
TopicDef def(const std::string &id, const Links &prerequisites = {})
{
    TopicDef t;
    t.id = id;
    t.strand = "s";
    t.module = "m";
    t.level = 1;
    t.core = true;
    t.lessonMinutes = 10;
    t.prerequisites = links(prerequisites);
    t.knowledgePoints = {KnowledgePointDef{"kp1", {}}};
    return t;
}

template <typename Change>
TopicDef with(TopicDef t, Change change)
{
    change(t);
    return t;
}

std::vector<std::string> codes(const std::vector<TopicDef> &defs)
{
    std::vector<std::string> out;
    for (const GraphProblem &problem : validateTopics(defs))
        out.push_back(problem.code);
    return out;
}

bool has(const std::vector<std::string> &list, const std::string &code)
{
    return std::find(list.begin(), list.end(), code) != list.end();
}

/** W(topic, B) for every B with W > 0, by id (FIRE.6). */
Reach reach(const Graph &graph, const std::string &id)
{
    Reach out;
    const LinkRows weights = effectiveWeights(graph);
    for (const Link &link : weights[size_t(*graph.find(id))])
        out[graph.topics[size_t(link.topic)].id] = link.weight;
    return out;
}

} // namespace

TEST_CASE("GRAPH.30 GRAPH.9 GRAPH.17 GRAPH.22 GRAPH.23 GRAPH.29 an invalid graph is rejected with every problem listed")
{
    CHECK(validateTopics({def("a"), def("b", {{"a", 1}}), def("c", {{"b", 0.5}})}).empty());

    const double nan = std::numeric_limits<double>::quiet_NaN();
    CHECK(has(codes({def("a"), def("a")}), "duplicate-id"));
    CHECK(has(codes({def("a", {{"missing", 1}})}), "unknown-topic"));
    CHECK(has(codes({def("a", {{"a", 1}})}), "self-link"));                       // GRAPH.29
    CHECK(has(codes({def("a"), def("b", {{"a", 1.2}})}), "weight-out-of-range")); // GRAPH.22
    CHECK(has(codes({def("a"), def("b", {{"a", -0.1}})}), "weight-out-of-range"));
    CHECK(has(codes({def("a"), def("b", {{"a", nan}})}), "weight-out-of-range"));
    CHECK(has(codes({with(def("a"), [&](TopicDef &t) { t.level = nan; })}), "bad-number"));
    CHECK(has(codes({with(def("a"), [](TopicDef &t) { t.lessonMinutes = 0; })}), "bad-number"));
    CHECK(has(codes({with(def("a"), [](TopicDef &t) { t.knowledgePoints.clear(); })}), "no-knowledge-points"));
    CHECK(has(codes({with(def("a"), [](TopicDef &t) { t.knowledgePoints.push_back(KnowledgePointDef{"kp1", {}}); })}),
              "duplicate-knowledge-point"));
    CHECK(has(codes({with(def("a"), [](TopicDef &t) { t.interferesWith = {"nowhere"}; })}), "unknown-topic"));
    CHECK(has(codes({with(def("a"), [](TopicDef &t) { t.interferesWith = {"a"}; })}), "self-link"));

    // GRAPH.23: one explicit weight per pair, so a prerequisite cannot also be an extra encompassing.
    CHECK(has(codes({def("a"), with(def("b", {{"a", 1}}), [](TopicDef &t) { t.encompasses = links({{"a", 0.5}}); })}),
              "duplicate-link"));

    // GRAPH.9, GRAPH.29: cycles, including ones closed by an encompassing link.
    CHECK(codes({def("a", {{"b", 1}}), def("b", {{"a", 1}})}) == std::vector<std::string>{"cycle"});
    CHECK(codes({def("a", {{"c", 1}}), def("b", {{"a", 1}}), def("c", {{"b", 1}})}) == std::vector<std::string>{"cycle"});
    CHECK(codes({with(def("a"), [](TopicDef &t) { t.encompasses = links({{"b", 1}}); }), def("b", {{"a", 1}})}) ==
          std::vector<std::string>{"weight-reversed", "cycle"});

    // GRAPH.17: a key prerequisite is a prerequisite, directly or further back.
    const auto withKey = [](const std::string &key) {
        return with(def("c", {{"b", 1}}), [&](TopicDef &t) { t.knowledgePoints[0].keyPrerequisites = {key}; });
    };
    const auto plus = [](TopicDef t) {
        std::vector<TopicDef> out = {def("a"), def("b", {{"a", 1}}), def("other")};
        out.push_back(std::move(t));
        return out;
    };
    CHECK(codes(plus(withKey("b"))).empty());
    CHECK(codes(plus(withKey("a"))).empty());
    CHECK(codes(plus(withKey("other"))) == std::vector<std::string>{"key-prerequisite-not-ancestor"});

    // GRAPH.30: buildGraph rejects the whole graph, every problem listed.
    const std::vector<TopicDef> broken = {def("a", {{"missing", 1}}), def("b", {{"a", 2}})};
    try {
        buildGraph(broken);
        FAIL("buildGraph accepted an invalid graph");
    } catch (const GraphError &error) {
        std::vector<std::string> found;
        for (const GraphProblem &p : error.problems)
            found.push_back(p.code);
        std::sort(found.begin(), found.end());
        CHECK(found == std::vector<std::string>{"unknown-topic", "weight-out-of-range"});
        CHECK(std::string(error.what()).find("missing") != std::string::npos);
    }
}

TEST_CASE("FIRE.6 FIRE.7 GRAPH.25 GRAPH.27 effective weights of chains, paths, zero weights and extra links")
{
    // FIRE.7: full credit passes down a chain of full encompassings, and reaches up the same way.
    Graph g = buildGraph({def("a"), def("b", {{"a", 1}}), def("c", {{"b", 1}}), def("d", {{"c", 1}})});
    CHECK(reach(g, "d") == Reach{{"a", 1}, {"b", 1}, {"c", 1}});
    CHECK(reach(g, "a").empty());
    std::vector<int> up;
    for (const Link &l : reachedTopics(effectiveWeights(g), *g.find("a"), false))
        up.push_back(l.topic);
    CHECK(up == std::vector<int>{*g.find("b"), *g.find("c"), *g.find("d")});

    // FIRE.7: it shrinks along partial weights by multiplying them, with no cutoff.
    g = buildGraph({def("a"), def("b", {{"a", 0.5}}), def("c", {{"b", 0.5}})});
    CHECK(reach(g, "c") == Reach{{"b", 0.5}, {"a", 0.25}});
    g = buildGraph({def("a"), def("b", {{"a", 0.2}}), def("c", {{"b", 0.2}})});
    CHECK(reach(g, "c").at("a") == doctest::Approx(0.04));

    // FIRE.7: the strongest of several paths counts; they are not added up.
    g = buildGraph({def("a"), def("left", {{"a", 0.9}}), def("right", {{"a", 0.4}}), def("top", {{"left", 0.5}, {"right", 1}})});
    CHECK(reach(g, "top").at("a") == doctest::Approx(0.45));

    // GRAPH.25: a weight-0 prerequisite is still a prerequisite but passes no credit.
    g = buildGraph({def("a"), def("b", {{"a", 1}}), def("c", {{"b", 0}})});
    CHECK(reach(g, "c").empty());
    const std::vector<Link> direct = g.prerequisites[size_t(*g.find("c"))];
    REQUIRE(direct.size() == 1);
    CHECK(direct[0].topic == *g.find("b"));
    CHECK(direct[0].weight == 0.0);

    // GRAPH.27: an explicit weight may join a topic that is not a prerequisite.
    g = buildGraph({def("basics"), def("simple", {{"basics", 1}}),
                    with(def("advanced"), [](TopicDef &t) { t.encompasses = links({{"simple", 1}}); }),
                    def("beyond", {{"advanced", 0.5}})});
    CHECK(reach(g, "advanced") == Reach{{"simple", 1}, {"basics", 1}});
    CHECK(reach(g, "beyond") == Reach{{"advanced", 0.5}, {"simple", 0.5}, {"basics", 0.5}});
    CHECK(g.prerequisites[size_t(*g.find("advanced"))].empty()); // not a prerequisite

    // FIRE.6: an explicit weight on a pair wins over the paths, up or down, and 0 blocks them.
    const auto chain = [](double weight) {
        return buildGraph({def("a"), def("b", {{"a", 0.5}}),
                           with(def("c", {{"b", 0.5}}), [&](TopicDef &t) { t.encompasses = links({{"a", weight}}); }),
                           def("d", {{"c", 1}})});
    };
    CHECK(reach(chain(0.9), "c") == Reach{{"a", 0.9}, {"b", 0.5}});
    CHECK(reach(chain(0.9), "d") == Reach{{"a", 0.9}, {"b", 0.5}, {"c", 1}});
    CHECK(reach(chain(0.1), "c") == Reach{{"a", 0.1}, {"b", 0.5}});
    CHECK(reach(chain(0), "c") == Reach{{"b", 0.5}});
}

namespace {

/** A random acyclic graph: topic i may only depend on topics before it. */
std::vector<TopicDef> randomDefs(Rng &rng)
{
    static const double weights[] = {0, 0.03, 0.2, 0.5, 0.8, 1};
    std::vector<TopicDef> defs;
    const int count = 1 + int(rng.intBelow(9));
    for (int i = 0; i < count; i++) {
        Links prerequisites;
        const int picks = int(rng.intBelow(4));
        for (int k = 0; k < picks; k++) {
            const int pick = int(rng.intBelow(1000));
            const double weight = weights[rng.intBelow(6)];
            if (i == 0)
                continue;
            // A repeated topic keeps its place and takes the later weight.
            const std::string id = "t" + std::to_string(pick % i);
            const auto it = std::find_if(prerequisites.begin(), prerequisites.end(), [&](const auto &e) { return e.first == id; });
            if (it != prerequisites.end())
                it->second = weight;
            else
                prerequisites.push_back({id, weight});
        }
        defs.push_back(with(def("t" + std::to_string(i), prerequisites), [i](TopicDef &t) { t.level = i; }));
    }
    return defs;
}

/** W(from, to) by FIRE.6, read straight off the definitions: the explicit weight, else the best product. */
double bruteWeight(const std::map<std::string, TopicDef> &byId, const std::string &from, const std::string &to)
{
    double best = 0;
    for (const WeightedLink &link : byId.at(from).prerequisites) {
        if (link.topic == to)
            return link.weight;
        best = std::max(best, link.weight * bruteWeight(byId, link.topic, to));
    }
    return best;
}

size_t countLinks(const LinkRows &rows)
{
    size_t n = 0;
    for (const auto &row : rows)
        n += row.size();
    return n;
}

} // namespace

TEST_CASE("FIRE.6 FIRE.8 GRAPH.9 random graphs: prerequisites first, W as defined, whatever the input order")
{
    Rng rng = createRng(5);
    for (int run = 0; run < 100; run++) {
        const std::vector<TopicDef> defs = randomDefs(rng);
        const Graph g = buildGraph(defs);

        // Topics are ordered so prerequisites come first.
        for (int i = 0; i < g.size(); i++)
            for (const Link &l : g.prerequisites[size_t(i)])
                CHECK(l.topic < i);
        CHECK(countLinks(g.dependents) == countLinks(g.prerequisites));

        // FIRE.6: W matches the definition evaluated on the topic definitions.
        std::map<std::string, TopicDef> byId;
        for (const TopicDef &t : defs)
            byId.insert_or_assign(t.id, t);
        const LinkRows w = effectiveWeights(g);
        for (const TopicDef &from : defs)
            for (const TopicDef &to : defs)
                if (to.id != from.id)
                    CHECK(effectiveWeight(w, *g.find(from.id), *g.find(to.id)) ==
                          doctest::Approx(bruteWeight(byId, from.id, to.id)).epsilon(1e-10));

        // FIRE.8: the result does not depend on the order the topics are given in.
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
        CHECK(otherIds == ids);
        for (const TopicDef &t : defs)
            CHECK(reach(other, t.id) == reach(g, t.id));
    }
}
