// Conformance tests for multistep tasks (multistep.h, the learner reducer and the runtime):
// when one is due and offered, how its run goes, what its answers do and what counts as done.
// Each case names the statements it checks.
#include "doctest.h"
#include "fixture.h"
#include "method_support.h"

#include <omalearn/multistep.h>
#include <omalearn/profile.h>
#include <omalearn/runtime.h>

#include <algorithm>
#include <string>
#include <vector>

using namespace omalearn;
using namespace method;
using nlohmann::json;

namespace {

const std::vector<MultistepDef> DEFS = {{{0, 1}, false}, {{0, 1, 2}, true}};
const std::vector<bool> ALL = {true, true, true};

json multistepPack() { return buildPack(fixture::package(MULTISTEP_FIXTURE_DIR)); }

/** Whether two speed states hold the same topic records and overall accuracies. */
bool sameAccuracies(const SpeedState &a, const SpeedState &b)
{
    const auto same = [](const Accuracy &x, const Accuracy &y) {
        return x.assessment == doctest::Approx(y.assessment) && x.practice == doctest::Approx(y.practice);
    };
    if (a.topics.size() != b.topics.size() || !same(a.overall, b.overall))
        return false;
    for (size_t t = 0; t < a.topics.size(); ++t)
        if (a.topics[t].has_value() != b.topics[t].has_value() || (a.topics[t] && !same(*a.topics[t], *b.topics[t])))
            return false;
    return true;
}

} // namespace

TEST_CASE("CONT.35, XP.23: a multistep is due after 100 XP since the last one was added, the clock starting again")
{
    MultistepState s = newMultistepState(2);
    countMultistepXp(s, 99);
    countMultistepXp(s, -10); // XP.23: a penalty does not count
    CHECK(s.clockXp == 99);
    CHECK_FALSE(addDueMultistep(DEFS, s, ALL));
    countMultistepXp(s, 1);
    REQUIRE(addDueMultistep(DEFS, s, ALL));
    CHECK(s.current->multistep == 0); // CONT.35: the first in course order
    CHECK_FALSE(s.current->started);
    CHECK(s.clockXp == 0);
}

TEST_CASE("CONT.35, CONT.50: only a multistep whose linked topics are all learned is added; the clock waits")
{
    MultistepState s = newMultistepState(2);
    countMultistepXp(s, 150);
    CHECK_FALSE(addDueMultistep(DEFS, s, {true, false, false}));
    CHECK(s.clockXp == 150);
    CHECK(addDueMultistep(DEFS, s, {true, true, false}));
    CHECK(s.current->multistep == 0);
}

TEST_CASE("CONT.43: one multistep at a time; it stays on the menu until finished")
{
    MultistepState s = newMultistepState(2);
    countMultistepXp(s, 100);
    REQUIRE(addDueMultistep(DEFS, s, ALL));
    countMultistepXp(s, 300);
    CHECK_FALSE(addDueMultistep(DEFS, s, ALL));
    CHECK_FALSE(addRequiredWhenIdle(DEFS, s, ALL));
    CHECK(s.current->multistep == 0);
    // CONT.44: answers count only once it is begun, and no more than it has questions.
    CHECK_FALSE(answerMultistep(DEFS, s, {true, 30, 1}));
    startMultistep(s);
    CHECK(answerMultistep(DEFS, s, {true, 30, 1}));
    CHECK_FALSE(multistepComplete(DEFS, s));
    CHECK(answerMultistep(DEFS, s, {true, 30, 1}));
    CHECK(multistepComplete(DEFS, s));
    CHECK_FALSE(answerMultistep(DEFS, s, {true, 30, 1}));
}

TEST_CASE("CONT.51, SEL.23: with nothing else to offer, a required multistep comes at once, whatever the clock")
{
    MultistepState s = newMultistepState(2);
    CHECK_FALSE(addRequiredWhenIdle(DEFS, s, {true, true, false})); // its topics not all learned
    REQUIRE(addRequiredWhenIdle(DEFS, s, ALL));
    CHECK(s.current->multistep == 1); // the optional one is not offered this way
    CHECK(s.clockXp == 0);
}

TEST_CASE("CONT.46: a multistep passes at 80 percent, the bar of a quiz")
{
    CHECK(multistepPassed(4, 5));
    CHECK_FALSE(multistepPassed(3, 5));
    CHECK(multistepPassed(8, 10));
    CHECK_FALSE(multistepPassed(7, 9));
    CHECK(multistepPassed(13, 13));
}

