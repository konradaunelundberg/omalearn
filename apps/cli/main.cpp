// omalearn: the command-line front end. Course authoring (check, build, graph, preview)
// and studying in a terminal. Exit status 0 on success, 1 on any failure; errors go to stderr.
#include <omalearn/course.h>
#include <omalearn/runtime.h>
#include <omalearn/yaml.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <cstdio>
#include <ctime>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using json = nlohmann::json;

namespace {

const char *const USAGE = R"(usage:
  omalearn course check DIR          validate a course package
  omalearn course build DIR [OUT]    build its course pack (to OUT, or stdout)
  omalearn course graph DIR          print the prerequisite graph as Mermaid
  omalearn course preview DIR TOPIC  print one topic's lesson and questions
  omalearn status [--json]           progress in the course being studied
  omalearn study                     study in the terminal
  omalearn goal XP                   set the daily goal (whole XP, 1 or more)
  omalearn leagues in|out            take part in the weekly leagues, or not
  omalearn enrol COURSE              study another course of the package (its id)
  omalearn holistic on|off           holistic mode in the course being studied
  omalearn sooner TOPIC on|off       want a topic of the course sooner (at most 5 marked), or not
  omalearn refresher                 ask for a refresher test in the course being studied, to
                                     bring what counts as learned up to date (after a break)
  omalearn cleanslate                start the course again from nothing: forget what counts as
                                     learned in it (and the courses of its graph), keep XP, and
                                     take a placement test (asks to confirm)
  omalearn testprep on|off [COURSE]  test-prep mode: stay in a course and review it all early
                                     (default: the course being studied)
  omalearn final on|off [COURSE]     end a course in a final exam after a review period, or not
  omalearn midterms N|M,M,.. [COURSE]  N evenly spaced midterms, or one at each share of the
                                     course learned (0.5 = half way); 0 for none
  omalearn examwindow FROM UNTIL [COURSE]  due exams can be started only from FROM until UNTIL
                                     (dates, YYYY-MM-DD, both included); `none` for any time
options for status, study, goal, leagues, enrol, holistic, sooner, refresher, cleanslate,
testprep, final, midterms and examwindow:
  --data DIR     the data folder (default ~/.local/share/omalearn); spec/record-format.md
  --course PACK  the course: a built pack or a package directory (kept in DIR/courses);
                 without it, the course studied last
)";

struct Failure
{
    std::string message;
};

std::string readFile(const fs::path &path)
{
    std::ifstream in(path, std::ios::binary);
    if (!in)
        throw Failure{"cannot read " + path.string()};
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

void writeFile(const fs::path &path, const std::string &text)
{
    const fs::path tmp = path.string() + ".tmp";
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!(out << text))
            throw Failure{"cannot write " + path.string()};
    }
    fs::rename(tmp, path);
}

/** The package's files by their path inside it: course.yaml and topics/NAME.yaml. */
omalearn::PackageFiles readPackage(const fs::path &dir)
{
    if (!fs::is_regular_file(dir / "course.yaml"))
        throw Failure{dir.string() + " is not a course package (no course.yaml)"};
    omalearn::PackageFiles files;
    files["course.yaml"] = readFile(dir / "course.yaml");
    if (fs::is_directory(dir / "topics"))
        for (const auto &entry : fs::directory_iterator(dir / "topics"))
            if (entry.is_regular_file() && entry.path().extension() == ".yaml")
                files["topics/" + entry.path().filename().string()] = readFile(entry.path());
    if (fs::is_directory(dir / "media"))
        for (const auto &entry : fs::directory_iterator(dir / "media"))
            if (entry.is_regular_file())
                files["media/" + entry.path().filename().string()] = readFile(entry.path());
    return files;
}

json buildOrFail(const fs::path &dir)
{
    try {
        return omalearn::buildPack(readPackage(dir));
    } catch (const omalearn::CourseError &e) {
        for (const omalearn::Issue &i : e.issues)
            std::cerr << omalearn::issueText(i) << "\n";
        throw Failure{"the course has errors"};
    }
}

json loadCourse(const fs::path &path)
{
    if (fs::is_directory(path))
        return buildOrFail(path);
    try {
        return json::parse(readFile(path));
    } catch (const json::exception &) {
        throw Failure{path.string() + " is not JSON"};
    }
}

/** Now, in days since the Unix epoch. */
double today()
{
    using namespace std::chrono;
    return duration<double>(system_clock::now().time_since_epoch()).count() / 86400;
}

/** Local time minus UTC now, in days: where the learner's days begin (spec/screens.md, "status"). */
double utcOffset()
{
    const std::time_t t = std::time(nullptr);
    std::tm local{};
    localtime_r(&t, &local);
    return double(local.tm_gmtoff) / 86400;
}

/** YYYY-MM-DD as a local day number (days since 1970-01-01), or nothing when it is no date. */
std::optional<long long> dayOf(const std::string &date)
{
    using namespace std::chrono;
    int y = 0;
    unsigned m = 0, d = 0;
    char dash1 = 0, dash2 = 0;
    std::istringstream in(date);
    if (!(in >> y >> dash1 >> m >> dash2 >> d) || dash1 != '-' || dash2 != '-' || !in.eof())
        return std::nullopt;
    const year_month_day ymd{year{y}, month{m}, day{d}};
    if (!ymd.ok())
        return std::nullopt;
    return sys_days(ymd).time_since_epoch().count();
}

/** A local day number (days since 1970-01-01) as YYYY-MM-DD. */
std::string dateOf(long long day)
{
    const std::time_t t = std::time_t(day * 86400);
    std::tm d{};
    gmtime_r(&t, &d);
    char out[16];
    std::strftime(out, sizeof out, "%Y-%m-%d", &d);
    return out;
}

