// The record: emitting events, applying them (live and on replay), and the open task as
// saved to active.json. Both formats are in spec/record-format.md.
#include "state.h"

#include <cmath>

namespace omalearn {

using json = nlohmann::json;

namespace detail {

// QuizAnswer, Part and Active as they are saved in active.json. Fields added after the first
// release (`marks`, `sureMisses`, `parts`, a quiz answer's `guess` and `unsure`) may be missing.

static json answersJson(const std::vector<QuizAnswer> &from)
{
    json out = json::array();
    for (const QuizAnswer &a : from)
        out.push_back({{"topic", a.topic}, {"correct", a.correct}, {"guess", a.guess}, {"unsure", a.unsure}});
    return out;
}

static std::vector<QuizAnswer> answersFrom(const json &from)
{
    std::vector<QuizAnswer> out;
    for (const json &q : from)
        out.push_back({q.at("topic"), q.at("correct"), q.value("guess", 0.0), q.value("unsure", false)});
    return out;
}

static json partJson(const Part &p) { return {{"progress", p.progress.toJson()}, {"passed", p.passed}, {"grade", p.grade}}; }

static Part partFrom(const json &j)
{
    Part p;
    p.progress = ReviewProgress::fromJson(j.at("progress"));
    if (j.at("passed").is_boolean())
        p.passed = j["passed"].get<bool>();
    j.at("grade").get_to(p.grade);
    return p;
}

void to_json(json &j, const Active &a)
{
    j = {{"kind", a.kind},         {"task", a.task.toJson()},   {"stage", a.stage},       {"point", a.point},
         {"item", a.item},         {"itemTopic", a.itemTopic},  {"order", a.order},       {"seen", a.seen},
         {"shownAt", a.shownAt},   {"answers", answersJson(a.answers)}, {"quizLog", a.quizLog}, {"deadline", a.deadline},
         {"timeUp", a.timeUp},     {"tryFirst", a.tryFirst},    {"passed", a.passed},     {"xp", a.xp},
         {"finished", a.finished}, {"marks", answersJson(a.marks)}, {"sureMisses", a.sureMisses}};
    for (const Part &part : a.parts)
        j["parts"].push_back(partJson(part));
    if (a.lesson)
        j["lesson"] = a.lesson->toJson();
    if (a.review)
        j["review"] = a.review->toJson();
    if (a.exampleFor)
        j["exampleFor"] = *a.exampleFor;
    if (a.pending)
        j["pending"] = *a.pending;
}

void from_json(const json &j, Active &a)
{
    j.at("kind").get_to(a.kind);
    a.task = Task::fromJson(j.at("task"));
    j.at("stage").get_to(a.stage);
    j.at("point").get_to(a.point);
    j.at("item").get_to(a.item);
    j.at("itemTopic").get_to(a.itemTopic);
    j.at("order").get_to(a.order);
    j.at("seen").get_to(a.seen);
    j.at("shownAt").get_to(a.shownAt);
    a.answers = answersFrom(j.at("answers"));
    a.marks = answersFrom(j.value("marks", json::array()));
    a.sureMisses = j.value("sureMisses", std::vector<int>{});
    for (const json &part : j.value("parts", json::array()))
        a.parts.push_back(partFrom(part));
    a.quizLog = j.at("quizLog");
    j.at("deadline").get_to(a.deadline);
    j.at("timeUp").get_to(a.timeUp);
    j.at("tryFirst").get_to(a.tryFirst);
    j.at("passed").get_to(a.passed);
    j.at("xp").get_to(a.xp);
    j.at("finished").get_to(a.finished);
    if (j.contains("lesson"))
        a.lesson = LessonProgress::fromJson(j["lesson"]);
    if (j.contains("review"))
        a.review = ReviewProgress::fromJson(j["review"]);
    if (j.contains("exampleFor"))
        a.exampleFor = j["exampleFor"].get<int>();
    if (j.contains("pending"))
        a.pending = j["pending"].get<Pending>();
}

} // namespace detail

using namespace detail;

void Runtime::State::emit(json event, Day at)
{
    if (lines == 0) {
        pending.push_back(json{{"record", "omalearn"}, {"version", RECORD_VERSION}}.dump());
        ++lines;
    }
    event["at"] = at;
    apply(event);
    pending.push_back(event.dump());
    ++lines;
}

void Runtime::State::apply(const json &e)
{
    const std::string type = e.at("type");
    const Day at = e.at("at");
    if (type == "enrolled") {
        if (e.at("course") != course.course.id)
            throw std::runtime_error("the record is for course \"" + e["course"].get<std::string>() + "\", not \"" +
                                     course.course.id + "\"");
        profile = Profile();
        profile.enrolled = true;
        profile.seed = e.at("seed");
        profile.xpDay = std::floor(at);
        if (e.value("placement", false))
            profile.placement = Placement{engine.belief->prior(e.at("level").get<double>()), {}};
        else
            profile.learner = startLearner(engine, at, std::nullopt, profile.seed);
        return;
    }
    if (!profile.enrolled)
        throw std::runtime_error("the record has \"" + type + "\" before enrolling");
    if (type == "placement-answered") {
        if (!profile.placement)
            throw std::runtime_error("the record has a placement answer after placement");
        Observation o;
        o.topic = indexOf(e.at("topic"));
        o.response = responseFromName(e.at("response"));
        o.guess = e.at("guess");
        o.mayDecline = true;
        o.retrievability = 1;
        profile.placement->belief = engine.belief->observe(profile.placement->belief, o);
        profile.placement->asked.push_back(o.topic);
    } else if (type == "placed") {
        if (profile.placement) {
            profile.learner = startLearner(engine, at, profile.placement->belief, profile.seed);
            profile.placement.reset();
        }
    } else if (type == "answered") {
        if (e.contains("confidence"))
            if (const auto confidence = parseName<Confidence>(e["confidence"].get<std::string>())) {
                auto &[answers, wrong] = profile.confidence[*confidence];
                ++answers;
                wrong += e.at("correct").get<bool>() ? 0 : 1;
            }
        // Lessons teach as they ask, so only reviews and quizzes test the prediction.
        const std::string task = e.value("task", "");
        if (e.contains("predicted") && (task == "review" || task == "quiz"))
            profile.predictions.add(e["predicted"].get<double>(), e.at("correct").get<bool>());
    } else if (type == "finished") {
        if (!profile.learner)
            throw std::runtime_error("the record has a finished task before placement");
        profile.learner = applyOutcome(engine, *profile.learner, outcomeOf(e.at("outcome"), at));
        const int xp = e.at("xp");
        const double day = std::floor(at);
        profile.xpToday = (day == profile.xpDay ? profile.xpToday : 0) + xp;
        profile.xpDay = day;
        profile.xp += xp;
    }
    // Other types are for reading, not for rebuilding the learner.
}

json Runtime::State::logged(const Outcome &o) const
{
    if (o.kind == TaskKind::Quiz) {
        json answers = json::array();
        for (const QuizAnswer &a : o.answers) {
            json answer = {{"topic", idOf(a.topic)}, {"correct", a.correct}};
            if (a.guess > 0)
                answer["guess"] = a.guess;
            if (a.unsure)
                answer["unsure"] = true;
            answers.push_back(answer);
        }
        return {{"kind", "quiz"}, {"answers", answers}};
    }
    json j = {{"kind", taskKindName(o.kind)}, {"topic", idOf(o.topic)}, {"passed", o.passed}};
    if (o.passed)
        j["grade"] = o.grade;
    else if (o.kind == TaskKind::Lesson)
        j["stuckAt"] = o.stuckAt;
    if (o.guess > 0)
        j["guess"] = o.guess;
    if (!o.sureMisses.empty()) {
        j["sureMisses"] = json::array();
        for (const int t : o.sureMisses)
            j["sureMisses"].push_back(idOf(t));
    }
    if (o.kind == TaskKind::Review && o.mixedWith) {
        j["mixedWith"] = idOf(*o.mixedWith);
        if (o.mixedPassed)
            j["mixedPassed"] = *o.mixedPassed;
        if (o.mixedGuess > 0)
            j["mixedGuess"] = o.mixedGuess;
    }
    return j;
}

Outcome Runtime::State::outcomeOf(const json &o, Day at) const
{
    const std::string kind = o.at("kind");
    if (kind == "quiz") {
        std::vector<QuizAnswer> answers;
        for (const json &a : o.at("answers"))
            answers.push_back({indexOf(a.at("topic")), a.at("correct"), a.value("guess", 0.0), a.value("unsure", false)});
        return Outcome::quiz(at, answers);
    }
    const int topic = indexOf(o.at("topic"));
    const bool passed = o.at("passed");
    Outcome out;
    if (kind == "lesson") {
        out = passed ? Outcome::lessonPassed(topic, at, o.at("grade")) : Outcome::lessonFailed(topic, at, o.at("stuckAt"));
    } else {
        std::optional<int> mixed;
        if (o.contains("mixedWith"))
            mixed = indexOf(o["mixedWith"]);
        out = passed ? Outcome::reviewPassed(topic, at, o.at("grade"), mixed) : Outcome::reviewFailed(topic, at, mixed);
        if (o.contains("mixedPassed"))
            out.mixedPassed = o["mixedPassed"].get<bool>();
        out.mixedGuess = o.value("mixedGuess", 0.0);
    }
    out.guess = o.value("guess", 0.0);
    for (const json &t : o.value("sureMisses", json::array()))
        out.sureMisses.push_back(indexOf(t));
    return out;
}

/** XP is minutes of focused work for a typical learner; a failed task earns none, its work comes back. */
int Runtime::State::earned(const Outcome &o) const
{
    if (o.kind == TaskKind::Quiz) {
        int right = 0;
        for (const QuizAnswer &a : o.answers)
            right += a.correct ? 1 : 0;
        return int(std::round(right * QUIZ_QUESTION_MINUTES));
    }
    if (!o.passed)
        return 0;
    return int(std::round(o.kind == TaskKind::Lesson ? graph().topics[size_t(o.topic)].lessonMinutes : REVIEW_MINUTES));
}

} // namespace omalearn
