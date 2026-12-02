// The screens (spec/screens.md) and the learner's status, read off the learner reducer.
#include "state.h"

#include "check.h"

#include <algorithm>
#include <cmath>

namespace omalearn {

using json = nlohmann::json;
using namespace detail;

/** A question or one part of a stepped one: kind, prompt and what answering it needs. */
json Runtime::State::partScreen(const json &part, const std::vector<int> &order, const std::vector<std::vector<int>> &blankOrders) const
{
    json j = {{"kind", part["kind"]}, {"prompt", part.value("prompt", "")}};
    if (part["kind"] == "choice") {
        j["options"] = json::array();
        for (int i : order)
            j["options"].push_back(part["options"][size_t(i)]);
    }
    if (part["kind"] == "select") {
        // CONT.42: every blank's drop-down at once, each in its one order (CONT.25).
        j["blanks"] = json::array();
        for (size_t k = 0; k < part["blanks"].size(); ++k) {
            json options = json::array();
            for (int i : blankOrders[k])
                options.push_back(part["blanks"][k]["options"][size_t(i)]);
            j["blanks"].push_back({{"options", options}});
        }
    }
    if (part["kind"] == "number") {
        j["decimalMark"] = comma ? "," : ".";
        if (part.contains("unit"))
            j["unit"] = part["unit"];
    }
    return j;
}

json Runtime::State::itemScreen(const json &item) const
{
    if (item["kind"] != "stepped") {
        json j = partScreen(item, active->order, blankOrdersOf(item, active->itemTopic, 0));
        j["id"] = item["id"];
        return j;
    }
    // CONT.27: the parts one at a time, each after a right answer to the one before; the parts
    // answered show the answer given and, once the question is over, whether it was right.
    const json &parts = item["parts"];
    const int answered = int(active->partResponses.size());
    json j = {{"id", item["id"]}, {"kind", "stepped"}, {"prompt", item["prompt"]}, {"part", active->part}, {"parts", json::array()}};
    for (int k = 0; k <= active->part && k < int(parts.size()); ++k) {
        json p = partScreen(parts[size_t(k)], k == active->part ? active->order : orderOf(item, active->itemTopic, k),
                            blankOrdersOf(item, active->itemTopic, k));
        if (k < answered) {
            p["response"] = active->partResponses[size_t(k)];
            if (active->pending)
                p["correct"] = k + 1 < answered || active->pending->correct;
        }
        j["parts"].push_back(p);
    }
    return j;
}

json Runtime::State::taskScreen() const
{
    json j = {{"kind", active->kind}};
    if (active->kind == ActiveKind::Lesson || active->kind == ActiveKind::Review) {
        j["topic"] = idOf(active->topic);
        j["title"] = titleOf(active->topic);
    }
    if (active->kind == ActiveKind::Lesson) {
        j["point"] = active->point;
        j["points"] = points(active->topic);
        j["prerequisites"] = json::array(); // LES.27, GRAPH.15
        for (int t : lessonPrerequisites())
            j["prerequisites"].push_back({{"topic", idOf(t)}, {"title", titleOf(t)}});
    }
    if (active->kind == ActiveKind::Multistep) {
        const json &ms = multistepJson(active->multistep);
        j["id"] = ms["id"];
        j["title"] = ms.value("title", "");
        j["required"] = ms.value("required", false);
        j["question"] = std::min(active->answered + 1, active->questions);
        j["questions"] = active->questions;
    }
    if (active->kind == ActiveKind::Quiz) {
        if (!active->exam.empty())
            j["exam"] = active->exam; // QUIZ.42: a course exam, run as a quiz (QUIZ.43)
        if (active->practice)
            j["practice"] = true; // QUIZ.49: a practice test, run as a quiz
        j["question"] = std::min(active->answered + 1, active->questions);
        j["questions"] = active->questions;
        j["deadline"] = active->deadline;
    }
    return j;
}

json Runtime::State::screen(Day now) const
{
    if (elsewhere)
        return fromOther(otherState(*elsewhere).screen(now)); // REP.7
    if (aside)
        return asideScreen(now); // LES.9, LES.27
    if (!active)
        return {{"kind", "menu"}, {"tasks", menu(now)}};
    const Stage stage = active->stage;
    json s = {{"kind", stage}};
    if (active->kind != ActiveKind::Placement)
        s["task"] = taskScreen();
    else if (active->refresher)
        s["refresher"] = true; // PLACE.36
    if (stage == Stage::PlacementQuestion) {
        s["number"] = active->answered + 1;
        s["item"] = itemScreen(itemJson(active->itemTopic, active->item));
    } else if (stage == Stage::Placed) {
        // PLACE.21, PLACE.22: what the diagnostic credited; GRAPH.13: what is ready next.
        const std::vector<bool> known = learnedTopics(graph(), creditedTopics(learner()), enrolledCourse(learner()).masteryFloor);
        const std::vector<bool> ready = knowledgeFrontier(graph(), known);
        int learnedCount = 0;
        for (int t = 0; t < graph().size(); ++t)
            learnedCount += taught()[size_t(t)] && learned(t) ? 1 : 0;
        s["learned"] = learnedCount;
        s["topics"] = int(std::count(taught().begin(), taught().end(), true));
        // PLACE.39: the placement is the course progress (XP.27), as `status` gives it; the share
        // of answers right is no measure and is not shown. The multisteps are the first course's.
        const std::vector<MultistepDef> none;
        const std::vector<MultistepDef> &own = learner().enrolled == 0 ? method->multisteps : none;
        s["progress"] = courseProgress(learnedCount, s["topics"].get<int>(), passedRequiredMultisteps(own, learner().multisteps),
                                       requiredMultisteps(own));
        if (!active->promoted.empty())
            s["promoted"] = {{"id", active->promoted}, {"title", enrolledDef().title}}; // GRAPH.37
        s["ready"] = json::array();
        for (int t = 0; t < graph().size(); ++t)
            if (ready[size_t(t)])
                s["ready"].push_back({{"topic", idOf(t)}, {"title", titleOf(t)}});
    } else if (stage == Stage::LessonIntro) {
        const json &t = topicJson(active->topic);
        s["intro"] = t.value("intro", "");
        s["points"] = json::array();
        for (const json &kp : t["knowledgePoints"])
            s["points"].push_back(kp["title"]);
    } else if (stage == Stage::Example) {
        const json &kp = pointJson(active->topic, active->point);
        s["title"] = kp["title"];
        s["explanation"] = kp.value("explanation", "");
        if (kp.contains("example"))
            s["example"] = kp["example"];
    } else if (stage == Stage::MultistepContext) {
        // CONT.44: the shared context, before the first question.
        const json &ms = multistepJson(active->multistep);
        s["title"] = ms.value("title", "");
        s["context"] = ms.value("context", "");
    } else if (stage == Stage::Question) {
        const json &item = shownItem();
        s["kind"] = active->kind == ActiveKind::Quiz ? "quiz-question" : "question";
        s["item"] = itemScreen(item);
        if (active->kind == ActiveKind::Lesson)
            s["canShowExample"] = hasExample(active->point);
        if (active->kind == ActiveKind::Multistep)
            s["context"] = multistepJson(active->multistep).value("context", ""); // CONT.44: shared by every question
    } else if (stage == Stage::Feedback) {
        const json &item = shownItem();
        const Pending &p = *active->pending;
        s["item"] = itemScreen(item);
        s["correct"] = p.correct;
        s["response"] = p.response;
        s["expected"] = expectedText(item, comma);
        s["solution"] = item["solution"]; // CONT.18: the one solution, whatever the answer
        if (!p.note.empty())
            s["misconception"] = p.note; // CONT.41, CONT.40: beside the solution (CONT.37: or the right answer)
    } else if (stage == Stage::Summary) {
        s["passed"] = active->passed;
        s["xp"] = active->xp;
        if (!active->band.empty())
            s["band"] = active->band; // XP.10
        s["blownOff"] = active->blownOff; // XP.14, XP.17
        if (!active->promoted.empty())
            s["promoted"] = {{"id", active->promoted}, {"title", enrolledDef().title}}; // GRAPH.37
        if (active->kind == ActiveKind::Quiz) {
            int right = 0;
            s["questions"] = json::array();
            for (const json &q : active->quizLog) {
                right += q["correct"].get<bool>() ? 1 : 0;
                json row = {{"topic", idOf(q["topic"])}, {"response", q["response"]}, {"correct", q["correct"]}};
                if (!q["item"].get<std::string>().empty()) {
                    const json &item = itemJson(q["topic"], q["item"]);
                    row["prompt"] = item["prompt"];
                    row["expected"] = expectedText(item, comma);
                    row["solution"] = item["solution"];
                }
                if (!q.value("misconception", "").empty())
                    row["misconception"] = q["misconception"]; // CONT.41: with the solutions at the end (QUIZ.20)
                s["questions"].push_back(row);
            }
            s["right"] = right;
            s["score"] = active->questions > 0 ? double(right) / active->questions : 0.0; // QUIZ.21
            s["timeUp"] = active->timeUp;
            if (active->practice) {
                // QUIZ.50: no pass or fail; the estimated score it gave.
                const std::optional<double> &estimate = learner().practice.estimate[size_t(learner().enrolled)];
                s["practice"] = true;
                s["estimate"] = estimate ? json(*estimate) : json(nullptr);
            }
        }
        if (active->kind == ActiveKind::Multistep) {
            // CONT.46: right of questions against the 80 percent bar, each question with its solution.
            const json &ms = multistepJson(active->multistep);
            int right = 0;
            s["questions"] = json::array();
            for (size_t i = 0; i < active->quizLog.size(); ++i) {
                const json &q = active->quizLog[i];
                const json &item = ms["questions"][i];
                right += q["correct"].get<bool>() ? 1 : 0;
                json row = {{"topic", idOf(q["topic"])}, {"response", q["response"]}, {"correct", q["correct"]},
                            {"prompt", item["prompt"]}, {"expected", expectedText(item, comma)}, {"solution", item["solution"]}};
                if (!q.value("misconception", "").empty())
                    row["misconception"] = q["misconception"];
                s["questions"].push_back(row);
            }
            s["right"] = right;
            s["score"] = active->questions > 0 ? double(right) / active->questions : 0.0;
            s["required"] = ms.value("required", false);
        }
    }
    if (lessonOpen()) {
        // LES.28: the content on screen a flag can name.
        json flags = json::array();
        if (stage == Stage::LessonIntro)
            flags.push_back(flagOf(active->topic, "intro", ""));
        if (stage == Stage::Example) {
            json f = flagOf(active->topic, "example", pointJson(active->topic, active->point)["id"]);
            f["title"] = pointJson(active->topic, active->point)["title"];
            flags.push_back(f);
        }
        if (stage == Stage::Question || stage == Stage::Feedback)
            flags.push_back(flagOf(active->itemTopic, "question", active->item));
        if (stage == Stage::Feedback)
            flags.push_back(flagOf(active->itemTopic, "solution", active->item));
        s["flags"] = flags;
    }
    return s;
}

// --- Status --------------------------------------------------------------------------

json Runtime::State::coursesJson() const
{
    const Profile &p = learner();
    json out = json::array();
    for (size_t c = 0; c < course.courses.size(); c++) {
        const CourseDef &def = course.courses[c];
        const GraphCourse &g = method->courses[c];
        const std::vector<bool> known = learnedTopics(graph(), creditedTopics(p), g.masteryFloor);
        // GRAPH.37, CONT.49: the first course's required multisteps are part of its completion.
        const bool multistepsPassed =
            c != 0 || passedRequiredMultisteps(method->multisteps, p.multisteps) == requiredMultisteps(method->multisteps);
        json row = {{"id", def.id},
                    {"title", def.title},
                    {"enrolled", enrolled && p.enrolled == int(c)},
                    {"promotionOnly", def.promotionOnly},       // GRAPH.38
                    {"holisticAllowed", def.holisticAllowed},   // GRAPH.40
                    {"holistic", bool(p.holistic[c])},
                    {"testPrep", bool(p.testPrep[c])}, // SEL.29
                    {"complete", enrolled && isCourseComplete(g, known) && multistepsPassed}}; // GRAPH.37
        // SEL.27: the course's own topics, the ones a gravity mark may go on, and its marks.
        row["topics"] = json::array();
        for (int t : g.topics)
            row["topics"].push_back(idOf(t));
        row["gravity"] = json::array();
        for (int t : p.gravity[c])
            row["gravity"].push_back(idOf(t));
        if (!def.next.empty())
            row["next"] = def.next;
        // QUIZ.39, QUIZ.43: the course's exam settings; SEL.31, QUIZ.46: its review period.
        const CourseExams &x = p.exams[c];
        row["exams"] = {{"final", x.settings.finalOn},
                        {"midterms", x.settings.midterms},
                        {"window", windowJson(x.settings.window)},
                        {"reviewPeriod", enrolled && inReviewPeriod(p, int(c))},
                        {"finalPassed", x.finalPassed}};
        out.push_back(row);
    }
    return out;
}

// See spec/screens.md, "Topic states".
std::string Runtime::State::topicState(int t) const
{
    if (floor()[size_t(t)])
        return "mastered"; // GRAPH.33
    if (const auto &schedule = learner().schedules[size_t(t)])
        return repetitionInterval(schedule->reps) >= MASTERED_DAYS ? "mastered" : "learned"; // REP.8
    const Profile &p = learner();
    const bool begun = p.task && p.task->kind == TaskKind::Lesson && p.task->topic == t;
    return begun || tally.failedLesson[size_t(t)] ? "in-progress" : "not-started";
}

/** The knowledge profile's shading of a learned topic (REP.27), or nothing for one not learned. */
std::optional<double> Runtime::State::topicProgress(int t) const
{
    const bool onFloor = floor()[size_t(t)];
    const auto &schedule = learner().schedules[size_t(t)];
    if (!onFloor && !schedule)
        return std::nullopt;
    return profileProgress(schedule, onFloor); // GRAPH.33: a floor topic shows full mastery
}

json Runtime::State::status(Day now, Day utcOffset, const json &others) const
{
    const Profile &p = learner();
    json s;
    s["course"] = {{"id", course.course.id},
                   {"title", course.pack.value("title", "")},
                   {"version", course.pack.value("version", "")},
                   {"contentVersion", course.pack["contentVersion"]}};
    s["enrolled"] = enrolled;
    s["courses"] = coursesJson(); // GRAPH.37, GRAPH.38, GRAPH.40
    s["graphs"] = graphsJson(now); // REP.7, G-REP.11: the learner's other graphs
    s["placing"] = enrolled && (p.diagnostic.has_value() || p.diagnosticDue); // PLACE.5
    // XP.22: the total and the local day's XP; XP.24: against the daily goal, 40 until one is set.
    const int today = dayXp(p.xp, localDay(now, utcOffset), utcOffset);
    const int goal = dailyGoal(p.dailyGoal);
    s["xp"] = {{"total", totalXp(p)}, {"today", today}, {"goal", goal}, {"goalMet", goalMet(today, goal)}};
    s["league"] = leagueJson(now, utcOffset, others); // XP.29-31
    s["pace"] = pace(p.xp, now, utcOffset).perWeekday; // XP.25
    s["tasks"] = p.xp.size();
    const std::vector<MultistepDef> &defs = method->multisteps;
    int learnedCount = 0, taughtCount = 0, due = 0;
    std::vector<int> unlearnedKps;
    s["topics"] = json::array();
    for (const json &tj : course.pack["topics"]) {
        const int t = *graph().find(tj["id"]);
        json row = {{"id", tj["id"]}, {"title", tj["title"]}, {"state", topicState(t)}};
        if (const std::optional<double> progress = topicProgress(t))
            row["progress"] = *progress; // REP.27
        if (const auto &schedule = p.schedules[size_t(t)]) {
            row["retrievability"] = currentMemory(*schedule, now); // REP.9
            row["dueAt"] = dueAt(*schedule);                       // REP.10
            if (taught()[size_t(t)] && isDue(*schedule, now))
                ++due;
        }
        if (taught()[size_t(t)]) {
            ++taughtCount;
            learnedCount += learned(t) ? 1 : 0;
            if (!learned(t))
                unlearnedKps.push_back(points(t));
        }
        s["topics"].push_back(row);
    }
    s["learned"] = learnedCount;
    s["taught"] = taughtCount;
    s["due"] = due;
    // XP.27: the share of the course's topics learned and required multisteps passed. XP.26: the
    // local day the course should be done at the current pace, or null without an estimate, the
    // required multisteps not yet passed counted in. GRAPH.37, CONT.49: complete.
    // The multisteps are the first course's (spec/course-format.md), so only it counts them.
    const std::vector<MultistepDef> none;
    const std::vector<MultistepDef> &own = p.enrolled == 0 ? defs : none;
    s["progress"] = courseProgress(learnedCount, taughtCount, passedRequiredMultisteps(own, p.multisteps),
                                   requiredMultisteps(own));
    const std::optional<long long> done =
        completionDay(p.xp, now, utcOffset, remainingNominalXp(unlearnedKps, unpassedRequiredQuestions(own, p.multisteps)));
    s["completion"] = done ? json(*done) : json(nullptr);
    s["complete"] = courseComplete(learnedCount, taughtCount, own, p.multisteps);
    // QUIZ.50: in a course with practice tests, the latest estimated score takes the place of
    // `progress` for the learner; null says there is no estimate yet.
    if (enrolled && enrolledCourse(p).practice) {
        const std::optional<double> &estimate = p.practice.estimate[size_t(p.enrolled)];
        s["estimate"] = estimate ? json(*estimate) : json(nullptr);
    }
    s["multisteps"] = json::array();
    for (size_t m = 0; m < defs.size(); ++m) {
        const json &ms = multistepJson(int(m));
        const bool isDone = m < p.multisteps.done.size() && p.multisteps.done[m];
        const bool onMenu = p.multisteps.current && p.multisteps.current->multistep == int(m);
        const std::string state = isDone ? (defs[m].required ? "passed" : "done") : onMenu ? "offered" : "waiting";
        s["multisteps"].push_back({{"id", ms["id"]}, {"title", ms.value("title", "")}, {"required", defs[m].required},
                                   {"state", state}, {"runs", m < p.multisteps.runs.size() ? p.multisteps.runs[m] : 0}});
    }
    return s;
}

} // namespace omalearn
