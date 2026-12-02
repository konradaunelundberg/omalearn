// Conformance tests for gravity (SEL.27, SEL.28; G-SEL.11): the learner marks topics they want
// sooner, the record keeps the marks per course, and the menu pulls the marked topics and their
// unlearned ancestors on the frontier. Whole sessions go through the runtime's JSON boundary, as
// a front end drives it. Times are in days.
#include "doctest.h"
#include "session.h"

#include <omalearn/course.h>
#include <omalearn/runtime.h>

#include <algorithm>
#include <string>
#include <vector>

using nlohmann::json;
using omalearn::Runtime;
using namespace session;

namespace {

/** One made-up topic, in a module of its own (so no two are close, SEL.24): two knowledge points of two number questions, each saying its answer. */
std::string topicYaml(const std::string &id, const std::vector<std::string> &prerequisites, int &number)
{
    std::string list;
    for (const std::string &p : prerequisites)
        list += (list.empty() ? "" : ", ") + p;
    std::string yaml = "title: Topic " + id + "\nprerequisites: [" + list + "]\nmodule: " + id + "\nknowledgePoints:\n";
    for (int k = 0; k < 2; ++k) {
        yaml += "  - id: k" + std::to_string(k) + "\n    title: Point " + std::to_string(k) + "\n";
        if (!list.empty())
            yaml += "    keyPrerequisites: [" + list + "]\n";
        yaml += "    example: {problem: Type 1., steps: [{text: Press the 1 key.}], answer: '1'}\n    items:\n";
        for (int i = 0; i < 2; ++i) {
            const std::string n = std::to_string(++number);
            yaml += "      - {id: " + id + "k" + std::to_string(k) + "i" + std::to_string(i) + ", kind: number, prompt: Type " +
                    n + "., value: " + n + ", solution: The answer is " + n + ".}\n";
        }
    }
    return yaml + "provenance: {draftedBy: human, sources: [], reviewedBy: [tests]}\n";
}

/**
 * Two courses over one graph:
 *   C (test.gravity): hub → h1, h2, h3; a; b; c; p → t
 *   D (test.gravity.d): x0 (after p, so p is a foundation of D); x1; x2; x3; x4
 * With nothing learned, C's frontier is hub, a, b, c, p, and SEL.17 ranks hub (3 descendants),
 * then p (1), then a, b, c by id.
 */
json gravityPack()
{
    omalearn::PackageFiles files;
    int number = 100;
    const std::vector<std::pair<std::string, std::vector<std::string>>> topics = {
        {"hub", {}}, {"h1", {"hub"}}, {"h2", {"hub"}}, {"h3", {"hub"}}, {"a", {}}, {"b", {}}, {"c", {}}, {"p", {}},
        {"t", {"p"}}, {"x0", {"p"}}, {"x1", {}}, {"x2", {}}, {"x3", {}}, {"x4", {}}};
    for (const auto &[id, prerequisites] : topics)
        files["topics/" + id + ".yaml"] = topicYaml(id, prerequisites, number);
    files["course.yaml"] = "format: 2\nid: test.gravity\nversion: 1.0.0\ntitle: Gravity (test course)\nlanguage: en\n"
                           "authors: [OmaLearn tests]\nlicence: CC0-1.0\ntopics: [hub, h1, h2, h3, a, b, c, p, t]\n"
                           "courses:\n  - id: test.gravity.d\n    title: Gravity, part two (test course)\n"
                           "    topics: [x0, x1, x2, x3, x4]\n";
    return omalearn::buildPack(files);
}

json courseRow(const json &status, const std::string &id)
{
    for (const json &c : status["courses"])
        if (c["id"] == id)
            return c;
    FAIL("no course " << id);
    return nullptr;
}

/** The topics of the menu's lessons, in menu order. */
std::vector<std::string> lessons(const Learner &l)
{
    std::vector<std::string> out;
    for (const json &t : l.rt.menu(l.now))
        if (t["kind"] == "lesson")
            out.push_back(t["topic"]);
    return out;
}

json mark(const std::string &topic, bool on = true) { return {{"gravity", {{"topic", topic}, {"on", on}}}}; }

/** Sets a mark through the runtime, as a front end does, and keeps what it records. */
json setMark(Learner &l, const std::string &topic, bool on = true) { return l.keep(l.rt.set(mark(topic, on), l.now)); }

/** Begins the menu's lesson on `topic` and passes it. */
void pass(Learner &l, const std::string &topic)
{
    const json t = l.task("lesson", topic);
    REQUIRE(!t.is_null());
    l.begin(t);
    l.finish();
    REQUIRE(l.screen["passed"] == true);
    l.proceed();
}

} // namespace