// --- course ------------------------------------------------------------------------------

int courseCheck(const fs::path &dir)
{
    const std::vector<omalearn::Issue> issues = omalearn::validate(readPackage(dir));
    int errors = 0;
    for (const omalearn::Issue &i : issues) {
        std::cerr << omalearn::issueText(i) << "\n";
        errors += i.error ? 1 : 0;
    }
    if (errors)
        throw Failure{std::to_string(errors) + " error(s)"};
    std::cout << "ok (" << issues.size() << " warning(s))\n";
    return 0;
}

int courseBuild(const fs::path &dir, const std::string &out)
{
    const std::string text = buildOrFail(dir).dump() + "\n";
    if (out.empty())
        std::cout << text;
    else
        writeFile(out, text);
    return 0;
}

std::string mermaidId(const std::string &id)
{
    std::string out;
    for (char c : id)
        out += std::isalnum(static_cast<unsigned char>(c)) ? c : '_';
    return out;
}

int courseGraph(const fs::path &dir)
{
    const json pack = buildOrFail(dir);
    std::cout << "flowchart TD\n";
    for (const json &t : pack["topics"]) {
        std::string title = t["title"];
        std::replace(title.begin(), title.end(), '"', '\'');
        std::cout << "  " << mermaidId(t["id"]) << "[\"" << title << "\"]\n";
    }
    for (const json &t : pack["topics"])
        for (const json &p : t["prerequisites"]) {
            const double w = p.value("weight", 0.0);
            std::cout << "  " << mermaidId(p["topic"]) << (w > 0 ? " -.-> " : " --> ") << mermaidId(t["id"]) << "\n";
        }
    return 0;
}

void printItem(const json &item)
{
    std::cout << "  [" << item["id"].get<std::string>() << ", " << item["kind"].get<std::string>() << "] "
              << item["prompt"].get<std::string>() << "\n";
    const std::string kind = item["kind"];
    if (kind == "choice")
        for (size_t i = 0; i < item["options"].size(); ++i) {
            const json &c = item["correct"];
            const bool right = std::find(c.begin(), c.end(), json(i)) != c.end();
            std::cout << "    " << (right ? "*" : " ") << " " << i + 1 << ". " << item["options"][i].get<std::string>() << "\n";
        }
    else if (kind == "text")
        std::cout << "    accept: " << item["accept"].dump() << "\n";
    else if (kind == "number")
        std::cout << "    value: " << item["value"].dump() << (item.contains("unit") ? " " + item["unit"].get<std::string>() : "") << "\n";
    else if (kind == "select")
        for (size_t b = 0; b < item["blanks"].size(); ++b) {
            const json &blank = item["blanks"][b];
            std::cout << "    [[" << b + 1 << "]]:";
            for (size_t i = 0; i < blank["options"].size(); ++i)
                std::cout << " " << (blank["correct"] == json(i) ? "*" : "") << blank["options"][i].get<std::string>();
            std::cout << "\n";
        }
    else if (item.contains("answer"))
        std::cout << "    answer: " << item["answer"].get<std::string>() << "\n";
    else if (item.contains("value"))
        std::cout << "    value: " << item["value"].get<std::string>() << "\n";
    for (const json &m : item.value("misconceptions", json::array()))
        std::cout << "    misconception " << m["match"].dump() << ": " << m["feedback"].get<std::string>() << "\n";
    if (!item["solution"].get<std::string>().empty())
        std::cout << "    solution: " << item["solution"].get<std::string>() << "\n";
}

int coursePreview(const fs::path &dir, const std::string &topic)
{
    const json pack = buildOrFail(dir);
    for (const json &t : pack["topics"]) {
        if (t["id"] != topic)
            continue;
        std::cout << "# " << t["title"].get<std::string>() << "\n\n";
        if (t.contains("intro"))
            std::cout << t["intro"].get<std::string>() << "\n\n";
        for (const json &kp : t["knowledgePoints"]) {
            std::cout << "## " << kp["title"].get<std::string>() << "\n";
            if (kp.contains("explanation"))
                std::cout << kp["explanation"].get<std::string>() << "\n";
            if (kp.contains("example")) {
                const json &ex = kp["example"];
                std::cout << "Example: " << ex["problem"].get<std::string>() << "\n";
                for (const json &s : ex["steps"])
                    std::cout << "  - " << (s.contains("goal") ? s["goal"].get<std::string>() + ": " : "")
                              << s["text"].get<std::string>() << "\n";
                std::cout << "  Answer: " << ex["answer"].get<std::string>() << "\n";
            }
            for (const json &item : kp["items"])
                printItem(item);
            std::cout << "\n";
        }
        return 0;
    }
    throw Failure{"no topic \"" + topic + "\" in the course"};
}

// --- studying ----------------------------------------------------------------------------

/** A course id as spec/course-format.md allows it, so it is safe as a file name. */
bool courseId(const std::string &id)
{
    return !id.empty() && std::isalnum(static_cast<unsigned char>(id[0])) &&
           std::all_of(id.begin(), id.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '-'; });
}

/**
 * Earlier versions of this tool kept one course in DATA/course.json, DATA/record.jsonl and
 * DATA/active.json. Moves them to where every front end looks now; never overwrites.
 */
