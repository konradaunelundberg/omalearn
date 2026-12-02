// The record read into the learner reducer (record.h, spec/record-format.md): version 2 replays
// to the same learner as the events applied live, and version 1 keeps replaying, mapped onto the
// reducer. Each case names the statements it checks. Times are in days.
#include "doctest.h"
#include "method_support.h"

#include <omalearn/record.h>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace omalearn;
using namespace method;
using nlohmann::json;

namespace {

/** A topic with `kps` knowledge points. */
TopicDef kpTopic(const char *id, std::vector<WeightedLink> prerequisites, int kps)
{
    TopicDef t = topic(id, std::move(prerequisites));
    const std::vector<TopicId> keys = t.knowledgePoints.front().keyPrerequisites;
    t.knowledgePoints.clear();
    for (int i = 0; i < kps; i++)
        t.knowledgePoints.push_back({"k" + std::to_string(i + 1), keys});
    return t;
}

/** The course of `defs`, every topic a course topic in graph order. */
std::shared_ptr<const ProfileCourse> courseOf(const std::vector<TopicDef> &defs)
{
    Graph graph = buildGraph(defs);
    std::vector<int> topics;
    for (int i = 0; i < graph.size(); i++)
        topics.push_back(i);
    return profileCourse(std::move(graph), topics, {});
}

/** The fixture course (tests/fixtures/course) as the reducer reads it; prerequisite weights as format 1 reads them. */
std::shared_ptr<const ProfileCourse> colours()
{
    TopicDef mixing = topic("mixing", {w("secondaries", 0.5), w("primaries", 0.3)}, "", {}, {"secondaries"});
    return courseOf({topic("primaries"), topic("secondaries", {w("primaries", 0.3)}), mixing});
}

std::vector<std::string> fixtureRecord()
{
    std::ifstream in(std::filesystem::path(FIXTURE_DIR).parent_path() / "records" / "v1-colours.jsonl");
    std::vector<std::string> lines;
    for (std::string line; std::getline(in, line);)
        lines.push_back(line);
    return lines;
}

const char *const V1 = R"({"record":"omalearn","version":1})";
const char *const V2 = R"({"record":"omalearn","version":2})";

std::string line(json e, Day at)
{
    e["at"] = at;
    return e.dump();
}

std::string enrolled(Day at = 0, bool placement = false)
{
    return line({{"type", "enrolled"}, {"course", "c"}, {"contentVersion", "x"}, {"seed", 1}, {"placement", placement}}, at);
}

/** A version-1 `answered` in `task` on `topic`. */
std::string v1Answered(const char *task, const char *topic, const char *item, bool correct, Day at)
{
    return line({{"type", "answered"}, {"task", task}, {"topic", topic}, {"item", item}, {"correct", correct},
                 {"seconds", 30}, {"response", "r"}},
                at);
}

std::string v1Finished(json outcome, int xp, Day at)
{
    return line({{"type", "finished"}, {"outcome", std::move(outcome)}, {"xp", xp}}, at);
}

/**
 * A learner driven event by event through `apply`, writing the version-2 record of what it does
 * as it goes; `replayed()` reads that record back.
 */
struct Twin
{
    std::shared_ptr<const ProfileCourse> course;
    Profile live;
    std::vector<std::string> record{V2};
    int asked = 0;

    explicit Twin(const std::vector<TopicDef> &defs) : course(courseOf(defs)), live(newProfile(course))
    {
        record.push_back(enrolled());
    }

    std::string id(int topic) const { return course->graph.topics[std::size_t(topic)].id; }
    int at(const char *topic) const { return *course->graph.find(topic); }
    void apply(const ProfileEvent &e) { live = omalearn::apply(live, e); }
    void write(json e, Day t) { record.push_back(line(std::move(e), t)); }

    /** Shows a question of `task` on `topic`: an `asked` event (LES.26). */
    void ask(const char *task, int topic, Day t)
    {
        const std::string item = "q" + std::to_string(++asked);
        apply(QuestionAsked{questionId(id(topic), item)});
        write({{"type", "asked"}, {"task", task}, {"topic", id(topic)}, {"item", item}}, t);
    }

