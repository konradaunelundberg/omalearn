// Validating and building course packages, and loading packs (spec/course-format.md).
#include "doctest.h"
#include "fixture.h"

#include <omalearn/course.h>

#include <algorithm>

using nlohmann::json;
using namespace omalearn;

namespace {

const char *const COURSE = "id: t.small\nversion: 1.0.0\ntitle: Small\nlanguage: en\nauthors: [t]\nlicence: CC0-1.0\n"
                           "topics: [a, b]\n";

/** A topic with one knowledge point keyed to `keys` (by default its prerequisites, GRAPH.16). */
std::string topic(const std::string &prerequisites, const std::string &items, std::string keys = "")
{
    if (keys.empty())
        keys = prerequisites;
    return "title: T\nprerequisites: " + prerequisites +
           "\nknowledgePoints:\n  - id: k\n    title: K\n    keyPrerequisites: " + keys + "\n    example: {problem: E, answer: A}\n    items:\n" + items +
           "provenance: {draftedBy: human, sources: [], reviewedBy: [t]}\n";
}

const char *const ITEMS = "      - {id: i1, kind: choice, prompt: P, options: [x, y, z], correct: 0, solution: S}\n"
                          "      - {id: i2, kind: text, prompt: P, accept: [x], solution: S}\n"
                          "      - {id: i3, kind: number, prompt: P, value: 2.5, tolerance: 0.1, solution: S}\n";

/** The same in format 2, where a number is exact (CONT.26). */
const char *const ITEMS2 = "      - {id: i1, kind: choice, prompt: P, options: [x, y, z], correct: 0, solution: S}\n"
                           "      - {id: i2, kind: text, prompt: P, accept: [x], solution: S}\n"
                           "      - {id: i3, kind: number, prompt: P, value: 2.5, solution: S}\n";

PackageFiles small(const std::string &bItems = ITEMS, const std::string &bPrereq = "[a]")
{
    return {{"course.yaml", COURSE}, {"topics/a.yaml", topic("[]", ITEMS)}, {"topics/b.yaml", topic(bPrereq, bItems)}};
}

/** "error|warning file where: message" lines, for matching; lesson-style warnings only when asked. */
std::vector<std::string> texts(const PackageFiles &files, bool style = false)
{
    std::vector<std::string> out;
    for (const Issue &i : validate(files))
        if (style || i.message.rfind("style: ", 0) != 0)
            out.push_back(issueText(i));
    return out;
}

bool has(const std::vector<std::string> &issues, const std::string &part)
{
    return std::any_of(issues.begin(), issues.end(), [&](const std::string &s) { return s.find(part) != std::string::npos; });
}

/** A format-2 package: the course's own topics, its floor, and every topic file of the graph. */
PackageFiles two(const std::string &course, const std::string &floor, const std::map<std::string, std::string> &topics)
{
    PackageFiles files{{"course.yaml", "format: 2\nid: t.two\nversion: 1.0.0\ntitle: Two\nlanguage: en\nauthors: [t]\n"
                                       "licence: CC0-1.0\ntopics: " + course + "\nmasteryFloor: " + floor + "\n"}};
    for (const auto &[id, text] : topics)
        files["topics/" + id + ".yaml"] = text;
    return files;
}

/** A format-2 topic in module m, its one knowledge point keyed to its prerequisites unless `keys` says otherwise. */
std::string t2(const std::string &prerequisites, const std::string &keys = "", const std::string &extra = "")
{
    return "module: m\n" + extra + topic(prerequisites, ITEMS2, keys);
}

std::vector<std::string> errors(const PackageFiles &files)
{
    std::vector<std::string> out;
    for (const Issue &i : validate(files))
        if (i.error)
            out.push_back(issueText(i));
    return out;
}

} // namespace

TEST_CASE("course: a valid package has no issues")
{
    CHECK(texts(small()).empty());
    // The test course is format 1: it warns of a KP without key prerequisites (CONT.39), two
    // self-rated items never asked (CONT.38); its misconception note is a wrong-answer note (CONT.40).
    const auto issues = texts(fixture::package());
    REQUIRE(issues.size() == 3);
    CHECK(has(issues, "warning: topics/secondaries.yaml: knowledge point \"name\" lists no key prerequisites"));
    CHECK(has(issues, "warning: topics/mixing.yaml: knowledgePoints[0].items[0]: graded by the learner, so never asked (CONT.38)"));
    CHECK(!has(issues, "misconceptions"));
}

