// The daily goal and the weekly leagues: setting them, the leaderboard in status, and settling
// last week's league. The other members of the learner's league are not in the record (one
// record holds one learner): the front end hands them in (spec/screens.md, "Other calls").
#include "state.h"

namespace omalearn {

using json = nlohmann::json;
using detail::misuse;

namespace {

/** One other member of the learner's league, as the front end gives them (XP.30, XP.31). */
struct Member
{
    std::string name;
    int weekXp = 0;
};

std::vector<Member> membersOf(const json &others)
{
    std::vector<Member> out;
    if (others.is_null())
        return out; // no one else given: the learner is alone in their league
    if (!others.is_array())
        throw misuse("the other league members are a list of {name, weekXp}");
    for (const json &o : others) {
        if (!o.is_object() || !o.contains("weekXp") || !o["weekXp"].is_number_integer())
            throw misuse("each other league member has a whole-number weekXp");
        out.push_back({o.value("name", ""), o["weekXp"].get<int>()});
    }
    return out;
}

} // namespace

json Runtime::State::leagueJson(Day now, Day utcOffset, const json &others) const
{
    const Profile &p = learner();
    if (p.league.optedOut)
        return {{"takingPart", false}, {"tier", p.league.tier}}; // XP.29: on no leaderboard, tier kept
    const std::vector<Member> members = membersOf(others);
    // XP.31: the week XP of the current local week; XP.30: the league is the learner and the
    // others taking part in their tier now, as given.
    const int mine = weekXp(p.xp, weekStart(localDay(now, utcOffset)), utcOffset);
    std::vector<int> week = {mine};
    for (const Member &m : members)
        week.push_back(m.weekXp);
    json board = json::array();
    for (const LeaderboardRow &row : leaderboard(week)) {
        json line = {{"weekXp", row.weekXp}, {"rank", row.rank}};
        if (row.member == 0)
            line["you"] = true;
        else if (const std::string &name = members[size_t(row.member - 1)].name; !name.empty())
            line["name"] = name;
        board.push_back(line);
    }
    return {{"takingPart", true}, {"tier", p.league.tier}, {"weekXp", mine}, {"leaderboard", board}};
}

json Runtime::State::set(const json &input, Day now, Day utcOffset)
{
    if (!input.is_object() || input.size() != 1 ||
        !(input.contains("goal") || input.contains("leagues") || input.contains("course") || input.contains("holistic") ||
          input.contains("gravity") || input.contains("testPrep") || input.contains("exams") || input.contains("refresher") ||
          input.contains("cleanSlate")))
        throw misuse("set takes {goal}, {leagues}, {course}, {holistic}, {gravity}, {testPrep}, {exams}, {refresher} or {cleanSlate}");
    if (input.contains("course"))
        return chooseCourse(input["course"], now, utcOffset);
    if (!enrolled)
        throw misuse("enrol first: begin the placement test");
    if (input.contains("holistic"))
        return setHolistic(input["holistic"], now, utcOffset);
    if (input.contains("gravity"))
        return setGravity(input["gravity"], now, utcOffset);
    if (input.contains("testPrep"))
        return setTestPrep(input["testPrep"], now, utcOffset);
    if (input.contains("exams"))
        return setExams(input["exams"], now, utcOffset);
    if (input.contains("refresher"))
        return askRefresher(input["refresher"], now, utcOffset);
    if (input.contains("cleanSlate"))
        return askCleanSlate(input["cleanSlate"], now, utcOffset);
    const Profile &p = learner();
    if (input.contains("goal")) {
        // XP.24: a whole number of XP, 1 or more, holding at once; whoever sets it.
        const json &requested = input["goal"];
        const std::optional<int> goal = requested.is_number() ? acceptDailyGoal(requested.get<double>()) : std::nullopt;
        if (!goal)
            return withIssue(status(now, utcOffset, nullptr), "The daily goal is a whole number of XP, 1 or more.");
        if (*goal != dailyGoal(p.dailyGoal))
            emit({{"type", "goal"}, {"goal", *goal}}, now);
    } else {
        // XP.29: opting out or back in at any time; the tier is kept either way.
        if (!input["leagues"].is_boolean())
            throw misuse("leagues is true (take part) or false (opt out)");
        const bool takingPart = input["leagues"];
        if (takingPart == p.league.optedOut)
            emit({{"type", "leagues"}, {"takingPart", takingPart}}, now);
    }
    return status(now, utcOffset, nullptr);
}

json Runtime::State::chooseCourse(const json &id, Day now, Day utcOffset)
{
    if (!id.is_string())
        throw misuse("course is the id of a course of the package");
    const auto chosen = std::find_if(course.courses.begin(), course.courses.end(), [&](const CourseDef &c) { return c.id == id.get<std::string>(); });
    if (chosen == course.courses.end())
        throw misuse("the package has no course \"" + id.get<std::string>() + "\"");
    if (chosen->promotionOnly) // GRAPH.38
        return withIssue(status(now, utcOffset, nullptr), "This course is reached only by finishing the one before it.");
    if (elsewhere || (active && !active->finished && active->stage != detail::Stage::Placed && active->kind != detail::ActiveKind::Placement))
        return withIssue(status(now, utcOffset, nullptr), "Finish the open task first.");
    if (!enrolled) // enrolling and choosing at once: a new learner may start in any course they may enter
        emit({{"type", "enrolled"}, {"course", course.course.id}, {"contentVersion", course.pack["contentVersion"]},
              {"seed", learnerSeed}},
             now);
    if (chosen - course.courses.begin() != learner().enrolled) {
        // PLACE.33: an open diagnostic is paused, and goes on when the learner comes back. The
        // question on screen was recorded as asked when shown.
        active.reset();
        emit({{"type", "course"}, {"course", chosen->id}}, now);
    }
    offerMenu(now);
    return status(now, utcOffset, nullptr);
}

json Runtime::State::setHolistic(const json &on, Day now, Day utcOffset)
{
    if (!on.is_boolean())
        throw misuse("holistic is true (on) or false (off)");
    const Profile &p = learner();
    const CourseDef &def = enrolledDef();
    if (on.get<bool>() && !def.holisticAllowed) // GRAPH.40
        return withIssue(status(now, utcOffset, nullptr), "This course has no holistic mode.");
    if (on.get<bool>() != bool(p.holistic[size_t(p.enrolled)])) {
        emit({{"type", "holistic"}, {"course", def.id}, {"on", on}}, now);
        offerMenu(now); // GRAPH.40: the lesson candidates change
    }
    return status(now, utcOffset, nullptr);
}

json Runtime::State::setGravity(const json &mark, Day now, Day utcOffset)
{
    if (!mark.is_object() || !mark.contains("topic") || !mark["topic"].is_string() || !mark.contains("on") ||
        !mark["on"].is_boolean())
        throw misuse("gravity is {topic, on}: a topic id, and true (mark) or false (take the mark off)");
    const std::string id = mark["topic"];
    const std::optional<int> topic = graph().find(id);
    if (!topic)
        throw misuse("the course has no topic \"" + id + "\"");
    const Profile &p = learner();
    const bool on = mark["on"];
    // SEL.27: on a topic of the course the learner is in, at most GRAVITY_MARKS of them; taken
    // off at any time, also while a task is open.
    switch (gravityChange(p, p.enrolled, *topic, on)) {
    case GravityChange::NotInCourse:
        return withIssue(status(now, utcOffset, nullptr), "This topic is not one of the course's own.");
    case GravityChange::Full:
        return withIssue(status(now, utcOffset, nullptr), "A course holds at most 5 marked topics. Take one off first.");
    case GravityChange::Holds:
        break;
    case GravityChange::Changes:
        emit({{"type", "gravity"}, {"course", enrolledDef().id}, {"topic", id}, {"on", on}}, now);
        offerMenu(now); // SEL.28: the pulled lessons change
        break;
    }
    return status(now, utcOffset, nullptr);
}

json Runtime::State::setTestPrep(const json &mode, Day now, Day utcOffset)
{
    if (!mode.is_object() || !mode.contains("course") || !mode["course"].is_string() || !mode.contains("on") ||
        !mode["on"].is_boolean())
        throw misuse("testPrep is {course, on}: a course id, and true (on) or false (off)");
    const std::string id = mode["course"];
    const auto def = std::find_if(course.courses.begin(), course.courses.end(), [&](const CourseDef &c) { return c.id == id; });
    if (def == course.courses.end())
        throw misuse("the package has no course \"" + id + "\"");
    const int c = int(def - course.courses.begin());
    const Profile &p = learner();
    const bool on = mode["on"];
    // SEL.29: any course the learner could choose (GRAPH.38), or the one they are in.
    if (!testPrepSwitchable(p, c))
        return withIssue(status(now, utcOffset, nullptr), "This course is reached only by finishing the one before it.");
    if (on != bool(p.testPrep[size_t(c)])) {
        emit({{"type", "test-prep"}, {"course", id}, {"on", on}}, now);
        offerMenu(now); // SEL.30: early reviews come or go; GRAPH.37: switched off, promotion follows
    }
    return status(now, utcOffset, nullptr);
}

json Runtime::State::askRefresher(const json &ask, Day now, Day utcOffset)
{
    if (!ask.is_boolean() || !ask.get<bool>())
        throw misuse("refresher is true: ask for a refresher on the course");
    if (elsewhere || (active && !active->finished && active->stage != detail::Stage::Placed && active->kind != detail::ActiveKind::Placement))
        return withIssue(status(now, utcOffset, nullptr), "Finish the open task first.");
    // PLACE.5: one diagnostic at a time; a first one owed or paused is taken first.
    const Profile &p = learner();
    if (p.diagnostic || p.diagnosticDue)
        return withIssue(status(now, utcOffset, nullptr), "Finish the placement test on the menu first.");
    // PLACE.36: asked for at any time on the current course; it waits on the menu as an added
    // task (PLACE.5, SEL.26) and runs, as the first diagnostic does, with re-assessment (PLACE.35).
    emit({{"type", "diagnostic-started"}, {"kind", "refresher"}, {"reassess", true}}, now);
    offerMenu(now);
    return status(now, utcOffset, nullptr);
}

json Runtime::State::askCleanSlate(const json &ask, Day now, Day utcOffset)
{
    if (!ask.is_boolean() || !ask.get<bool>())
        throw misuse("cleanSlate is true: ask for a clean slate on the course");
    if (elsewhere) // a review of another graph is that graph's task, not one this slate wipes
        return withIssue(status(now, utcOffset, nullptr), "Finish the open task first.");
    // PLACE.38, G-PLACE.20: the graph's profile is wiped, and with it the unfinished task on it,
    // if any; the front end has asked the learner to confirm. A first diagnostic is then owed
    // (PLACE.5) and waits on the menu.
    active.reset();
    emit({{"type", "clean-slate"}}, now);
    offerMenu(now);
    return status(now, utcOffset, nullptr);
}

json Runtime::State::setExams(const json &input, Day now, Day utcOffset)
{
    // QUIZ.39, QUIZ.43: the learner, or a parent or teacher directing their work (as XP.24), sets a
    // course's final exam switch, midterm markers and start window; what is left out stays.
    const char *usage = "exams is {course, final?, midterms?, window?}: a course id, true or false, a list of "
                        "markers or a number of evenly spaced ones, and {from, until} or null";
    if (!input.is_object() || !input.contains("course") || !input["course"].is_string())
        throw misuse(usage);
    for (const auto &[key, value] : input.items())
        if (key != "course" && key != "final" && key != "midterms" && key != "window")
            throw misuse(usage);
    const std::string id = input["course"];
    const auto def = std::find_if(course.courses.begin(), course.courses.end(), [&](const CourseDef &c) { return c.id == id; });
    if (def == course.courses.end())
        throw misuse("the package has no course \"" + id + "\"");
    const int c = int(def - course.courses.begin());
    ExamSettings settings = learner().exams[size_t(c)].settings;
    if (input.contains("final")) {
        if (!input["final"].is_boolean())
            throw misuse(usage);
        settings.finalOn = input["final"];
    }
    if (input.contains("midterms")) {
        const json &m = input["midterms"];
        if (m.is_number_integer()) {
            if (m.get<long long>() < 0 || m.get<long long>() > 99)
                return withIssue(status(now, utcOffset, nullptr), "The number of midterms is a whole number from 0 to 99.");
            settings.midterms = evenMarkers(m.get<int>()); // QUIZ.39
        } else if (m.is_array() && std::all_of(m.begin(), m.end(), [](const json &v) { return v.is_number(); })) {
            settings.midterms = m.get<std::vector<double>>();
        } else {
            throw misuse(usage);
        }
        if (!validMarkers(settings.midterms))
            return withIssue(status(now, utcOffset, nullptr),
                             "Midterm markers are shares of the course above 0 and below 1.");
        std::sort(settings.midterms.begin(), settings.midterms.end());
        settings.midterms.erase(std::unique(settings.midterms.begin(), settings.midterms.end()), settings.midterms.end());
    }
    if (input.contains("window")) {
        const json &w = input["window"];
        if (w.is_null()) {
            settings.window.reset();
        } else if (w.is_object() && w.contains("from") && w["from"].is_number() && w.contains("until") &&
                   w["until"].is_number()) {
            if (w["from"].get<double>() > w["until"].get<double>())
                return withIssue(status(now, utcOffset, nullptr), "The start window ends before it begins.");
            settings.window = ExamWindow{w["from"].get<double>(), w["until"].get<double>()};
        } else {
            throw misuse(usage);
        }
    }
    if (settings != learner().exams[size_t(c)].settings) {
        emit({{"type", "exams"}, {"course", id}, {"final", settings.finalOn}, {"midterms", settings.midterms},
              {"window", detail::windowJson(settings.window)}},
             now);
        offerMenu(now); // QUIZ.40, QUIZ.46: exams and the review period come or go; promotion may follow
    }
    return status(now, utcOffset, nullptr);
}

json Runtime::State::settle(const json &others, Day now, Day utcOffset)
{
    if (!enrolled)
        throw misuse("enrol first: begin the placement test");
    if (!others.is_array())
        throw misuse("settle takes the other league members, a list of {name, weekXp}");
    const std::vector<Member> members = membersOf(others);
    const Profile &p = learner();
    // XP.32: the week settled is the one before the learner's current local week, which has
    // ended for them; that it has ended for the others is the caller's to know.
    const long long week = weekStart(localDay(now, utcOffset)) - 7;
    if (p.league.optedOut)
        return withIssue(status(now, utcOffset, nullptr), "Not taking part in leagues."); // XP.30
    if (p.settledWeek && week <= *p.settledWeek)
        return withIssue(status(now, utcOffset, nullptr), "Last week's league is settled already.");
    if (members.empty())
        return status(now, utcOffset, nullptr); // XP.32: a league of one settles with no move
    const int mine = weekXp(p.xp, week, utcOffset); // XP.31
    std::vector<int> all = {mine}, rest;
    for (const Member &m : members) {
        all.push_back(m.weekXp);
        rest.push_back(m.weekXp);
    }
    const int tier = settleLeague(p.league.tier, all).front();
    emit({{"type", "league-settled"}, {"week", week}, {"weekXp", mine}, {"others", rest}, {"tier", tier}}, now);
    return status(now, utcOffset, nullptr);
}

} // namespace omalearn