    void diagnoseNothing(Day t)
    {
        apply(DiagnosticStarted{t});
        write({{"type", "diagnostic-started"}}, t);
        while (const std::optional<int> next = nextDiagnosticQuestion(live)) {
            const std::string item = "d" + std::to_string(++asked);
            apply(QuestionAsked{questionId(id(*next), item)});
            apply(DiagnosticAnswered{{*next, false, 30, true}, t});
            write({{"type", "placement-answered"}, {"topic", id(*next)}, {"item", item}, {"response", "incorrect"},
                   {"seconds", 30}, {"dontKnow", true}},
                  t);
        }
    }

    /** Starts a lesson or review and gives it `answers`, without finishing it. */
    void begin(TaskKind kind, const char *topic, const std::vector<bool> &answers, Day t)
    {
        const char *task = kind == TaskKind::Lesson ? "lesson" : "review";
        apply(TaskStarted{kind, at(topic), t});
        write({{"type", "started"}, {"task", task}, {"topic", topic}}, t);
        for (const bool right : answers) {
            ask(task, at(topic), t);
            apply(TaskAnswered{{right, 30}, t});
            write({{"type", "answered"}, {"task", task}, {"topic", topic}, {"item", "q" + std::to_string(asked)},
                   {"correct", right}, {"seconds", 30}, {"response", "r"}},
                  t);
        }
    }

    /** A whole lesson or review; the `finished` outcome says what the writer believed, which replay does not read. */
    void task(TaskKind kind, const char *topic, const std::vector<bool> &answers, Day t)
    {
        begin(kind, topic, answers, t);
        const std::vector<TaskAnswer> given = live.task->answers;
        if (kind == TaskKind::Lesson)
            apply(LessonFinished{at(topic), given, t});
        else
            apply(ReviewFinished{at(topic), given, t});
        write({{"type", "finished"},
               {"outcome", {{"kind", kind == TaskKind::Lesson ? "lesson" : "review"}, {"topic", topic}, {"passed", true}}},
               {"xp", 0}},
              t);
    }

    void menu(Day t)
    {
        apply(MenuAsked{t});
        write({{"type", "menu"}, {"tasks", json::array()}}, t);
    }

    Profile replayed() const { return replayRecord(course, "c", record); }
};

void sameLearner(const Profile &a, const Profile &b)
{
    REQUIRE(a.schedules.size() == b.schedules.size());
    for (std::size_t t = 0; t < a.schedules.size(); t++) {
        REQUIRE(a.schedules[t].has_value() == b.schedules[t].has_value());
        if (a.schedules[t]) {
            CHECK(a.schedules[t]->reps == b.schedules[t]->reps);
            CHECK(a.schedules[t]->memory == b.schedules[t]->memory);
            CHECK(a.schedules[t]->last == b.schedules[t]->last);
        }
    }
    CHECK(a.scheduledAt == b.scheduledAt);
    CHECK(a.conditional == b.conditional);
    CHECK(a.lessonPassedAt == b.lessonPassedAt);
    CHECK(a.reviewFailedAt == b.reviewFailedAt);
    CHECK(a.history == b.history);
    CHECK(totalXp(a) == totalXp(b));
    CHECK(a.xp.size() == b.xp.size());
    CHECK(a.quiz.clockXp == b.quiz.clockXp);
    CHECK(a.quiz.waitingXp == b.quiz.waitingXp);
    CHECK(a.quiz.open.has_value() == b.quiz.open.has_value());
    CHECK(a.quiz.retake.has_value() == b.quiz.retake.has_value());
    CHECK(a.quiz.secondsPerQuestion == b.quiz.secondsPerQuestion);
    CHECK(a.diagnosticDue == b.diagnosticDue);
    CHECK(a.diagnostic.has_value() == b.diagnostic.has_value());
    CHECK(a.reviewsSinceLesson == b.reviewsSinceLesson);
    CHECK(a.remediation.waiting.size() == b.remediation.waiting.size());
    CHECK(a.remediation.reviews.size() == b.remediation.reviews.size());
    CHECK(a.menu.added == b.menu.added);
    CHECK(a.menu.lessons == b.menu.lessons);
    CHECK(a.menu.reviews == b.menu.reviews);
    REQUIRE(a.task.has_value() == b.task.has_value());
    if (a.task) {
        CHECK(a.task->kind == b.task->kind);
        CHECK(a.task->topic == b.task->topic);
        CHECK(a.task->answers.size() == b.task->answers.size());
    }
}

} // namespace