void moveOldLayout(const fs::path &data)
{
    const fs::path record = data / "record.jsonl";
    if (!fs::exists(record))
        return;
    std::string id;
    std::istringstream in(readFile(record));
    for (std::string line; id.empty() && std::getline(in, line);) {
        const json e = json::parse(line, nullptr, false);
        if (e.is_object() && e.value("type", "") == "enrolled" && e.contains("course") && e["course"].is_string())
            id = e["course"];
    }
    if (id.empty() && fs::exists(data / "course.json")) {
        const json pack = json::parse(readFile(data / "course.json"), nullptr, false);
        if (pack.is_object() && pack.contains("id") && pack["id"].is_string())
            id = pack["id"];
    }
    const fs::path to = data / "study" / id;
    if (!courseId(id) || fs::exists(to / "record.jsonl"))
        return;
    fs::create_directories(to);
    fs::create_directories(data / "courses");
    fs::rename(record, to / "record.jsonl");
    if (fs::exists(data / "active.json"))
        fs::rename(data / "active.json", to / "active.json");
    if (fs::exists(data / "course.json") && !fs::exists(data / "courses" / (id + ".json")))
        fs::rename(data / "course.json", data / "courses" / (id + ".json"));
}

/** The data folder: --data, else $XDG_DATA_HOME/omalearn, else ~/.local/share/omalearn. */
fs::path dataFolder(const std::string &dataDir)
{
    if (!dataDir.empty())
        return dataDir;
    if (const char *xdg = std::getenv("XDG_DATA_HOME"); xdg && *xdg)
        return fs::path(xdg) / "omalearn";
    if (const char *home = std::getenv("HOME"); home && *home)
        return fs::path(home) / ".local/share/omalearn";
    throw Failure{"no data directory: pass --data DIR"};
}

/** The course whose record changed last, else the only course; empty if there is none. */
std::string lastCourse(const fs::path &data)
{
    std::vector<std::string> ids;
    if (fs::is_directory(data / "courses"))
        for (const auto &f : fs::directory_iterator(data / "courses"))
            if (f.path().extension() == ".json")
                ids.push_back(f.path().stem().string());
    std::string last;
    fs::file_time_type newest;
    for (const std::string &id : ids) {
        const fs::path record = data / "study" / id / "record.jsonl";
        if (fs::exists(record) && (last.empty() || fs::last_write_time(record) > newest)) {
            last = id;
            newest = fs::last_write_time(record);
        }
    }
    return last.empty() && ids.size() == 1 ? ids[0] : last;
}

struct Study
{
    fs::path data;
    json pack;
    std::unique_ptr<omalearn::Runtime> runtime;

    // spec/record-format.md, "Where the files live".
    fs::path folder() const { return data / "study" / pack["id"].get<std::string>(); }
    fs::path record() const { return folder() / "record.jsonl"; }
    fs::path activeFile() const { return folder() / "active.json"; }

    Study(const std::string &dataDir, const std::string &course)
    {
        data = dataFolder(dataDir);
        moveOldLayout(data);
        fs::create_directories(data / "courses");
        if (!course.empty()) {
            pack = loadCourse(course);
            if (!pack.contains("id") || !pack["id"].is_string())
                throw Failure{course + " has no course id"};
            writeFile(data / "courses" / (pack["id"].get<std::string>() + ".json"), pack.dump() + "\n");
        } else if (const std::string id = lastCourse(data); !id.empty()) {
            pack = loadCourse(data / "courses" / (id + ".json"));
        } else {
            throw Failure{"no course yet: pass --course PACK"};
        }
        if (!courseId(pack["id"]))
            throw Failure{"bad course id in " + (course.empty() ? data.string() : course)};
        fs::create_directories(folder());
        try {
            // A new learner's seed; once enrolled, the record's seed is used.
            runtime = std::make_unique<omalearn::Runtime>(pack, json{{"seed", std::random_device()() % 1000000}});
        } catch (const omalearn::CourseError &e) {
            throw Failure{e.issues.empty() ? "bad course pack" : omalearn::issueText(e.issues.front())};
        }
        try {
            runtime->otherGraphs(otherGraphs());
            runtime->replay(lines(record()), today(), utcOffset());
        } catch (const std::exception &e) {
            throw Failure{record().string() + ": " + e.what()};
        }
    }

    static std::vector<std::string> lines(const fs::path &file)
    {
        std::vector<std::string> out;
        if (fs::exists(file)) {
            std::istringstream in(readFile(file));
            for (std::string line; std::getline(in, line);)
                out.push_back(line);
        }
        return out;
    }

    /** The learner's other courses, each with its record and its pack or null (spec/screens.md, otherGraphs). */
    json otherGraphs() const
    {
        json graphs = json::array();
        if (!fs::is_directory(data / "study"))
            return graphs;
        for (const auto &dir : fs::directory_iterator(data / "study")) {
            const std::string id = dir.path().filename().string();
            const fs::path record = dir.path() / "record.jsonl";
            if (id == pack["id"].get<std::string>() || !courseId(id) || !fs::exists(record))
                continue;
            json other = nullptr;
            const fs::path file = data / "courses" / (id + ".json");
            if (fs::exists(file))
                other = json::parse(readFile(file), nullptr, false);
            graphs.push_back({{"course", id}, {"pack", other.is_discarded() ? json() : other}, {"record", lines(record)}});
        }
        return graphs;
    }

    static void append(const fs::path &file, const std::vector<std::string> &lines)
    {
        if (lines.empty())
            return;
        std::ofstream out(file, std::ios::app | std::ios::binary);
        for (const std::string &l : lines)
            out << l << "\n";
        if (!out)
            throw Failure{"cannot write " + file.string()};
    }

    /** Appends new record lines (also to other courses' records), and keeps active.json in step with the open task. */
    void save()
    {
        append(record(), runtime->takeEvents());
        const json other = runtime->takeOtherEvents();
        for (auto it = other.begin(); it != other.end(); ++it)
            append(data / "study" / it.key() / "record.jsonl", it.value().get<std::vector<std::string>>());
        const json active = runtime->active();
        if (active.is_null())
            fs::remove(activeFile());
        else
            writeFile(activeFile(), active.dump() + "\n");
    }
};

std::string text(const json &j, const char *key) { return j.contains(key) && j[key].is_string() ? j[key].get<std::string>() : ""; }

