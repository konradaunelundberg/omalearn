// Whole study sessions driven through the runtime's JSON boundary, on the fixture course.
#include "doctest.h"
#include "fixture.h"

#include <omalearn/learner.h>
#include <omalearn/runtime.h>

#include <set>

using nlohmann::json;
using omalearn::QUIZ_QUESTION_MINUTES;
using omalearn::Runtime;

namespace {

/** A learner at a front end: shows screens, answers, and keeps the record. */
struct Learner
{
    json pack;
    Runtime rt;
    double now = 100;
    std::vector<std::string> record;
    json screen;
    int questions = 0;

    explicit Learner(json learner = {{"seed", 7}}, json course = fixture::pack())
        : pack(std::move(course)), rt(pack, learner)
    {
        screen = rt.screen(now);
    }

    json keep(json s)
    {
        for (std::string &line : rt.takeEvents())
            record.push_back(line);
        screen = s;
        return s;
    }
    json begin(const json &task) { return keep(rt.begin(task, now)); }
    json answer(const json &input) { now += 20.0 / 86400; return keep(rt.answer(input, now)); }
    json proceed() { return keep(rt.proceed(now)); }

    const json &item(const std::string &id) const
    {
        for (const json &t : pack["topics"])
            for (const json &kp : t["knowledgePoints"])
                for (const json &i : kp["items"])
                    if (i["id"] == id)
                        return i;
        throw std::runtime_error("no item " + id);
    }

    /** The right answer to the question on screen (or a wrong one). */
    json input(bool right, const char *confidence = "sure") const
    {
        const json &shown = screen["item"];
        const json &i = item(shown["id"]);
        json a;
        const std::string kind = i["kind"];
        if (kind == "choice") {
            // The options are shuffled on screen: find the right ones by their text.
            const json correct = i["correct"].is_array() ? i["correct"] : json::array({i["correct"]});
            json picks = json::array();
            for (size_t k = 0; k < shown["options"].size(); ++k) {
                bool good = false;
                for (const json &c : correct)
                    good = good || shown["options"][k] == i["options"][c.get<size_t>()];
                if (good == right)
                    picks.push_back(int(k));
            }
            a = correct.size() > 1 && right ? picks : picks[0];
        } else if (kind == "text")
            a = right ? i["accept"][0].get<std::string>() : "no idea";
        else if (kind == "number")
            a = right ? i["value"].dump() : "999";
        else
            a = right ? i["answer"].get<std::string>() : "something";
        json in = {{"answer", a}};
        if (screen["kind"] != "placement-question")
            in["confidence"] = confidence;
        return in;
    }

    /** Answers until the task's summary, right except for the questions listed as misses. */
    void finish(std::vector<int> misses = {})
    {
        for (int guard = 0; guard < 100 && screen["kind"] != "summary"; ++guard) {
            const std::string kind = screen["kind"];
            if (kind == "question" || kind == "quiz-question") {
                const bool miss = std::find(misses.begin(), misses.end(), questions) != misses.end();
                ++questions;
                answer(input(!miss));
            } else if (kind == "selfrate")
                answer({{"rating", "good"}});
            else
                proceed();
        }
        REQUIRE(screen["kind"] == "summary");
    }

    /** The topic the question on screen belongs to. */
    std::string topicOfItem() const
    {
        for (const json &t : pack["topics"])
            for (const json &kp : t["knowledgePoints"])
                for (const json &i : kp["items"])
                    if (i["id"] == screen["item"]["id"])
                        return t["id"];
        throw std::runtime_error("no item on screen");
    }

    json topicStatus(const std::string &id) const
    {
        const json status = rt.status(now);
        for (const json &t : status["topics"])
            if (t["id"] == id)
                return t;
        throw std::runtime_error("no topic " + id);
    }

    json task(const std::string &kind, const std::string &topic = "") const
    {
        for (const json &t : rt.menu(now))
            if (t["kind"] == kind && (topic.empty() || t.value("topic", "") == topic))
                return t;
        return nullptr;
    }