// ---------------------------------------------------------------------------------------------
// Version 2

TEST_CASE("REP.5, QUIZ.10, LES.16, LES.26, REV.16, SEL.22: a version-2 record replays to the learner it was written from")
{
    Twin l({topic("A"), topic("B", {w("A", 0.5)}), topic("C", {w("B", 0.5)})});
    l.diagnoseNothing(0);
    l.menu(0.01);
    l.task(TaskKind::Lesson, "A", {true, false, true}, 0.02);
    l.task(TaskKind::Lesson, "B", {false, false, false, false}, 0.03); // fails: it waits (REM.4)
    l.menu(0.04);
    l.task(TaskKind::Review, "A", {true, true, true}, 3);
    l.menu(3.1);

    const Profile replayed = l.replayed();
    sameLearner(replayed, l.live);
    const int A = l.at("A"), B = l.at("B");
    CHECK(replayed.schedules[std::size_t(A)].has_value()); // LES.16: decided from the answers
    CHECK_FALSE(replayed.schedules[std::size_t(B)].has_value());
    CHECK(replayed.scheduledAt[std::size_t(A)] == Day(0.02)); // REP.5, QUIZ.10: when it began
    CHECK(replayed.history.size() == std::size_t(l.asked));   // LES.26
}

TEST_CASE("LES.16, LES.18, REV.17: a version-2 finished outcome is not read; the answers decide")
{
    Twin l({topic("A")});
    l.diagnoseNothing(0);
    // The writer claims a pass (see Twin::task), the answers fail the lesson.
    l.task(TaskKind::Lesson, "A", {false, false, false, false}, 1);
    const Profile p = l.replayed();
    CHECK_FALSE(p.schedules[0].has_value());
    REQUIRE(p.remediation.waiting.size() == 1); // REM.4
}

TEST_CASE("LES.22, REV.22, SEL.22: an unfinished lesson is rebuilt from `started` and its answers")
{
    Twin l({topic("A"), topic("B")});
    l.diagnoseNothing(0);
    l.menu(0.01);
    REQUIRE(l.live.menu.lessons.size() == 2);
    l.begin(TaskKind::Lesson, "A", {true, false}, 0.02);

    const Profile p = l.replayed();
    sameLearner(p, l.live);
    REQUIRE(p.task);
    CHECK(p.task->kind == TaskKind::Lesson);
    CHECK(p.task->topic == l.at("A"));
    CHECK(p.task->answers.size() == 2);
    CHECK(p.menu.lessons.size() == 1); // SEL.22: the started task left the kept menu

    // It resumes: the next answer finishes it (LES.12), as if never interrupted.
    std::vector<std::string> record = l.record;
    record.push_back(line({{"type", "answered"}, {"task", "lesson"}, {"topic", "A"}, {"item", "x"}, {"correct", true},
                           {"seconds", 30}},
                          0.03));
    record.push_back(line({{"type", "finished"}, {"outcome", {{"kind", "lesson"}, {"topic", "A"}}}}, 0.03));
    const Profile done = replayRecord(l.course, "c", record);
    CHECK_FALSE(done.task);
    CHECK(done.schedules[std::size_t(l.at("A"))].has_value());
}

TEST_CASE("PLACE.5, PLACE.14, PLACE.16, PLACE.33: a paused diagnostic is rebuilt from `diagnostic-started` and its answers")
{
    const auto course = courseOf({topic("A"), topic("B", {w("A", 0.5)}), topic("C", {w("B", 0.5)})});
    std::vector<std::string> record{V2, enrolled()};
    Profile p = replayRecord(course, "c", record);
    CHECK(p.diagnosticDue); // PLACE.5: owed from enrolling
    CHECK_FALSE(p.diagnostic);

    record.push_back(line({{"type", "diagnostic-started"}}, 0));
    p = replayRecord(course, "c", record);
    REQUIRE(p.diagnostic);
    const int first = *nextDiagnosticQuestion(p);
    record.push_back(line({{"type", "placement-answered"}, {"topic", course->graph.topics[std::size_t(first)].id},
                           {"item", "i"}, {"response", "correct"}, {"seconds", 360}},
                          0.01));
    p = replayRecord(course, "c", record);
    REQUIRE(p.diagnostic); // PLACE.33: still open, paused
    REQUIRE(p.diagnostic->answers.size() == 1);
    CHECK(p.diagnostic->answers[0].topic == first);
    CHECK(p.diagnostic->answers[0].right);
    CHECK(p.diagnostic->answers[0].seconds == 360); // PLACE.16 weighs it 0.5
    CHECK_FALSE(p.diagnostic->answers[0].dontKnow);
    CHECK(p.history == QuestionHistory{questionId(course->graph.topics[std::size_t(first)].id, "i")});

    // PLACE.14: "I don't know" counts wrong, whatever `response` says.
    record.push_back(line({{"type", "placement-answered"}, {"topic", "A"}, {"response", "correct"}, {"dontKnow", true}},
                          0.02));
    p = replayRecord(course, "c", record);
    if (p.diagnostic) {
        REQUIRE(p.diagnostic->answers.size() == 2);
        CHECK(p.diagnostic->answers[1].dontKnow);
    }
}