bool ask(const std::string &prompt, std::string &line)
{
    std::cout << prompt << std::flush;
    if (!std::getline(std::cin, line))
        return false;
    while (!line.empty() && (line.back() == '\r' || line.back() == ' '))
        line.pop_back();
    return true;
}

/** What is answered now: the question, or the current part of a stepped one. */
const json &answering(const json &item)
{
    return item["kind"] == "stepped" ? item["parts"][item["part"].get<size_t>()] : item;
}

void showOptions(const json &part)
{
    if (part["kind"] == "choice")
        for (size_t i = 0; i < part["options"].size(); ++i)
            std::cout << "  " << i + 1 << ". " << part["options"][i].get<std::string>() << "\n";
    if (part["kind"] == "select") {
        for (size_t b = 0; b < part["blanks"].size(); ++b) {
            std::cout << "  [[" << b + 1 << "]]:";
            const json &options = part["blanks"][b]["options"];
            for (size_t i = 0; i < options.size(); ++i)
                std::cout << "  " << i + 1 << ". " << options[i].get<std::string>();
            std::cout << "\n";
        }
        std::cout << "  (one option number per blank, separated by spaces)\n";
    }
}

void showItem(const json &item)
{
    std::cout << "\n" << text(item, "prompt") << "\n";
    if (item["kind"] != "stepped") {
        showOptions(item);
        return;
    }
    // A stepped question shows its parts so far, the earlier ones with the answers given.
    for (const json &p : item["parts"]) {
        std::cout << "- " << text(p, "prompt") << "\n";
        if (p.contains("response"))
            std::cout << "  " << text(p, "response") << "\n";
        else
            showOptions(p);
    }
}

/** The learner's typed answer as the runtime takes it: an option number becomes its index. */
json answerOf(const json &item, const std::string &line)
{
    if (answering(item)["kind"] == "select") {
        // One option number per blank; anything else goes as typed, for the runtime to refuse.
        std::istringstream in(line);
        json picks = json::array();
        std::string word;
        while (in >> word) {
            try {
                picks.push_back(std::stoi(word) - 1);
            } catch (const std::exception &) {
                return line;
            }
        }
        return picks;
    }
    if (answering(item)["kind"] != "choice")
        return line;
    try {
        return std::stoi(line) - 1;
    } catch (const std::exception &) {
        return line;
    }
}

/**
 * A typed line that looks aside (spec/screens.md, Looking aside), or null: `ref <topic>` reads a
 * topic in reference mode (LES.27), and in a lesson `back` looks back (LES.9) and `flag <n> <words>`
 * flags the screen's n-th piece of content (LES.28). Not offered in a quiz or the diagnostic.
 */
json asideOf(const json &screen, const std::string &line)
{
    const std::string kind = screen["kind"];
    const std::string task = screen.contains("task") ? text(screen["task"], "kind") : "";
    if (kind == "placement-question" || kind == "placed" || task == "quiz")
        return nullptr;
    if (line.rfind("ref ", 0) == 0) {
        std::istringstream in(line.substr(4));
        std::string topic;
        in >> topic;
        return {{"reference", topic}};
    }
    if (!screen.contains("flags"))
        return nullptr;
    if (line == "back")
        return {{"lookBack", true}};
    if (line.rfind("flag ", 0) == 0) {
        std::istringstream in(line.substr(5));
        size_t n = 0;
        in >> n;
        std::string words;
        std::getline(in >> std::ws, words);
        const json &flags = screen["flags"];
        const json item = n >= 1 && n <= flags.size() ? flags[n - 1]["id"] : json("");
        return {{"flag", {{"item", item}, {"text", words}}}}; // the runtime says what is wrong with it
    }
    return nullptr;
}

/** What can be looked at beside a lesson screen: its prerequisites, the look-back and flags. */
void showAsides(const json &screen)
{
    if (!screen.contains("flags"))
        return;
    std::cout << "  (back looks back";
    if (screen.contains("task") && screen["task"].contains("prerequisites") && !screen["task"]["prerequisites"].empty()) {
        std::cout << "; ref <topic> reads a prerequisite:";
        for (const json &p : screen["task"]["prerequisites"])
            std::cout << " " << text(p, "topic");
    }
    std::cout << "; flag <n> <words> says what could be explained better:";
    int n = 0;
    for (const json &f : screen["flags"])
        std::cout << " " << ++n << " " << text(f, "about") << (f.contains("title") ? " \"" + text(f, "title") + "\"" : "");
    std::cout << ")\n";
}

/** A practice test's estimated score (QUIZ.50), as the score table gives it. */
std::string scoreText(const json &score)
{
    std::ostringstream out;
    out << score.get<double>();
    return out.str();
}

/** The introduction and worked examples of a reference or look-back screen. */
void showPoints(const json &screen)
{
    for (const json &p : screen["points"]) {
        std::cout << "\n-- " << text(p, "title") << " --\n" << text(p, "explanation") << "\n";
        if (p.contains("example"))
            std::cout << "Example: " << text(p["example"], "problem") << "\n  Answer: " << text(p["example"], "answer") << "\n";
    }
}