    void learn(const std::string &topic)
    {
        const json t = task("lesson", topic);
        REQUIRE(!t.is_null());
        begin(t);
        finish();
        CHECK(screen["passed"] == true);
        proceed();
    }
};

std::vector<std::string> events(const Learner &l, const std::string &type)
{
    std::vector<std::string> out;
    for (const std::string &line : l.record)
        if (line.find("\"type\":\"" + type + "\"") != std::string::npos)
            out.push_back(line);
    return out;
}

} // namespace

TEST_CASE("runtime: before enrolling the menu offers placement or the beginning")
{
    Learner l;
    REQUIRE(l.screen["kind"] == "menu");
    CHECK(l.screen["tasks"].size() == 2);
    CHECK(l.rt.status(l.now)["enrolled"] == false);
    CHECK_THROWS(l.begin({{"kind", "lesson"}, {"topic", "primaries"}}));
}

TEST_CASE("runtime: a lesson with a miss")
{
    Learner l;
    l.begin({{"kind", "start"}});
    REQUIRE(l.record.size() == 2);
    CHECK(l.record[0] == R"({"record":"omalearn","version":1})");
    const json lesson = l.task("lesson", "primaries");
    REQUIRE(!lesson.is_null());
    CHECK(lesson["minutes"].get<double>() > 0);
    CHECK(lesson["topicTitle"] == "Primary colours");

    l.begin(lesson);
    CHECK(l.screen["kind"] == "lesson-intro");
    CHECK(l.screen["intro"].get<std::string>().find("primary") != std::string::npos);
    l.proceed();
    REQUIRE(l.screen["kind"] == "example");
    CHECK(l.screen["example"]["answer"] == "No.");
    l.proceed();
    REQUIRE(l.screen["kind"] == "question");
    CHECK(l.screen["canShowExample"] == true);

    // Confidence is asked for before the answer counts.
    json noConfidence = l.input(true);
    noConfidence.erase("confidence");
    l.answer(noConfidence);
    CHECK(l.screen["kind"] == "question");
    CHECK(l.screen.contains("issue"));

    // A miss: feedback with the full solution, and the lesson asks more.
    l.answer(l.input(false));
    REQUIRE(l.screen["kind"] == "feedback");
    CHECK(l.screen["correct"] == false);
    CHECK(!l.screen["solution"].get<std::string>().empty());
    CHECK(!l.screen["expected"].get<std::string>().empty());
    l.questions = 1;
    l.finish();
    CHECK(l.screen["passed"] == true);
    CHECK(l.screen["xp"] == 3);
    CHECK(l.questions > 2);
    CHECK(events(l, "answered").size() == size_t(l.questions));
    CHECK(events(l, "finished").size() == 1);
    l.proceed();
    CHECK(l.screen["kind"] == "menu");

    const json status = l.rt.status(l.now);
    CHECK(status["learned"] == 1);
    CHECK(status["xp"]["total"] == 3);
    CHECK(status["topics"][0]["state"] == "learned");
    CHECK(status["topics"][1]["state"] == "not-started");
    CHECK(status["calibration"]["sure"]["answers"] == l.questions);
    CHECK(status["calibration"]["sure"]["wrong"] == 1);
    CHECK(status["calibration"]["sureWrongRate"].get<double>() == doctest::Approx(1.0 / l.questions));
}

TEST_CASE("runtime: an unreadable answer is not marked; decimal commas in Norwegian")
{
    auto files = fixture::package();
    files["course.yaml"].replace(files["course.yaml"].find("language: en"), 12, "language: nb");
    files["topics/primaries.yaml"].replace(files["topics/primaries.yaml"].find("value: 3"), 8, "value: 2.5");
    Runtime rt(omalearn::buildPack(files), {{"seed", 1}});
    rt.begin({{"kind", "start"}}, 1);
    json s = rt.begin({{"kind", "lesson"}, {"topic", "primaries"}}, 1);
    for (int guard = 0; guard < 20 && !(s["kind"] == "question" && s["item"]["kind"] == "number"); ++guard)
        s = s["kind"] == "question" ? rt.answer({{"dontKnow", true}}, 1) : rt.proceed(1);
    REQUIRE(s["item"]["kind"] == "number");
    CHECK(s["item"]["decimalMark"] == ",");
    s = rt.answer({{"answer", "2.5"}, {"confidence", "sure"}}, 1);
    CHECK(s["kind"] == "question");
    CHECK(s["issue"].get<std::string>().find("comma") != std::string::npos);
    s = rt.answer({{"answer", "2,5"}, {"confidence", "sure"}}, 1);
    CHECK(s["kind"] == "feedback");
    CHECK(s["correct"] == true);
    CHECK(s["expected"] == "2,5");
}