TEST_CASE("PLACE.33, LES.26, XP.8: a shown diagnostic question is in the history; only answers earn XP")
{
    const auto course = courseOf({topic("A"), topic("B", {w("A", 0.5)}), topic("C", {w("B", 0.5)})});
    const auto name = [&](int t) { return course->graph.topics[std::size_t(t)].id; };
    std::vector<std::string> record{V2, enrolled(), line({{"type", "diagnostic-started"}}, 0)};
    Profile p = replayRecord(course, "c", record);
    REQUIRE(p.diagnostic);

    // LES.26: shown and answered, it is in the history once, not once for `asked` and again
    // for `placement-answered`.
    const int first = *nextDiagnosticQuestion(p);
    record.push_back(line({{"type", "asked"}, {"task", "diagnostic"}, {"topic", name(first)}, {"item", "i1"}}, 0));
    record.push_back(line({{"type", "placement-answered"}, {"topic", name(first)}, {"item", "i1"},
                           {"response", "correct"}, {"seconds", 20}},
                          0.001));
    p = replayRecord(course, "c", record);
    CHECK(p.history == QuestionHistory{questionId(name(first), "i1")});

    // PLACE.33, Q37: shown and left at a pause, it counts as asked but is no answer.
    REQUIRE(p.diagnostic); // a right answer on the root leaves its descendants at balance 0
    const int second = *nextDiagnosticQuestion(p);
    record.push_back(line({{"type", "asked"}, {"task", "diagnostic"}, {"topic", name(second)}, {"item", "i2"}}, 0.002));
    p = replayRecord(course, "c", record);
    REQUIRE(p.diagnostic);
    CHECK(p.diagnostic->answers.size() == 1);
    CHECK(p.history == QuestionHistory{questionId(name(first), "i1"), questionId(name(second), "i2")});
    CHECK(*nextDiagnosticQuestion(p) == second); // PLACE.11: the pick is afresh, from the answers

    // XP.8, Q40: the award counts the answers ("I don't know" included), never the questions only shown.
    int answers = 1;
    for (int i = 3; p.diagnostic && i < 20; ++i) {
        const int t = *nextDiagnosticQuestion(p);
        const std::string item = "i" + std::to_string(i);
        record.push_back(line({{"type", "asked"}, {"task", "diagnostic"}, {"topic", name(t)}, {"item", item}}, 0.01 * i));
        record.push_back(line({{"type", "placement-answered"}, {"topic", name(t)}, {"item", item},
                               {"response", "incorrect"}, {"seconds", 20}, {"dontKnow", true}},
                              0.01 * i + 0.001));
        ++answers;
        p = replayRecord(course, "c", record);
    }
    REQUIRE_FALSE(p.diagnostic);
    CHECK(totalXp(p) == answers);
    CHECK(p.history.size() == std::size_t(answers + 1)); // the paused one stays in the history
}