int study(const std::string &dataDir, const std::string &course)
{
    Study s(dataDir, course);
    omalearn::Runtime &rt = *s.runtime;
    json screen = fs::exists(s.activeFile()) ? rt.resume(json::parse(readFile(s.activeFile()), nullptr, false), today())
                                             : rt.screen(today());
    std::cout << s.pack.value("title", "") << "   (q quits; your place is kept)\n";
    std::string line;
    for (;;) {
        s.save();
        const std::string kind = screen["kind"];
        if (screen.contains("issue"))
            std::cout << "! " << screen["issue"].get<std::string>() << "\n";
        auto proceed = [&] {
            showAsides(screen);
            if (!ask("[enter] ", line) || line == "q")
                return false;
            const json aside = asideOf(screen, line);
            screen = aside.is_null() ? rt.proceed(today()) : rt.answer(aside, today());
            return true;
        };
        if (kind == "menu") {
            const json &tasks = screen["tasks"];
            if (tasks.empty()) {
                std::cout << "\nNothing to do right now. Come back later.\n";
                return 0;
            }
            std::cout << "\n";
            for (size_t i = 0; i < tasks.size(); ++i) {
                std::cout << "  " << i + 1 << ". " << text(tasks[i], "kind") << (tasks[i].value("remedial", false) ? " (again)" : "")
                          << (tasks[i].value("early", false) ? " (early)" : "")
                          << (tasks[i].value("required", false) ? " (required)" : "")
                          << (tasks[i]["kind"] == "exam" && tasks[i].value("retake", false) ? " (retake)" : "") << ": "
                          << text(tasks[i], "title");
                if (tasks[i]["kind"] == "exam" && !tasks[i].value("startable", true) && tasks[i]["window"].is_object())
                    std::cout << " [can be started " << dateOf((long long)std::floor(tasks[i]["window"]["from"].get<double>() + utcOffset()))
                              << " to " << dateOf((long long)std::floor(tasks[i]["window"]["until"].get<double>() + utcOffset())) << "]";
                if (tasks[i]["kind"] == "practice") // QUIZ.49
                    std::cout << " [" << tasks[i]["questions"] << " questions, " << scoreText(tasks[i]["minutes"]) << " minutes]";
                if (tasks[i].contains("courseTitle"))
                    std::cout << " [" << text(tasks[i], "courseTitle") << "]";
                if (tasks[i].contains("xp"))
                    std::cout << " (" << tasks[i]["xp"] << " XP)";
                std::cout << "\n";
            }
            std::cout << "  (ref <topic> reads a topic you have learned)\n";
            if (!ask("> ", line) || line == "q")
                return 0;
            if (const json aside = asideOf(screen, line); !aside.is_null()) {
                screen = rt.answer(aside, today()); // LES.27
                continue;
            }
            size_t pick = 0;
            try {
                pick = size_t(std::stoul(line));
            } catch (const std::exception &) {
            }
            if (pick < 1 || pick > tasks.size())
                continue;
            if (tasks[pick - 1]["kind"] == "exam" && !tasks[pick - 1].value("startable", true)) {
                std::cout << "This exam cannot be started now.\n"; // QUIZ.43
                continue;
            }
            screen = rt.begin(tasks[pick - 1], today());
        } else if (kind == "placement-question" || kind == "question" || kind == "quiz-question") {
            const json &item = screen["item"];
            if (kind == "placement-question")
                std::cout << (screen.value("refresher", false) ? "\nRefresher question " : "\nPlacement question ") << screen["number"] << " (? if you don't know, stop to finish)";
            else if (kind == "quiz-question" && screen["task"].value("practice", false))
                std::cout << "\nPractice test question " << screen["task"]["question"] << " of " << screen["task"]["questions"];
            else if (kind == "quiz-question")
                std::cout << "\nQuiz question " << screen["task"]["question"] << " of " << screen["task"]["questions"];
            else if (screen["task"]["kind"] == "multistep")
                std::cout << "\nStep " << screen["task"]["question"] << " of " << screen["task"]["questions"];
            else if (screen["task"].contains("courseTitle"))
                std::cout << "\nReview from " << text(screen["task"], "courseTitle"); // REP.7
            showItem(item);
            const bool review = kind == "question" && (screen["task"]["kind"] == "review" || screen["task"]["kind"] == "multistep");
            const char *prompt = screen.value("canShowExample", false) ? "> (ex for the example) "
                                 : review                              ? "> (ref to read the lesson) "
                                                                       : "> ";
            showAsides(screen);
            if (!ask(prompt, line) || line == "q")
                return 0;
            json input = asideOf(screen, line); // LES.9, LES.27, LES.28: answers nothing
            if (input.is_null()) {
                if (kind == "placement-question" && line == "?")
                    input = {{"dontKnow", true}};
                else if (kind == "placement-question" && line == "stop")
                    input = {{"stop", true}};
                else if (line == "ex" && kind == "question")
                    input = {{"showExample", true}};
                else if (line == "ref" && review)
                    input = {{"openLesson", true}};
                else
                    input = {{"answer", answerOf(item, line)}};
            }
            screen = rt.answer(input, today());
        } else if (kind == "reference") {
            std::cout << "\n== " << text(screen, "title") << " (to read) ==\n" << text(screen, "intro") << "\n";
            showPoints(screen);
            if (!proceed())
                return 0;
        } else if (kind == "look-back") {
            std::cout << "\n== Looking back ==\n" << text(screen, "intro") << "\n";
            showPoints(screen);
            for (const json &a : screen["answered"])
                std::cout << "\n" << (a["correct"].get<bool>() ? "right" : "wrong") << ": " << text(a, "prompt") << "\n  "
                          << text(a, "solution") << "\n";
            if (!proceed())
                return 0;
        } else if (kind == "feedback") {
            std::cout << (screen["correct"].get<bool>() ? "Right." : "Not right.") << "\n";
            if (!screen["correct"].get<bool>() && !text(screen, "expected").empty())
                std::cout << "Answer: " << text(screen, "expected") << "\n";
            if (!text(screen, "solution").empty())
                std::cout << text(screen, "solution") << "\n";
            if (!text(screen, "misconception").empty())
                std::cout << "Note: " << text(screen, "misconception") << "\n";
            if (!proceed())
                return 0;
        } else if (kind == "multistep-context") {
            std::cout << "\n== " << text(screen, "title") << " ==\n" << text(screen, "context") << "\n";
            if (!proceed())
                return 0;
        } else if (kind == "lesson-intro") {
            std::cout << "\n== " << text(screen["task"], "title") << " ==\n" << text(screen, "intro") << "\n";
            if (!proceed())
                return 0;
        } else if (kind == "example") {
            std::cout << "\n-- " << text(screen, "title") << " --\n" << text(screen, "explanation") << "\n";
            if (screen.contains("example")) {
                const json &ex = screen["example"];
                std::cout << "Example: " << text(ex, "problem") << "\n";
                for (const json &st : ex["steps"])
                    std::cout << "  - " << (st.contains("goal") ? text(st, "goal") + ": " : "") << text(st, "text") << "\n";
                std::cout << "  Answer: " << text(ex, "answer") << "\n";
            }
            if (!proceed())
                return 0;
        } else if (kind == "placed") {
            std::cout << (screen.value("refresher", false) ? "\nRefreshed: " : "\nPlaced: ") << screen["learned"] << " of " << screen["topics"]
                      << " topics known already.\n"; // PLACE.37: a refresher may also take some back
            if (screen.contains("promoted")) // GRAPH.37
                std::cout << "Course finished. On to " << text(screen["promoted"], "title") << ".\n";
            if (!proceed())
                return 0;
        } else if (kind == "summary") {
            std::cout << "\n" << (screen["passed"].get<bool>() ? "Done" : "Not passed this time") << ", +" << screen["xp"] << " XP";
            if (screen.contains("band"))
                std::cout << " (" << text(screen, "band") << ")";
            if (screen.contains("right"))
                std::cout << ", " << screen["right"] << " of " << screen["questions"].size() << " right"
                          << (screen.value("timeUp", false) ? " (time ran out)" : "");
            std::cout << "\n";
            if (screen.value("practice", false) && !screen["estimate"].is_null()) // QUIZ.50
                std::cout << "Estimated score: " << scoreText(screen["estimate"]) << "\n";
            if (screen.contains("results"))
                for (const json &r : screen["results"])
                    std::cout << "  " << (r["passed"].get<bool>() ? "passed" : "not passed") << ": " << text(r, "title") << "\n";
            if (screen.contains("questions"))
                for (const json &q : screen["questions"]) {
                    std::cout << "  " << (q["correct"].get<bool>() ? "right" : "wrong") << ": " << text(q, "prompt") << " "
                              << text(q, "expected") << "\n";
                    if (!text(q, "misconception").empty())
                        std::cout << "    Note: " << text(q, "misconception") << "\n";
                }
            if (screen.contains("promoted")) // GRAPH.37
                std::cout << "Course finished. On to " << text(screen["promoted"], "title") << ".\n";
            if (!proceed())
                return 0;
        } else {
            throw Failure{"unknown screen " + kind};
        }
    }
}