TEST_CASE("course: errors")
{
    SUBCASE("unknown field and missing field")
    {
        auto files = small();
        files["topics/b.yaml"] = "colour: red\n" + topic("[a]", ITEMS);
        files["course.yaml"] = std::string(COURSE).replace(0, 12, "");
        const auto issues = texts(files);
        CHECK(has(issues, "error: topics/b.yaml: colour: unknown field"));
        CHECK(has(issues, "error: course.yaml: id: missing"));
    }
    SUBCASE("too few items, bad option, negative tolerance")
    {
        const auto issues = texts(small("      - {id: i1, kind: choice, prompt: P, options: [x], correct: 3}\n"
                                        "      - {id: i3, kind: number, prompt: P, value: 1, tolerance: -1}\n"));
        CHECK(has(issues, "at least 3 items"));
        CHECK(has(issues, "at least 2 options")); // CONT.24
        CHECK(!has(texts(small(std::string(ITEMS) + "      - {id: i4, kind: choice, prompt: P, options: [x, y], correct: 0, solution: S}\n")),
                   "options"));
        CHECK(has(issues, "out of range"));
        CHECK(has(issues, "cannot be negative"));
    }
    SUBCASE("unknown prerequisite and cycle")
    {
        CHECK(has(texts(small(ITEMS, "[nowhere]")), "unknown topic id \"nowhere\""));
        auto files = small();
        files["topics/a.yaml"] = topic("[b]", ITEMS);
        CHECK(has(texts(files), "cycle"));
    }
    SUBCASE("encompasses and interferesWith: unknown ids, self-links, weights, cycles")
    {
        const auto withLinks = [](const std::string &links) {
            auto files = small();
            files["topics/b.yaml"] = links + topic("[a]", ITEMS);
            return texts(files);
        };
        CHECK(withLinks("encompasses: [{topic: a, weight: 0.5}]\ninterferesWith: [a]\n").size() == 1); // duplicate-link only
        CHECK(has(withLinks("encompasses: [{topic: a, weight: 0.5}]\n"), "linked more than once"));
        CHECK(has(withLinks("encompasses: [{topic: nowhere, weight: 0.5}]\n"),
                  "error: topics/b.yaml: encompasses[0]: unknown topic id \"nowhere\""));
        CHECK(has(withLinks("encompasses: [{topic: b, weight: 0.5}]\n"), "encompasses[0]: a topic cannot list itself"));
        CHECK(has(withLinks("encompasses: [{topic: a}]\n"), "encompasses[0].weight: missing"));
        CHECK(has(withLinks("encompasses: [{topic: a, weight: 2}]\n"), "above 0 and at most 1"));
        CHECK(has(withLinks("interferesWith: [nowhere]\n"), "interferesWith: unknown topic id \"nowhere\""));
        CHECK(has(withLinks("interferesWith: [b]\n"), "interferesWith: a topic cannot list itself"));
        CHECK(has(withLinks("interferesWith: [a, a]\n"), "listed twice"));
        CHECK(withLinks("interferesWith: [a]\n").empty());
        // a encompasses b while b rests on a: a cycle through both kinds of link.
        auto files = small();
        files["topics/a.yaml"] = "encompasses: [{topic: b, weight: 0.5}]\n" + topic("[]", ITEMS);
        CHECK(has(texts(files), "form a cycle"));
    }
    SUBCASE("topic file not listed, listed topic file missing")
    {
        auto files = small();
        files["topics/c.yaml"] = topic("[]", ITEMS);
        files.erase("topics/b.yaml");
        const auto issues = texts(files);
        CHECK(has(issues, "topic \"c\" is not listed"));
        CHECK(has(issues, "error: topics/b.yaml: missing file"));
    }
    SUBCASE("YAML errors carry the line")
    {
        auto files = small();
        files["topics/a.yaml"] = "title: T\ntitle: U\n";
        CHECK(has(texts(files), "topics/a.yaml: line 2"));
    }
    SUBCASE("a selfrated item has no misconceptions")
    {
        CHECK(has(texts(small(std::string(ITEMS) +
                              "      - {id: i4, kind: selfrated, prompt: P, answer: A, misconceptions: [{match: x, feedback: F}]}\n")),
                  "selfrated item has no misconceptions"));
    }
    SUBCASE("errors come before warnings, and buildPack refuses errors")
    {
        auto files = small(std::string(ITEMS) + "      - {id: i1, kind: text, prompt: P, accept: [x]}\n");
        const auto issues = validate(files);
        REQUIRE(issues.size() >= 2);
        CHECK(issues.front().error);
        CHECK(!issues.back().error);
        CHECK_THROWS_AS(buildPack(files), CourseError);
    }
}

TEST_CASE("course: lesson-style warnings")
{
    auto files = small();
    files["topics/a.yaml"] = "title: A\nprerequisites: []\nintro: You did it!\nknowledgePoints:\n"
                             "  - id: p\n    title: P\n    items:\n"
                             "      - {id: i1, kind: choice, prompt: Pick $3!$, options: [x, y, z], correct: 0, solution: s}\n"
                             "      - {id: i2, kind: text, prompt: q, accept: [a], solution: s}\n"
                             "      - {id: i3, kind: text, prompt: q, accept: [a], solution: s}\n"
                             "provenance: {draftedBy: human, sources: [], reviewedBy: []}\n";
    const auto issues = texts(files, true);
    CHECK(has(issues, "knowledgePoints: style: a lesson has 2 to 5 knowledge points, this one has 1")); // GRAPH.6
    CHECK(has(issues, "knowledgePoints[0]: style: every knowledge point has one worked example"));
    CHECK(has(issues, "knowledgePoints[0].items: style: a knowledge point has at least 10 items, this one has 3")); // LES.4, CONT.13
    CHECK(has(issues, "items[0].options: style: a choice item has exactly 5 options, this one has 3"));
    CHECK(has(issues, "intro: style: write \"we\", never \"you\""));
    CHECK(has(issues, "intro: style: no exclamation marks"));
    CHECK(!has(issues, "items[0].prompt: style: no exclamation marks")); // 3! is mathematics
    CHECK(std::all_of(issues.begin(), issues.end(), [](const std::string &s) { return s.rfind("warning", 0) == 0; }));
}