TEST_CASE("QUIZ.9, QUIZ.14, QUIZ.19, QUIZ.22, QUIZ.23, QUIZ.27: quizzes replay from `started` (with its seed) and `answered`")
{
    std::vector<TopicDef> defs;
    for (const char *id : {"T1", "T2", "T3", "T4", "T5"})
        defs.push_back(kpTopic(id, {}, 4));
    Twin l(defs);
    l.diagnoseNothing(0);
    for (const char *id : {"T1", "T2", "T3", "T4", "T5"})
        l.task(TaskKind::Lesson, id, std::vector<bool>(8, true), 0.5);
    l.menu(1.6);
    REQUIRE(l.live.quiz.waitingXp);

    l.apply(QuizStarted{false, 1.6, 7});
    l.write({{"type", "started"}, {"task", "quiz"}, {"seed", 7}}, 1.6);
    REQUIRE(l.live.quiz.open);
    const std::vector<QuizTopic> asked = l.live.quiz.open->topics;
    const Day s = 30.0 / 86400;
    for (int i = 0; i < 5; i++) {
        const QuizTopic q = asked[std::size_t(i)];
        l.ask("quiz", q.topic, 1.6 + s * i);
        l.apply(QuizAnswered{i >= 2, 30, 1.6 + s * (i + 1)});
        l.write({{"type", "answered"}, {"task", "quiz"}, {"topic", l.id(q.topic)}, {"item", "q"}, {"correct", i >= 2},
                 {"seconds", 30}},
                1.6 + s * (i + 1));
    }
    l.write({{"type", "finished"}, {"outcome", {{"kind", "quiz"}, {"answers", json::array()}, {"timeUp", false}}}}, 1.6 + s * 5);
    REQUIRE(l.live.quiz.retake); // a score of 0.6
    sameLearner(l.replayed(), l.live);

    // The retake, left to run out of time: it ends at its limit (QUIZ.23) when `finished` is read.
    const Day t = 1.6 + s * 5 + 1.2;
    // QUIZ.26, QUIZ.28: the remedial reviews on the two missed topics come first.
    l.task(TaskKind::Review, l.id(asked[0].topic).c_str(), {true, true, true}, t);
    l.task(TaskKind::Review, l.id(asked[1].topic).c_str(), {true, true, true}, t);
    l.menu(t + 0.01);
    l.apply(QuizStarted{true, t + 0.01, 9});
    l.write({{"type", "started"}, {"task", "quiz"}, {"retake", true}, {"seed", 9}}, t + 0.01);
    REQUIRE(l.live.quiz.open);
    REQUIRE(l.live.quiz.open->retake);
    l.apply(QuizEnded{t + 1});
    l.write({{"type", "finished"}, {"outcome", {{"kind", "quiz"}, {"retake", true}, {"timeUp", true}}}}, t + 1);
    CHECK_FALSE(l.live.quiz.open);
    sameLearner(l.replayed(), l.live);
}

TEST_CASE("LES.12, LES.16: version-2 fields missing from an event take their defaults")
{
    Twin l({topic("A")});
    l.diagnoseNothing(0);
    std::vector<std::string> record = l.record;
    // `answered` without `seconds` (0), `started` without `remedial`, `finished` without `xp`.
    record.push_back(line({{"type", "started"}, {"task", "lesson"}, {"topic", "A"}}, 1));
    for (int i = 0; i < 2; i++)
        record.push_back(line({{"type", "answered"}, {"task", "lesson"}, {"topic", "A"}, {"correct", true}}, 1));
    record.push_back(line({{"type", "finished"}, {"outcome", {{"kind", "lesson"}, {"topic", "A"}}}}, 1));
    const Profile p = replayRecord(l.course, "c", record);
    CHECK(p.schedules[0].has_value());
}

// ---------------------------------------------------------------------------------------------
// Version 1