/** The package's courses, when it has more than one (GRAPH.37, GRAPH.38, GRAPH.40). */
void printCourses(const json &st)
{
    if (st["courses"].size() < 2)
        return;
    std::cout << "Courses:\n";
    for (const json &c : st["courses"]) {
        std::cout << (c["enrolled"].get<bool>() ? "  * " : "    ") << text(c, "id") << "\t" << text(c, "title");
        if (c["complete"].get<bool>())
            std::cout << " (finished)";
        else if (c["promotionOnly"].get<bool>())
            std::cout << " (reached by finishing the one before)";
        if (c["holistic"].get<bool>())
            std::cout << " (holistic)";
        if (c.value("testPrep", false))
            std::cout << " (test prep)";
        if (c.contains("exams") && c["exams"]["final"].get<bool>())
            std::cout << (c["exams"]["finalPassed"].get<bool>() ? " (final exam passed)" : " (final exam)");
        if (c.contains("exams") && c["exams"]["reviewPeriod"].get<bool>())
            std::cout << " (review period)"; // SEL.31
        std::cout << "\n";
    }
}

/** The gravity marks of the course the learner is in (SEL.27), as topic ids. */
std::vector<std::string> enrolledMarks(const json &st)
{
    for (const json &c : st["courses"])
        if (c["enrolled"].get<bool>())
            return c.value("gravity", std::vector<std::string>{});
    return {};
}

int status(const std::string &dataDir, const std::string &course, bool asJson)
{
    Study s(dataDir, course);
    const json st = s.runtime->status(today(), utcOffset());
    if (asJson) {
        std::cout << st.dump(2) << "\n";
        return 0;
    }
    std::cout << text(st["course"], "title") << "\n";
    for (const json &g : st.value("graphs", json::array()))
        std::cout << "  " << text(g, "title") << ": "
                  << (g["missing"].get<bool>() ? std::string("course missing, its reviews skipped")
                                               : std::to_string(g["due"].get<int>()) + " review(s) due")
                  << "\n";
    if (!st["enrolled"].get<bool>()) {
        std::cout << "Not started. Run: omalearn study\n";
        return 0;
    }
    std::cout << "Learned " << st["learned"] << " of " << st["taught"] << " topics, " << st["due"] << " review(s) due. XP "
              << st["xp"]["total"] << ", " << st["xp"]["today"] << " of " << st["xp"]["goal"] << " today.\n";
    // QUIZ.50: a course with practice tests shows its estimated score in place of progress.
    if (st.contains("estimate"))
        std::cout << (st["estimate"].is_null() ? std::string("No estimate yet") : "Estimated score " + scoreText(st["estimate"])) << ", ";
    else
        std::cout << int(st["progress"].get<double>() * 100 + 0.5) << "% of the course, ";
    std::cout
              << int(st["pace"].get<double>() + 0.5) << " XP a weekday";
    if (st["completion"].is_number())
        std::cout << ", done around " << dateOf(st["completion"].get<long long>());
    std::cout << ".\n";
    if (st.value("complete", false))
        std::cout << "The course is complete.\n"; // GRAPH.37
    // XP.29-31: the league's tier and this week's leaderboard.
    const json &league = st["league"];
    if (!league["takingPart"].get<bool>()) {
        std::cout << "Not in a league (tier " << league["tier"] << " kept).\n";
    } else {
        std::cout << "League, tier " << league["tier"] << ":";
        for (const json &r : league["leaderboard"])
            std::cout << "  " << r["rank"] << ". " << (r.value("you", false) ? "you" : text(r, "name")) << " " << r["weekXp"] << " XP";
        std::cout << "\n";
    }
    printCourses(st);
    const std::vector<std::string> marks = enrolledMarks(st);
    for (const json &t : st["topics"]) {
        std::cout << "  " << text(t, "state") << "\t" << text(t, "title");
        if (t.contains("progress"))
            std::cout << " (" << int(t["progress"].get<double>() * 100 + 0.5) << "%)";
        if (std::find(marks.begin(), marks.end(), text(t, "id")) != marks.end())
            std::cout << " (wanted sooner)"; // SEL.27
        std::cout << "\n";
    }
    for (const json &m : st.value("multisteps", json::array()))
        std::cout << "  " << text(m, "state") << "\t" << text(m, "title") << (m.value("required", false) ? " (required)" : "")
                  << "\n";
    return 0;
}

