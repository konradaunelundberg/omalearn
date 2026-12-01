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

std::string topic(const std::string &prerequisites, const std::string &items)
{
    return "title: T\nprerequisites: " + prerequisites +
           "\nknowledgePoints:\n  - id: k\n    title: K\n    items:\n" + items +
           "provenance: {draftedBy: human, sources: [], reviewedBy: [t]}\n";
}

const char *const ITEMS = "      - {id: i1, kind: choice, prompt: P, options: [x, y, z], correct: 0, solution: S}\n"
                          "      - {id: i2, kind: text, prompt: P, accept: [x], solution: S}\n"
                          "      - {id: i3, kind: number, prompt: P, value: 2.5, tolerance: 0.1, solution: S}\n";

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

} // namespace

TEST_CASE("course: a valid package has no issues")
{
    CHECK(texts(small()).empty());
    CHECK(texts(fixture::package()).empty());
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
        CHECK(has(issues, "at least 3 options"));
        CHECK(has(texts(small(std::string(ITEMS) + "      - {id: i4, kind: choice, prompt: P, options: [x, y], correct: 0}\n")),
                  "at least 3 options"));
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
    json old = fixture::pack();
    old["format"] = 2;
    CHECK_THROWS_AS(loadPack(old), CourseError);
}