TEST_CASE("REP.12, LES.16, LES.19: a version-1 lesson keeps its recorded result where replaying its answers would differ")
{
    const auto course = courseOf({topic("A"), topic("B")});
    // A: recorded passed after [right, wrong, right, right]; LES.12 would have ended it at the
    // third answer. B: recorded failed after two right answers, which LES.12 would pass.
    const std::vector<std::string> record{
        V1,
        enrolled(),
        v1Answered("lesson", "A", "a1", true, 1),
        v1Answered("lesson", "A", "a2", false, 1),
        v1Answered("lesson", "A", "a3", true, 1),
        v1Answered("lesson", "A", "a4", true, 1),
        v1Finished({{"kind", "lesson"}, {"topic", "A"}, {"passed", true}, {"grade", 3}}, 3, 1),
        v1Answered("lesson", "B", "b1", true, 2),
        v1Answered("lesson", "B", "b2", true, 2),
        v1Finished({{"kind", "lesson"}, {"topic", "B"}, {"passed", false}, {"stuckAt", 0}}, 0, 2),
    };
    const Profile p = replayRecord(course, "c", record);
    const int A = *course->graph.find("A"), B = *course->graph.find("B");

    // The same answers given live are refused: the attempt ended before its last answer.
    CHECK_THROWS(apply(newProfile(course), LessonFinished{A, {{true, 30}, {false, 30}, {true, 30}, {true, 30}}, 1}));

    REQUIRE(p.schedules[std::size_t(A)].has_value());
    CHECK(p.lessonPassedAt[std::size_t(A)] == Day(1));
    // q = 3/4 (REP.12): the schedule is the one a pass with that q makes at that speed.
    SpeedState speed = p.speed;
    const Schedule expected = *lessonSchedule({1, true, 0.75}, topicSpeed(course->graph, speed, A, std::nullopt));
    CHECK(p.schedules[std::size_t(A)]->reps == doctest::Approx(expected.reps));
    CHECK(p.schedules[std::size_t(A)]->memory == doctest::Approx(expected.memory));

    CHECK_FALSE(p.schedules[std::size_t(B)].has_value()); // kept as failed
    REQUIRE(p.remediation.waiting.size() == 1);           // REM.4: it waits
    CHECK(p.remediation.waiting[0].topic == B);

    CHECK(p.history.size() == 6); // LES.26: every question answered
    CHECK(totalXp(p) == 3);       // XP.22: the recorded awards
    CHECK_FALSE(p.diagnosticDue); // Q32: owed (PLACE.5) until a course topic was learned, here A
}

TEST_CASE("XP.22, REV.1: a version-1 review on a topic the rebuilt schedules do not hold keeps only its XP")
{
    const auto course = courseOf({topic("A")});
    const std::vector<std::string> record{
        V1,
        enrolled(),
        v1Answered("review", "A", "a1", true, 1),
        v1Answered("review", "A", "a2", true, 1),
        v1Answered("review", "A", "a3", true, 1),
        v1Finished({{"kind", "review"}, {"topic", "A"}, {"passed", true}, {"grade", 3}}, 4, 1),
    };
    const Profile p = replayRecord(course, "c", record);
    CHECK_FALSE(p.schedules[0].has_value());
    CHECK(totalXp(p) == 4);
}

TEST_CASE("PLACE.12, PLACE.14, PLACE.16, PLACE.21: a version-1 placement test is the first diagnostic, ended by `placed`")
{
    const auto course = courseOf({topic("A"), topic("B", {w("A", 0.5)}), topic("C", {w("B", 0.5)})});
    std::vector<std::string> record{V1, enrolled(0, true)};
    Profile p = replayRecord(course, "c", record);
    REQUIRE(p.diagnostic); // started with enrolling

    record.push_back(line({{"type", "placement-answered"}, {"topic", "B"}, {"item", "b1"}, {"response", "correct"},
                           {"guess", 0}, {"pace", 1}},
                          0.01));
    record.push_back(line({{"type", "placement-answered"}, {"topic", "C"}, {"item", "c1"}, {"response", "declined"},
                           {"guess", 0}, {"pace", 1}},
                          0.02));
    p = replayRecord(course, "c", record);
    if (p.diagnostic) {
        REQUIRE(p.diagnostic->answers.size() == 2);
        CHECK(p.diagnostic->answers[0].right);
        CHECK(p.diagnostic->answers[0].seconds <= 180); // PLACE.16: weight 1
        CHECK(p.diagnostic->answers[1].dontKnow);       // PLACE.14
    }
    CHECK(p.history == QuestionHistory{"B/b1", "C/c1"}); // LES.26

    record.push_back(line({{"type", "placed"}}, 0.02));
    p = replayRecord(course, "c", record);
    CHECK_FALSE(p.diagnostic);
    CHECK_FALSE(p.diagnosticDue);
    // PLACE.21: B and its ancestor A are credited from the right answer, C is not.
    CHECK(p.schedules[std::size_t(*course->graph.find("A"))].has_value());
    CHECK(p.schedules[std::size_t(*course->graph.find("B"))].has_value());
    CHECK_FALSE(p.schedules[std::size_t(*course->graph.find("C"))].has_value());
    CHECK(totalXp(p) == 2); // XP.8: one per question
}