TEST_CASE("runtime: a format-1 misconception note is never shown (CONT.40)")
{
    Learner l;
    l.begin({{"kind", "start"}});
    l.learn("primaries");
    l.learn("secondaries");
    l.begin(l.task("lesson", "mixing"));
    // Items come in the authored order: m1 and m2 are self-rated; a miss on m1 brings m3.
    for (int guard = 0; guard < 20 && !(l.screen["kind"] == "question" && l.screen["item"]["id"] == "m3"); ++guard) {
        if (l.screen["kind"] == "question")
            l.answer(l.input(true));
        else if (l.screen["kind"] == "selfrate")
            l.answer({{"rating", l.screen["item"]["id"] == "m1" ? "again" : "good"}});
        else
            l.proceed();
    }
    REQUIRE(l.screen["item"]["id"] == "m3");
    const json &options = l.screen["item"]["options"];
    int green = 0;
    for (size_t k = 0; k < options.size(); ++k)
        if (options[k] == "Green")
            green = int(k);
    l.answer({{"answer", green}, {"confidence", "unsure"}});
    CHECK(l.screen["correct"] == false);
    // CONT.40: the solution is the feedback for every answer; the authored note is dropped.
    CHECK(!l.screen.contains("misconception"));
    CHECK(l.screen.dump().find("Green needs blue.") == std::string::npos);
    CHECK(events(l, "answered").back().find("misconception") == std::string::npos);
}

TEST_CASE("runtime: the right option is not always in the same place (CONT.25)")
{
    // CONT.25: over many learners the right option of the first choice question shows in every position.
    std::set<size_t> places;
    for (int seed = 1; seed <= 40; ++seed) {
        Learner l({{"seed", seed}});
        l.begin({{"kind", "start"}});
        l.begin(l.task("lesson", "primaries"));
        for (int guard = 0; guard < 20 && !(l.screen["kind"] == "question" && l.screen["item"].contains("options")); ++guard)
            if (l.screen["kind"] == "question")
                l.answer(l.input(true));
            else
                l.proceed();
        REQUIRE(l.screen["item"].contains("options"));
        const json &item = l.item(l.screen["item"]["id"]);
        const json &correct = item["correct"].is_array() ? item["correct"][0] : item["correct"]; // format 1 keeps a list
        const json &right = item["options"][correct.get<size_t>()];
        const json &shown = l.screen["item"]["options"];
        for (size_t k = 0; k < shown.size(); ++k)
            if (shown[k] == right)
                places.insert(k);
    }
    CHECK(places.size() == 3);
}

