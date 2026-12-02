// The record: reading it into the learner reducer, emitting events (read the same way), and the
// open task as saved to active.json. The record format is spec/record-format.md.
#include "state.h"

#include "check.h"

namespace omalearn {

using json = nlohmann::json;

namespace detail {

void to_json(json &j, const Active &a)
{
    j = {{"format", ACTIVE_FORMAT}, {"kind", a.kind},       {"topic", a.topic},         {"remedial", a.remedial},
         {"retake", a.retake},      {"stage", a.stage},     {"point", a.point},         {"item", a.item},
         {"itemTopic", a.itemTopic}, {"order", a.order},    {"shownAt", a.shownAt},     {"answered", a.answered},
         {"kps", a.kps},            {"quizLog", a.quizLog}, {"questions", a.questions}, {"deadline", a.deadline},
         {"timeUp", a.timeUp},      {"passed", a.passed},   {"xp", a.xp},               {"finished", a.finished},
         {"part", a.part},          {"partResponses", a.partResponses}, {"band", a.band}, {"blownOff", a.blownOff},
         {"multistep", a.multistep}};
    if (a.early)
        j["early"] = true;
    if (!a.exam.empty())
        j["exam"] = a.exam;
    if (a.practice)
        j["practice"] = true;
    if (a.refresher)
        j["refresher"] = true;
    if (!a.promoted.empty())
        j["promoted"] = a.promoted;
    if (a.pending)
        j["pending"] = *a.pending;
}

void from_json(const json &j, Active &a)
{
    j.at("kind").get_to(a.kind);
    j.at("topic").get_to(a.topic);
    j.at("remedial").get_to(a.remedial);
    a.early = j.value("early", false); // a save from before early reviews has none
    j.at("retake").get_to(a.retake);
    j.at("stage").get_to(a.stage);
    j.at("point").get_to(a.point);
    j.at("item").get_to(a.item);
    j.at("itemTopic").get_to(a.itemTopic);
    j.at("order").get_to(a.order);
    j.at("shownAt").get_to(a.shownAt);
    j.at("answered").get_to(a.answered);
    j.at("kps").get_to(a.kps);
    a.quizLog = j.at("quizLog");
    j.at("questions").get_to(a.questions);
    j.at("deadline").get_to(a.deadline);
    j.at("timeUp").get_to(a.timeUp);
    j.at("passed").get_to(a.passed);
    j.at("xp").get_to(a.xp);
    j.at("finished").get_to(a.finished);
    // Added with screens version 2; a save from before has none of them.
    a.part = j.value("part", 0);
    a.partResponses = j.value("partResponses", std::vector<std::string>());
    a.band = j.value("band", "");
    a.blownOff = j.value("blownOff", false);
    a.multistep = j.value("multistep", 0); // added with multisteps
    a.exam = j.value("exam", "");          // added with course exams
    a.practice = j.value("practice", false); // added with practice tests
    a.refresher = j.value("refresher", false); // added with refreshers
    a.promoted = j.value("promoted", ""); // added with course sequences
    if (j.contains("pending"))
        a.pending = j["pending"].get<Pending>();
}

} // namespace detail

using namespace detail;

void Runtime::State::startRecord()
{
    reader.emplace(method, course.course.id);
    version = 0;
    enrolled = false;
    seed = 0;
    tally = Tally();
    tally.failedLesson.assign(size_t(graph().size()), false);
    openEvents.clear();
    attemptAnswers.clear();
    active.reset();
    aside.reset();
    pending.clear();
}

/** Reads one record line into the learner, and notes what the runtime keeps beside it. */
void Runtime::State::read(const std::string &line)
{
    reader->read(line);
    version = reader->version();
    if (line.find_first_not_of(" \t\r\n") == std::string::npos)
        return;
    const json e = json::parse(line);
    if (!e.is_object() || !e.contains("type"))
        return;
    const std::string type = e["type"];
    if (type == "enrolled") {
        enrolled = true;
        seed = e.value("seed", 0.0);
        tally = Tally();
        tally.failedLesson.assign(size_t(graph().size()), false);
        openEvents.clear();
    } else if (type == "started") {
        openEvents = {e};
        attemptAnswers.clear();
    } else if (type == "asked" || type == "answered") {
        // Only the open task's own questions; one that does not apply changes nothing (Replay).
        if (!openEvents.empty() && e.value("task", "") == openEvents.front().value("task", "")) {
            openEvents.push_back(e);
            if (type == "answered" && e.value("task", "") == "lesson")
                attemptAnswers.push_back(e); // LES.9: what the attempt's look-back shows
        }
        // LES.7: a version-1 `confidence` or `predicted` counts for nothing and is not read.
    } else if (type == "clean-slate") {
        // PLACE.38, G-PLACE.20: the unfinished task goes, and with the topics' states their failed lessons.
        openEvents.clear();
        attemptAnswers.clear();
        tally.failedLesson.assign(size_t(graph().size()), false);
    } else if (type == "finished") {
        openEvents.clear();
        const json &outcome = e.at("outcome");
        if (outcome.value("kind", "") == "lesson")
            tally.failedLesson[size_t(indexOf(outcome.at("topic")))] = !outcome.at("passed").get<bool>();
    }
}

/** Writes one event to the record and reads it into the learner, as replay would. */
void Runtime::State::emit(json event, Day at)
{
    if (version < RECORD_VERSION) {
        // A new record starts with the header; a version-1 record goes on under a second header
        // (spec/record-format.md, Header).
        const std::string header = json{{"record", "omalearn"}, {"version", RECORD_VERSION}}.dump();
        read(header);
        pending.push_back(header);
    }
    event["at"] = at;
    const std::string line = event.dump();
    const int before = enrolled ? learner().enrolled : 0;
    read(line);
    pending.push_back(line);
    // GRAPH.37: a promotion follows the event that completed the course; the task's last screen
    // tells of it. A course the learner chose is not a promotion.
    if (active && event["type"] != "course" && learner().enrolled != before)
        active->promoted = enrolledDef().id;
}

/**
 * The open task after replay, from the record alone (LES.22, REV.22, QUIZ.18): the reducer's
 * open lesson, review or quiz, on the screen its last event left it at. A paused diagnostic
 * (PLACE.33) waits on the menu instead.
 */
void Runtime::State::rebuildActive(Day now)
{
    active.reset();
    if (openEvents.empty())
        return;
    const json &started = openEvents.front();
    const std::string task = started.value("task", "");
    const Profile &p = learner();
    Active a;
    if (task == "multistep") {
        // CONT.44: the multistep under way, on its context until its first question is shown.
        const auto &run = p.multisteps.current;
        if (!run || !run->started)
            return;
        a.kind = ActiveKind::Multistep;
        a.multistep = run->multistep;
        a.questions = int(multistepJson(run->multistep)["questions"].size());
        a.answered = int(run->answers.size());
        const json *last = nullptr;
        for (const json &e : openEvents) {
            if (e["type"] == "answered")
                a.quizLog.push_back({{"topic", indexOf(e["topic"])}, {"item", e["item"]}, {"response", e.value("response", "")},
                                     {"correct", e["correct"]}, {"seconds", e.value("seconds", 0.0)}});
            if (e["type"] == "asked" || e["type"] == "answered")
                last = &e;
        }
        active = a;
        if (!last) {
            active->stage = Stage::MultistepContext;
            return;
        }
        const int asked = (*last)["type"] == "asked" ? a.answered : a.answered - 1;
        const json &q = multistepJson(a.multistep)["questions"][size_t(asked)];
        active->topic = indexOf(q["topic"]);
        show(q, active->topic, asked, (*last)["at"]);
        if ((*last)["type"] == "asked") {
            active->stage = Stage::Question;
            return;
        }
        Pending done;
        done.correct = (*last)["correct"];
        done.response = (*last).value("response", "");
        done.seconds = (*last).value("seconds", 0.0);
        if ((*last).contains("misconception") && (*last)["misconception"].is_string() && !done.correct)
            done.note = (*last)["misconception"];
        done.committed = true;
        active->pending = done;
        active->stage = Stage::Feedback;
        return;
    }
    if (task == "quiz") {
        if (!p.quiz.open)
            return;
        a.kind = ActiveKind::Quiz;
        a.retake = p.quiz.open->retake;
        if (p.quiz.open->exam)
            a.exam = examName(*p.quiz.open->exam); // QUIZ.42
        a.practice = p.quiz.open->practice;     // QUIZ.49
        a.questions = int(p.quiz.open->topics.size());
        a.deadline = quizEndsAt(*p.quiz.open);
        a.answered = int(p.quiz.open->answers.size());
    } else {
        if (!p.task || !started.contains("topic"))
            return;
        const int topic = indexOf(started["topic"]);
        const TaskKind kind = task == "lesson" ? TaskKind::Lesson : TaskKind::Review;
        if (p.task->kind != kind || p.task->topic != topic)
            return;
        a.kind = kind == TaskKind::Lesson ? ActiveKind::Lesson : ActiveKind::Review;
        a.topic = topic;
        a.remedial = started.value("remedial", false);
        a.early = started.value("early", false);
        a.answered = int(p.task->answers.size());
    }
    const json *last = nullptr;
    for (const json &e : openEvents) {
        if (e["type"] == "asked" && a.kind == ActiveKind::Review)
            a.kps.push_back(pointOf(indexOf(e["topic"]), e["item"]));
        if (e["type"] == "answered" && a.kind == ActiveKind::Quiz) {
            a.quizLog.push_back({{"topic", indexOf(e["topic"])}, {"item", e["item"]}, {"response", e.value("response", "")},
                                 {"correct", e["correct"]}, {"seconds", e.value("seconds", 0.0)}});
            if (version >= 2 && e.contains("misconception") && e["misconception"].is_string() && !e.value("correct", false))
                a.quizLog.back()["misconception"] = e["misconception"]; // CONT.41
        }
        if (e["type"] == "asked" || e["type"] == "answered")
            last = &e;
    }
    active = a;
    if (!last && a.kind == ActiveKind::Lesson) {
        active->stage = Stage::LessonIntro;
        active->point = lessonPoint();
        return;
    }
    if (!last || ((*last)["type"] == "answered" && a.kind != ActiveKind::Lesson && a.kind != ActiveKind::Review)) {
        // A review's or quiz's next question is shown in the same call as its last event; a
        // record that stops short of it gets it now.
        question(now);
        return;
    }
    const int topic = indexOf((*last)["topic"]);
    const json &item = itemJson(topic, (*last)["item"]);
    const int point = pointOf(topic, item["id"]);
    if ((*last)["type"] == "asked") {
        if (served(item)) {
            show(item, topic, point, (*last)["at"]);
        } else {
            // CONT.38: an older record left a question open that is no longer served; the same
            // knowledge point asks one that is.
            Rng r = rng("item:" + std::to_string(learner().history.size()));
            ask(topic, point, r, now);
        }
        active->stage = Stage::Question;
        return;
    }
    show(item, topic, point, (*last)["at"]);
    Pending done;
    done.correct = (*last)["correct"];
    done.response = (*last).value("response", "");
    done.seconds = (*last).value("seconds", 0.0);
    if (version >= 2 && (*last).contains("misconception") && (*last)["misconception"].is_string() && !done.correct)
        done.note = (*last)["misconception"]; // CONT.41: the note shown with it
    done.committed = true;
    active->pending = done;
    active->stage = Stage::Feedback;
    if (!served(item))
        proceed(now); // CONT.38: no screen shows an item that is no longer served
}

/** Whether a saved open task is the one the record has open, at the same answer. */
bool Runtime::State::fitsRecord(const Active &a) const
{
    const Profile &p = learner();
    if (!a.item.empty() && a.kind != ActiveKind::Multistep && !served(itemJson(a.itemTopic, a.item)))
        return false; // CONT.38: a save on an item no longer served
    if (a.finished || a.stage == Stage::Placed)
        return !active; // a summary: nothing open in the record
    switch (a.kind) {
    case ActiveKind::Placement:
        return p.diagnostic && a.answered == int(p.diagnostic->answers.size());
    case ActiveKind::Quiz:
        return p.quiz.open && a.answered == int(p.quiz.open->answers.size());
    case ActiveKind::Multistep:
        return p.multisteps.current && p.multisteps.current->started && p.multisteps.current->multistep == a.multistep &&
               a.answered == int(p.multisteps.current->answers.size());
    case ActiveKind::Lesson:
    case ActiveKind::Review:
        return p.task && (p.task->kind == TaskKind::Lesson) == (a.kind == ActiveKind::Lesson) && p.task->topic == a.topic &&
               a.answered == int(p.task->answers.size());
    }
    return false;
}

} // namespace omalearn