/** A setting (spec/screens.md, `set`): the daily goal (XP.24) or taking part in leagues (XP.29). */
int setting(const std::string &dataDir, const std::string &course, const json &input)
{
    Study s(dataDir, course);
    json st;
    try {
        st = s.runtime->set(input, today(), utcOffset());
    } catch (const std::invalid_argument &) {
        throw Failure{"start the course first: omalearn study"};
    }
    s.save();
    if (st.contains("issue"))
        throw Failure{text(st, "issue")};
    std::cout << "Daily goal " << st["xp"]["goal"] << " XP; "
              << (st["league"]["takingPart"].get<bool>() ? "in the leagues" : "not in the leagues") << ".\n";
    return 0;
}

/**
 * Another course of the package (GRAPH.38), holistic mode in this one (GRAPH.40), a gravity
 * mark on one of its topics (SEL.27), or test-prep mode of a course (SEL.29); spec/screens.md, `set`.
 */
int courseSetting(const std::string &dataDir, const std::string &course, const json &input)
{
    Study s(dataDir, course);
    json st;
    try {
        st = s.runtime->set(input, today(), utcOffset());
    } catch (const std::invalid_argument &e) {
        throw Failure{input.contains("course") || s.runtime->status(today(), utcOffset())["enrolled"].get<bool>()
                          ? e.what()
                          : "start the course first: omalearn study"};
    }
    s.save();
    if (st.contains("issue"))
        throw Failure{text(st, "issue")};
    if (input.contains("gravity")) {
        const std::vector<std::string> marks = enrolledMarks(st);
        std::cout << "Wanted sooner (" << marks.size() << " of 5):";
        for (const std::string &m : marks)
            std::cout << " " << m;
        std::cout << "\n";
        return 0;
    }
    if (input.contains("exams")) {
        for (const json &c : st["courses"])
            if (c["id"] == input["exams"]["course"]) {
                const json &x = c["exams"];
                std::cout << "Course exams in " << text(c, "title") << ": final exam " << (x["final"].get<bool>() ? "on" : "off")
                          << "; midterms";
                if (x["midterms"].empty())
                    std::cout << " none";
                for (const json &m : x["midterms"])
                    std::cout << " " << int(std::lround(m.get<double>() * 100)) << "%";
                if (x["window"].is_object())
                    std::cout << "; exams can be started " << dateOf((long long)std::floor(x["window"]["from"].get<double>() + utcOffset()))
                              << " to " << dateOf((long long)std::floor(x["window"]["until"].get<double>() + utcOffset()));
                std::cout << (x["reviewPeriod"].get<bool>() ? "; in its review period" : "") << ".\n";
            }
        return 0;
    }
    if (input.contains("cleanSlate")) { // PLACE.38, PLACE.5: a first diagnostic waits on the menu
        std::cout << "Clean slate: nothing counts as learned now. A placement test is on the menu: omalearn study\n";
        return 0;
    }
    if (input.contains("refresher")) { // PLACE.36: it waits on the menu
        std::cout << "A refresher test is on the menu: omalearn study\n";
        return 0;
    }
    if (input.contains("testPrep")) {
        for (const json &c : st["courses"])
            if (c["id"] == input["testPrep"]["course"])
                std::cout << "Test-prep mode " << (c["testPrep"].get<bool>() ? "on" : "off") << " in " << text(c, "title") << ".\n";
    }
    for (const json &c : st["courses"])
        if (c["enrolled"].get<bool>())
            std::cout << "In " << text(c, "title") << (c["holistic"].get<bool>() ? ", holistic mode on" : "") << ".\n";
    return 0;
}