TEST_CASE("runtime: a self-rated answer and a second opinion")
{
    Learner l;
    l.begin({{"kind", "start"}});
    l.learn("primaries");
    l.learn("secondaries");
    l.begin(l.task("lesson", "mixing"));
    const size_t before = events(l, "answered").size();
    while (l.screen["kind"] != "question")
        l.proceed();
    REQUIRE(l.screen["item"]["kind"] == "selfrated");
    const std::string first = l.screen["item"]["id"];
    l.answer({{"answer", "Some colours."}, {"confidence", "sure"}});
    REQUIRE(l.screen["kind"] == "selfrate");
    CHECK(l.screen["response"] == "Some colours.");
    CHECK(l.screen["rubric"].size() == 2);
    l.answer({{"rating", "easy"}});
    REQUIRE(l.screen["kind"] == "feedback");
    CHECK(l.screen["correct"] == true);
    CHECK(events(l, "answered").size() == before); // not counted until the learner moves on

    // One step apart: the learner's rating stands. Two or more: the opinion is used.
    l.keep(l.rt.secondOpinion({{"item", first}, {"rating", "good"}}, l.now));
    CHECK(l.screen["rating"] == "easy");
    CHECK(l.screen["secondOpinion"]["used"] == false);
    l.keep(l.rt.secondOpinion({{"item", first}, {"rating", "again"}, {"reason", "names no colours"}}, l.now));
    CHECK(l.screen["rating"] == "again");
    CHECK(l.screen["correct"] == false);
    CHECK(l.screen["secondOpinion"]["used"] == true);
    CHECK(l.screen["secondOpinion"]["reason"] == "names no colours");
    CHECK(l.screen["canKeep"] == true);
    l.proceed();
    std::string line = events(l, "answered").back();
    CHECK(line.find("\"rating\":\"again\"") != std::string::npos);
    CHECK(line.find("\"correct\":false") != std::string::npos);
    CHECK(line.find("\"kept\":false") != std::string::npos);

    // The next self-rated answer: the learner keeps their rating.
    while (!(l.screen["kind"] == "question" && l.screen["item"]["kind"] == "selfrated"))
        l.screen["kind"] == "question" ? l.answer(l.input(true)) : l.proceed();
    const std::string second = l.screen["item"]["id"];
    CHECK(second != first);
    l.answer({{"answer", "Yellow and blue."}, {"confidence", "sure"}});
    l.answer({{"rating", "good"}});
    l.keep(l.rt.secondOpinion({{"item", second}, {"rating", "again"}}, l.now));
    CHECK(l.screen["correct"] == false);
    l.answer({{"keep", true}});
    CHECK(l.screen["rating"] == "good");
    CHECK(l.screen["correct"] == true);
    CHECK(l.screen["canKeep"] == false);
    l.proceed();
    line = events(l, "answered").back();
    CHECK(line.find("\"kept\":true") != std::string::npos);
    CHECK(line.find("\"rating\":\"good\"") != std::string::npos);
}

TEST_CASE("runtime: a review days later")
{
    Learner l;
    l.begin({{"kind", "start"}});
    l.learn("primaries");
    json review;
    for (int day = 1; day <= 120 && review.is_null(); ++day) {
        l.now = 100 + day;
        review = l.task("review", "primaries");
    }
    REQUIRE(!review.is_null());
    const double dueBefore = l.rt.status(l.now)["topics"][0]["dueAt"];
    // The status shows it due on the day the planner first offers it.
    CHECK(dueBefore <= l.now);
    CHECK(dueBefore > l.now - 1);
    l.begin(review);
    CHECK(l.screen["kind"] == "question"); // no instruction in a review
    l.finish();
    CHECK(l.screen["passed"] == true);
    CHECK(l.screen["xp"] == 4); // round(3.5)
    l.proceed();
    CHECK(l.rt.status(l.now)["topics"][0]["dueAt"].get<double>() > dueBefore);
}

TEST_CASE("runtime: a quiz gives no feedback until it is over")
{
    Learner l;
    l.begin({{"kind", "start"}});
    l.learn("primaries");
    CHECK(l.task("quiz").is_null()); // one topic is not enough for a quiz
    l.learn("secondaries");
    const json quiz = l.task("quiz");
    REQUIRE(!quiz.is_null());
    CHECK(quiz["questions"] == 2); // a label can be built from the kind and the count
    l.begin(quiz);
    REQUIRE(l.screen["kind"] == "quiz-question");
    CHECK(l.screen["task"]["questions"] == 2);
    l.answer(l.input(false));
    CHECK(l.screen["kind"] == "quiz-question");
    l.answer(l.input(true));
    REQUIRE(l.screen["kind"] == "summary");
    CHECK(l.screen["score"] == 1);
    CHECK(l.screen["timeUp"] == false);
    CHECK(l.screen["questions"].size() == 2);
    CHECK(!l.screen["questions"][0]["solution"].get<std::string>().empty());
    CHECK(l.screen["xp"] == 2); // round(1 right * QUIZ_QUESTION_MINUTES)
    CHECK(quiz["minutes"] == 2 * QUIZ_QUESTION_MINUTES); // the time limit and the menu agree
    CHECK(events(l, "finished").back().find("\"kind\":\"quiz\"") != std::string::npos);

    SUBCASE("time runs out")
    {
        l.proceed();
        l.begin(l.task("quiz"));
        l.answer(l.input(true));
        l.now += 1; // a day later
        l.answer(l.input(true));
        REQUIRE(l.screen["kind"] == "summary");
        CHECK(l.screen["timeUp"] == true);
        CHECK(l.screen["score"] == 1);
    }
}