TEST_CASE("course: lesson-style counts at their limits")
{
    // GRAPH.6: 5 KPs is the extreme, still in style; LES.4, CONT.13: 10 items meets the bank minimum.
    std::string kp = "    items:\n";
    for (int i = 1; i <= 10; ++i)
        kp += "      - {id: i" + std::to_string(i) + ", kind: text, prompt: q, accept: [a], solution: s}\n";
    std::string t = "title: A\nprerequisites: []\nintro: We go.\nknowledgePoints:\n";
    for (int k = 1; k <= 5; ++k)
        t += "  - id: p" + std::to_string(k) + "\n    title: P\n" + kp;
    auto files = small();
    files["topics/a.yaml"] = t + "provenance: {draftedBy: human, sources: [], reviewedBy: []}\n";
    auto issues = texts(files, true);
    CHECK(!has(issues, "topics/a.yaml: knowledgePoints: style"));
    CHECK(!has(issues, "topics/a.yaml: knowledgePoints[0].items: style"));
    files["topics/a.yaml"] = t + "  - id: p6\n    title: P\n" + kp + "provenance: {draftedBy: human, sources: [], reviewedBy: []}\n";
    issues = texts(files, true);
    CHECK(has(issues, "topics/a.yaml: knowledgePoints: style: a lesson has 2 to 5 knowledge points, this one has 6"));
}

TEST_CASE("course: warnings")
{
    auto files = small("      - {id: i1, kind: choice, prompt: P, options: [x, y, z], correct: 0}\n"
                       "      - {id: i2, kind: text, prompt: P, accept: [x], solution: S}\n"
                       "      - {id: i3, kind: number, prompt: P, value: 2, solution: S}\n");
    files["topics/a.yaml"] = topic("[]", ITEMS);
    files["topics/a.yaml"].replace(files["topics/a.yaml"].find("draftedBy: human"), 16, "draftedBy: ai");
    files["topics/a.yaml"].replace(files["topics/a.yaml"].find("reviewedBy: [t]"), 15, "reviewedBy: []");
    const auto all = validate(files);
    CHECK(std::none_of(all.begin(), all.end(), [](const Issue &i) { return i.error; }));
    const auto issues = texts(files);
    CHECK(has(issues, "warning: topics/b.yaml"));
    CHECK(has(issues, "no solution"));
    CHECK(has(issues, "not yet reviewed"));
    CHECK_NOTHROW(buildPack(files));
}

TEST_CASE("course: the build is deterministic and complete")
{
    const json a = fixture::pack();
    const json b = fixture::pack();
    CHECK(a.dump() == b.dump());
    CHECK(a["format"] == 1);
    CHECK(a["contentVersion"].get<std::string>().size() == 64);
    // The content version is the SHA-256 of the pack without it.
    json bare = a;
    bare.erase("contentVersion");
    CHECK(a["contentVersion"] == sha256(bare.dump()));
    // Topics in course order, defaults written out.
    REQUIRE(a["topics"].size() == 3);
    CHECK(a["topics"][0]["id"] == "primaries");
    CHECK(a["topics"][1]["lessonMinutes"] == 5);
    CHECK(a["topics"][2]["prerequisites"][0] == json::parse(R"({"topic": "secondaries", "weight": 0.5})"));
    // A bare prerequisite gets the default encompassing weight; an explicit 0 stays 0.
    CHECK(a["topics"][1]["prerequisites"][0] == json{{"topic", "primaries"}, {"weight", omalearn::DEFAULT_PREREQUISITE_WEIGHT}});
    {
        auto files = fixture::package();
        files["topics/secondaries.yaml"].replace(files["topics/secondaries.yaml"].find("[primaries]"), 11,
                                                 "[{topic: primaries, weight: 0}]");
        CHECK(buildPack(files)["topics"][1]["prerequisites"][0]["weight"] == 0);
    }
    const json &p1 = a["topics"][0]["knowledgePoints"][0]["items"][0];
    CHECK(p1["correct"] == json::array({0}));
    CHECK(p1["shuffle"] == true);
    // Small media are embedded as data URLs; big ones keep their relative path.
    const std::string intro = a["topics"][0]["intro"];
    CHECK(intro.find("](data:image/svg+xml;base64,PHN2Zy") != std::string::npos);
    CHECK(intro.find("media/") == std::string::npos);
    {
        auto big = fixture::package();
        big["media/primaries.svg"] = std::string(200 * 1024 + 1, ' ');
        CHECK(buildPack(big)["topics"][0]["intro"].get<std::string>().find("](media/primaries.svg)") != std::string::npos);
        big["media/primaries.svg"] = "abcd";
        CHECK(buildPack(big)["topics"][0]["intro"].get<std::string>().find("](data:image/svg+xml;base64,YWJjZA==)") != std::string::npos);
        big["media/primaries.svg"] = "ab";
        CHECK(buildPack(big)["topics"][0]["intro"].get<std::string>().find("base64,YWI=)") != std::string::npos);
    }
    // Any change to the content changes the version.
    auto files = fixture::package();
    files["topics/primaries.yaml"] += "\n# a comment changes nothing\n";
    CHECK(buildPack(files)["contentVersion"] == a["contentVersion"]);
    files["topics/primaries.yaml"].replace(files["topics/primaries.yaml"].find("Red is one"), 3, "RED");
    CHECK(buildPack(files)["contentVersion"] != a["contentVersion"]);
}