TEST_CASE("SEL.27, G-SEL.11: at most 5 gravity marks on a course's own topics, recorded and replayed")
{
    Learner l({{"seed", 7}}, gravityPack());
    CHECK_THROWS_AS(l.rt.set(mark("t"), l.now), std::invalid_argument); // before enrolling
    l.place();
    json s = l.rt.status(l.now);
    CHECK(courseRow(s, "test.gravity")["gravity"] == json::array()); // no marks until the learner sets them
    CHECK(courseRow(s, "test.gravity")["topics"] == json{"hub", "h1", "h2", "h3", "a", "b", "c", "p", "t"});
    for (const std::string topic : {"hub", "h1", "h2", "h3", "a"})
        CHECK(!setMark(l, topic).contains("issue"));
    CHECK(events(l, "gravity").size() == 5);
    // A sixth is refused, and nothing is recorded.
    s = setMark(l, "b");
    CHECK(s.contains("issue"));
    CHECK(events(l, "gravity").size() == 5);
    CHECK(courseRow(s, "test.gravity")["gravity"] == json{"hub", "h1", "h2", "h3", "a"});
    // After one is taken off, it is accepted.
    s = setMark(l, "a", false);
    CHECK(courseRow(s, "test.gravity")["gravity"] == json{"hub", "h1", "h2", "h3"});
    // A topic of another course is not one of this course's own.
    s = setMark(l, "x1");
    CHECK(s.contains("issue"));
    s = setMark(l, "b");
    CHECK(!s.contains("issue"));
    CHECK(courseRow(s, "test.gravity")["gravity"] == json{"hub", "h1", "h2", "h3", "b"});
    // What already holds records nothing.
    setMark(l, "b");
    setMark(l, "c", false);
    CHECK(events(l, "gravity").size() == 7);
    CHECK(events(l, "gravity")[6] ==
          json{{"type", "gravity"}, {"course", "test.gravity"}, {"topic", "b"}, {"on", true}, {"at", l.now}});
    // Replay rebuilds the marks.
    Runtime again(l.pack, {{"seed", 7}});
    again.replay(l.record, l.now);
    CHECK(courseRow(again.status(l.now), "test.gravity")["gravity"] == json{"hub", "h1", "h2", "h3", "b"});
    // A sixth mark in a record (written by hand) is refused on replay as it is when set.
    std::vector<std::string> extra = l.record;
    extra.push_back(json{{"type", "gravity"}, {"course", "test.gravity"}, {"topic", "c"}, {"on", true}, {"at", l.now}}.dump());
    Runtime third(l.pack, {{"seed", 7}});
    third.replay(extra, l.now);
    CHECK(courseRow(third.status(l.now), "test.gravity")["gravity"] == json{"hub", "h1", "h2", "h3", "b"});
    // Malformed marks and unknown topics throw.
    CHECK_THROWS_AS(l.rt.set({{"gravity", "t"}}, l.now), std::invalid_argument);
    CHECK_THROWS_AS(l.rt.set({{"gravity", {{"topic", "t"}}}}, l.now), std::invalid_argument);
    CHECK_THROWS_AS(l.rt.set(mark("nowhere"), l.now), std::invalid_argument);
}

TEST_CASE("SEL.27: marks belong to their course: kept across course switches, each course its own limit")
{
    Learner l({{"seed", 7}}, gravityPack());
    l.place();
    for (const std::string topic : {"hub", "h1", "h2", "h3", "t"})
        setMark(l, topic);
    l.keep(l.rt.set({{"course", "test.gravity.d"}}, l.now));
    // C's marks stay; D accepts 5 of its own.
    for (const std::string topic : {"x0", "x1", "x2", "x3", "x4"})
        CHECK(!setMark(l, topic).contains("issue"));
    json s = l.rt.status(l.now);
    CHECK(courseRow(s, "test.gravity")["gravity"] == json{"hub", "h1", "h2", "h3", "t"});
    CHECK(courseRow(s, "test.gravity.d")["gravity"] == json{"x0", "x1", "x2", "x3", "x4"});
    CHECK(events(l, "gravity").back()["course"] == "test.gravity.d");
    // In D, C's topics take no mark: they are not D's own.
    CHECK(setMark(l, "c").contains("issue"));
    l.keep(l.rt.set({{"course", "test.gravity"}}, l.now));
    s = l.rt.status(l.now);
    CHECK(courseRow(s, "test.gravity")["gravity"] == json{"hub", "h1", "h2", "h3", "t"});
    CHECK(courseRow(s, "test.gravity.d")["gravity"] == json{"x0", "x1", "x2", "x3", "x4"});
    Runtime again(l.pack, {{"seed", 7}});
    again.replay(l.record, l.now);
    CHECK(courseRow(again.status(l.now), "test.gravity.d")["gravity"] == json{"x0", "x1", "x2", "x3", "x4"});
}