TEST_CASE("runtime: placement")
{
    SUBCASE("a learner who knows it all")
    {
        Learner l({{"seed", 3}, {"level", 0}});
        l.begin({{"kind", "placement"}});
        int asked = 0, selfrated = 0;
        while (l.screen["kind"] == "placement-question" && asked < 20) {
            // Checkable items first; a self-rated one only once the topic has no other left.
            if (l.screen["item"]["kind"] == "selfrated") {
                // The learner rates against the model answer, as on a selfrate screen.
                ++selfrated;
                CHECK(!l.screen["answer"].get<std::string>().empty());
                CHECK(l.screen["rubric"].size() == 2);
            } else {
                CHECK(!l.screen.contains("answer"));
            }
            l.answer(l.screen["item"]["kind"] == "selfrated" ? json{{"rating", "good"}} : l.input(true));
            ++asked;
        }
        REQUIRE(l.screen["kind"] == "placed");
        CHECK(asked >= 1);
        CHECK(selfrated >= 1);
        CHECK(l.screen["learned"].get<int>() >= 2);
        CHECK(events(l, "placement-answered").size() == size_t(asked));
        l.proceed();
        CHECK(l.screen["kind"] == "menu");
        CHECK(l.rt.status(l.now)["placing"] == false);
    }
    SUBCASE("a learner who knows nothing, and stopping early")
    {
        Learner l({{"seed", 3}});
        l.begin({{"kind", "placement"}});
        REQUIRE(l.screen["kind"] == "placement-question");
        l.answer({{"dontKnow", true}});
        if (l.screen["kind"] == "placement-question")
            l.answer({{"stop", true}});
        REQUIRE(l.screen["kind"] == "placed");
        CHECK(l.screen["learned"] == 0);
        l.proceed();
        CHECK(!l.task("lesson", "primaries").is_null());
    }
    SUBCASE("an unfinished placement is resumed from the menu")
    {
        Learner l({{"seed", 3}});
        l.begin({{"kind", "placement"}});
        Runtime again(l.pack);
        again.replay(l.record, l.now);
        const json menu = again.menu(l.now);
        REQUIRE(menu.size() == 1);
        CHECK(menu[0]["kind"] == "placement");
        CHECK(again.begin(menu[0], l.now)["kind"] == "placement-question");
    }
}

TEST_CASE("runtime: replaying the record gives the same learner")
{
    Learner l({{"seed", 11}, {"level", 0}});
    l.begin({{"kind", "placement"}});
    l.answer({{"dontKnow", true}});
    while (l.screen["kind"] == "placement-question")
        l.answer({{"dontKnow", true}});
    l.proceed();
    l.learn("primaries");
    l.begin(l.task("lesson", "secondaries"));
    l.finish({0, 1});
    l.proceed();
    l.now += 9;
    for (const json &t : l.rt.menu(l.now))
        if (t["kind"] == "review" || t["kind"] == "lesson") {
            l.begin(t);
            l.finish({1});
            l.proceed();
            break;
        }
    l.now += 2;
    const json live = l.rt.status(l.now);

    Runtime again(l.pack, {{"seed", 999}}); // the record's seed counts, not this one
    CHECK(again.replay(l.record, l.now) == live);
    CHECK(again.menu(l.now) == l.rt.menu(l.now));
    CHECK(again.takeEvents().empty());

    // Picks up where the record ends: no second header.
    const json next = again.menu(l.now)[0];
    again.begin(next, l.now);
    for (const std::string &line : again.takeEvents())
        CHECK(line.find("\"record\"") == std::string::npos);

    // Blank lines are skipped, also before the header.
    std::vector<std::string> blank = l.record;
    blank.insert(blank.begin(), "");
    blank.insert(blank.begin() + 3, "   ");
    Runtime third(l.pack);
    CHECK(third.replay(blank, l.now) == live);

    // A bad record is refused.
    std::vector<std::string> bad = l.record;
    bad[0] = R"({"record":"omalearn","version":99})";
    CHECK_THROWS(again.replay(bad, l.now));
    bad = l.record;
    bad.push_back("not json");
    CHECK_THROWS(again.replay(bad, l.now));
}

