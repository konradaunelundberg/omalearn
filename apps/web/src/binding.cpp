// The core for the browser: JSON strings in, JSON strings out. Every call returns an
// envelope, {"ok": value} or {"error": message, "type": ..., "issues"?: [...]}, so no C++
// exception crosses into JavaScript; js/core.js unwraps it and throws a plain Error.
#include <omalearn/course.h>
#include <omalearn/runtime.h>
#include <omalearn/yaml.h>

#include <emscripten/bind.h>

#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

using nlohmann::json;

namespace {

json issuesJson(const std::vector<omalearn::Issue> &issues)
{
    json out = json::array();
    for (const omalearn::Issue &i : issues)
        out.push_back({{"error", i.error}, {"file", i.file}, {"where", i.where}, {"message", i.message},
                       {"text", omalearn::issueText(i)}});
    return out;
}

template <typename F> std::string guard(F &&f)
{
    try {
        return json{{"ok", f()}}.dump();
    } catch (const omalearn::CourseError &e) {
        return json{{"error", e.what()}, {"type", "course"}, {"issues", issuesJson(e.issues)}}.dump();
    } catch (const std::invalid_argument &e) {
        return json{{"error", e.what()}, {"type", "misuse"}}.dump();
    } catch (const std::exception &e) {
        return json{{"error", e.what()}, {"type", "error"}}.dump();
    }
}

/** Base64 to bytes; JSON strings cannot carry the bytes of an image. */
std::string unbase64(const std::string &text)
{
    std::string out;
    unsigned v = 0;
    int bits = 0;
    for (char c : text) {
        int d = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52
              : c == '+' ? 62 : c == '/' ? 63 : -1;
        if (d < 0)
            continue;
        v = v << 6 | d;
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            out += static_cast<char>(v >> bits & 0xff);
        }
    }
    return out;
}

/** A package's files: text, except media/…, which come base64-encoded. */
omalearn::PackageFiles files(const std::string &filesJson)
{
    auto files = json::parse(filesJson).get<omalearn::PackageFiles>();
    for (auto &[path, value] : files)
        if (path.rfind("media/", 0) == 0)
            value = unbase64(value);
    return files;
}

std::vector<std::string> lines(const std::string &text)
{
    std::vector<std::string> out;
    size_t start = 0;
    while (start < text.size()) {
        size_t end = text.find('\n', start);
        if (end == std::string::npos)
            end = text.size();
        std::string line = text.substr(start, end - start);
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (!line.empty())
            out.push_back(std::move(line));
        start = end + 1;
    }
    return out;
}

/** omalearn::Runtime behind strings. `open` loads the pack, since a constructor cannot return an envelope. */
class Runtime
{
public:
    std::string open(const std::string &pack, const std::string &learner)
    {
        return guard([&] {
            rt = std::make_unique<omalearn::Runtime>(json::parse(pack), learner.empty() ? json::object() : json::parse(learner));
            return json(true);
        });
    }
    /** `record`: the record as JSON Lines text. `utcOffset`: local time minus UTC, in days (XP.22). */
    std::string replay(const std::string &record, double now, double utcOffset)
    {
        return guard([&] {
            const std::vector<std::string> l = lines(record);
            return get().replay(l, now, utcOffset);
        });
    }
    std::string status(double now, double utcOffset) { return guard([&] { return get().status(now, utcOffset); }); }
    std::string set(const std::string &input, double now, double utcOffset)
    {
        return guard([&] { return get().set(json::parse(input), now, utcOffset); });
    }
    std::string menu(double now) { return guard([&] { return get().menu(now); }); }
    std::string begin(const std::string &task, double now) { return guard([&] { return get().begin(json::parse(task), now); }); }
    std::string answer(const std::string &input, double now) { return guard([&] { return get().answer(json::parse(input), now); }); }
    std::string proceed(double now) { return guard([&] { return get().proceed(now); }); }
    std::string screen(double now) { return guard([&] { return get().screen(now); }); }
    std::string active() { return guard([&] { return get().active(); }); }
    std::string resume(const std::string &a, double now) { return guard([&] { return get().resume(json::parse(a), now); }); }
    std::string graph() { return guard([&] { return get().graph(); }); }
    /** The new record lines, as a JSON array of strings. */
    std::string takeEvents() { return guard([&] { return json(get().takeEvents()); }); }
    /** The learner's other graphs, `[{course, pack, record}]` (spec/screens.md). */
    std::string otherGraphs(const std::string &graphs)
    {
        return guard([&] {
            get().otherGraphs(json::parse(graphs));
            return json(true);
        });
    }
    /** The new lines of other courses' records, `{course id: [line]}`. */
    std::string takeOtherEvents() { return guard([&] { return get().takeOtherEvents(); }); }

private:
    std::unique_ptr<omalearn::Runtime> rt;
    omalearn::Runtime &get()
    {
        if (!rt)
            throw std::invalid_argument("no course is open");
        return *rt;
    }
};

std::string buildPack(const std::string &filesJson) { return guard([&] { return omalearn::buildPack(files(filesJson)); }); }
std::string parseYaml(const std::string &text) { return guard([&] { return omalearn::parseYaml(text); }); }
std::string validate(const std::string &filesJson) { return guard([&] { return issuesJson(omalearn::validate(files(filesJson))); }); }

} // namespace

EMSCRIPTEN_BINDINGS(omalearn)
{
    using namespace emscripten;
    class_<Runtime>("Runtime")
        .constructor<>()
        .function("open", &Runtime::open)
        .function("replay", &Runtime::replay)
        .function("status", &Runtime::status)
        .function("set", &Runtime::set)
        .function("menu", &Runtime::menu)
        .function("begin", &Runtime::begin)
        .function("answer", &Runtime::answer)
        .function("proceed", &Runtime::proceed)
        .function("screen", &Runtime::screen)
        .function("active", &Runtime::active)
        .function("resume", &Runtime::resume)
        .function("graph", &Runtime::graph)
        .function("takeEvents", &Runtime::takeEvents)
        .function("otherGraphs", &Runtime::otherGraphs)
        .function("takeOtherEvents", &Runtime::takeOtherEvents);
    function("buildPack", &buildPack);
    function("validate", &validate);
    function("parseYaml", &parseYaml);
}
