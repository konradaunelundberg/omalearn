// The record read into the learner reducer. Formats: spec/record-format.md.
#include "omalearn/record.h"

#include <stdexcept>
#include <utility>

namespace omalearn {

using json = nlohmann::json;

QuestionId questionId(const std::string &topic, const std::string &item) { return topic + "/" + item; }

RecordReader::RecordReader(std::shared_ptr<const ProfileCourse> course_, std::string courseId_)
    : course(std::move(course_)), courseId(std::move(courseId_)), state(newProfile(course))
{
}

void RecordReader::read(const std::string &line)
{
    ++lines;
    if (line.find_first_not_of(" \t\r\n") == std::string::npos)
        return; // blank lines are skipped anywhere
    try {
        const json e = json::parse(line);
        if (format == 0) {
            if (!e.is_object() || e.value("record", "") != "omalearn" || !e.contains("version"))
                throw std::runtime_error("the record has no header");
            const int version = e.at("version");
            if (version < 1 || version > RECORD_FORMAT_VERSION)
                throw std::runtime_error("the record is version " + std::to_string(version) +
                                         ", which this version cannot read");
            format = version;
            return;
        }
        if (e.is_object() && e.contains("record")) {
            // A version-1 record that a newer runtime goes on with gets a second header; the
            // events after it are of that version (spec/record-format.md, Header).
            const int version = e.at("version");
            if (e.value("record", "") != "omalearn" || version < format || version > RECORD_FORMAT_VERSION)
                throw std::runtime_error("a second header must name a version from " + std::to_string(format) +
                                         " to " + std::to_string(RECORD_FORMAT_VERSION));
            format = version;
            v1Answers.clear();
            v1Finished = false;
            return;
        }
        event(e);
    } catch (const std::exception &error) {
        throw std::runtime_error("record line " + std::to_string(lines) + ": " + error.what());
    }
}

int RecordReader::topic(const json &id) const
{
    const std::string name = id.get<std::string>();
    if (const std::optional<int> t = course->graph.find(name))
        return *t;
    throw std::runtime_error("the record names topic \"" + name + "\", which the course does not have");
}

int RecordReader::courseIndex(const json &id) const
{
    const std::string name = id.get<std::string>();
    for (std::size_t c = 0; c < course->courses.size(); c++)
        if (course->courses[c].id == name)
            return int(c);
    throw std::runtime_error("the record names course \"" + name + "\", which the graph does not have");
}

void RecordReader::event(const json &e)
{
    const std::string type = e.at("type");
    const Day at = e.at("at");
    if (type == "enrolled") {
        if (e.at("course") != courseId)
            throw std::runtime_error("the record is for course \"" + e["course"].get<std::string>() + "\", not \"" +
                                     courseId + "\"");
        std::vector<OtherGraph> others = std::move(state.others); // REP.7: not this record's
        state = newProfile(course);
        state.others = std::move(others);
        enrolled = true;
        v1Answers.clear();
        v1Finished = false;
        // Version 1: a placement test started with enrolling; it is the first diagnostic.
        if (format == 1 && e.value("placement", false))
            apply(DiagnosticStarted{at, DiagnosticKind::First, false}); // PLACE.35: recorded without re-assessment
        return;
    }
    if (!enrolled)
        throw std::runtime_error("the record has \"" + type + "\" before enrolling");
    if (format == 1) {
        eventV1(type, e, at);
        // Version 1, Q32: a learner who enrolled without the placement test stops owing the first
        // diagnostic for good once a topic of the course itself is learned (PLACE.5, GRAPH.12).
        if (state.diagnosticDue && !state.diagnostic)
            for (int t : enrolledCourse(state).topics)
                if (state.schedules[std::size_t(t)]) {
                    state.diagnosticDue = false;
                    break;
                }
    } else {
        eventV2(type, e, at);
    }
}

void RecordReader::eventV2(const std::string &type, const json &e, Day at)
{
    if (type == "asked") {
        // CONT.30: a multistep's questions are its own, not a topic's items, so not in the history.
        if (e.value("task", "") == "multistep")
            return;
        // LES.26, PLACE.33: every question shown is in the history, a diagnostic one too, even
        // when it was left unanswered at a pause; that earns nothing (XP.8).
        const QuestionId question = questionId(e.at("topic"), e.at("item"));
        apply(QuestionAsked{question});
        if (e.value("task", "") == "diagnostic")
            diagnosticShown = question;
    } else if (type == "started") {
        const std::string task = e.at("task");
        if (task == "quiz" && e.contains("exam")) // QUIZ.42, QUIZ.45: a course exam in the quiz slot
            apply(ExamStarted{e.at("exam") == "final" ? ExamKind::Final : ExamKind::Midterm, e.value("retake", false), at,
                              e.value("seed", std::uint32_t(0))});
        else if (task == "quiz" && e.value("practice", false)) // QUIZ.49: a practice test in the quiz slot
            apply(PracticeStarted{at, e.value("seed", std::uint32_t(0))});
        else if (task == "quiz")
            apply(QuizStarted{e.value("retake", false), at, e.value("seed", std::uint32_t(0))});
        else if (task == "multistep")
            apply(MultistepStarted{at}); // CONT.44: the multistep on the menu
        else if (task == "lesson" || task == "review")
            apply(TaskStarted{task == "lesson" ? TaskKind::Lesson : TaskKind::Review, topic(e.at("topic")), at});
    } else if (type == "answered") {
        const TaskAnswer answer{e.at("correct"), e.value("seconds", 0.0)};
        if (e.at("task") == "quiz")
            apply(QuizAnswered{answer.correct, answer.seconds, at});
        else if (e.at("task") == "multistep")
            apply(MultistepAnswered{answer.correct, answer.seconds, at}); // CONT.44-47: the last one ends it
        else
            apply(TaskAnswered{answer, at});
    } else if (type == "finished") {
        const json &outcome = e.at("outcome");
        const std::string kind = outcome.at("kind");
        if (kind == "quiz") {
            apply(QuizEnded{at}); // QUIZ.22, QUIZ.23: the reducer ends and grades it
            return;
        }
        if (kind == "multistep")
            return; // for reading: the reducer ended it at its last answer (CONT.44)
        // The pass or fail, q and reach come from the task's answers (LES.16-19, REV.16-19).
        const int t = topic(outcome.at("topic"));
        const TaskKind k = kind == "lesson" ? TaskKind::Lesson : TaskKind::Review;
        std::vector<TaskAnswer> answers;
        if (state.task && state.task->kind == k && state.task->topic == t)
            answers = state.task->answers;
        if (k == TaskKind::Lesson)
            apply(LessonFinished{t, std::move(answers), at});
        else
            apply(ReviewFinished{t, std::move(answers), at});
    } else if (type == "diagnostic-started") {
        // PLACE.5: the kind, `first` when missing (the boolean `supplemental` of earlier records
        // names a supplemental one); PLACE.35: re-assessment only where the record says it ran.
        const std::string kind = e.value("kind", e.value("supplemental", false) ? "supplemental" : "first");
        const DiagnosticKind k = kind == "refresher"      ? DiagnosticKind::Refresher
                                 : kind == "supplemental" ? DiagnosticKind::Supplemental
                                                          : DiagnosticKind::First;
        apply(DiagnosticStarted{at, k, e.value("reassess", false)});
    } else if (type == "placement-answered") {
        // LES.26: in the history once. Records written before diagnostic questions had `asked`
        // events put it there through its answer.
        if (e.contains("item")) {
            const QuestionId question = questionId(e.at("topic"), e.at("item"));
            if (diagnosticShown != question)
                apply(QuestionAsked{question});
        }
        diagnosticShown.reset();
        const bool dontKnow = e.value("dontKnow", false) || e.value("response", "") == "declined";
        apply(DiagnosticAnswered{{topic(e.at("topic")), e.value("response", "") == "correct", e.value("seconds", 0.0),
                                  dontKnow},
                                 at}); // PLACE.14-16
    } else if (type == "clean-slate") {
        apply(CleanSlate{at}); // PLACE.38, G-PLACE.20
    } else if (type == "menu") {
        apply(MenuAsked{at}); // SEL.22, SEL.26: the menu as offered then
    } else if (type == "goal") {
        if (e.at("goal").is_number_integer())
            apply(GoalSet{e.at("goal").get<int>()}); // XP.24
    } else if (type == "leagues") {
        apply(LeaguesChosen{e.at("takingPart").get<bool>()}); // XP.29
    } else if (type == "course") {
        apply(CourseChosen{courseIndex(e.at("course"))}); // GRAPH.38; a refused choice changes nothing
    } else if (type == "holistic") {
        apply(HolisticSet{courseIndex(e.at("course")), e.at("on").get<bool>()}); // GRAPH.40
    } else if (type == "gravity") {
        // SEL.27: a refused mark (a sixth, or off the course's topics) changes nothing.
        apply(GravitySet{courseIndex(e.at("course")), topic(e.at("topic")), e.at("on").get<bool>()});
    } else if (type == "test-prep") {
        // SEL.29: a promotion-only course the learner is not in is refused and changes nothing.
        apply(TestPrepSet{courseIndex(e.at("course")), e.at("on").get<bool>()});
    } else if (type == "exams") {
        // QUIZ.39, QUIZ.43: the course's exam settings as set then; invalid markers change nothing.
        ExamSettings settings;
        settings.finalOn = e.at("final").get<bool>();
        settings.midterms = e.at("midterms").get<std::vector<double>>();
        if (const auto w = e.find("window"); w != e.end() && w->is_object())
            settings.window = ExamWindow{w->at("from").get<double>(), w->at("until").get<double>()};
        apply(ExamsSet{courseIndex(e.at("course")), settings, at});
    } else if (type == "league-settled") {
        apply(LeagueSettled{e.at("week").get<long long>(), e.at("weekXp").get<int>(),
                            e.at("others").get<std::vector<int>>()}); // XP.32; `tier` is for reading
    }
    // `placed` and other types are for reading: what they say is derived on replay. A `flag`
    // is for the course's authors and never evidence about the learner (LES.28, CONT.20).
}

std::vector<TaskAnswer> RecordReader::takeV1Answers(const std::string &task, int t)
{
    std::vector<TaskAnswer> out;
    std::erase_if(v1Answers, [&](const V1Answer &a) {
        if (a.task != task || a.topic != t)
            return false;
        out.push_back(a.answer);
        return true;
    });
    return out;
}

void RecordReader::eventV1(const std::string &type, const json &e, Day at)
{
    if (type == "placement-answered") {
        // Weight 1 (seconds 0 is within PLACE.16's limit); "declined" is "I don't know" (PLACE.14).
        if (e.contains("item"))
            apply(QuestionAsked{questionId(e.at("topic"), e.at("item"))}); // LES.26
        const std::string response = e.at("response");
        apply(DiagnosticAnswered{{topic(e.at("topic")), response == "correct", 0, response == "declined"}, at});
    } else if (type == "placed") {
        apply(DiagnosticEnded{at});
    } else if (type == "answered") {
        // Every question of a task comes before its `finished` events; the next task's first
        // answer drops what a task left over (a contrast review's partner questions).
        if (v1Finished) {
            v1Answers.clear();
            v1Finished = false;
        }
        const std::string task = e.value("task", "");
        const int t = topic(e.at("topic"));
        if (e.contains("item"))
            apply(QuestionAsked{questionId(e.at("topic"), e.at("item"))}); // LES.26
        v1Answers.push_back({task, t, {e.at("correct"), e.value("seconds", 0.0)}, at});
    } else if (type == "finished") {
        v1Finished = true;
        const json &outcome = e.at("outcome");
        const std::string kind = outcome.at("kind");
        const int xp = e.value("xp", 0); // XP.22: old awards stay in the total
        if (kind == "quiz") {
            // An original quiz; answer times from its `answered` events when they match.
            std::vector<V1Answer> asked;
            for (const V1Answer &a : v1Answers)
                if (a.task == "quiz")
                    asked.push_back(a);
            std::erase_if(v1Answers, [](const V1Answer &a) { return a.task == "quiz"; });
            RecordedQuiz quiz{{}, xp, at};
            const json &answers = outcome.at("answers");
            for (std::size_t i = 0; i < answers.size(); i++) {
                const bool matched = asked.size() == answers.size();
                quiz.answers.push_back({topic(answers[i].at("topic")), answers[i].at("correct"),
                                        matched ? asked[i].answer.seconds : 0, matched ? asked[i].at : at});
            }
            apply(quiz);
            return;
        }
        const int t = topic(outcome.at("topic"));
        RecordedResult recorded{outcome.at("passed"), outcome.value("stuckAt", 0), xp};
        if (kind == "lesson")
            apply(LessonFinished{t, takeV1Answers("lesson", t), at, recorded});
        else
            apply(ReviewFinished{t, takeV1Answers("review", t), at, recorded});
    }
    // Other types are for reading.
}

Profile replayRecord(std::shared_ptr<const ProfileCourse> course, const std::string &courseId,
                     const std::vector<std::string> &lines)
{
    RecordReader reader(std::move(course), courseId);
    for (const std::string &line : lines)
        reader.read(line);
    if (reader.version() == 0)
        throw std::runtime_error("the record has no header");
    return reader.profile();
}

} // namespace omalearn