TEST_CASE("runtime: the open task survives a restart")
{
    Learner l;
    l.begin({{"kind", "start"}});
    l.begin(l.task("lesson", "primaries"));
    l.proceed();
    l.proceed();
    l.answer(l.input(true));
    l.proceed();
    REQUIRE(l.screen["kind"] == "question");
    const json saved = l.rt.active();
    CHECK(saved["contentVersion"] == l.pack["contentVersion"]);

    Runtime again(l.pack);
    again.replay(l.record, l.now);
    CHECK(again.resume(saved, l.now) == l.screen);

    // A task saved under other content is dropped.
    json stale = saved;
    stale["contentVersion"] = "old";
    Runtime third(l.pack);
    third.replay(l.record, l.now);
    CHECK(third.resume(stale, l.now)["kind"] == "menu");
}

TEST_CASE("runtime: graph")
{
    Learner l;
    const json g = l.rt.graph();
    CHECK(g["topics"].size() == 3);
    CHECK(g["links"].size() == 3);
    // A bare prerequisite has the default encompassing weight.
    CHECK(g["links"][0] == json{{"from", "primaries"}, {"to", "secondaries"}, {"weight", omalearn::DEFAULT_PREREQUISITE_WEIGHT}});
}

TEST_CASE("runtime: topic states")
{
    Learner l;
    const auto state = [&](const std::string &id) {
        std::string graphState, statusState;
        const json graph = l.rt.graph(), status = l.rt.status(l.now);
        for (const json &t : graph["topics"])
            if (t["id"] == id)
                graphState = t["state"];
        for (const json &t : status["topics"])
            if (t["id"] == id)
                statusState = t["state"];
        CHECK(graphState == statusState);
        return graphState;
    };
    l.begin({{"kind", "start"}});
    CHECK(state("primaries") == "not-started");

    l.begin(l.task("lesson", "primaries"));
    CHECK(state("primaries") == "in-progress"); // begun
    l.finish();
    l.proceed();
    CHECK(state("primaries") == "learned");

    l.begin(l.task("lesson", "secondaries"));
    l.finish({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19});
    CHECK(l.screen["passed"] == false);
    l.proceed();
    CHECK(state("secondaries") == "in-progress"); // failed, not yet passed

    // Study a little every day, best task first, until primaries has lasted.
    const double start = l.now;
    for (int day = 1; day <= 400 && state("primaries") != "mastered"; ++day) {
        l.now = start + day;
        const json menu = l.rt.menu(l.now);
        if (menu.empty())
            continue;
        l.begin(menu[0]);
        l.finish();
        l.proceed();
    }
    CHECK(state("primaries") == "mastered");
}

namespace {

/** Items of `topic` in the fixture course. */
std::vector<std::string> topicItems(const json &pack, const std::string &topic)
{
    std::vector<std::string> out;
    for (const json &t : pack["topics"])
        if (t["id"] == topic)
            for (const json &kp : t["knowledgePoints"])
                for (const json &i : kp["items"])
                    out.push_back(i["id"]);
    return out;
}

/** No item twice in a row, and none again while its topic has items not yet shown. */
void checkNoRepeats(const json &pack, const std::vector<std::pair<std::string, std::string>> &shown)
{
    for (size_t k = 1; k < shown.size(); ++k) {
        CHECK(shown[k].second != shown[k - 1].second);
        bool before = false;
        for (size_t j = 0; j < k; ++j)
            before = before || shown[j].second == shown[k].second;
        if (!before)
            continue;
        for (const std::string &id : topicItems(pack, shown[k].first)) {
            bool used = false;
            for (size_t j = 0; j < k; ++j)
                used = used || shown[j].second == id;
            INFO("item ", shown[k].second, " repeated while ", id, " was unused");
            CHECK(used);
        }
    }
}

std::string topicOfItem(const json &pack, const std::string &item)
{
    for (const json &t : pack["topics"])
        for (const std::string &id : topicItems(pack, t["id"]))
            if (id == item)
                return t["id"];
    return "";
}

} // namespace

