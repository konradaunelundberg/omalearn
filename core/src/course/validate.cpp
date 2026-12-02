// Checking a course package against spec/course-format.md.
#include "omalearn/course.h"
#include "omalearn/yaml.h"

#include "../runtime/check.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <numeric>
#include <optional>
#include <regex>
#include <set>

namespace omalearn {

using json = nlohmann::json;

std::string issueText(const Issue &issue)
{
    std::string out = issue.error ? "error: " : "warning: ";
    out += issue.file;
    if (!issue.where.empty())
        out += ": " + issue.where;
    return out + ": " + issue.message;
}

CourseError::CourseError(std::vector<Issue> list)
    : std::runtime_error(list.empty() ? "invalid course" : issueText(list.front())), issues(std::move(list))
{
}

namespace {

enum class Type { String, Number, Bool, StringList, Other };

struct Field
{
    const char *name;
    Type type;
    bool required;
};

std::string at(const std::string &where, const std::string &key)
{
    return where.empty() ? key : where + "." + key;
}

std::string at(const std::string &where, size_t index)
{
    return where + "[" + std::to_string(index) + "]";
}

bool isStringList(const json &v)
{
    return v.is_array() && std::all_of(v.begin(), v.end(), [](const json &x) { return x.is_string(); });
}

bool isIndex(const json &v) { return v.is_number_integer(); }

const std::regex COURSE_ID("[a-z0-9][a-z0-9.-]*");
const std::regex SEMVER("(0|[1-9][0-9]*)\\.(0|[1-9][0-9]*)\\.(0|[1-9][0-9]*)(-[0-9A-Za-z.-]+)?(\\+[0-9A-Za-z.-]+)?");
const std::regex LANGUAGE("[A-Za-z]{2,3}(-[A-Za-z0-9]{2,8})*");
const std::regex FRACTION("-?[0-9]+/[0-9]*[1-9][0-9]*");
const std::regex SPDX("[A-Za-z0-9.+-]+( (AND|OR|WITH) [A-Za-z0-9.+-]+)*");

class Checker
{
public:
    std::vector<Issue> issues;
    std::string file;

    void error(const std::string &where, const std::string &message) { issues.push_back({true, file, where, message}); }
    void warn(const std::string &where, const std::string &message) { issues.push_back({false, file, where, message}); }

    /** Checks the shape of an object: no unknown fields, the required ones present, simple types right. */
    bool object(const json &v, const std::string &where, std::initializer_list<Field> fields)
    {
        if (!v.is_object()) {
            error(where, "expected a mapping");
            return false;
        }
        for (const auto &[key, value] : v.items()) {
            const auto f = std::find_if(fields.begin(), fields.end(), [&](const Field &x) { return key == x.name; });
            if (f == fields.end()) {
                error(at(where, key), "unknown field");
                continue;
            }
            const bool ok = f->type == Type::String       ? value.is_string()
                            : f->type == Type::Number     ? value.is_number()
                            : f->type == Type::Bool       ? value.is_boolean()
                            : f->type == Type::StringList ? isStringList(value)
                                                          : true;
            static const char *names[] = {"text", "a number", "true or false", "a list of text", ""};
            if (!ok)
                error(at(where, key), std::string("expected ") + names[int(f->type)]);
        }
        for (const Field &f : fields)
            if (f.required && !v.contains(f.name))
                error(at(where, f.name), "missing");
        return true;
    }