TEST_CASE("QUIZ.6, QUIZ.9, QUIZ.21, QUIZ.25, QUIZ.27, QUIZ.31, XP.22: a version-1 quiz is an original quiz on the topics it asked")
{
    const auto course = courseOf({topic("A"), topic("B")});
    std::vector<std::string> record{V1, enrolled()};
    for (const char *t : {"A", "B"}) {
        record.push_back(v1Answered("lesson", t, "1", true, 1));
        record.push_back(v1Answered("lesson", t, "2", true, 1));
        record.push_back(v1Finished({{"kind", "lesson"}, {"topic", t}, {"passed", true}}, 3, 1));
    }
    const Profile before = replayRecord(course, "c", record);
    record.push_back(v1Answered("quiz", "A", "3", false, 3));
    record.push_back(v1Answered("quiz", "B", "4", true, 3.001));
    record.push_back(v1Finished({{"kind", "quiz"}, {"answers", {{{"topic", "A"}, {"correct", false}}, {{"topic", "B"}, {"correct", true}}}}},
                                2, 3.001));
    const Profile p = replayRecord(course, "c", record);
    CHECK_FALSE(p.quiz.open);
    CHECK(p.quiz.clockXp == 0);                                         // QUIZ.6: an original quiz restarts it
    CHECK(p.quiz.secondsPerQuestion != before.quiz.secondsPerQuestion); // QUIZ.25
    REQUIRE(p.quiz.retake);                                             // QUIZ.24, QUIZ.27: 1 of 2
    CHECK(p.quiz.retake->topics.size() == 2);
    // QUIZ.31: the wrong answer on A is a failed event at its own time.
    CHECK(p.schedules[std::size_t(*course->graph.find("A"))]->last == Day(3));
    CHECK(p.schedules[std::size_t(*course->graph.find("B"))]->last == Day(3.001));
    CHECK(totalXp(p) == 3 + 3 + 2); // XP.22: recorded awards
    CHECK(p.history.size() == 6);
}

TEST_CASE("XP.22, LES.26, PLACE.21, REP.5: the version-1 fixture record keeps replaying into the reducer")
{
    const std::vector<std::string> record = fixtureRecord();
    REQUIRE(record.front() == V1);
    const auto course = colours();
    const Profile p = replayRecord(course, "test.colours", record);

    int recorded = 0, answered = 0, diagnostic = 0;
    for (const std::string &l : record) {
        const json e = json::parse(l);
        recorded += e.value("xp", 0);
        answered += e.value("type", "") == "answered" ? 1 : 0;
        diagnostic += e.value("type", "") == "placement-answered" ? 1 : 0;
    }
    CHECK_FALSE(p.diagnosticDue);
    CHECK_FALSE(p.diagnostic);
    CHECK(p.history.size() == std::size_t(answered + diagnostic)); // LES.26
    for (const char *t : {"primaries", "secondaries", "mixing"})
        CHECK(p.schedules[std::size_t(*course->graph.find(t))].has_value());
    // XP.22: every recorded award, plus the diagnostic's own (XP.8), at most one per question.
    CHECK(totalXp(p) >= recorded);
    CHECK(totalXp(p) <= recorded + diagnostic);
    // REP.5, QUIZ.10: each schedule's start is known.
    for (std::size_t t = 0; t < p.schedules.size(); t++)
        CHECK(p.scheduledAt[t].has_value() == p.schedules[t].has_value());
    CHECK_FALSE(p.task); // no unfinished task in version 1
}