TEST_CASE("CONT.46, CONT.52, CONT.49: an optional multistep is done either way; a required one only once passed")
{
    MultistepState s = newMultistepState(2);
    auto run = [&](int m, int right) {
        s.current = MultistepRun{m, true, {}};
        for (int i = 0; i < int(DEFS[size_t(m)].topics.size()); i++)
            REQUIRE(answerMultistep(DEFS, s, {i < right, 30, 1}));
        finishMultistep(DEFS, s, multistepPassed(right, int(DEFS[size_t(m)].topics.size())));
    };
    run(0, 0); // CONT.46: failed, and done all the same
    CHECK(s.done[0]);
    CHECK_FALSE(canTakeMultistep(DEFS, s, 0, ALL));
    run(1, 1); // CONT.52: failed, so it comes back as a fresh run
    CHECK_FALSE(s.done[1]);
    CHECK(s.runs[1] == 1);
    CHECK_FALSE(s.current);
    CHECK(canTakeMultistep(DEFS, s, 1, ALL));
    CHECK(requiredMultisteps(DEFS) == 1);
    CHECK(passedRequiredMultisteps(DEFS, s) == 0);
    CHECK(unpassedRequiredQuestions(DEFS, s) == std::vector<int>{3}); // XP.26
    CHECK_FALSE(courseComplete(3, 3, DEFS, s));                       // GRAPH.37
    run(1, 3);
    CHECK(s.done[1]);
    CHECK(s.runs[1] == 2);
    CHECK(passedRequiredMultisteps(DEFS, s) == 1);
    CHECK(unpassedRequiredQuestions(DEFS, s).empty());
    CHECK(courseComplete(3, 3, DEFS, s));
    CHECK_FALSE(courseComplete(2, 3, DEFS, s));
    // CONT.49: a pass is never undone, whatever happens to its topics later.
    CHECK_FALSE(canTakeMultistep(DEFS, s, 1, {false, false, false}));
    CHECK(courseComplete(3, 3, DEFS, s));
}

TEST_CASE("XP.27, XP.26: required multisteps count in progress and in the XP left")
{
    CHECK(courseProgress(3, 3, 0, 1) < 1.0);
    CHECK(courseProgress(3, 3, 1, 1) == doctest::Approx(1.0));
    CHECK(remainingNominalXp({}, {5}) > 0);
    CHECK(remainingNominalXp({}, {}) == 0);
}

TEST_CASE("CONT.45, QUIZ.31-33, PLACE.28-30: each answer is one event on its linked topic; a wrong one takes conditional credit")
{
    const Graph graph = buildGraph({topic("A"), topic("B", {w("A", 1)}), topic("C")});
    const LinkRows weights = effectiveWeights(graph);
    const int A = *graph.find("A"), B = *graph.find("B"), C = *graph.find("C");
    Schedules schedules(3);
    schedules[size_t(A)] = placedSchedule(1, 0);
    schedules[size_t(B)] = placedSchedule(1, 0);
    std::vector<bool> conditional(3, false);
    conditional[size_t(B)] = true;
    const Schedules before = schedules;
    const MultistepDef def{{A, B, C}, false};
    const MultistepResult r = applyMultistepEvents(graph, weights, schedules, conditional, def,
                                                   {{true, 30, 2}, {false, 30, 2.01}, {true, 30, 2.02}},
                                                   [](int) { return 1.0; });
    CHECK(r.right == 2);
    CHECK(r.questions == 3);
    CHECK_FALSE(r.passed);
    CHECK(r.applied == std::vector<int>{A, B}); // QUIZ.33: C has no schedule, so no event
    CHECK(schedules[size_t(A)]->last == doctest::Approx(2.0)); // at its own time
    CHECK(schedules[size_t(A)]->reps > before[size_t(A)]->reps);
    CHECK(r.lostCredit == std::vector<int>{B}); // PLACE.28
    CHECK_FALSE(schedules[size_t(B)]);
    CHECK_FALSE(schedules[size_t(C)]);
}

TEST_CASE("CONT.45, PLACE.30: a right answer makes conditional credit firm")
{
    const Graph graph = buildGraph({topic("A"), topic("B")});
    Schedules schedules(2);
    schedules[0] = placedSchedule(1, 0);
    schedules[1] = placedSchedule(1, 0);
    std::vector<bool> conditional = {true, true};
    applyMultistepEvents(graph, effectiveWeights(graph), schedules, conditional, {{0, 1}, true}, {{true, 30, 1}, {true, 30, 1}},
                         [](int) { return 1.0; });
    CHECK(conditional == std::vector<bool>{false, false});
    CHECK(schedules[0]);
    CHECK(schedules[1]);
}

