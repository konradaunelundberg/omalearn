// Building a course pack from a package, and loading a pack for the models.
#include "omalearn/course.h"
#include "omalearn/yaml.h"

#include "../runtime/check.h"

#include <algorithm>

namespace omalearn {

using json = nlohmann::json;

namespace {


/**
 * An item, or a part of a stepped item, with its defaults written out, so a pack needs no
 * defaulting to be read. Format 2 has no fields that only format 1 knows, and a choice keeps
 * its one right option as a single index (CONT.24).
 */
json normalItem(json item, int format)
{
    const std::string kind = item["kind"];
    if (format == 2) {
        if (kind == "text") {
            // CONT.26: letter case counts unless the author sets it aside (format 1: CONT.48).
            if (!item.contains("caseSensitive"))
                item["caseSensitive"] = true;
            if (!item.contains("normalize"))
                item["normalize"] = {"whitespace"};
        } else if (kind == "stepped") {
            for (json &part : item["parts"])
                part = normalItem(part, 2);
        }
        return item;
    }
    if (kind == "choice") {
        json correct = item["correct"].is_array() ? item["correct"] : json::array({item["correct"]});
        std::vector<int> sorted = correct.get<std::vector<int>>();
        std::sort(sorted.begin(), sorted.end());
        item["correct"] = sorted;
        if (!item.contains("shuffle"))
            item["shuffle"] = true;
    } else if (kind == "text") {
        // CONT.48: format 1 set letter case aside unless the author said otherwise.
        if (!item.contains("caseSensitive"))
            item["caseSensitive"] = false;
        if (!item.contains("normalize"))
            item["normalize"] = {"whitespace"};
    } else if (kind == "number") {
        if (!item.contains("tolerance") && !item.contains("relTolerance"))
            item["tolerance"] = 0;
    } else if (kind == "selfrated") {
        if (!item.contains("rubric"))
            item["rubric"] = json::array();
    }
    if (!item.contains("solution"))
        item["solution"] = "";
    if (!item.contains("misconceptions"))
        item["misconceptions"] = json::array();
    return item;
}

json normalTopic(const std::string &id, json topic, int format)
{
    topic["id"] = id;
    json prerequisites = json::array();
    for (const json &p : topic["prerequisites"]) {
        json link = {{"topic", p.is_string() ? p : p["topic"]}};
        if (p.is_object() && p.contains("weight"))
            link["weight"] = p["weight"];
        else if (format == 1) // format 1 documented 0.3 as the weight of a bare prerequisite
            link["weight"] = DEFAULT_PREREQUISITE_WEIGHT;
        // Format 2: no weight written means no explicit weight (GRAPH.26).
        prerequisites.push_back(link);
    }
    topic["prerequisites"] = prerequisites;
    if (!topic.contains("level"))
        topic["level"] = 0;
    if (!topic.contains("lessonMinutes"))
        topic["lessonMinutes"] = 5;
    if (!topic.contains("core"))
        topic["core"] = true;
    json &provenance = topic["provenance"];
    for (const char *key : {"sources", "reviewedBy"})
        if (!provenance.contains(key))
            provenance[key] = json::array();
    for (json &kp : topic["knowledgePoints"]) {
        if (!kp.contains("keyPrerequisites"))
            kp["keyPrerequisites"] = json::array();
        if (kp.contains("example") && !kp["example"].contains("steps"))
            kp["example"]["steps"] = json::array();
        for (json &item : kp["items"])
            item = normalItem(item, format);
    }
    return topic;
}

// spec/course-format.md, "Media".
constexpr size_t EMBED_LIMIT = 200 * 1024;

std::string base64(const std::string &bytes)
{
    static const char *const digits = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve((bytes.size() + 2) / 3 * 4);
    for (size_t i = 0; i < bytes.size(); i += 3) {
        const size_t n = std::min<size_t>(3, bytes.size() - i);
        unsigned v = 0;
        for (size_t k = 0; k < 3; ++k)
            v = v << 8 | (k < n ? static_cast<unsigned char>(bytes[i + k]) : 0);
        for (size_t k = 0; k < 4; ++k)
            out += k <= n ? digits[v >> (18 - 6 * k) & 63] : '=';
    }
    return out;
}

std::string mediaType(const std::string &path)
{
    const std::string ext = path.substr(path.rfind('.') + 1);
    if (ext == "png" || ext == "gif" || ext == "webp")
        return "image/" + ext;
    if (ext == "jpg" || ext == "jpeg")
        return "image/jpeg";
    if (ext == "svg")
        return "image/svg+xml";
    return "";
}

/** Replaces `](media/…)` in Markdown with a data URL when the file is small enough to embed. */
void embedMedia(json &value, const PackageFiles &files)
{
    if (value.is_object() || value.is_array()) {
        for (json &v : value)
            embedMedia(v, files);
        return;
    }
    if (!value.is_string())
        return;
    std::string text = value;
    bool changed = false;
    for (size_t at = text.find("](", 0); at != std::string::npos; at = text.find("](", at + 2)) {
        size_t start = at + 2;
        if (text.compare(start, 8, "./media/") == 0)
            text.erase(start, 2);
        if (text.compare(start, 6, "media/") != 0)
            continue;
        const size_t end = text.find_first_of(") \t\n", start);
        const auto file = files.find(text.substr(start, end - start));
        const std::string type = file == files.end() ? "" : mediaType(file->first);
        if (type.empty() || file->second.size() > EMBED_LIMIT)
            continue;
        text.replace(start, end - start, "data:" + type + ";base64," + base64(file->second));
        changed = true;
    }
    if (changed)
        value = text;
}

/**
 * The content rules a pack is held to when it loads (CONT.31, CONT.36): errors in format 2;
 * in format 1 load warnings naming the item (CONT.37, CONT.38), except a knowledge
 * point with no question that can be asked, which fails in any format.
 */
std::vector<Issue> contentProblems(const json &topic, int format)
{
    std::vector<Issue> out;
    const std::string file = "topics/" + topic.at("id").get<std::string>() + ".yaml";
    auto report = [&](const std::string &where, const std::string &message) {
        out.push_back({format == 2, file, where, format == 2 ? message : message + FORMAT_1_NOTE});
    };
    const json &kps = topic.at("knowledgePoints");
    for (size_t k = 0; k < kps.size(); ++k) {
        const std::string w = "knowledgePoints[" + std::to_string(k) + "]";
        if (!kps[k].contains("example"))
            report(w, "no worked example, so its questions follow the screen before it (CONT.37)");
        const json &items = kps[k].at("items");
        bool asked = false;
        for (size_t i = 0; i < items.size(); ++i) {
            const json &item = items[i];
            const std::string iw = w + ".items[" + std::to_string(i) + "]";
            asked = asked || detail::served(item);
            if (!detail::served(item))
                report(iw, "never asked: graded by the learner or not exactly one right option (CONT.38)");
            if (item.value("solution", "").find_first_not_of(" \t\r\n") == std::string::npos)
                report(iw, "no solution, so only right or wrong, the right answer and a matching note are shown (CONT.37)");
            // CONT.40: format-1 misconception notes are wrong-answer notes, loaded without a warning.
        }
        if (!asked)
            out.push_back({true, file, w + ".items", "no question that can be asked (CONT.31, CONT.36)"});
    }
    return out;
}

CourseError packError(const std::string &message)
{
    return CourseError({Issue{true, "pack", "", message}});
}

/** A course's practice-test mark in the pack (QUIZ.47); throws `CourseError` when it is malformed. */
std::optional<PracticeMark> practiceOf(const json &course, const std::string &id)
{
    try {
        return readPracticeMark(course);
    } catch (const std::invalid_argument &e) {
        throw packError("course \"" + id + "\": " + e.what());
    }
}

/**
 * The package's courses: the first from the top of the pack, already in `loaded.course`, then
 * `courses` (format 2). Throws `CourseError` on a link that breaks GRAPH.37, a first course that is
 * promotion-only (a new learner starts there, GRAPH.38), or a course topic without a module (GRAPH.32).
 */
void readSequence(LoadedCourse &loaded, const json &pack)
{
    loaded.course.next = pack.value("next", "");
    loaded.course.promotionOnly = pack.value("promotionOnly", false);
    loaded.course.holisticAllowed = pack.value("holistic", true);
    loaded.course.practice = practiceOf(pack, loaded.course.id);
    loaded.courses = {loaded.course};
    for (const json &c : pack.value("courses", json::array())) {
        CourseDef def;
        def.id = c.at("id");
        def.title = c.value("title", "");
        def.next = c.value("next", "");
        def.promotionOnly = c.value("promotionOnly", false);
        def.holisticAllowed = c.value("holistic", true);
        def.practice = practiceOf(c, def.id);
        def.masteryFloor = c.value("masteryFloor", std::vector<std::string>{});
        for (const json &id : c.at("topics")) {
            const auto i = id.is_string() ? loaded.graph.find(id) : std::nullopt;
            if (!i)
                throw packError("course \"" + def.id + "\" names an unknown topic " + id.dump());
            if (loaded.topics[size_t(*i)].value("module", json()).is_null()) // GRAPH.32
                throw packError("topic " + id.dump() + " of course \"" + def.id + "\" has no module");
            def.topics.push_back(id);
        }
        for (const std::string &id : def.masteryFloor)
            if (!loaded.graph.find(id))
                throw packError("course \"" + def.id + "\" has an unknown floor topic \"" + id + "\"");
        loaded.courses.push_back(def);
    }
    if (loaded.course.promotionOnly)
        throw packError("the first course is where a new learner starts, so it cannot be promotion-only (GRAPH.38)");
    for (std::size_t c = 0; c < loaded.courses.size(); c++)
        for (std::size_t d = 0; d < c; d++)
            if (loaded.courses[c].id == loaded.courses[d].id)
                throw packError("two courses have the id \"" + loaded.courses[c].id + "\"");
    const std::vector<GraphCourse> courses = graphCourses(loaded); // GRAPH.37: next names a course of the package
    if (const std::vector<int> cycle = courseCycle(courses); !cycle.empty())
        throw packError("the next-course links of \"" + loaded.courses[size_t(cycle.front())].id + "\" form a cycle (GRAPH.37)");
}

} // namespace

std::optional<PracticeMark> readPracticeMark(const json &course)
{
    // QUIZ.47: the full test's number of questions, its time limit and its score table.
    if (!course.is_object() || !course.contains("practiceTest"))
        return std::nullopt;
    const json &m = course["practiceTest"];
    if (!m.is_object())
        throw std::invalid_argument("practiceTest is {questions, minutes, scores}");
    for (const auto &[key, value] : m.items())
        if (key != "questions" && key != "minutes" && key != "scores")
            throw std::invalid_argument("practiceTest has no field \"" + key + "\"");
    const json questions = m.value("questions", json());
    if (!questions.is_number_integer() || questions.get<long long>() < 1 || questions.get<long long>() > 1000)
        throw std::invalid_argument("practiceTest.questions is a whole number of questions from 1 to 1000");
    const json minutes = m.value("minutes", json());
    if (!minutes.is_number() || !(minutes.get<double>() > 0))
        throw std::invalid_argument("practiceTest.minutes is the time limit in minutes, above 0");
    const json scores = m.value("scores", json());
    if (!scores.is_array() || !std::all_of(scores.begin(), scores.end(), [](const json &v) { return v.is_number(); }))
        throw std::invalid_argument("practiceTest.scores is a list of numbers");
    if (scores.size() != std::size_t(questions.get<long long>()) + 1)
        throw std::invalid_argument("practiceTest.scores has one score for each number right from 0 to " +
                                    std::to_string(questions.get<long long>()) + ", so " +
                                    std::to_string(questions.get<long long>() + 1) + " of them");
    return PracticeMark{questions.get<int>(), minutes.get<double>(), scores.get<std::vector<double>>()};
}

json buildPack(const PackageFiles &files)
{
    std::vector<Issue> issues = validate(files);
    std::erase_if(issues, [](const Issue &i) { return !i.error; });
    if (!issues.empty())
        throw CourseError(issues);
    json pack = parseYaml(files.at("course.yaml"));
    const int format = pack.value("format", 1);
    if (!pack.contains("masteryFloor"))
        pack["masteryFloor"] = json::array();
    if (pack.contains("courses"))
        for (json &c : pack["courses"])
            if (!c.contains("masteryFloor"))
                c["masteryFloor"] = json::array();
    std::vector<std::string> ids = pack["topics"];
    if (format == 2) {
        // The course's own topics, then the rest of the graph by id (GRAPH.33, GRAPH.34).
        pack["courseTopics"] = ids;
        std::vector<std::string> outside;
        for (const auto &[path, text] : files)
            if (path.rfind("topics/", 0) == 0 && path.size() > 12 && path.substr(path.size() - 5) == ".yaml" &&
                std::find(ids.begin(), ids.end(), path.substr(7, path.size() - 12)) == ids.end())
                outside.push_back(path.substr(7, path.size() - 12));
        std::sort(outside.begin(), outside.end());
        ids.insert(ids.end(), outside.begin(), outside.end());
    }
    json topics = json::array();
    for (const std::string &id : ids)
        topics.push_back(normalTopic(id, parseYaml(files.at("topics/" + id + ".yaml")), format));
    embedMedia(topics, files);
    pack["topics"] = topics;
    // CONT.30, CONT.49: multisteps in course order, their questions' defaults and `required`
    // written out. A package without them has no `multisteps` in its pack.
    if (pack.contains("multisteps")) {
        for (json &ms : pack["multisteps"]) {
            if (!ms.contains("required"))
                ms["required"] = false;
            for (json &q : ms["questions"])
                q = normalItem(q, 2);
        }
        embedMedia(pack["multisteps"], files);
    }
    pack["format"] = format;
    // nlohmann::json keeps object keys sorted, so dump() is canonical.
    pack["contentVersion"] = sha256(pack.dump());
    return pack;
}

std::vector<GraphCourse> graphCourses(const LoadedCourse &loaded)
{
    const auto indices = [&](const std::vector<TopicId> &ids) {
        std::vector<int> out;
        for (const TopicId &id : ids)
            if (const auto t = loaded.graph.find(id))
                out.push_back(*t);
        return out;
    };
    std::vector<GraphCourse> out;
    for (const CourseDef &c : loaded.courses) {
        GraphCourse g;
        g.id = c.id;
        g.topics = indices(c.topics);
        g.masteryFloor = indices(c.masteryFloor);
        g.promotionOnly = c.promotionOnly;
        g.holisticAllowed = c.holisticAllowed;
        g.practice = c.practice;
        if (!c.next.empty()) {
            const auto next = std::find_if(loaded.courses.begin(), loaded.courses.end(), [&](const CourseDef &d) { return d.id == c.next; });
            if (next == loaded.courses.end())
                throw CourseError({Issue{true, "pack", "", "course \"" + c.id + "\" names \"" + c.next +
                                                               "\" as its next course, which is no course of this package (GRAPH.37)"}});
            g.next = int(next - loaded.courses.begin());
        }
        out.push_back(std::move(g));
    }
    return out;
}

LoadedCourse loadPack(const json &pack)
{
    const json format = pack.is_object() ? pack.value("format", json()) : json();
    if (format != json(1) && format != json(2))
        throw packError("not a course pack of format 1 or 2 (build it with `omalearn course build`)");
    if (!pack.contains("contentVersion") || !pack.contains("topics") || !pack["topics"].is_array())
        throw packError("the pack has no contentVersion or topics");
    if (format == json(2) && !(pack.contains("courseTopics") && pack["courseTopics"].is_array()))
        throw packError("the pack has no courseTopics");
    LoadedCourse loaded;
    loaded.pack = pack;
    std::vector<TopicDef> defs;
    try {
        for (const json &t : pack["topics"]) {
            TopicDef def;
            def.id = t.at("id");
            def.strand = t.value("strand", "");
            def.module = t.value("module", "");
            def.level = t.at("level");
            def.core = t.at("core");
            def.lessonMinutes = t.at("lessonMinutes");
            // A format-1 pack writes every weight; in format 2 an absent one is no explicit weight (GRAPH.26).
            for (const json &p : t.at("prerequisites"))
                def.prerequisites.push_back(p.contains("weight") || format == json(1)
                                                ? WeightedLink{p.at("topic"), p.at("weight")}
                                                : WeightedLink{p.at("topic"), 0, false});
            // Optional: packs built before these fields existed have neither.
            for (const json &e : t.value("encompasses", json::array()))
                def.encompasses.push_back({e.at("topic"), e.at("weight")});
            def.interferesWith = t.value("interferesWith", std::vector<std::string>{});
            for (const json &kp : t.at("knowledgePoints"))
                def.knowledgePoints.push_back({kp.at("id"), kp.at("keyPrerequisites")});
            defs.push_back(def);
        }
        loaded.graph = buildGraph(defs);
    } catch (const json::exception &e) {
        throw packError(std::string("malformed pack: ") + e.what());
    } catch (const GraphError &e) {
        throw packError(e.what());
    }
    loaded.topics.resize(defs.size());
    for (const json &t : pack["topics"])
        loaded.topics[size_t(*loaded.graph.find(t["id"]))] = t;

    loaded.course.id = pack.value("id", "");
    loaded.course.masteryFloor = pack.value("masteryFloor", std::vector<std::string>{});
    if (format == json(2)) {
        for (const json &id : pack["courseTopics"]) {
            const auto i = id.is_string() ? loaded.graph.find(id) : std::nullopt;
            if (!i)
                throw packError("courseTopics names an unknown topic " + id.dump());
            if (loaded.topics[size_t(*i)].value("module", json()).is_null()) // GRAPH.32
                throw packError("topic " + id.dump() + " of the course has no module");
            loaded.course.topics.push_back(id);
        }
    } else {
        // Format 1 teaches its topics except those under the mastery floor: the floor and all it rests on.
        std::vector<int> floor;
        for (const json &id : pack.value("masteryFloor", json::array()))
            if (const auto i = loaded.graph.find(id))
                floor.push_back(*i);
        const std::vector<bool> under = withFoundations(loaded.graph, floor);
        for (const json &t : pack["topics"])
            if (!under[size_t(*loaded.graph.find(t["id"]))])
                loaded.course.topics.push_back(t["id"]);
    }

    // CONT.31: a multistep with no question, a question linked to a topic not in the graph, or two
    // linked to one topic does not load, in any format (multisteps came after format 1).
    if (pack.contains("multisteps")) {
        if (!pack["multisteps"].is_array())
            throw packError("multisteps is not a list");
        for (const json &ms : pack["multisteps"]) {
            const json questions = ms.is_object() ? ms.value("questions", json()) : json();
            const std::string id = ms.is_object() ? ms.value("id", "") : "";
            if (id.empty() || !questions.is_array() || questions.empty())
                throw packError("a multistep has no id or no question (CONT.31)");
            std::vector<std::string> linked;
            for (const json &q : questions) {
                const json topic = q.is_object() ? q.value("topic", json()) : json();
                if (!topic.is_string() || !loaded.graph.find(topic.get<std::string>()))
                    throw packError("multistep \"" + id + "\" links a question to a topic not in the graph (CONT.31)");
                if (std::find(linked.begin(), linked.end(), topic.get<std::string>()) != linked.end())
                    throw packError("multistep \"" + id + "\" links two questions to " + topic.dump() + " (CONT.31)");
                if (!q.contains("id") || !q.contains("kind") || !q.contains("solution"))
                    throw packError("multistep \"" + id + "\" has a question without an id, kind or solution (CONT.31)");
                linked.push_back(topic);
            }
        }
    }

    loaded.course.title = pack.value("title", "");
    try {
        readSequence(loaded, pack);
    } catch (const json::exception &e) {
        throw packError(std::string("malformed pack: ") + e.what());
    }

    // Errors in format 2, load warnings in format 1 (CONT.36, CONT.39), then the content rules.
    std::vector<Issue> problems;
    for (const CourseDef &c : loaded.courses)
        for (const GraphProblem &p : validateCourse(defs, c.topics, c.masteryFloor))
            problems.push_back({format == json(2), "topics/" + p.topic + ".yaml", "",
                                format == json(2) ? p.message : p.message + FORMAT_1_NOTE});
    // GRAPH.41: a format-2 course that is all core or all supplemental loads with a warning, each
    // course of the package (GRAPH.37) on its own.
    if (format == json(2))
        for (const CourseDef &c : loaded.courses)
            if (const std::string w = coreBalanceWarning(defs, c.topics, c.id); !w.empty())
                problems.push_back({false, "course.yaml", "", w});
    try {
        for (const json &t : pack["topics"])
            for (Issue &i : contentProblems(t, format.get<int>()))
                problems.push_back(i);
    } catch (const json::exception &e) {
        throw packError(std::string("malformed pack: ") + e.what());
    }
    if (std::any_of(problems.begin(), problems.end(), [](const Issue &i) { return i.error; }))
        throw CourseError(problems);
    loaded.warnings = problems;
    return loaded;
}

} // namespace omalearn