TEST_CASE("runtime: items do not repeat within a placement, review or quiz")
{
    for (int seed = 1; seed <= 25; ++seed) {
        INFO("seed ", seed);
        {
            Learner l({{"seed", seed}, {"level", 0}});
            l.begin({{"kind", "placement"}});
            std::vector<std::pair<std::string, std::string>> shown;
            for (int n = 0; l.screen["kind"] == "placement-question" && n < 40; ++n) {
                const std::string id = l.screen["item"]["id"];
                shown.push_back({topicOfItem(l.pack, id), id});
                if (l.screen["item"]["kind"] == "selfrated")
                    l.answer({{"rating", n % 2 ? "good" : "again"}});
                else
                    l.answer(n % 3 == 1 ? json{{"dontKnow", true}} : l.input(n % 2 == 0));
            }
            checkNoRepeats(l.pack, shown);
        }
        {
            Learner l({{"seed", seed}});
            l.begin({{"kind", "start"}});
            l.learn("primaries");
            l.learn("secondaries");
            for (int round = 0; round < 6; ++round) {
                l.now += 5;
                json task = l.task("review");
                if (task.is_null())
                    task = l.task("quiz");
                if (task.is_null())
                    continue;
                l.begin(task);
                std::vector<std::pair<std::string, std::string>> shown;
                for (int n = 0; l.screen["kind"] != "summary" && n < 60; ++n) {
                    const std::string kind = l.screen["kind"];
                    if (kind == "question" || kind == "quiz-question") {
                        const std::string id = l.screen["item"]["id"];
                        shown.push_back({topicOfItem(l.pack, id), id});
                        l.answer(l.input(n % 3 != 2));
                    } else
                        l.proceed();
                }
                checkNoRepeats(l.pack, shown);
                l.proceed();
            }
        }
    }
}

TEST_CASE("runtime: confusable and encompassing topics (tests/fixtures/contrast)")
{
    Learner l({{"seed", 5}}, fixture::contrastPack());
    l.begin({{"kind", "start"}});
    l.learn("area");
    l.learn("perimeter");

    // An encompassing topic's lesson counts as practice of what it encompasses.
    l.now += 3;
    const double perimeterDue = l.topicStatus("perimeter")["dueAt"];
    l.learn("squares");
    CHECK(l.topicStatus("perimeter")["dueAt"].get<double>() > perimeterDue);

    // In time a review of one confusable topic mixes in the other.
    json review;
    for (int day = 1; day <= 200 && review.is_null(); ++day) {
        l.now += 1;
        for (const json &t : l.rt.menu(l.now))
            if (t["kind"] == "review" && t.contains("mixWith"))
                review = t;
    }
    REQUIRE(!review.is_null());
    const std::string own = review["topic"], mate = review["mixWith"];
    CHECK((own == "area" ? mate == "perimeter" : own == "perimeter" && mate == "area"));
    CHECK(review["mixWithTitle"] == l.topicStatus(mate)["title"]);

    // Right on the topic's own questions, wrong on every one of the partner's.
    l.begin(review);
    std::set<std::string> asked;
    for (int guard = 0; guard < 40 && l.screen["kind"] != "summary"; ++guard) {
        if (l.screen["kind"] == "question") {
            const std::string topic = l.topicOfItem();
            asked.insert(topic);
            l.answer(l.input(topic == own));
        } else
            l.proceed();
    }
    REQUIRE(l.screen["kind"] == "summary");
    CHECK(asked.size() == 2);
    // The review is judged on its own topic; the partner's misses count against the partner.
    CHECK(l.screen["passed"] == true);
    const std::string finished = events(l, "finished").back();
    CHECK(finished.find("\"mixedPassed\":false") != std::string::npos);
    l.proceed();
    CHECK(l.topicStatus(mate)["dueAt"].get<double>() < l.now + 2); // lapsed: due again soon

    // Replaying the record gives the same learner.
    Runtime again(l.pack);
    CHECK(again.replay(l.record, l.now) == l.rt.status(l.now));
}