TEST_CASE("CONT.47, SEL.19, SEL.26, SPEED.7: in the reducer a multistep earns XP as a quiz, knocks out nothing and leaves the review count")
{
    const auto learner = [](std::vector<MultistepDef> defs) {
        Profile p = newProfile(profileCourse(buildGraph({topic("A"), topic("B"), topic("C")}), {0, 1, 2}, {}, defs));
        p.diagnosticDue = false;
        p.schedules[0] = placedSchedule(1, 0);
        p.schedules[1] = placedSchedule(1, 0);
        p.multisteps.clockXp = 100;
        p.reviewsSinceLesson = 2;
        return apply(p, MenuAsked{1});
    };
    Profile s = learner({{{0, 1}, false}});
    const Profile without = learner({});
    REQUIRE(s.multisteps.current);
    const auto has = [&](Offer o) {
        return std::any_of(s.menu.added.begin(), s.menu.added.end(), [&](const MenuTask &t) { return t.offer == o; });
    };
    CHECK(has(Offer::Multistep));
    // SEL.26: an added task that knocks out nothing; the lessons and reviews are as without it.
    CHECK(s.menu.lessons == without.menu.lessons);
    CHECK(s.menu.reviews == without.menu.reviews);
    CHECK(s.menu.added.size() == without.menu.added.size() + 1);
    s = apply(s, MultistepStarted{1});
    s = apply(s, MultistepAnswered{true, 30, 1.01});
    CHECK(s.multisteps.current);
    const size_t awards = s.xp.size();
    s = apply(s, MultistepAnswered{true, 30, 1.02});
    CHECK_FALSE(s.multisteps.current);
    REQUIRE(s.xp.size() == awards + 1);
    CHECK(s.xp.back().award >= quizNominalXp(2)); // CONT.47: banded on the quiz's nominal XP
    CHECK(s.reviewsSinceLesson == 2);           // SEL.19
    CHECK(s.multisteps.done[0]);
    CHECK_FALSE(has(Offer::Multistep));
    CHECK(s.speed.topics[0].has_value()); // SPEED.7: counted on the linked topic
}

TEST_CASE("CONT.51, SEL.23, SEL.26: with no lesson or review but a quiz waiting, a required multistep still comes at once")
{
    const auto learner = [](bool quizWaiting) {
        Profile p = newProfile(profileCourse(buildGraph({topic("A"), topic("B")}), {0, 1}, {}, {{{0, 1}, true}}));
        p.diagnosticDue = false;
        p.schedules[0] = Schedule{4, 1, 0}; // learned, with long intervals: nothing due
        p.schedules[1] = Schedule{4, 1, 0};
        p.scheduledAt = {0.0, 0.0}; // a day old, so a waiting quiz has topics to ask (QUIZ.10, QUIZ.52)
        p.multisteps.clockXp = 20; // far from the 100 XP of CONT.35
        if (quizWaiting)
            p.quiz.waitingXp = 0;
        return apply(p, MenuAsked{1.5});
    };
    for (const bool quizWaiting : {false, true}) {
        const Profile s = learner(quizWaiting);
        const auto has = [&](Offer o) {
            return std::any_of(s.menu.added.begin(), s.menu.added.end(), [&](const MenuTask &t) { return t.offer == o; });
        };
        CHECK(s.menu.lessons.empty());
        CHECK(s.menu.reviews.empty());
        REQUIRE(s.multisteps.current);
        CHECK(s.multisteps.current->multistep == 0);
        CHECK(has(Offer::Multistep));
        CHECK(has(Offer::Quiz) == quizWaiting); // the quiz stays beside it (CONT.43)
    }
}