    bool str(const json &v, const char *key) { return v.contains(key) && v[key].is_string(); }
};

struct TopicRefs
{
    std::vector<std::pair<std::string, std::string>> prerequisites; // id, where
    std::vector<std::pair<std::string, std::string>> keys;
    std::vector<std::pair<std::string, std::string>> encompasses;
    std::vector<std::pair<std::string, std::string>> interferesWith;
};

/**
 * Checks the wrong-answer notes (CONT.41) of `shown`, an item or part of `kind`, or a select
 * question's blank (`kind` "blank"): a list of `{match, feedback}`, each match an answer of the
 * question's form and, in format 2, a wrong one. `choiceAnswer` checks option indices.
 */
template <class ChoiceAnswer>
void checkNotes(Checker &c, const json &shown, const std::string &mw, const std::string &kind, int format, bool comma,
                ChoiceAnswer choiceAnswer)
{
    const json &list = shown["misconceptions"];
    if (!list.is_array()) {
        c.error(mw, "expected a list of {match, feedback}");
        return;
    }
    const size_t options = shown.contains("options") && shown["options"].is_array() ? shown["options"].size() : 0;
    const std::string wrong = "is right: a note is for a wrong answer (CONT.41)";
    for (size_t m = 0; m < list.size(); ++m) {
        const std::string ww = at(mw, m);
        if (!c.object(list[m], ww, {{"match", Type::Other, true}, {"feedback", Type::String, true}}) || !list[m].contains("match"))
            continue;
        const json &match = list[m]["match"];
        const std::string mt = at(ww, "match");
        if (kind == "choice" || kind == "blank") {
            const size_t before = c.issues.size();
            choiceAnswer(match, mt, options);
            if (c.issues.size() != before || format == 1)
                continue;
            if (!isIndex(match))
                c.error(mt, "expected the index of one wrong option (CONT.41)");
            else if (shown.contains("correct") && shown["correct"] == match)
                c.error(mt, "option " + match.dump() + " " + wrong);
            continue;
        }
        auto isFraction = [](const json &v) { return v.is_string() && std::regex_match(v.get<std::string>(), FRACTION); };
        // The item reads well enough to check the match against it.
        const bool sound = kind == "text"     ? shown.contains("accept") && isStringList(shown["accept"])
                           : kind == "number" ? shown.contains("value") && (shown["value"].is_number() || isFraction(shown["value"]))
                                              : shown.contains("value") && shown["value"].is_string() && detail::expressionIssue(shown, comma).empty();
        if (kind == "text" && !match.is_string())
            c.error(mt, "expected text, the same form as the answer");
        else if (kind == "number" && !match.is_number() && (format == 1 || !isFraction(match)))
            c.error(mt, format == 1 ? "expected a number, the same form as the answer" : "expected a number or a fraction such as 1/3");
        else if (kind == "expression" && !(match.is_string() && detail::expressionIssue({{"value", match}}, comma).empty()))
            c.error(mt, "expected an expression, the same form as the answer");
        else if (format == 2 && sound && detail::checkAnswer(shown, match, {}, comma).correct)
            c.error(mt, match.dump() + " " + wrong);
    }
}

/**
 * Checks an item, or with `ids` null one part of a stepped item (CONT.27), which has no id,
 * solution or parts of its own and is held to format 2. `comma`: the course writes decimals with a comma.
 */
void checkItem(Checker &c, const json &item, const std::string &w, std::set<std::string> *ids, int format, bool comma)
{
    if (!item.is_object()) {
        c.error(w, "expected a mapping");
        return;
    }
    const bool part = ids == nullptr;
    if (part)
        format = 2;
    const std::string kind = item.value("kind", std::string());
    std::vector<Field> fields = {{"kind", Type::String, true}, {"prompt", Type::String, true}};
    if (!part)
        fields.insert(fields.end(), {{"id", Type::String, true}, {"solution", Type::String, format == 2}});
    // CONT.41: wrong-answer notes on a question with one answer to match (a select question has
    // them on its blanks, a stepped one on its parts); format 1 allowed them anywhere (CONT.40).
    // Format 1 only: choice `shuffle` (CONT.25 draws the order), number tolerances (CONT.26
    // compares exactly; CONT.48) and self-graded items (CONT.21).
    const bool noted = kind == "choice" || kind == "text" || kind == "number" || kind == "expression";
    if (format == 1 || noted)
        fields.push_back({"misconceptions", Type::Other, false});
    if (kind == "select") {
        fields.push_back({"blanks", Type::Other, true});
    } else if (kind == "choice") {
        fields.insert(fields.end(), {{"options", Type::StringList, true}, {"correct", Type::Other, true}});
        if (format == 1)
            fields.push_back({"shuffle", Type::Bool, false});
    } else if (kind == "text") {
        fields.insert(fields.end(), {{"accept", Type::StringList, true}, {"caseSensitive", Type::Bool, false}, {"normalize", Type::StringList, false}});
    } else if (kind == "number") {
        fields.insert(fields.end(), {{"value", format == 1 ? Type::Number : Type::Other, true}, {"unit", Type::String, false}});
        if (format == 1)
            fields.insert(fields.end(), {{"tolerance", Type::Number, false}, {"relTolerance", Type::Number, false}});
    } else if (kind == "expression") {
        fields.insert(fields.end(), {{"value", Type::String, true}, {"forms", Type::StringList, false}});
    } else if (kind == "stepped" && !part) {
        fields.push_back({"parts", Type::Other, true});
    } else if (kind == "selfrated" && !part) {
        fields.insert(fields.end(), {{"answer", Type::String, true}, {"rubric", Type::StringList, false}});
        if (format == 2)
            c.error(at(w, "kind"), "selfrated is not allowed in format 2: every question is graded by the engine (CONT.21)");
        else
            c.warn(w, "graded by the learner, so never asked (CONT.38)" + std::string(FORMAT_1_NOTE));
    } else if (item.contains("kind")) {
        c.error(at(w, "kind"), "unknown kind \"" + item["kind"].dump() + (part ? "\"; a part is choice, select, text, number or expression"
                                                                              : "\"; expected choice, select, text, number, expression or stepped"));
    }

    for (const auto &[key, value] : item.items()) {
        const auto f = std::find_if(fields.begin(), fields.end(), [&](const Field &x) { return key == x.name; });
        if (f == fields.end()) {
            c.error(at(w, key), "unknown field" + (kind.empty() ? std::string() : " for a " + kind + " item"));
            continue;
        }
        const bool ok = f->type == Type::String       ? value.is_string()
                        : f->type == Type::Number     ? value.is_number()
                        : f->type == Type::Bool       ? value.is_boolean()
                        : f->type == Type::StringList ? isStringList(value)
                                                      : true;
        static const char *names[] = {"text", "a number", "true or false", "a list of text", ""};
        if (!ok)
            c.error(at(w, key), std::string("expected ") + names[int(f->type)]);
    }
    for (const Field &f : fields)
        if (f.required && !item.contains(f.name))
            c.error(at(w, f.name), "missing");

    if (!part && c.str(item, "id") && !ids->insert(item["id"].get<std::string>()).second)
        c.error(at(w, "id"), "duplicate item id \"" + item["id"].get<std::string>() + "\"");
    // CONT.31: every question has a solution (format 1: CONT.37, a warning).
    const bool blank = c.str(item, "solution") && item["solution"].get<std::string>().find_first_not_of(" \t\r\n") == std::string::npos;
    if (!part && format == 1 && (!item.contains("solution") || blank))
        c.warn(w, "no solution: every answer should be followed by the full solution");
    else if (!part && blank)
        c.error(at(w, "solution"), "empty: every question has a full solution (CONT.31)");

    // Is `v` a valid answer of this item's form (or a blank's, with `options` its option count)?
    // Used for `correct` and wrong-answer note matches.
    auto optionCount = [](const json &x) { return x.contains("options") && x["options"].is_array() ? x["options"].size() : 0; };
    const size_t options = optionCount(item);
    auto choiceAnswer = [&](const json &v, const std::string &where, size_t options) {
        std::vector<json> list = v.is_array() ? std::vector<json>(v.begin(), v.end()) : std::vector<json>{v};
        if (list.empty())
            c.error(where, "expected an option index or a list of them");
        std::set<std::int64_t> seen;
        for (const json &x : list) {
            if (!isIndex(x)) {
                c.error(where, "expected an option index (counting from 0) or a list of them");
                return;
            }
            const std::int64_t n = x.get<std::int64_t>();
            if (n < 0 || size_t(n) >= options)
                c.error(where, "option " + std::to_string(n) + " is out of range (there are " + std::to_string(options) + ")");
            else if (!seen.insert(n).second)
                c.error(where, "option " + std::to_string(n) + " is listed twice");
        }
    };
    if (kind == "choice") {
        // CONT.24: at least 2 options and exactly one right option.
        if (options > 0 && options < 2)
            c.error(at(w, "options"), "a choice needs at least 2 options (CONT.24)");
        if (item.contains("correct")) {
            const json &correct = item["correct"];
            choiceAnswer(correct, at(w, "correct"), options);
            if (format == 2 && !isIndex(correct))
                c.error(at(w, "correct"), "expected the index of the one right option (CONT.24)");
            else if (format == 1 && correct.is_array() && correct.size() > 1)
                c.warn(w, "more than one right option, so never asked (CONT.24, CONT.38)" + std::string(FORMAT_1_NOTE));
        }
    }
    if (kind == "text") {
        if (item.contains("accept") && item["accept"].is_array() && item["accept"].empty())
            c.error(at(w, "accept"), "expected at least one accepted answer");
        if (item.contains("normalize") && isStringList(item["normalize"]))
            for (const json &n : item["normalize"])
                if (n != "whitespace" && n != "punctuation" && n != "diacritics")
                    c.error(at(w, "normalize"), "unknown normalisation " + n.dump() + "; expected whitespace, punctuation or diacritics");
    }
    if (kind == "number") {
        for (const char *key : {"value", "tolerance", "relTolerance"})
            if (item.contains(key) && item[key].is_number() && !std::isfinite(item[key].get<double>()))
                c.error(at(w, key), "expected a finite number");
        for (const char *key : {"tolerance", "relTolerance"})
            if (item.contains(key) && item[key].is_number() && item[key].get<double>() < 0)
                c.error(at(w, key), "cannot be negative");
        if (item.contains("tolerance") && item.contains("relTolerance"))
            c.error(w, "give tolerance or relTolerance, not both");
        // CONT.26: compared by exact value, so a value that is not a decimal is a fraction "a/b".
        if (format == 2 && item.contains("value") && !item["value"].is_number() &&
            !(item["value"].is_string() && std::regex_match(item["value"].get<std::string>(), FRACTION)))
            c.error(at(w, "value"), "expected a number or a fraction of whole numbers such as 1/3");
    }
    if (kind == "expression") {
        const std::string issue = detail::expressionIssue(item, comma);
        if (!issue.empty())
            c.error(at(w, issue.substr(0, issue.find(':'))), issue.substr(issue.find(':') + 2) + " (CONT.26)");
    }
    if (kind == "stepped" && !part && item.contains("parts")) {
        // CONT.27: ordered parts, each a multiple-choice or free-response answer.
        const json &parts = item["parts"];
        if (!parts.is_array() || parts.size() < 2)
            c.error(at(w, "parts"), "expected a list of at least 2 parts (CONT.27)");
        else
            for (size_t i = 0; i < parts.size(); ++i)
                checkItem(c, parts[i], at(at(w, "parts"), i), nullptr, 2, comma);
    }
    if (kind == "select" && item.contains("blanks")) {
        // CONT.42: one or more blanks, each marked once in the prompt where it belongs, each a
        // drop-down of at least 2 options with one right option (CONT.24).
        const json &blanks = item["blanks"];
        if (!blanks.is_array() || blanks.empty()) {
            c.error(at(w, "blanks"), "expected a list of at least 1 blank (CONT.42)");
        } else {
            for (size_t b = 0; b < blanks.size(); ++b) {
                const json &blank = blanks[b];
                const std::string bw = at(at(w, "blanks"), b);
                if (!c.object(blank, bw, {{"options", Type::StringList, true}, {"correct", Type::Other, true}, {"misconceptions", Type::Other, false}}))
                    continue;
                if (optionCount(blank) == 1 || (blank.contains("options") && blank["options"].is_array() && blank["options"].empty()))
                    c.error(at(bw, "options"), "a blank needs at least 2 options (CONT.24)");
                if (blank.contains("correct")) {
                    if (!isIndex(blank["correct"]))
                        c.error(at(bw, "correct"), "expected the index of the one right option (CONT.24)");
                    else
                        choiceAnswer(blank["correct"], at(bw, "correct"), optionCount(blank));
                }
                if (blank.contains("misconceptions"))
                    checkNotes(c, blank, at(bw, "misconceptions"), "blank", format, comma, choiceAnswer);
            }
            std::vector<int> marked = c.str(item, "prompt") ? detail::blankMarkers(item["prompt"]) : std::vector<int>();
            std::sort(marked.begin(), marked.end());
            std::vector<int> expected(blanks.size());
            std::iota(expected.begin(), expected.end(), 1);
            if (c.str(item, "prompt") && marked != expected)
                c.error(at(w, "prompt"), "mark each blank once where it belongs, [[1]] to [[" + std::to_string(blanks.size()) + "]] (CONT.42)");
        }
    }
    if (item.contains("misconceptions")) {
        if (kind == "selfrated")
            c.error(at(w, "misconceptions"), "a selfrated item has no misconceptions: its answer is not checked");
        else if (noted)
            checkNotes(c, item, at(w, "misconceptions"), kind, format, comma, choiceAnswer);
        else if (kind == "stepped" || kind == "select") // format 1 only
            c.warn(at(w, "misconceptions"), "never shown: the notes of a " + kind + " question belong to its " + (kind == "select" ? "blanks" : "parts") + " (CONT.41)" + std::string(FORMAT_1_NOTE));
    }
}

/** Text outside $…$ math, for the voice rules. */
std::string prose(const std::string &text)
{
    std::string out;
    bool math = false;
    for (char ch : text) {
        if (ch == '$')
            math = !math;
        else if (!math)
            out += ch;
    }
    return out;
}

/** The machine-checkable rules of spec/lesson-style.md, as warnings: the format allows more. */
void checkStyle(Checker &c, const json &t)
{
    const json &kps = t["knowledgePoints"];
    // GRAPH.6: usually 3 or 4 KPs, 2 and 5 at the extremes.
    if (kps.size() < 2 || kps.size() > 5)
        c.warn("knowledgePoints", "style: a lesson has 2 to 5 knowledge points, this one has " + std::to_string(kps.size()));
    std::vector<std::pair<std::string, std::string>> texts;  // (where, text)
    if (t.contains("intro") && t["intro"].is_string())
        texts.push_back({"intro", t["intro"]});
    for (size_t k = 0; k < kps.size(); ++k) {
        const std::string w = at("knowledgePoints", k);
        const json &kp = kps[k];
        if (!kp.is_object())
            continue;
        if (!kp.contains("example"))
            c.warn(w, "style: every knowledge point has one worked example");
        if (kp.contains("explanation") && kp["explanation"].is_string())
            texts.push_back({at(w, "explanation"), kp["explanation"]});
        const json items = kp.value("items", json::array());
        if (!items.is_array())
            continue;
        // LES.4, CONT.13: a bank holds 10 or more; under 10 is a warning. Items never asked are
        // not in the bank (CONT.38).
        const auto bank = std::count_if(items.begin(), items.end(), [](const json &i) { return i.is_object() && detail::served(i); });
        if (bank < 10)
            c.warn(at(w, "items"), "style: a knowledge point has at least 10 items, this one has " + std::to_string(bank));
        for (size_t i = 0; i < items.size(); ++i) {
            const json &item = items[i];
            const std::string iw = at(at(w, "items"), i);
            if (!item.is_object())
                continue;
            if (item.value("kind", "") == "choice" && item.contains("options") && item["options"].is_array() &&
                item["options"].size() != 5)
                c.warn(at(iw, "options"), "style: a choice item has exactly 5 options, this one has " +
                                              std::to_string(item["options"].size()));
            for (const char *key : {"prompt", "solution"})
                if (item.contains(key) && item[key].is_string())
                    texts.push_back({at(iw, key), item[key]});
        }
    }
    static const std::regex you(R"(\b(you|your|yours|yourself)\b)", std::regex::icase);
    for (const auto &[where, text] : texts) {
        const std::string p = prose(text);
        if (std::regex_search(p, you))
            c.warn(where, "style: write \"we\", never \"you\"");
        if (p.find('!') != std::string::npos)
            c.warn(where, "style: no exclamation marks");
    }
}

/**
 * `format` is the package's (1 or 2); `inCourse` is false for a format-2 topic outside the
 * course; `comma`: the course writes decimals with a comma.
 */
void checkTopic(Checker &c, const json &t, TopicRefs &refs, int format, bool inCourse, bool comma)
{
    if (!c.object(t, "", {{"title", Type::String, true},       {"prerequisites", Type::Other, true},
                          {"strand", Type::String, false},     {"module", Type::String, false},
                          {"level", Type::Number, false},      {"lessonMinutes", Type::Number, false},
                          {"core", Type::Bool, false},         {"intro", Type::String, false},
                          {"knowledgePoints", Type::Other, true}, {"provenance", Type::Other, true},
                          {"encompasses", Type::Other, false}, {"interferesWith", Type::StringList, false}}))
        return;
    // GRAPH.32: in format 2 the course's topics are partitioned into modules. In format 1 a topic
    // without one is its own module.
    if (format == 2 && inCourse && !t.contains("module"))
        c.error("module", "missing (format 2 puts every topic of the course in a module)");
    if (t.contains("lessonMinutes") && t["lessonMinutes"].is_number() &&
        !(t["lessonMinutes"].get<double>() > 0 && std::isfinite(t["lessonMinutes"].get<double>())))
        c.error("lessonMinutes", "expected a positive number");
    if (t.contains("prerequisites")) {
        const json &p = t["prerequisites"];
        if (!p.is_array()) {
            c.error("prerequisites", "expected a list (it may be empty: [])");
        } else {
            for (size_t i = 0; i < p.size(); ++i) {
                const std::string w = at("prerequisites", i);
                if (p[i].is_string()) {
                    refs.prerequisites.push_back({p[i], w});
                } else if (c.object(p[i], w, {{"topic", Type::String, true}, {"weight", Type::Number, false}})) {
                    if (c.str(p[i], "topic"))
                        refs.prerequisites.push_back({p[i]["topic"], w});
                    if (p[i].contains("weight") && p[i]["weight"].is_number()) {
                        const double weight = p[i]["weight"];
                        if (!(weight >= 0 && weight <= 1))
                            c.error(at(w, "weight"), "expected a number from 0 to 1");
                    }
                }
            }
        }
    }
    if (t.contains("encompasses")) {
        const json &e = t["encompasses"];
        if (!e.is_array()) {
            c.error("encompasses", "expected a list of {topic, weight}");
        } else {
            for (size_t i = 0; i < e.size(); ++i) {
                const std::string w = at("encompasses", i);
                if (!c.object(e[i], w, {{"topic", Type::String, true}, {"weight", Type::Number, true}}))
                    continue;
                if (c.str(e[i], "topic"))
                    refs.encompasses.push_back({e[i]["topic"], w});
                if (e[i].contains("weight") && e[i]["weight"].is_number()) {
                    const double weight = e[i]["weight"];
                    if (format == 2 && !(weight >= 0 && weight <= 1)) // GRAPH.22
                        c.error(at(w, "weight"), "expected a number from 0 to 1");
                    else if (format == 1 && !(weight > 0 && weight <= 1))
                        c.error(at(w, "weight"), "expected a number above 0 and at most 1");
                }
            }
        }
    }
    if (isStringList(t.value("interferesWith", json()))) {
        std::set<std::string> seen;
        for (const json &id : t["interferesWith"]) {
            refs.interferesWith.push_back({id, "interferesWith"});
            if (!seen.insert(id).second)
                c.error("interferesWith", "\"" + id.get<std::string>() + "\" is listed twice");
        }
    }
    if (t.contains("provenance") && c.object(t["provenance"], "provenance",
                                             {{"draftedBy", Type::String, true},
                                              {"sources", Type::StringList, false},
                                              {"reviewedBy", Type::StringList, false}})) {
        const json &p = t["provenance"];
        const std::string by = p.value("draftedBy", std::string());
        if (p.contains("draftedBy") && by != "human" && by != "ai")
            c.error("provenance.draftedBy", "expected human or ai");
        if (by == "ai" && (!p.contains("reviewedBy") || !p["reviewedBy"].is_array() || p["reviewedBy"].empty()))
            c.warn("provenance.reviewedBy", "drafted by AI and not yet reviewed by anyone");
    }
    if (!t.contains("knowledgePoints"))
        return;
    const json &kps = t["knowledgePoints"];
    if (!kps.is_array() || kps.empty()) {
        c.error("knowledgePoints", "expected a list of at least one knowledge point");
        return;
    }
    std::set<std::string> pointIds, itemIds;
    for (size_t k = 0; k < kps.size(); ++k) {
        const std::string w = at("knowledgePoints", k);
        const json &kp = kps[k];
        if (!c.object(kp, w, {{"id", Type::String, true},             {"title", Type::String, true},
                              {"keyPrerequisites", Type::StringList, false}, {"explanation", Type::String, false},
                              {"example", Type::Other, false},        {"items", Type::Other, true}}))
            continue;
        if (c.str(kp, "id") && !pointIds.insert(kp["id"].get<std::string>()).second)
            c.error(at(w, "id"), "duplicate knowledge point id \"" + kp["id"].get<std::string>() + "\"");
        if (isStringList(kp.value("keyPrerequisites", json::array())))
            for (const json &id : kp.value("keyPrerequisites", json::array()))
                refs.keys.push_back({id, at(w, "keyPrerequisites")});
        if (kp.contains("example") && c.object(kp["example"], at(w, "example"),
                                               {{"problem", Type::String, true}, {"steps", Type::Other, false}, {"answer", Type::String, true}})) {
            const json &steps = kp["example"].value("steps", json::array());
            if (!steps.is_array())
                c.error(at(w, "example.steps"), "expected a list of {goal, text}");
            else
                for (size_t s = 0; s < steps.size(); ++s)
                    c.object(steps[s], at(at(w, "example.steps"), s), {{"goal", Type::String, false}, {"text", Type::String, true}});
        }
        // CONT.31: every knowledge point has its worked example (format 1: CONT.37, a style warning below).
        if (format == 2 && !kp.contains("example"))
            c.error(at(w, "example"), "missing: every knowledge point has one worked example (CONT.31)");
        if (!kp.contains("items"))
            continue;
        const json &items = kp["items"];
        if (!items.is_array()) {
            c.error(at(w, "items"), "expected a list of items");
            continue;
        }
        if (format == 1 && items.size() < 3)
            c.error(at(w, "items"), "a knowledge point needs at least 3 items, it has " + std::to_string(items.size()));
        for (size_t i = 0; i < items.size(); ++i)
            checkItem(c, items[i], at(at(w, "items"), i), &itemIds, format, comma);
        // CONT.31, CONT.36: a bank with no question that can be asked (CONT.38) fails in any format.
        if (std::none_of(items.begin(), items.end(), [](const json &i) { return i.is_object() && detail::served(i); }))
            c.error(at(w, "items"), "no question that can be asked (CONT.31)");
    }
    checkStyle(c, t);
}

/** Parses one YAML file, reporting a syntax error as an issue. */
/** A multistep's question count outside this range is an authoring warning (CONT.30, CONT.31). */
constexpr size_t MULTISTEP_MIN_QUESTIONS = 8;
constexpr size_t MULTISTEP_MAX_QUESTIONS = 13;

/**
 * The course's multisteps (CONT.30, CONT.31, CONT.49): each an id, a title, a context and its
 * ordered questions, each a question of any kind linked to a topic of the graph, a different
 * topic for every question. Checked as format 2 whatever the package's format.
 */
void checkMultisteps(Checker &c, const json &list, const std::set<std::string> &known, bool comma)
{
    if (!list.is_array()) {
        c.error("multisteps", "expected a list");
        return;
    }
    std::set<std::string> ids;
    for (size_t m = 0; m < list.size(); ++m) {
        const json &ms = list[m];
        const std::string w = at("multisteps", m);
        if (!c.object(ms, w, {{"id", Type::String, true}, {"title", Type::String, true}, {"context", Type::String, true},
                              {"required", Type::Bool, false}, {"questions", Type::Other, true}}))
            continue;
        if (c.str(ms, "id")) {
            const std::string id = ms["id"];
            if (id.empty() || id.find('/') != std::string::npos)
                c.error(at(w, "id"), "bad multistep id \"" + id + "\"");
            else if (!ids.insert(id).second)
                c.error(at(w, "id"), "duplicate multistep id \"" + id + "\"");
        }
        if (!ms.contains("questions"))
            continue;
        const json &questions = ms["questions"];
        if (!questions.is_array() || questions.empty()) {
            c.error(at(w, "questions"), "a multistep has at least one question (CONT.31)");
            continue;
        }
        if (questions.size() < MULTISTEP_MIN_QUESTIONS || questions.size() > MULTISTEP_MAX_QUESTIONS)
            c.warn(at(w, "questions"), std::to_string(questions.size()) + " questions: a multistep usually has 8 to 13 (CONT.30)");
        std::set<std::string> itemIds, linked;
        for (size_t q = 0; q < questions.size(); ++q) {
            const std::string qw = at(at(w, "questions"), q);
            if (!questions[q].is_object()) {
                c.error(qw, "expected a mapping");
                continue;
            }
            json item = questions[q];
            if (!item.contains("topic") || !item["topic"].is_string()) {
                c.error(at(qw, "topic"), item.contains("topic") ? "expected text" : "missing");
            } else {
                const std::string topic = item["topic"];
                if (!known.count(topic))
                    c.error(at(qw, "topic"), "unknown topic id \"" + topic + "\" (CONT.31)");
                else if (!linked.insert(topic).second)
                    c.error(at(qw, "topic"), "topic \"" + topic + "\" is linked to two questions; each question has its own (CONT.31)");
            }
            item.erase("topic");
            checkItem(c, item, qw, &itemIds, 2, comma);
        }
    }
}

std::optional<json> readYaml(Checker &c, const PackageFiles &files, const std::string &path)
{
    c.file = path;
    const auto found = files.find(path);
    if (found == files.end()) {
        c.error("", "missing file");
        return std::nullopt;
    }
    try {
        json v = parseYaml(found->second);
        (void)v.dump(); // throws on text that is not UTF-8
        return v;
    } catch (const YamlError &e) {
        c.error("line " + std::to_string(e.line) + ", column " + std::to_string(e.column), e.message);
    } catch (const json::exception &) {
        c.error("", "not valid UTF-8");
    }
    return std::nullopt;
}

} // namespace

/** A course's `practiceTest` mark (QUIZ.47), when it has one, is well formed. */
static void checkPracticeMark(Checker &c, const json &course, const std::string &where)
{
    try {
        readPracticeMark(course);
    } catch (const std::invalid_argument &e) {
        c.error(where, std::string(e.what()) + " (QUIZ.47)");
    }
}

/** A course of the package as `course.yaml` names it (GRAPH.37, GRAPH.38). */
struct SequenceCourse
{
    std::string id;
    std::vector<std::string> topics;
    std::vector<std::string> masteryFloor;
    std::string next;
    bool promotionOnly = false;
    /** Where in course.yaml it is written: "" for the first course, "courses[i]" for the others. */
    std::string where;
};

/**
 * The package's courses: the first from the top of course.yaml (`topics` already read), then
 * `courses`, format 2 only. Checks their shape, their ids, and the next-course links: each names
 * a course of the package and they form no cycle (GRAPH.37); the first course, where a new learner
 * starts, is not promotion-only, and a promotion-only course no course leads to warns (GRAPH.38).
 * Topic ids are checked against the topic files later.
 */
std::vector<SequenceCourse> readCourses(Checker &c, const json &course, int format, const std::vector<std::string> &topics)
{
    c.file = "course.yaml";
    SequenceCourse first;
    first.id = course.is_object() ? course.value("id", json("")).is_string() ? course.value("id", "") : "" : "";
    first.topics = topics;
    std::vector<SequenceCourse> out = {first};
    if (!course.is_object())
        return out;
    if (format == 1) {
        for (const char *key : {"next", "promotionOnly", "holistic", "courses", "practiceTest"})
            if (course.contains(key))
                c.error(key, "format 2 only");
        return out;
    }
    if (course.contains("next") && course["next"].is_string())
        out[0].next = course["next"];
    if (course.contains("promotionOnly") && course["promotionOnly"].is_boolean())
        out[0].promotionOnly = course["promotionOnly"];
    if (out[0].promotionOnly)
        c.error("promotionOnly", "the first course is where a new learner starts, so it cannot be promotion-only (GRAPH.38)");
    checkPracticeMark(c, course, "practiceTest");
    const json list = course.value("courses", json::array());
    if (!list.is_array()) {
        c.error("courses", "expected a list of courses");
        return out;
    }
    std::set<std::string> ids = {out[0].id};
    for (size_t i = 0; i < list.size(); i++) {
        const std::string w = at("courses", i);
        if (!c.object(list[i], w, {{"id", Type::String, true}, {"title", Type::String, true}, {"description", Type::String, false},
                                   {"topics", Type::StringList, true}, {"masteryFloor", Type::StringList, false},
                                   {"next", Type::String, false}, {"promotionOnly", Type::Bool, false}, {"holistic", Type::Bool, false},
                                   {"practiceTest", Type::Other, false}}))
            continue;
        checkPracticeMark(c, list[i], at(w, "practiceTest"));
        SequenceCourse sc;
        sc.where = w;
        if (c.str(list[i], "id")) {
            sc.id = list[i]["id"];
            if (!std::regex_match(sc.id, COURSE_ID))
                c.error(at(w, "id"), "expected lowercase letters, digits, `.` and `-`, starting with a letter or digit");
            else if (!ids.insert(sc.id).second)
                c.error(at(w, "id"), "another course of the package has the id \"" + sc.id + "\"");
        }
        if (isStringList(list[i].value("topics", json())))
            sc.topics = list[i]["topics"].get<std::vector<std::string>>();
        if (isStringList(list[i].value("masteryFloor", json())))
            sc.masteryFloor = list[i]["masteryFloor"].get<std::vector<std::string>>();
        if (c.str(list[i], "next"))
            sc.next = list[i]["next"];
        if (list[i].value("promotionOnly", json()).is_boolean())
            sc.promotionOnly = list[i]["promotionOnly"];
        out.push_back(sc);
    }
    // GRAPH.37: each link names a course of the package; together they form no cycle.
    std::vector<GraphCourse> links(out.size());
    for (size_t i = 0; i < out.size(); i++) {
        if (out[i].next.empty())
            continue;
        const auto next = std::find_if(out.begin(), out.end(), [&](const SequenceCourse &x) { return x.id == out[i].next; });
        if (next == out.end())
            c.error(at(out[i].where, "next"), "\"" + out[i].next + "\" is no course of this package (GRAPH.37)");
        else
            links[i].next = int(next - out.begin());
    }
    if (const std::vector<int> cycle = courseCycle(links); !cycle.empty()) {
        std::string names;
        for (int k : cycle)
            names += (names.empty() ? "\"" : ", \"") + out[size_t(k)].id + "\"";
        c.error("courses", "the next-course links of " + names + " form a cycle (GRAPH.37)");
    }
    for (size_t i = 1; i < out.size(); i++)
        if (out[i].promotionOnly && std::none_of(links.begin(), links.end(), [&](const GraphCourse &l) { return l.next == int(i); }))
            c.warn(at(out[i].where, "promotionOnly"), "no course names \"" + out[i].id + "\" as its next course, so no learner can reach it (GRAPH.38)");
    return out;
}

std::vector<Issue> validate(const PackageFiles &files)
{
    Checker c;
    const std::optional<json> course = readYaml(c, files, "course.yaml");
    if (!course)
        return c.issues;
    std::vector<std::string> topics;
    std::set<std::string> known;
    int format = 1;
    if (c.object(*course, "", {{"format", Type::Number, false},   {"id", Type::String, true},
                               {"version", Type::String, true},
                               {"title", Type::String, true},     {"description", Type::String, false},
                               {"language", Type::String, true},  {"translationOf", Type::String, false},
                               {"authors", Type::StringList, true}, {"licence", Type::String, true},
                               {"topics", Type::StringList, true}, {"masteryFloor", Type::StringList, false},
                               {"multisteps", Type::Other, false},
                               {"next", Type::String, false},       {"promotionOnly", Type::Bool, false},
                               {"holistic", Type::Bool, false},     {"courses", Type::Other, false},
                               {"practiceTest", Type::Other, false}})) {
        if (course->contains("format") && course->at("format").is_number()) {
            const json &f = course->at("format");
            if (f == json(1) || f == json(2))
                format = f.get<int>();
            else
                c.error("format", "expected 1 or 2");
        }
        if (c.str(*course, "id") && !std::regex_match(course->at("id").get<std::string>(), COURSE_ID))
            c.error("id", "expected lowercase letters, digits, `.` and `-`, starting with a letter or digit");
        if (c.str(*course, "translationOf") && !std::regex_match(course->at("translationOf").get<std::string>(), COURSE_ID))
            c.error("translationOf", "expected a course id");
        if (c.str(*course, "version") && !std::regex_match(course->at("version").get<std::string>(), SEMVER))
            c.error("version", "expected a semantic version such as 1.0.0");
        if (c.str(*course, "language") && !std::regex_match(course->at("language").get<std::string>(), LANGUAGE))
            c.error("language", "expected a BCP 47 language tag such as en, nb or pt-BR");
        if (c.str(*course, "licence") && !std::regex_match(course->at("licence").get<std::string>(), SPDX))
            c.error("licence", "expected an SPDX licence id such as CC-BY-4.0");
        if (isStringList(course->value("topics", json())))
            for (const json &id : course->at("topics")) {
                const std::string s = id;
                if (s.empty() || s.find('/') != std::string::npos)
                    c.error("topics", "bad topic id \"" + s + "\"");
                else if (!known.insert(s).second)
                    c.error("topics", "duplicate topic id \"" + s + "\"");
                else
                    topics.push_back(s);
            }
    }
    // Format 1 lists every topic of the pack. In format 2 `topics` is the course, and any other
    // topic file is a topic of the graph outside it: a foundation or on the floor (GRAPH.33, GRAPH.34).
    const std::vector<std::string> courseTopics = topics;
    std::vector<SequenceCourse> sequence = readCourses(c, *course, format, courseTopics);
    std::set<std::string> inSomeCourse;
    for (const SequenceCourse &sc : sequence)
        inSomeCourse.insert(sc.topics.begin(), sc.topics.end());
    for (const auto &[path, text] : files)
        if (path.rfind("topics/", 0) == 0 && path.size() > 12 && path.substr(path.size() - 5) == ".yaml" &&
            !known.count(path.substr(7, path.size() - 12))) {
            const std::string id = path.substr(7, path.size() - 12);
            c.file = path;
            if (format == 1)
                c.error("", "topic \"" + id + "\" is not listed in course.yaml `topics`");
            else if (id.find('/') != std::string::npos)
                c.error("", "topic files sit directly in topics/");
            else if (known.insert(id).second)
                topics.push_back(id);
        }
    std::vector<std::string> floor;
    c.file = "course.yaml";
    if (isStringList(course->value("masteryFloor", json())))
        for (const json &id : course->at("masteryFloor")) {
            if (!known.count(id))
                c.error("masteryFloor", "unknown topic id \"" + id.get<std::string>() + "\"");
            else
                floor.push_back(id);
        }
    // The further courses name topic files of the one graph (GRAPH.2).
    for (SequenceCourse &sc : sequence) {
        if (&sc == &sequence.front())
            continue;
        for (auto *list : {&sc.topics, &sc.masteryFloor}) {
            std::vector<std::string> kept;
            for (const std::string &id : *list)
                if (!known.count(id))
                    c.error(sc.where + (list == &sc.topics ? ".topics" : ".masteryFloor"), "unknown topic id \"" + id + "\"");
                else
                    kept.push_back(id);
            *list = kept;
        }
    }
    sequence.front().masteryFloor = floor;

    // CONT.30, CONT.31: the course's multisteps, linked to topics of the graph.
    if (course->is_object() && course->contains("multisteps")) {
        const json lang = course->value("language", json());
        checkMultisteps(c, course->at("multisteps"), known, lang.is_string() && detail::decimalComma(lang.get<std::string>()));
    }

    // Topics, and then the graph they form.
    std::vector<TopicDef> defs;
    bool refsOk = true;
    const json language = course->is_object() ? course->value("language", json()) : json();
    const bool comma = language.is_string() && detail::decimalComma(language.get<std::string>());
    for (const std::string &id : topics) {
        const std::optional<json> topic = readYaml(c, files, "topics/" + id + ".yaml");
        if (!topic) {
            refsOk = false;
            continue;
        }
        TopicRefs refs;
        const size_t before = c.issues.size();
        const bool inCourse = inSomeCourse.count(id) > 0; // GRAPH.32: a module for every course topic
        checkTopic(c, *topic, refs, format, inCourse, comma);
        TopicDef def;
        def.id = id;
        def.lessonMinutes = 5;
        for (const auto &[ref, where] : refs.prerequisites)
            if (!known.count(ref)) {
                c.error(where, "unknown topic id \"" + ref + "\"");
                refsOk = false;
            }
        for (const auto *list : {&refs.keys, &refs.encompasses, &refs.interferesWith})
            for (const auto &[ref, where] : *list)
                if (!known.count(ref)) {
                    c.error(where, "unknown topic id \"" + ref + "\"");
                    refsOk = false;
                } else if (ref == id) {
                    c.error(where, "a topic cannot list itself");
                    refsOk = false;
                }
        const bool clean = std::none_of(c.issues.begin() + std::ptrdiff_t(before), c.issues.end(), [](const Issue &i) { return i.error; });
        if (!clean) {
            refsOk = false;
            continue;
        }
        for (const json &p : topic->at("prerequisites")) {
            const json weight = p.is_object() ? p.value("weight", json()) : json();
            if (!weight.is_null())
                def.prerequisites.push_back({p["topic"], weight.get<double>()});
            else if (format == 1) // format 1 documented 0.3 as the weight of a bare prerequisite
                def.prerequisites.push_back({p.is_string() ? p : p["topic"], DEFAULT_PREREQUISITE_WEIGHT});
            else // GRAPH.26: no explicit weight
                def.prerequisites.push_back({p.is_string() ? p : p["topic"], 0, false});
        }
        for (const json &e : topic->value("encompasses", json::array()))
            def.encompasses.push_back({e["topic"], e["weight"]});
        def.interferesWith = topic->value("interferesWith", std::vector<std::string>{});
        def.core = topic->value("core", true);
        for (const json &kp : topic->at("knowledgePoints"))
            def.knowledgePoints.push_back({kp["id"], kp.value("keyPrerequisites", std::vector<std::string>{})});
        defs.push_back(def);
    }
    if (refsOk && !defs.empty()) {
        const std::vector<GraphProblem> problems = validateTopics(defs);
        for (const GraphProblem &p : problems) {
            c.file = "topics/" + p.topic + ".yaml";
            c.error("", p.message);
        }
        // The rules format 2 enforces are warnings for format 1 (CONT.36, CONT.39), whose course
        // is its topics less the floor and all it rests on. GRAPH.30: listed beside the problems above.
        std::vector<GraphProblem> broken;
        if (format == 2) {
            for (const SequenceCourse &sc : sequence)
                for (const GraphProblem &p : validateCourse(defs, sc.topics, sc.masteryFloor))
                    if (std::none_of(broken.begin(), broken.end(), [&](const GraphProblem &q) { return q.topic == p.topic && q.message == p.message; }))
                        broken.push_back(p);
        } else if (problems.empty()) {
            const Graph graph = buildGraph(defs);
            std::vector<int> floorIndices;
            for (const std::string &id : floor)
                floorIndices.push_back(*graph.find(id));
            const std::vector<bool> under = withFoundations(graph, floorIndices);
            std::vector<TopicId> taught;
            for (const std::string &id : courseTopics)
                if (!under[size_t(*graph.find(id))])
                    taught.push_back(id);
            broken = validateCourse(defs, taught, floor);
        }
        for (const GraphProblem &p : broken) {
            c.file = "topics/" + p.topic + ".yaml";
            if (format == 2)
                c.error("", p.message);
            else
                c.warn("", p.message + FORMAT_1_NOTE);
        }
        // GRAPH.41: format 2 warns about a course that is all core or all supplemental, each course
        // of the package (GRAPH.37) on its own.
        if (format == 2)
            for (const SequenceCourse &sc : sequence)
                if (const std::string w = coreBalanceWarning(defs, sc.topics, sc.id); !w.empty()) {
                    c.file = "course.yaml";
                    c.warn("", w);
                }
    }

    // Topics of the course with no route from the mastery floor: nothing the learner is assumed
    // to know leads to them.
    if (refsOk && !floor.empty()) {
        std::map<std::string, const TopicDef *> byId;
        for (const TopicDef &d : defs)
            byId[d.id] = &d;
        std::map<std::string, bool> reach;
        std::function<bool(const std::string &)> reached = [&](const std::string &id) {
            if (auto r = reach.find(id); r != reach.end())
                return r->second;
            reach[id] = false; // guards against cycles, which are reported above
            bool r = std::find(floor.begin(), floor.end(), id) != floor.end();
            for (const WeightedLink &p : byId.count(id) ? byId[id]->prerequisites : std::vector<WeightedLink>{})
                r = r || reached(p.topic);
            return reach[id] = r;
        };
        for (const TopicDef &d : defs)
            if (std::find(courseTopics.begin(), courseTopics.end(), d.id) != courseTopics.end() && !reached(d.id)) {
                c.file = "topics/" + d.id + ".yaml";
                c.warn("", "unreachable from the mastery floor: none of its prerequisites leads back to it");
            }
    }

    std::stable_sort(c.issues.begin(), c.issues.end(), [](const Issue &a, const Issue &b) { return a.error && !b.error; });
    return c.issues;
}

} // namespace omalearn