TEST_CASE("runtime: confidence grades a review and owes a re-test after a confident error")
{
    Learner l;
    l.begin({{"kind", "start"}});
    l.learn("primaries");
    json review;
    for (int day = 1; day <= 120 && review.is_null(); ++day) {
        l.now = 100 + day;
        review = l.task("review", "primaries");
    }
    REQUIRE(!review.is_null());
    l.begin(review);
    // A confident miss, then right answers given unsure: the review passes, as hard.
    l.answer(l.input(false, "sure"));
    while (l.screen["kind"] != "summary") {
        if (l.screen["kind"] == "question")
            l.answer(l.input(true, "unsure"));
        else
            l.proceed();
    }
    CHECK(l.screen["passed"] == true);
    l.proceed();
    const std::vector<std::string> finished = events(l, "finished");
    REQUIRE(!finished.empty());
    const json outcome = json::parse(finished.back())["outcome"];
    CHECK(outcome["grade"] == omalearn::GRADE::hard);
    CHECK(outcome["sureMisses"] == json::array({"primaries"}));

    // Every answer logs the engine's prediction, and the status scores it (log-loss, Brier).
    for (const std::string &line : events(l, "answered")) {
        const double p = json::parse(line)["predicted"];
        CHECK(p > 0);
        CHECK(p < 1);
    }
    const json prediction = l.rt.status(l.now)["prediction"];
    int scored = 0;
    for (const std::string &line : events(l, "answered"))
        scored += json::parse(line)["task"] == "review";
    CHECK(prediction["answers"] == scored);
    CHECK(prediction["logLoss"].get<double>() > 0);
    CHECK(prediction["brier"].get<double>() > 0);

    // The record replays to the same learner, the re-test included.
    Runtime again(l.pack);
    CHECK(again.replay(l.record, l.now) == l.rt.status(l.now));
    CHECK(again.menu(l.now + 1) == l.rt.menu(l.now + 1));
}

TEST_CASE("runtime: a mixed review shuffles due topics and credits each on its own")
{
    Learner l;
    l.begin({{"kind", "start"}});
    l.learn("primaries");
    l.learn("secondaries");
    json mixed;
    for (int day = 1; day <= 200 && mixed.is_null(); ++day) {
        l.now = 100 + day;
        for (const json &t : l.rt.menu(l.now))
            if (t["kind"] == "review" && t.contains("topics"))
                mixed = t;
    }
    REQUIRE(!mixed.is_null());
    CHECK(mixed["topics"].size() == 2);
    CHECK(mixed["topicTitles"].size() == 2);
    l.begin(mixed);
    REQUIRE(l.screen["kind"] == "question");
    CHECK(l.screen["task"]["topics"] == mixed["topics"]);
    CHECK(!l.screen["task"].contains("topic")); // which topic a question tests is not shown

    // Questions come from both topics, and the open task survives a restart.
    std::set<std::string> asked{l.topicOfItem()};
    l.answer(l.input(true));
    l.proceed();
    const json saved = l.rt.active();
    Runtime again(l.pack);
    again.replay(l.record, l.now);
    CHECK(again.resume(saved, l.now) == l.screen);
    // Miss every question on the first topic asked; the other passes.
    const std::string missed = l.topicOfItem();
    while (l.screen["kind"] != "summary") {
        if (l.screen["kind"] == "question") {
            asked.insert(l.topicOfItem());
            l.answer(l.input(l.topicOfItem() != missed));
        } else
            l.proceed();
    }
    CHECK(asked.size() == 2);
    CHECK(l.screen["passed"] == false);
    REQUIRE(l.screen["results"].size() == 2);
    for (const json &r : l.screen["results"])
        CHECK(r["passed"] == (r["topic"] != missed));
    l.proceed();

    // One finished event per topic, and the record replays.
    int finished = 0;
    for (const std::string &line : events(l, "finished"))
        finished += json::parse(line)["outcome"]["kind"] == "review";
    CHECK(finished == 2);
    Runtime third(l.pack);
    CHECK(third.replay(l.record, l.now) == l.rt.status(l.now));
}

TEST_CASE("runtime: a version-1 record from the fixture course keeps replaying")
{
    // tests/fixtures/records/v1-colours.jsonl, as the runtime wrote it; the reducer reads it too
    // (method_record_tests.cpp).
    std::vector<std::string> lines;
    std::istringstream in(fixture::read(std::filesystem::path(FIXTURE_DIR).parent_path() / "records" / "v1-colours.jsonl"));
    for (std::string line; std::getline(in, line);)
        lines.push_back(line);
    REQUIRE(lines.front() == R"({"record":"omalearn","version":1})");
    Runtime rt(fixture::pack());
    const json status = rt.replay(lines, 130);
    CHECK(status["enrolled"] == true);
    CHECK(status["placing"] == false);
    CHECK(status["xp"]["total"] == 61); // the sum of the record's xp
}