TEST_CASE("CONT.45, SPEED.7, SPEED.18: an unfinished multistep moves no speed accuracy; finished, its answers count before its events")
{
    const Graph graph = buildGraph({topic("A"), topic("B")});
    const MultistepDef def{{0, 1}, false};
    Profile p = newProfile(profileCourse(graph, {0, 1}, {}, {def}));
    p.diagnosticDue = false;
    p.schedules[0] = placedSchedule(1, 0);
    p.schedules[1] = placedSchedule(1, 0);
    p.multisteps.clockXp = 100;
    p = apply(p, MenuAsked{1});
    REQUIRE(p.multisteps.current);
    p = apply(p, MultistepStarted{1});
    const Profile begun = p;

    // Left after one answer: no accuracy has moved and no schedule has changed.
    p = apply(p, MultistepAnswered{false, 30, 1.01});
    REQUIRE(p.multisteps.current);
    CHECK(sameAccuracies(p.speed, begun.speed));
    CHECK(p.speed.overall.practice == begun.speed.overall.practice);
    for (size_t t = 0; t < 2; ++t)
        CHECK(p.schedules[t]->reps == begun.schedules[t]->reps);

    // Finished: both answers counted as practice, in answer order, and then the events, which read
    // the speeds that include them.
    p = apply(p, MultistepAnswered{true, 30, 1.02});
    CHECK_FALSE(p.multisteps.current);
    const std::vector<MultistepAnswer> answers = {{false, 30, 1.01}, {true, 30, 1.02}};
    SpeedState counted = begun.speed;
    countMultistepAnswers(graph, begun.course->weights, counted, def, answers);
    CHECK(sameAccuracies(p.speed, counted));
    CHECK(p.speed.overall.practice == doctest::Approx(counted.overall.practice));
    CHECK_FALSE(sameAccuracies(p.speed, begun.speed));

    const auto eventsWith = [&](SpeedState speed) {
        Schedules schedules = begun.schedules;
        std::vector<bool> conditional = begun.conditional;
        applyMultistepEvents(graph, begun.course->weights, schedules, conditional, def, answers,
                             [&](int t) { return topicSpeed(graph, speed, t, std::nullopt); });
        return schedules;
    };
    const Schedules after = eventsWith(counted);
    for (size_t t = 0; t < 2; ++t) {
        REQUIRE(p.schedules[t]);
        REQUIRE(after[t]);
        CHECK(p.schedules[t]->reps == doctest::Approx(after[t]->reps));
        CHECK(p.schedules[t]->last == doctest::Approx(after[t]->last));
    }
    // Read before the answers were counted, B's passed event would come out otherwise.
    const Schedules early = eventsWith(begun.speed);
    CHECK(early[1]->reps != doctest::Approx(after[1]->reps));
}

TEST_CASE("CONT.31: a multistep without questions, or with a question on an unknown or repeated topic, is an error")
{
    PackageFiles files = fixture::package(MULTISTEP_FIXTURE_DIR);
    const auto errors = [](const PackageFiles &f) {
        int n = 0;
        for (const Issue &i : validate(f))
            n += i.error ? 1 : 0;
        return n;
    };
    CHECK(errors(files) == 0);
    const std::string course = files["course.yaml"];
    PackageFiles bad = files;
    bad["course.yaml"] = course + "  - {id: empty, title: E, context: C, questions: []}\n";
    CHECK(errors(bad) > 0);
    bad["course.yaml"] = course + "  - {id: lost, title: L, context: C, questions: [{topic: nowhere, id: q, kind: number, prompt: P, "
                                  "value: 1, solution: S}]}\n";
    CHECK(errors(bad) > 0);
    CHECK_THROWS_AS(loadPack(buildPack(bad)), CourseError);
    bad["course.yaml"] = course + "  - {id: twice, title: T, context: C, questions: [{topic: ones, id: a, kind: number, prompt: P, "
                                  "value: 1, solution: S}, {topic: ones, id: b, kind: number, prompt: P, value: 1, solution: S}]}\n";
    CHECK(errors(bad) > 0);
    CHECK_THROWS_AS(loadPack(buildPack(bad)), CourseError);
}

TEST_CASE("CONT.30, CONT.49: old packs: a course without multisteps builds no `multisteps` and keeps its content version")
{
    const json pack = fixture::pack();
    CHECK_FALSE(pack.contains("multisteps"));
    const json ms = multistepPack();
    REQUIRE(ms["multisteps"].size() == 2);
    CHECK(ms["multisteps"][0]["required"] == false); // CONT.49: optional unless marked
    CHECK(ms["multisteps"][1]["required"] == true);
}

// --- Whole sessions through the runtime ----------------------------------------------------

namespace {

struct Learner
{
    json pack = multistepPack();
    Runtime rt{pack, json{{"seed", 7}}};
    double now = 100;
    std::vector<std::string> record;
    json screen;

    Learner() { screen = rt.screen(now); }

    json keep(json s)
    {
        for (std::string &line : rt.takeEvents())
            record.push_back(line);
        screen = s;
        return s;
    }
    json begin(const json &task) { return keep(rt.begin(task, now)); }
    json answer(const json &input)
    {
        now += 20.0 / 86400;
        return keep(rt.answer(input, now));
    }
    json proceed() { return keep(rt.proceed(now)); }

