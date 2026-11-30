// Building a course pack from a package, and loading a pack for the models.
#include "omalearn/course.h"
#include "omalearn/yaml.h"

#include <algorithm>

namespace omalearn {

using json = nlohmann::json;

namespace {

constexpr int FORMAT = 1;

/** An item with its defaults written out, so a pack needs no defaulting to be read. */
json normalItem(json item)
{
    const std::string kind = item["kind"];
    if (kind == "choice") {
        json correct = item["correct"].is_array() ? item["correct"] : json::array({item["correct"]});
        std::vector<int> sorted = correct.get<std::vector<int>>();
        std::sort(sorted.begin(), sorted.end());
        item["correct"] = sorted;
        if (!item.contains("shuffle"))
            item["shuffle"] = true;
    } else if (kind == "text") {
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

json normalTopic(const std::string &id, json topic)
{
    topic["id"] = id;
    json prerequisites = json::array();
    for (const json &p : topic["prerequisites"])
        prerequisites.push_back(p.is_string()
                                    ? json{{"topic", p}, {"weight", DEFAULT_PREREQUISITE_WEIGHT}}
                                    : json{{"topic", p["topic"]}, {"weight", p.value("weight", json(DEFAULT_PREREQUISITE_WEIGHT))}});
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
            item = normalItem(item);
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

CourseError packError(const std::string &message)
{
    return CourseError({Issue{true, "pack", "", message}});
}

} // namespace

json buildPack(const PackageFiles &files)
{
    std::vector<Issue> issues = validate(files);
    std::erase_if(issues, [](const Issue &i) { return !i.error; });
    if (!issues.empty())
        throw CourseError(issues);
    json pack = parseYaml(files.at("course.yaml"));
    if (!pack.contains("masteryFloor"))
        pack["masteryFloor"] = json::array();
    json topics = json::array();
    for (const json &id : pack["topics"])
        topics.push_back(normalTopic(id, parseYaml(files.at("topics/" + id.get<std::string>() + ".yaml"))));
    embedMedia(topics, files);
    pack["topics"] = topics;
    pack["format"] = FORMAT;
    // nlohmann::json keeps object keys sorted, so dump() is canonical.
    pack["contentVersion"] = sha256(pack.dump());
    return pack;
}

LoadedCourse loadPack(const json &pack)
{
    if (!pack.is_object() || pack.value("format", json()) != json(FORMAT))
        throw packError("not a course pack of format 1 (build it with `omalearn course build`)");
    if (!pack.contains("contentVersion") || !pack.contains("topics") || !pack["topics"].is_array())
        throw packError("the pack has no contentVersion or topics");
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
            for (const json &p : t.at("prerequisites"))
                def.prerequisites.push_back({p.at("topic"), p.at("weight")});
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

    // The course teaches its topics except those under the mastery floor: the floor and all it rests on.
    std::vector<int> floor;
    for (const json &id : pack.value("masteryFloor", json::array()))
        if (const auto i = loaded.graph.find(id))
            floor.push_back(*i);
    const std::vector<bool> under = withFoundations(loaded.graph, floor);
    loaded.course.id = pack.value("id", "");
    loaded.course.masteryFloor = pack.value("masteryFloor", std::vector<std::string>{});
    for (const json &t : pack["topics"])
        if (!under[size_t(*loaded.graph.find(t["id"]))])
            loaded.course.topics.push_back(t["id"]);
    return loaded;
}

} // namespace omalearn