TEST_CASE("CONT.38, G-CONT.26: answers the version-1 fixture holds on questions no longer served stand on replay")
{
    // The fixture's m1 and m2 are graded by the learner, so a format-1 pack no longer serves them
    // (CONT.38); the record still holds a passed mixing lesson answered on them, worth 5 XP.
    const std::vector<std::string> record = fixtureRecord();
    const auto course = colours();
    const std::size_t mixing = std::size_t(*course->graph.find("mixing"));
    std::size_t first = 0;
    while (first < record.size() && !(json::parse(record[first]).value("type", "") == "answered" &&
                                      json::parse(record[first]).value("item", "") == "m1"))
        first++;
    REQUIRE(first + 2 < record.size());
    const json m2 = json::parse(record[first + 1]);
    const json finished = json::parse(record[first + 2]);
    REQUIRE(m2.value("item", "") == "m2");
    REQUIRE(finished.value("type", "") == "finished");
    REQUIRE(finished["outcome"] == json{{"grade", 3}, {"kind", "lesson"}, {"passed", true}, {"topic", "mixing"}});
    REQUIRE(finished.value("xp", 0) == 5);

    const auto readTo = [&](const std::vector<std::string> &lines, std::size_t end) {
        RecordReader reader(course, "test.colours");
        for (std::size_t i = 0; i < end; i++)
            reader.read(lines[i]);
        return reader.profile();
    };
    const Profile before = readTo(record, first);
    const Profile after = readTo(record, first + 3);

    // The question history holds both (LES.26).
    REQUIRE(after.history.size() == before.history.size() + 2);
    CHECK(after.history[before.history.size()] == questionId("mixing", "m1"));
    CHECK(after.history.back() == questionId("mixing", "m2"));
    // They are the task's answers: the lesson ends at its last answer, m2's (LES.18), with its
    // recorded pass, which gives the topic its schedule (REP.6), and its recorded XP (XP.22).
    CHECK(after.lessonPassedAt[mixing] == m2["at"].get<Day>());
    CHECK(after.schedules[mixing].has_value());
    REQUIRE(after.xp.size() == before.xp.size() + 1);
    CHECK(after.xp.back().award == 5);
    CHECK(after.xp.back().lesson);
    REQUIRE(after.speed.topics[mixing].has_value());

    // The same answers marked wrong move the speed records differently (SPEED.7, SPEED.8), so they
    // count there; the recorded pass and XP still stand.
    std::vector<std::string> wrong = record;
    for (std::size_t i : {first, first + 1}) {
        json e = json::parse(wrong[i]);
        e["correct"] = false;
        wrong[i] = e.dump();
    }
    const Profile w = readTo(wrong, first + 3);
    REQUIRE(w.speed.topics[mixing].has_value());
    CHECK(w.speed.topics[mixing]->practice < after.speed.topics[mixing]->practice);
    CHECK(w.lessonPassedAt[mixing] == after.lessonPassedAt[mixing]);
    CHECK(w.xp.back().award == 5);
    CHECK_NOTHROW(replayRecord(course, "test.colours", wrong));
}

TEST_CASE("PLACE.5, Q32: a version-1 record enrolled without a placement test owes it until a topic is learned")
{
    const auto course = courseOf({topic("A"), topic("B")});
    std::vector<std::string> record{V1, enrolled()};
    CHECK(replayRecord(course, "c", record).diagnosticDue); // PLACE.5
    // A failed lesson learns nothing: still owed.
    record.push_back(v1Answered("lesson", "A", "a1", false, 1));
    record.push_back(v1Answered("lesson", "A", "a2", false, 1));
    record.push_back(v1Finished({{"kind", "lesson"}, {"topic", "A"}, {"passed", false}, {"stuckAt", 0}}, 0, 1));
    CHECK(replayRecord(course, "c", record).diagnosticDue);
    // A passed one clears it for good (Q32).
    record.push_back(v1Answered("lesson", "B", "b1", true, 2));
    record.push_back(v1Answered("lesson", "B", "b2", true, 2));
    record.push_back(v1Finished({{"kind", "lesson"}, {"topic", "B"}, {"passed", true}, {"grade", 4}}, 4, 2));
    CHECK_FALSE(replayRecord(course, "c", record).diagnosticDue);
}

TEST_CASE("PLACE.5: a version-1 record goes on under a second header in version 2")
{
    // spec/record-format.md, Header: the runtime continues a version-1 record in version 2.
    const auto course = courseOf({topic("A"), topic("B")});
    const std::vector<std::string> record{V1, enrolled(), V2, line({{"type", "diagnostic-started"}}, 1)};
    RecordReader reader(course, "c");
    for (const std::string &l : record)
        reader.read(l);
    CHECK(reader.version() == 2);
    CHECK(reader.profile().diagnostic.has_value()); // the owed diagnostic (PLACE.5), begun in version 2
    // A second header never lowers the version, nor names one this reader does not know.
    RecordReader again(course, "c");
    again.read(V2);
    again.read(enrolled());
    CHECK_THROWS(again.read(V1));
    CHECK_THROWS(again.read(R"({"record":"omalearn","version":99})"));
}