int run(std::vector<std::string> args)
{
    std::string dataDir, course;
    bool asJson = false;
    std::vector<std::string> rest;
    for (size_t i = 0; i < args.size(); ++i) {
        if ((args[i] == "--data" || args[i] == "--course") && i + 1 < args.size()) {
            std::string &option = args[i] == "--data" ? dataDir : course;
            option = args[++i];
        }
        else if (args[i] == "--json")
            asJson = true;
        else if (args[i] == "--help" || args[i] == "-h") {
            std::cout << USAGE;
            return 0;
        } else
            rest.push_back(args[i]);
    }
    const size_t n = rest.size();
    if (n >= 3 && rest[0] == "course") {
        if (rest[1] == "check" && n == 3)
            return courseCheck(rest[2]);
        if (rest[1] == "build" && (n == 3 || n == 4))
            return courseBuild(rest[2], n == 4 ? rest[3] : "");
        if (rest[1] == "graph" && n == 3)
            return courseGraph(rest[2]);
        if (rest[1] == "preview" && n == 4)
            return coursePreview(rest[2], rest[3]);
    }
    if (n == 1 && rest[0] == "status")
        return status(dataDir, course, asJson);
    if (n == 1 && rest[0] == "study")
        return study(dataDir, course);
    if (n == 2 && rest[0] == "goal") {
        // The core decides what goal is accepted; text that is not a number is sent as text.
        const std::string &v = rest[1];
        json goal = v;
        if (!v.empty() && v.find_first_not_of("0123456789") == std::string::npos && v.size() < 10)
            goal = std::stoi(v);
        return setting(dataDir, course, {{"goal", goal}});
    }
    if (n == 2 && rest[0] == "leagues" && (rest[1] == "in" || rest[1] == "out"))
        return setting(dataDir, course, {{"leagues", rest[1] == "in"}});
    if (n == 2 && rest[0] == "enrol")
        return courseSetting(dataDir, course, {{"course", rest[1]}});
    if (n == 2 && rest[0] == "holistic" && (rest[1] == "on" || rest[1] == "off"))
        return courseSetting(dataDir, course, {{"holistic", rest[1] == "on"}});
    if (n == 3 && rest[0] == "sooner" && (rest[2] == "on" || rest[2] == "off"))
        return courseSetting(dataDir, course, {{"gravity", {{"topic", rest[1]}, {"on", rest[2] == "on"}}}});
    // The course named, or else the one being studied.
    const auto courseId = [&](size_t at) {
        if (at < n)
            return rest[at];
        Study s(dataDir, course);
        const json st = s.runtime->status(today(), utcOffset());
        for (const json &c : st["courses"])
            if (c["enrolled"].get<bool>())
                return c["id"].get<std::string>();
        throw Failure{"start the course first: omalearn study"};
    };
    if (n == 1 && rest[0] == "refresher")
        return courseSetting(dataDir, course, {{"refresher", true}});
    if (n == 1 && rest[0] == "cleanslate") {
        // PLACE.38: the learner confirms first; nothing is wiped without it.
        std::cout << "A clean slate forgets everything that counts as learned in this course and the\n"
                     "courses that share its topics, with their reviews and unfinished tasks. Your XP\n"
                     "is kept. Then a placement test finds where to start. Type yes to go ahead: "
                  << std::flush;
        std::string answer;
        if (!std::getline(std::cin, answer) || answer != "yes") {
            std::cout << "Nothing changed.\n";
            return 0;
        }
        return courseSetting(dataDir, course, {{"cleanSlate", true}});
    }
    if ((n == 2 || n == 3) && rest[0] == "testprep" && (rest[1] == "on" || rest[1] == "off"))
        return courseSetting(dataDir, course, {{"testPrep", {{"course", courseId(2)}, {"on", rest[1] == "on"}}}});
    // QUIZ.39, QUIZ.43: course exam settings (spec/screens.md, `set` `{exams}`).
    if ((n == 2 || n == 3) && rest[0] == "final" && (rest[1] == "on" || rest[1] == "off"))
        return courseSetting(dataDir, course, {{"exams", {{"course", courseId(2)}, {"final", rest[1] == "on"}}}});
    if ((n == 2 || n == 3) && rest[0] == "midterms") {
        json midterms;
        const std::string &v = rest[1];
        if (!v.empty() && v.find_first_not_of("0123456789") == std::string::npos && v.size() < 3) {
            midterms = std::stoi(v);
        } else {
            midterms = json::array();
            std::istringstream in(v);
            for (std::string part; std::getline(in, part, ',');) {
                char *end = nullptr;
                const double m = std::strtod(part.c_str(), &end);
                if (part.empty() || *end != '\0')
                    throw Failure{"midterms are a number of midterms, or shares of the course such as 0.5,0.75"};
                midterms.push_back(m);
            }
        }
        return courseSetting(dataDir, course, {{"exams", {{"course", courseId(2)}, {"midterms", midterms}}}});
    }
    if ((n == 2 || n == 3) && rest[0] == "examwindow" && rest[1] == "none")
        return courseSetting(dataDir, course, {{"exams", {{"course", courseId(2)}, {"window", nullptr}}}});
    if ((n == 3 || n == 4) && rest[0] == "examwindow") {
        const std::optional<long long> from = dayOf(rest[1]), until = dayOf(rest[2]);
        if (!from || !until)
            throw Failure{"the window is two dates, YYYY-MM-DD"};
        // Local days, both included: from the start of the first to the end of the last.
        const double offset = utcOffset();
        return courseSetting(dataDir, course,
                             {{"exams", {{"course", courseId(3)},
                                         {"window", {{"from", double(*from) - offset}, {"until", double(*until + 1) - offset - 1.0 / 86400}}}}}});
    }
    std::cerr << USAGE;
    return 1;
}

} // namespace

/** For the desktop app, which shares the data folder: moves a record kept the old way. */
void omalearnMoveOldLayout(const std::string &data)
{
    try {
        moveOldLayout(data);
    } catch (const std::exception &e) {
        std::cerr << "omalearn: could not move the old record in " << data << ": " << e.what() << "\n";
    }
}

int main(int argc, char **argv)
{
    try {
        return run(std::vector<std::string>(argv + 1, argv + argc));
    } catch (const Failure &f) {
        std::cerr << "omalearn: " << f.message << "\n";
    } catch (const std::exception &e) {
        std::cerr << "omalearn: " << e.what() << "\n";
    }
    return 1;
}