    /** The item on screen as the pack has it: a topic's, or a multistep's own question. */
    json item() const
    {
        const std::string id = screen["item"]["id"];
        if (screen["task"]["kind"] == "multistep") {
            for (const json &m : pack["multisteps"])
                if (m["id"] == screen["task"]["id"])
                    for (const json &q : m["questions"])
                        if (q["id"] == id)
                            return q;
        }
        for (const json &t : pack["topics"])
            for (const json &kp : t["id"] == screen["task"].value("topic", "") ? t["knowledgePoints"] : json::array())
                for (const json &i : kp["items"])
                    if (i["id"] == id)
                        return i;
        throw std::runtime_error("no item " + id);
    }

    json input(bool right) const
    {
        const json i = item();
        if (i["kind"] == "choice") {
            const json &shown = screen["item"]["options"];
            for (size_t k = 0; k < shown.size(); ++k)
                if ((shown[k] == i["options"][i["correct"].get<size_t>()]) == right)
                    return {{"answer", int(k)}};
        }
        return {{"answer", right ? i["value"].dump() : "999"}};
    }

    /** Answers until the summary: right, except the questions (from 0) listed. */
    void finish(std::vector<int> misses = {})
    {
        int asked = 0;
        for (int guard = 0; guard < 200 && screen["kind"] != "summary"; ++guard) {
            if (screen["kind"] == "question") {
                const bool miss = std::find(misses.begin(), misses.end(), asked) != misses.end();
                ++asked;
                answer(input(!miss));
            } else
                proceed();
        }
        REQUIRE(screen["kind"] == "summary");
    }

    json task(const std::string &kind) const
    {
        for (const json &t : rt.menu(now))
            if (t["kind"] == kind)
                return t;
        return nullptr;
    }

    void place()
    {
        begin({{"kind", "placement"}});
        for (int guard = 0; guard < 100 && screen["kind"] == "placement-question"; ++guard)
            answer({{"dontKnow", true}});
        proceed();
        REQUIRE(screen["kind"] == "menu");
    }

    /** Takes the menu's lessons, perfectly, until a multistep is on it. */
    void learnUntilMultistep()
    {
        for (int guard = 0; guard < 20 && task("multistep").is_null(); ++guard) {
            json t = task("lesson");
            if (t.is_null())
                t = task("review");
            if (t.is_null()) {
                now += 1;
                continue;
            }
            begin(t);
            finish();
            proceed();
        }
    }

    json multistepStatus(const std::string &id) const
    {
        const json status = rt.status(now);
        for (const json &m : status["multisteps"])
            if (m["id"] == id)
                return m;
        return nullptr;
    }
};

std::vector<json> eventsOf(const std::vector<std::string> &record, const std::string &type)
{
    std::vector<json> out;
    for (const std::string &line : record) {
        const json e = json::parse(line);
        if (e.value("type", "") == type)
            out.push_back(e);
    }
    return out;
}

} // namespace