TEST_CASE("SEL.27, SEL.28: only the enrolled course's marks pull")
{
    // Each learner enrols by choosing a course, so no lesson is kept from another course's menu
    // (SEL.22). In D, p (a foundation of D) is the only candidate while D's diagnostic is owed
    // (SEL.5), so it is offered then and kept; then x1 and x2 by SEL.17.
    Learner z({{"seed", 7}}, gravityPack());
    z.keep(z.rt.set({{"course", "test.gravity.d"}}, z.now));
    z.place();
    CHECK(lessons(z) == std::vector<std::string>{"p", "x1", "x2"});
    // C's marks pull nothing in D: C's mark on c changes nothing there.
    Learner l({{"seed", 7}}, gravityPack());
    l.keep(l.rt.set({{"course", "test.gravity"}}, l.now));
    setMark(l, "c");
    l.keep(l.rt.set({{"course", "test.gravity.d"}}, l.now));
    l.place();
    CHECK(l.rt.menu(l.now) == z.rt.menu(z.now));
    // D's own mark on x4 pulls it ahead of x1 and x2.
    Learner m({{"seed", 7}}, gravityPack());
    m.keep(m.rt.set({{"course", "test.gravity.d"}}, m.now));
    setMark(m, "x4");
    m.place();
    CHECK(lessons(m) == std::vector<std::string>{"p", "x4", "x1"});
    // Back in C (placed there now), C's mark pulls: c before hub and p, which SEL.17 alone ranks first.
    l.keep(l.rt.set({{"course", "test.gravity"}}, l.now));
    l.place();
    CHECK(lessons(l) == std::vector<std::string>{"c", "hub", "p"});
}

TEST_CASE("SEL.28, SEL.22: pulled lessons take places after kept tasks and before the other new choices")
{
    Learner l({{"seed", 7}}, gravityPack());
    l.place();
    CHECK(lessons(l) == std::vector<std::string>{"hub", "p", "a"}); // SEL.17 alone
    // Kept tasks come first: the three places are full, so the mark pulls nothing yet.
    setMark(l, "c");
    CHECK(lessons(l) == std::vector<std::string>{"hub", "p", "a"});
    // A place frees: c is pulled into it, ahead of b, which SEL.17 ranks first among the rest.
    pass(l, "hub");
    CHECK(lessons(l) == std::vector<std::string>{"p", "a", "c"});
    // Taken off, it pulls nothing; the menu keeps what it offered (SEL.22).
    setMark(l, "c", false);
    CHECK(lessons(l) == std::vector<std::string>{"p", "a", "c"});
}

TEST_CASE("SEL.28, SEL.7: gravity never skips the frontier or the 24-hour hold; a learned mark pulls nothing")
{
    Learner l({{"seed", 7}}, gravityPack());
    l.place();
    setMark(l, "t"); // beyond the frontier: its ancestor p is pulled, never t itself
    CHECK(l.task("lesson", "t").is_null());
    pass(l, "p");
    pass(l, "hub");
    pass(l, "a");
    // p passed less than 24 hours ago holds t back, and hub holds h1-h3: only b and c are left.
    CHECK(lessons(l) == std::vector<std::string>{"b", "c"});
    // A day later, with the reviews come due done, t is pulled ahead of h1, which SEL.17 ranks first.
    l.now += 1.01;
    for (int guard = 0; guard < 10; ++guard) {
        const json review = l.task("review");
        if (review.is_null())
            break;
        l.begin(review);
        l.finish();
        l.proceed();
    }
    const std::vector<std::string> now = lessons(l);
    const auto at = [&](const std::string &topic) { return std::find(now.begin(), now.end(), topic) - now.begin(); };
    REQUIRE(at("t") < std::ptrdiff_t(now.size()));
    CHECK(at("t") < at("h1"));
    // Once t is learned its mark stays, and pulls nothing.
    pass(l, "t");
    CHECK(courseRow(l.rt.status(l.now), "test.gravity")["gravity"] == json{"t"});
}

TEST_CASE("SEL.25: two learners with the same results and the same gravity marks get the same menu")
{
    Learner one({{"seed", 7}}, gravityPack()), two({{"seed", 7}}, gravityPack()), three({{"seed", 7}}, gravityPack());
    for (Learner *l : {&one, &two, &three}) {
        l->place();
        setMark(*l, l == &three ? "h1" : "c");
        pass(*l, "hub");
    }
    CHECK(one.rt.menu(one.now) == two.rt.menu(two.now));
    CHECK(lessons(one) == std::vector<std::string>{"p", "a", "c"});
    // A different mark is a different menu: h1 is held back a day (SEL.7), so b fills the place.
    CHECK(lessons(three) == std::vector<std::string>{"p", "a", "b"});
}
