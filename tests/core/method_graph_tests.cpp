// Conformance tests for the graph queries and effective weights of spec/method/graph.md
// (GRAPH.10-13, GRAPH.19, GRAPH.32-34) and spec/method/fire.md (FIRE.6-8). Each graph is a
// format-2 course package, built and loaded as a pack.
#include "doctest.h"

#include <omalearn/course.h>

#include <algorithm>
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