TEST_CASE("CONT.35, CONT.43-47, CONT.51, CONT.52, GRAPH.37: multisteps in a whole study session")
{
    Learner l;
    l.place();
    l.learnUntilMultistep();
    // CONT.35: the first in course order, once 100 XP were earned and its topics learned.
    json offer = l.task("multistep");
    REQUIRE_FALSE(offer.is_null());
    CHECK(offer["id"] == "warmup");
    CHECK(offer["questions"] == 3);
    CHECK(offer["xp"] == quizNominalXp(3)); // CONT.47
    CHECK(offer["required"] == false);
    CHECK(l.multistepStatus("warmup")["state"] == "offered");

    // CONT.44: the context first, then every question in order with the context beside it.
    l.begin(offer);
    CHECK(l.screen["kind"] == "multistep-context");
    CHECK(l.screen["context"] == "A made-up context shared by the three questions.");
    l.proceed();
    REQUIRE(l.screen["kind"] == "question");
    CHECK(l.screen["task"]["kind"] == "multistep");
    CHECK(l.screen["task"]["question"] == 1);
    CHECK(l.screen["item"]["id"] == "q1");
    CHECK(l.screen.contains("context"));
    CHECK(l.answer({{"dontKnow", true}}).contains("issue")); // no "I don't know"
    l.answer(l.input(true));
    CHECK(l.screen["kind"] == "feedback");
    CHECK(l.screen["solution"] == "The answer is 21.");
    l.proceed();
    CHECK(l.screen["item"]["id"] == "q2");
    // REV.10: the linked topic's lesson can be read, nothing recorded.
    const size_t lines = l.record.size();
    CHECK(l.answer({{"openLesson", true}})["kind"] == "reference");
    CHECK(l.screen["title"] == "Typing twos");
    l.proceed();
    CHECK(l.screen["item"]["id"] == "q2");
    l.keep(l.rt.screen(l.now));
    CHECK(l.record.size() == lines);

    // Resume: the record alone rebuilds the run on its question, as does the saved screen.
    {
        Runtime fresh(l.pack, json{{"seed", 7}});
        const json replayed = fresh.replay(l.record, l.now);
        CHECK(fresh.screen(l.now)["item"]["id"] == "q2");
        CHECK(fresh.screen(l.now)["task"]["question"] == 2);
        CHECK(fresh.resume(l.rt.active(), l.now)["item"]["id"] == "q2");
        (void)replayed;
    }

    l.finish({0}); // q2 wrong: 2 of 3 is under 80 percent
    CHECK(l.screen["passed"] == false);                // CONT.46
    CHECK(l.screen["right"] == 2);
    CHECK(l.screen["questions"].size() == 3);
    const json finished = eventsOf(l.record, "finished").back();
    CHECK(finished["outcome"]["kind"] == "multistep");
    CHECK(finished["nominal"] == quizNominalXp(3));
    CHECK(eventsOf(l.record, "answered").back()["multistep"] == "warmup");
    CHECK(l.multistepStatus("warmup")["state"] == "done"); // CONT.46: done either way
    l.proceed();

    // CONT.51: nothing else to do, so the required multistep comes at once.
    offer = l.task("multistep");
    for (int day = 0; day < 40 && offer.is_null(); ++day) {
        if (json t = l.task("review"); !t.is_null()) {
            l.begin(t);
            l.finish();
            l.proceed();
        } else if (json q = l.task("quiz"); !q.is_null()) {
            l.begin(q);
            l.finish();
            l.proceed();
        } else
            l.now += 1;
        offer = l.task("multistep");
    }
    REQUIRE_FALSE(offer.is_null());
    CHECK(offer["id"] == "final");
    CHECK(offer["required"] == true);
    json status = l.rt.status(l.now);
    CHECK_FALSE(status["complete"].get<bool>()); // GRAPH.37: a required multistep not passed
    CHECK(status["progress"].get<double>() < 1.0); // XP.27

    l.begin(offer);
    l.finish({1, 2}); // 3 of 5
    CHECK(l.screen["passed"] == false);
    CHECK(l.multistepStatus("final")["state"] != "passed");
    CHECK(l.multistepStatus("final")["runs"] == 1);
    l.proceed();

    // CONT.52: a failed required multistep comes back as a fresh run.
    offer = l.task("multistep");
    for (int day = 0; day < 40 && offer.is_null(); ++day) {
        if (json t = l.task("review"); !t.is_null()) {
            l.begin(t);
            l.finish();
            l.proceed();
        } else if (json q = l.task("quiz"); !q.is_null()) {
            l.begin(q);
            l.finish();
            l.proceed();
        } else
            l.now += 1;
        offer = l.task("multistep");
    }
    REQUIRE_FALSE(offer.is_null());
    CHECK(offer["id"] == "final");
    CHECK_FALSE(offer.contains("answered"));
    l.begin(offer);
    CHECK(l.screen["kind"] == "multistep-context");
    // CONT.41: a wrong answer's note, beside the solution.
    l.proceed();
    while (l.screen["item"]["id"] != "q4") {
        l.answer(l.input(true));
        l.proceed();
    }
    l.answer({{"answer", "43"}});
    CHECK(l.screen["misconception"] == "The digits are swapped.");
    l.finish();
    CHECK(l.screen["passed"] == true); // 4 of 5
    CHECK(l.multistepStatus("final")["state"] == "passed");
    l.proceed();
    status = l.rt.status(l.now);
    CHECK(status["complete"] == true); // GRAPH.37, CONT.49
    CHECK(status["progress"].get<double>() == doctest::Approx(1.0));

    // The record replays to the same learner.
    Runtime fresh(l.pack, json{{"seed", 7}});
    fresh.replay(l.record, l.now);
    const json again = fresh.status(l.now);
    CHECK(again["multisteps"] == status["multisteps"]);
    CHECK(again["xp"] == status["xp"]);
    CHECK(again["topics"] == status["topics"]);
    CHECK(again["complete"] == true);
}