TEST_CASE("course: sha256 test vectors")
{
    CHECK(sha256("") == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    CHECK(sha256("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    CHECK(sha256("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq") ==
          "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
    CHECK(sha256(std::string(1000, 'a')) == "41edece42d63e8d9bf515a9ba6932e1c20cbc9f5a5d134645adb5db1b9737ea3");
}

TEST_CASE("course: loadPack maps onto the graph")
{
    const LoadedCourse c = loadPack(fixture::pack());
    CHECK(c.graph.size() == 3);
    CHECK(c.course.id == "test.colours");
    CHECK(c.course.topics.size() == 3);
    const int mixing = *c.graph.find("mixing");
    CHECK(c.topics[size_t(mixing)]["id"] == "mixing");
    CHECK(c.graph.prerequisites[size_t(mixing)].size() == 2);
    CHECK_THROWS_AS(loadPack(json::object()), CourseError);
    json future = fixture::pack();
    future["format"] = 3;
    CHECK_THROWS_AS(loadPack(future), CourseError);
}

// --- Format 2: the graph rules of spec/method/graph.md ------------------------------------

TEST_CASE("course format 2: a clean package builds and loads")
{
    // B supplemental, so the course holds both kinds (GRAPH.41).
    const auto files = two("[a, b]", "[]", {{"a", t2("[]")}, {"b", t2("[a]", "", "core: false\n")}});
    CHECK(texts(files).empty());
    const json pack = buildPack(files);
    CHECK(pack["format"] == 2);
    CHECK(pack["courseTopics"] == json::array({"a", "b"}));
    const LoadedCourse c = loadPack(pack);
    CHECK(c.course.topics == std::vector<std::string>{"a", "b"});
    CHECK(c.warnings.empty());
    // An unknown format is refused.
    auto later = files;
    later["course.yaml"].replace(0, 9, "format: 3");
    CHECK(has(errors(later), "error: course.yaml: format: expected 1 or 2"));
    json pack3 = pack;
    pack3["format"] = 3;
    CHECK_THROWS_AS(loadPack(pack3), CourseError);
    // A format-2 pack names its course.
    json bare = pack;
    bare.erase("courseTopics");
    CHECK_THROWS_AS(loadPack(bare), CourseError);
}

TEST_CASE("course format 2: key prerequisites are required after a prerequisite (GRAPH.16, CONT.39)")
{
    // GRAPH.16: a topic with a direct prerequisite and a KP with no key prerequisite is rejected.
    const auto files = two("[a, b]", "[]", {{"a", t2("[]")}, {"b", t2("[a]", "[]")}});
    CHECK(has(errors(files), "error: topics/b.yaml: knowledge point \"k\" lists no key prerequisites"));
    CHECK_THROWS_AS(buildPack(files), CourseError);
    // GRAPH.16: a topic with no prerequisites may have KPs with none.
    CHECK(!has(texts(files), "topics/a.yaml"));
    // CONT.39: the same in a format-1 pack is a warning, and the pack builds and loads with it.
    auto old = small();
    old["topics/b.yaml"] = topic("[a]", ITEMS, "[]");
    const auto issues = texts(old);
    REQUIRE(issues.size() == 1);
    CHECK(has(issues, "warning: topics/b.yaml: knowledge point \"k\" lists no key prerequisites"));
    const LoadedCourse c = loadPack(buildPack(old));
    REQUIRE(c.warnings.size() == 1);
    CHECK(!c.warnings[0].error);
    CHECK(c.warnings[0].file == "topics/b.yaml");
    // A format-2 pack that breaks it does not load.
    json pack = buildPack(two("[a, b]", "[]", {{"a", t2("[]")}, {"b", t2("[a]")}}));
    pack["topics"][1]["knowledgePoints"][0]["keyPrerequisites"] = json::array();
    CHECK_THROWS_AS(loadPack(pack), CourseError);
}

TEST_CASE("course format 2: a key prerequisite lies behind its topic (GRAPH.17)")
{
    // GRAPH.17: A→B→C with a KP of C keyed to A is accepted; keyed to an unrelated Z, rejected.
    std::map<std::string, std::string> topics = {{"a", t2("[]")}, {"b", t2("[a]")}, {"c", t2("[b]", "[a]")}, {"z", t2("[]", "", "core: false\n")}};
    CHECK(texts(two("[a, b, c, z]", "[]", topics)).empty());
    topics["c"] = t2("[b]", "[z]");
    CHECK(has(errors(two("[a, b, c, z]", "[]", topics)), "names \"z\" as a key prerequisite, but it is not a prerequisite"));
}

TEST_CASE("course format 2: explicit weights (GRAPH.22, GRAPH.23, GRAPH.26)")
{
    const auto with = [](const std::string &prerequisites, const std::string &extra = "") {
        // C supplemental, so the course holds both kinds (GRAPH.41).
        return two("[a, b, c]", "[]", {{"a", t2("[]")}, {"b", t2("[]")}, {"c", t2(prerequisites, "[a]", "core: false\n" + extra)}});
    };
    // GRAPH.22: 1, 0.4 and 0 are weights; 1.2 and -0.1 are not, on prerequisites or encompassings.
    CHECK(texts(with("[{topic: a, weight: 1}]")).empty());
    CHECK(texts(with("[{topic: a, weight: 0.4}]")).empty());
    CHECK(texts(with("[{topic: a, weight: 0}]", "encompasses: [{topic: b, weight: 0}]\n")).empty());
    CHECK(has(errors(with("[{topic: a, weight: 1.2}]")), "prerequisites[0].weight: expected a number from 0 to 1"));
    CHECK(has(errors(with("[{topic: a, weight: -0.1}]")), "prerequisites[0].weight: expected a number from 0 to 1"));
    CHECK(has(errors(with("[a]", "encompasses: [{topic: b, weight: 1.2}]\n")), "encompasses[0].weight: expected a number from 0 to 1"));
    // GRAPH.23: at most one explicit weight per ordered pair.
    CHECK(has(errors(with("[{topic: a, weight: 0.5}]", "encompasses: [{topic: a, weight: 0.5}]\n")), "linked more than once"));
    // GRAPH.26, GRAPH.23: format 2 gives a prerequisite no weight unless one is written, so it passes no credit.
    const json pack = buildPack(with("[a]"));
    CHECK(pack["topics"][2]["prerequisites"][0] == json{{"topic", "a"}});
    const LoadedCourse c = loadPack(pack);
    const size_t ci = size_t(*c.graph.find("c"));
    REQUIRE(c.graph.topics[ci].prerequisites.size() == 1);
    CHECK(!c.graph.topics[ci].prerequisites[0].explicitWeight);
    CHECK(c.graph.topics[ci].prerequisites[0].weight == 0);
    CHECK(effectiveWeights(c.graph)[ci].empty()); // FIRE.6: no explicit weight, no W
    // An explicit weight, even 0, is marked as one.
    const LoadedCourse w = loadPack(buildPack(with("[{topic: a, weight: 0}]")));
    CHECK(w.graph.topics[size_t(*w.graph.find("c"))].prerequisites[0].explicitWeight);
    // Format 1 keeps its documented 0.3 for a bare prerequisite.
    CHECK(buildPack(small())["topics"][1]["prerequisites"][0]["weight"] == DEFAULT_PREREQUISITE_WEIGHT);
}

TEST_CASE("course format 2: weights do not run backwards (GRAPH.29)")
{
    // Weights (A, B) and (B, A): a cycle.
    CHECK(has(errors(two("[a, b]", "[]",
                         {{"a", t2("[]", "", "encompasses: [{topic: b, weight: 0.5}]\n")},
                          {"b", t2("[]", "", "encompasses: [{topic: a, weight: 0.5}]\n")}})),
              "form a cycle"));
    // A→B with weight (A, B): the simpler topic B is a descendant of A.
    CHECK(has(errors(two("[a, b]", "[]", {{"a", t2("[]", "", "encompasses: [{topic: b, weight: 0.5}]\n")}, {"b", t2("[a]")}})),
              "error: topics/a.yaml: encompasses \"b\", which rests on it"));
    // Weight (A, A).
    CHECK(has(errors(two("[a]", "[]", {{"a", t2("[]", "", "encompasses: [{topic: a, weight: 0.5}]\n")}})),
              "a topic cannot list itself"));
}

TEST_CASE("course format 2: holes (GRAPH.31) and every violation listed (GRAPH.30)")
{
    // GRAPH.31: A→M→B with course {A, B} has a hole at M; {A, M, B} has none.
    const std::map<std::string, std::string> chain = {{"a", t2("[]")}, {"m", t2("[a]")}, {"b", t2("[m]")}};
    CHECK(has(errors(two("[a, b]", "[]", chain)), "error: topics/m.yaml: the course has a hole here"));
    CHECK(errors(two("[a, m, b]", "[]", chain)).empty());
    // GRAPH.30: a cycle and a hole are both listed.
    auto both = chain;
    both["c"] = t2("[d]");
    both["d"] = t2("[c]");
    const auto issues = errors(two("[a, b, c, d]", "[]", both));
    CHECK(has(issues, "form a cycle"));
    CHECK(has(issues, "hole"));
}

TEST_CASE("course format 2: modules (GRAPH.32)")
{
    // Every course topic names its module in format 2; an outside topic need not.
    const std::string bare = topic("[]", ITEMS2);
    CHECK(has(errors(two("[a]", "[]", {{"a", bare}})), "error: topics/a.yaml: module: missing"));
    CHECK(texts(two("[b]", "[]", {{"a", bare}, {"b", t2("[a]")}})).empty());
    json pack = buildPack(two("[a]", "[]", {{"a", t2("[]")}}));
    pack["topics"][0].erase("module");
    CHECK_THROWS_AS(loadPack(pack), CourseError);
    // Format 1 needs none.
    CHECK(texts(small()).empty());
}

TEST_CASE("course format 2: topics outside the course, the floor and foundations (GRAPH.33, GRAPH.34)")
{
    // GRAPH.34: course {C}, outside E→F→C, floor {E}: F is a foundation, E is on the floor.
    const std::map<std::string, std::string> graph = {{"e", t2("[]")}, {"f", t2("[e]")}, {"c", t2("[f]")}};
    const auto files = two("[c]", "[e]", graph);
    CHECK(texts(files).empty());
    const json pack = buildPack(files);
    CHECK(pack["courseTopics"] == json::array({"c"}));
    REQUIRE(pack["topics"].size() == 3);
    CHECK(pack["topics"][0]["id"] == "c"); // the course first, then the rest by id
    CHECK(pack["topics"][1]["id"] == "e");
    const LoadedCourse c = loadPack(pack);
    CHECK(c.graph.size() == 3);
    CHECK(c.course.topics == std::vector<std::string>{"c"});
    const auto at = [&](const std::string &id) { return *c.graph.find(id); };
    const auto indices = [&](const std::vector<std::string> &ids) {
        std::vector<int> out;
        for (const std::string &id : ids)
            out.push_back(at(id));
        return out;
    };
    const std::vector<bool> floor = withFoundations(c.graph, indices(c.course.masteryFloor));
    CHECK(floor[size_t(at("e"))]);
    CHECK(!floor[size_t(at("f"))]);
    const std::vector<bool> foundations = courseFoundations(c.graph, indices(c.course.topics), indices(c.course.masteryFloor));
    CHECK(foundations[size_t(at("f"))]);
    CHECK(!foundations[size_t(at("e"))]);
    CHECK(!foundations[size_t(at("c"))]);
    // GRAPH.33: floor {F} with E→F: both are on the floor, and nothing is left as a foundation.
    const LoadedCourse f = loadPack(buildPack(two("[c]", "[f]", graph)));
    const std::vector<bool> floored = withFoundations(c.graph, indices(f.course.masteryFloor));
    CHECK(floored[size_t(at("e"))]);
    CHECK(floored[size_t(at("f"))]);
    CHECK(courseFoundations(c.graph, indices(f.course.topics), indices(f.course.masteryFloor)) ==
          std::vector<bool>(c.graph.topics.size(), false));
    // GRAPH.33: a floor topic, or an ancestor of one, cannot be in the course.
    CHECK(has(errors(two("[f, c]", "[f]", graph)), "error: topics/f.yaml: in the course but on its mastery floor"));
    CHECK(has(errors(two("[e, c]", "[f]", graph)), "error: topics/e.yaml: in the course but on its mastery floor"));
    // Floor topics must exist.
    CHECK(has(errors(two("[c]", "[x]", graph)), "masteryFloor: unknown topic id \"x\""));
}

TEST_CASE("course format 2: core topics are closed under ancestors (GRAPH.35)")
{
    // A→B in the course with A supplemental and B core: rejected in format 2, a warning in format 1.
    const auto files = two("[a, b]", "[]", {{"a", t2("[]", "", "core: false\n")}, {"b", t2("[a]")}});
    CHECK(has(errors(files), "error: topics/a.yaml: supplemental, but the core topic \"b\" rests on it"));
    auto old = small();
    old["topics/a.yaml"] = "core: false\n" + topic("[]", ITEMS);
    CHECK(has(texts(old), "warning: topics/a.yaml: supplemental, but the core topic \"b\" rests on it"));
    CHECK(loadPack(buildPack(old)).warnings.size() == 1);
    // An unmarked topic is core; a supplemental topic after a core one is fine.
    CHECK(buildPack(two("[a, b]", "[]", {{"a", t2("[]")}, {"b", t2("[a]")}}))["topics"][0]["core"] == true);
    CHECK(texts(two("[a, b]", "[]", {{"a", t2("[]")}, {"b", t2("[a]", "", "core: false\n")}})).empty());
}

TEST_CASE("course format 2: core marks hold over the whole graph (GRAPH.35, GRAPH.30)")
{
    const std::string sup = "core: false\n";
    /** The pack's topic object for `id`. */
    const auto at = [](json &pack, const std::string &id) -> json & {
        for (json &t : pack["topics"])
            if (t["id"] == id)
                return t;
        throw std::out_of_range(id);
    };

    // GRAPH.35: course {B} with foundation F→B, B core and F supplemental: rejected (GRAPH.30).
    const auto foundation = two("[b]", "[]", {{"f", t2("[]", "", sup)}, {"b", t2("[f]")}});
    CHECK(has(errors(foundation), "error: topics/f.yaml: supplemental, but the core topic \"b\" rests on it"));
    // GRAPH.35: with F unmarked it is accepted and F is core.
    json pack = buildPack(two("[b]", "[]", {{"f", t2("[]")}, {"b", t2("[f]")}}));
    CHECK(at(pack, "f")["core"] == true);
    CHECK(loadPack(pack).warnings.empty());
    // GRAPH.30: a pack whose foundation is supplemental under a core topic does not load.
    at(pack, "f")["core"] = false;
    CHECK_THROWS_AS(loadPack(pack), CourseError);

    // GRAPH.35: a floor topic too. Course {C}, E→F→C, floor {E}: E supplemental is rejected.
    CHECK(has(errors(two("[c]", "[e]", {{"e", t2("[]", "", sup)}, {"f", t2("[e]")}, {"c", t2("[f]")}})),
              "error: topics/e.yaml: supplemental, but the core topic"));
    // Even when the core topic resting on it is not the course's: F core over E, C supplemental.
    CHECK(has(errors(two("[c]", "[e]", {{"e", t2("[]", "", sup)}, {"f", t2("[e]")}, {"c", t2("[f]", "", sup)}})),
              "error: topics/e.yaml: supplemental, but the core topic \"f\" rests on it"));
    // A supplemental topic that no core topic rests on is fine wherever it lies.
    CHECK(errors(two("[c]", "[e]", {{"e", t2("[]", "", sup)}, {"f", t2("[e]", "", sup)}, {"c", t2("[f]", "", sup)}})).empty());

    // Format 1: over the whole graph too, as a warning, and the pack loads with it as a load
    // warning. Topics [e, a, b] with floor [e]: E is on the floor and A rests on it.
    std::string course = COURSE;
    course.replace(course.find("topics: [a, b]"), 14, "topics: [e, a, b]\nmasteryFloor: [e]");
    const PackageFiles old = {{"course.yaml", course},
                              {"topics/e.yaml", sup + topic("[]", ITEMS)},
                              {"topics/a.yaml", topic("[e]", ITEMS)},
                              {"topics/b.yaml", topic("[a]", ITEMS)}};
    CHECK(has(texts(old), "warning: topics/e.yaml: supplemental, but the core topic \"a\" rests on it"));
    CHECK(errors(old).empty());
    const LoadedCourse loaded = loadPack(buildPack(old));
    REQUIRE(loaded.warnings.size() == 1);
    CHECK(loaded.warnings[0].message.find("supplemental, but the core topic \"a\" rests on it") != std::string::npos);
}

TEST_CASE("course format 2: a course holds core and supplemental topics (GRAPH.41)")
{
    const std::string sup = "core: false\n";
    const std::string warning = "warning: course.yaml: the course \"t.two\"";
    // Three topics, all core: accepted, with a warning naming the course, at check and at load.
    const auto allCore = two("[a, b, c]", "[]", {{"a", t2("[]")}, {"b", t2("[a]")}, {"c", t2("[b]")}});
    CHECK(errors(allCore).empty());
    CHECK(has(texts(allCore), warning + " has only core topics"));
    const LoadedCourse loaded = loadPack(buildPack(allCore));
    REQUIRE(loaded.warnings.size() == 1);
    CHECK(!loaded.warnings[0].error);
    CHECK(loaded.warnings[0].file == "course.yaml");
    CHECK(loaded.warnings[0].message.find("\"t.two\"") != std::string::npos);
    // All supplemental: the same.
    const auto allSup = two("[a, b, c]", "[]", {{"a", t2("[]", "", sup)}, {"b", t2("[a]", "", sup)}, {"c", t2("[b]", "", sup)}});
    CHECK(errors(allSup).empty());
    CHECK(has(texts(allSup), warning + " has only supplemental topics"));
    CHECK(loadPack(buildPack(allSup)).warnings.size() == 1);
    // One supplemental topic: no warning.
    const auto mixed = two("[a, b, c]", "[]", {{"a", t2("[]")}, {"b", t2("[a]")}, {"c", t2("[b]", "", sup)}});
    CHECK(texts(mixed).empty());
    CHECK(loadPack(buildPack(mixed)).warnings.empty());
    // A course of one topic: no warning, core or not.
    CHECK(texts(two("[a]", "[]", {{"a", t2("[]")}})).empty());
    CHECK(texts(two("[a]", "[]", {{"a", t2("[]", "", sup)}})).empty());
    // Only the course's own topics count: a supplemental topic outside it does not balance it.
    const auto outside = two("[b, c]", "[]", {{"a", t2("[]", "", sup)}, {"b", t2("[]")}, {"c", t2("[b]")}});
    CHECK(has(texts(outside), warning + " has only core topics"));
    // Format 1: no warning.
    CHECK(texts(small()).empty());
    CHECK(loadPack(buildPack(small())).warnings.empty());
}

namespace {

/** A format-2 package of graph a→b→c with the first course {a}; `top` is added to course.yaml, then `courses` as its list. */
PackageFiles sequence(const std::string &top, const std::string &courses)
{
    PackageFiles files = two("[a]", "[]", {{"a", t2("[]")}, {"b", t2("[a]")}, {"c", t2("[b]")}});
    files["course.yaml"] += top + (courses.empty() ? "" : "courses:\n" + courses);
    return files;
}

} // namespace

TEST_CASE("course format 2: a sequence of courses over one graph (GRAPH.37, GRAPH.38, GRAPH.40)")
{
    const auto files = sequence("next: t.b\n", "  - {id: t.b, title: B, topics: [b], next: t.c}\n"
                                               "  - {id: t.c, title: C, topics: [c], promotionOnly: true, holistic: false}\n");
    CHECK(texts(files).empty());
    const LoadedCourse c = loadPack(buildPack(files));
    REQUIRE(c.courses.size() == 3);
    CHECK(c.courses[0].id == "t.two"); // the first course is the package's, where a new learner starts
    CHECK(c.courses[0].title == "Two");
    CHECK(c.courses[0].next == "t.b");
    CHECK(c.courses[1].topics == std::vector<std::string>{"b"});
    CHECK(c.courses[2].promotionOnly);
    CHECK_FALSE(c.courses[2].holisticAllowed);
    CHECK(c.courses[1].holisticAllowed); // GRAPH.40: allowed unless the author marks it otherwise
    const std::vector<GraphCourse> g = graphCourses(c);
    CHECK(g[0].next == 1);
    CHECK(g[1].next == 2);
    CHECK_FALSE(g[2].next);
    // The fixture package of three courses loads the same way.
    const auto dir = std::filesystem::path(FIXTURE_DIR).parent_path() / "sequence";
    CHECK(texts(fixture::package(dir)).empty());
    CHECK(loadPack(buildPack(fixture::package(dir))).courses.size() == 3);
}

TEST_CASE("course: a one-course package loads unchanged, with itself as its only course (GRAPH.37)")
{
    const json pack = buildPack(two("[a, b]", "[]", {{"a", t2("[]")}, {"b", t2("[a]")}}));
    CHECK_FALSE(pack.contains("courses"));
    CHECK_FALSE(pack.contains("next"));
    const LoadedCourse c = loadPack(pack);
    REQUIRE(c.courses.size() == 1);
    CHECK(c.courses[0].topics == c.course.topics);
    CHECK(c.courses[0].next.empty());
    CHECK(loadPack(fixture::pack()).courses.size() == 1); // format 1
}

TEST_CASE("course format 2: next-course links name a course of the package and form no cycle (GRAPH.37)")
{
    CHECK(has(errors(sequence("next: t.x\n", "")), "error: course.yaml: next: \"t.x\" is no course of this package"));
    CHECK(has(errors(sequence("next: t.b\n", "  - {id: t.b, title: B, topics: [b], next: t.c}\n"
                                             "  - {id: t.c, title: C, topics: [c], next: t.b}\n")),
              "form a cycle"));
    CHECK(has(errors(sequence("next: t.b\n", "  - {id: t.b, title: B, topics: [b], next: t.two}\n")), "form a cycle"));
    // The loader refuses the same packs.
    json pack = buildPack(sequence("next: t.b\n", "  - {id: t.b, title: B, topics: [b]}\n"));
    CHECK_NOTHROW(loadPack(pack));
    pack["courses"][0]["next"] = "t.two";
    CHECK_THROWS_AS(loadPack(pack), CourseError);
    pack["courses"][0]["next"] = "t.nowhere";
    CHECK_THROWS_AS(loadPack(pack), CourseError);
}

TEST_CASE("course format 2: the courses of a package are checked (GRAPH.32, GRAPH.38)")
{
    // GRAPH.38: the first course is entered directly, so it cannot be promotion-only.
    CHECK(has(errors(sequence("promotionOnly: true\n", "")), "error: course.yaml: promotionOnly: the first course"));
    // A promotion-only course no link leads to cannot be reached.
    CHECK(has(texts(sequence("", "  - {id: t.b, title: B, topics: [b], promotionOnly: true}\n")),
              "warning: course.yaml: courses[0].promotionOnly: no course names \"t.b\""));
    // Ids are distinct; topics are topics of the graph; course topics have a module.
    CHECK(has(errors(sequence("", "  - {id: t.two, title: B, topics: [b]}\n")), "another course of the package has the id"));
    CHECK(has(errors(sequence("", "  - {id: t.b, title: B, topics: [x]}\n")), "courses[0].topics: unknown topic id \"x\""));
    CHECK(has(errors(sequence("", "  - {id: t.b, title: B}\n")), "courses[0].topics: missing"));
    PackageFiles bare = sequence("", "  - {id: t.b, title: B, topics: [b]}\n");
    bare["topics/b.yaml"] = topic("[a]", ITEMS2);
    CHECK(has(errors(bare), "error: topics/b.yaml: module: missing"));
    // Format 1 has one course.
    PackageFiles old = small();
    old["course.yaml"] += "next: t.b\n";
    CHECK(has(errors(old), "error: course.yaml: next: format 2 only"));
}
