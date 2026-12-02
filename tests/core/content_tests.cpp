// Conformance tests for the content formats (spec/method/ CONT.*, spec/course-format.md "Item").
#include "doctest.h"

#include "runtime/check.h"

#include <omalearn/course.h>
#include <omalearn/runtime.h>

#include <algorithm>

using nlohmann::json;
using namespace omalearn;
using omalearn::detail::checkAnswer;
using omalearn::detail::checkPart;
using omalearn::detail::served;
using omalearn::detail::stepAfter;

namespace {

const std::string SOLID = "      - {id: s1, kind: choice, prompt: P, options: [x, y, z], correct: 0, solution: S}\n"
                          "      - {id: s2, kind: text, prompt: P, accept: [x], solution: S}\n"
                          "      - {id: s3, kind: number, prompt: P, value: 3, solution: S}\n";

/** A one-topic package of `format` whose knowledge point has `items` and, if asked, a worked example. */
PackageFiles package(int format, const std::string &items, bool example = true, const std::string &language = "en")
{
    std::string course = "id: t.c\nversion: 1.0.0\ntitle: C\nlanguage: " + language +
                         "\nauthors: [t]\nlicence: CC0-1.0\ntopics: [a]\n";
    if (format == 2)
        course = "format: 2\n" + course + "masteryFloor: []\n";
    const std::string topic = std::string(format == 2 ? "module: m\n" : "") +
                              "title: T\nprerequisites: []\nknowledgePoints:\n  - id: k\n    title: K\n    keyPrerequisites: []\n" +
                              (example ? "    example: {problem: E, answer: A}\n" : "") + "    items:\n" + items +
                              "provenance: {draftedBy: human, sources: [], reviewedBy: [t]}\n";
    return {{"course.yaml", course}, {"topics/a.yaml", topic}};
}

std::vector<std::string> texts(const PackageFiles &files, bool style = false)
{
    std::vector<std::string> out;
    for (const Issue &i : validate(files))
        if (style || i.message.rfind("style: ", 0) != 0)
            out.push_back(issueText(i));
    return out;
}

std::vector<std::string> errors(const PackageFiles &files)
{
    std::vector<std::string> out;
    for (const Issue &i : validate(files))
        if (i.error)
            out.push_back(issueText(i));
    return out;
}

bool has(const std::vector<std::string> &issues, const std::string &part)
{
    return std::any_of(issues.begin(), issues.end(), [&](const std::string &s) { return s.find(part) != std::string::npos; });
}

std::vector<std::string> loadWarnings(const json &pack)
{
    std::vector<std::string> out;
    for (const Issue &i : loadPack(pack).warnings)
        out.push_back(issueText(i));
    return out;
}

std::vector<std::string> loadErrors(const json &pack)
{
    try {
        loadPack(pack);
    } catch (const CourseError &e) {
        std::vector<std::string> out;
        for (const Issue &i : e.issues)
            out.push_back(issueText(i));
        return out;
    }
    return {};
}

bool right(const json &item, const json &answer, bool comma = false)
{
    const detail::Checked c = checkAnswer(item, answer, {}, comma);
    CHECK(c.readable);
    return c.correct;
}

bool readable(const json &item, const json &answer, bool comma = false)
{
    return checkAnswer(item, answer, {}, comma).readable;
}

const json &itemOf(const json &pack, const std::string &id)
{
    for (const json &kp : pack["topics"][0]["knowledgePoints"])
        for (const json &i : kp["items"])
            if (i["id"] == id)
                return i;
    throw std::runtime_error("no item " + id);
}

} // namespace

TEST_CASE("CONT.22 the formats: choice, exact number, expression and stepped load and are checked by rule")
{
    const auto files = package(2, SOLID +
                                      "      - {id: e1, kind: expression, prompt: P, value: \"2x+2\", solution: S}\n"
                                      "      - {id: t1, kind: stepped, prompt: P, solution: S, parts: ["
                                      "{kind: number, prompt: A, value: 2}, {kind: text, prompt: B, accept: [b]}]}\n");
    CHECK(texts(files).empty());
    const json pack = buildPack(files);
    CHECK(loadWarnings(pack).empty());
    CHECK(right(itemOf(pack, "s1"), 0));
    CHECK(right(itemOf(pack, "s2"), "x"));
    CHECK(right(itemOf(pack, "s3"), "3"));
    CHECK(right(itemOf(pack, "e1"), "2(x+1)"));
    CHECK(checkPart(itemOf(pack, "t1"), 0, "2", {}, false).correct);
    CHECK(checkPart(itemOf(pack, "t1"), 1, "b", {}, false).correct);
    // A format-2 choice keeps its one right index as authored.
    CHECK(itemOf(pack, "s1")["correct"] == 0);
}

TEST_CASE("CONT.24 a choice has at least two options and exactly one right one")
{
    const std::string two = "      - {id: c2, kind: choice, prompt: P, options: [x, y], correct: 1, solution: S}\n";
    CHECK(texts(package(2, SOLID + two)).empty());
    CHECK(right(json::parse(R"j({"kind": "choice", "options": ["x", "y"], "correct": 1})j"), 1));
    CHECK(has(errors(package(2, SOLID + "      - {id: c1, kind: choice, prompt: P, options: [x], correct: 0, solution: S}\n")),
              "a choice needs at least 2 options (CONT.24)"));
    const std::string many = "      - {id: c3, kind: choice, prompt: P, options: [x, y, z], correct: [0, 1], solution: S}\n";
    CHECK(!errors(package(2, SOLID + many)).empty());
    // Format 1: two right options load, with a warning; the item is never asked (CONT.38).
    CHECK(errors(package(1, SOLID + many)).empty());
    CHECK(has(texts(package(1, SOLID + many)),
              "warning: topics/a.yaml: knowledgePoints[0].items[3]: more than one right option, so never asked"));
    CHECK(served(json::parse(R"j({"kind": "choice", "correct": 2})j")));
    CHECK(served(json::parse(R"j({"kind": "choice", "correct": [2]})j")));
    CHECK(!served(json::parse(R"j({"kind": "choice", "correct": [0, 2]})j")));
}

TEST_CASE("CONT.26 a number is the same value exactly, written any way")
{
    const json half = json::parse(R"j({"kind": "number", "value": 0.5})j");
    CHECK(right(half, "0.5"));
    CHECK(right(half, "1/2"));
    CHECK(right(half, "2/4"));
    CHECK(right(half, "0.50"));
    CHECK(right(half, 0.5));
    CHECK(!right(half, "0.51"));
    CHECK(!right(half, "0.5000000001"));
    // A value no decimal can write is given as a fraction, and only that value matches.
    const json third = json::parse(R"j({"kind": "number", "value": "1/3"})j");
    CHECK(right(third, "2/6"));
    CHECK(!right(third, "0.333"));
    CHECK(!right(third, "0.3333333333333333"));
    CHECK(detail::expectedText(third, false) == "1/3");
    // Comma notation.
    CHECK(right(json::parse(R"j({"kind": "number", "value": 2.5})j"), "2,5", true));
    // A format-1 item keeps its tolerance.
    const json old = json::parse(R"j({"kind": "number", "value": 2.5, "tolerance": 0.1})j");
    CHECK(right(old, "2.55"));
    CHECK(!right(old, "2.7"));
    // Format 2 has no tolerance, and its value is a number or a fraction.
    CHECK(has(errors(package(2, SOLID + "      - {id: n, kind: number, prompt: P, value: 1, tolerance: 0.1, solution: S}\n")),
              "tolerance"));
    CHECK(has(errors(package(2, SOLID + "      - {id: n, kind: number, prompt: P, value: \"1/0\", solution: S}\n")), "value"));
    CHECK(texts(package(2, SOLID + "      - {id: n, kind: number, prompt: P, value: \"-2/3\", solution: S}\n")).empty());
}

TEST_CASE("CONT.26 an expression is checked by its value, and by its form when forms are listed")
{
    const json e = json::parse(R"j({"kind": "expression", "value": "x^2+2x"})j");
    CHECK(right(e, "x(x+2)"));
    CHECK(right(e, "x*x + 2*x"));
    CHECK(right(e, "(x+1)^2 - 1"));
    CHECK(!right(e, "x^2+2"));
    CHECK(!right(e, "x^2+2y"));
    CHECK(!readable(e, "x^2+"));
    CHECK(!readable(e, ""));
    // With forms, the value must be right and the answer one of the forms as written.
    const json factored = json::parse(R"j({"kind": "expression", "value": "x^2+2x", "forms": ["x(x+2)"]})j");
    CHECK(right(factored, "x (x + 2)"));
    CHECK(!right(factored, "x^2+2x"));
    CHECK(!right(factored, "x(x+3)"));
    CHECK(detail::expectedText(factored, false) == "x(x+2)");
    // Only points where the expected expression has a value count.
    CHECK(right(json::parse(R"j({"kind": "expression", "value": "sqrt(x)*sqrt(x)"})j"), "x"));
    CHECK(!right(json::parse(R"j({"kind": "expression", "value": "x"})j"), "sqrt(x)*sqrt(x)"));
    // Comma notation.
    CHECK(right(json::parse(R"j({"kind": "expression", "value": "0,5x"})j"), "x/2", true));
    // Validation: the value reads, and every form has its value.
    CHECK(has(errors(package(2, SOLID + "      - {id: e, kind: expression, prompt: P, value: \"x+\", solution: S}\n")),
              "value: not an expression"));
    CHECK(has(errors(package(2, SOLID + "      - {id: e, kind: expression, prompt: P, value: \"2x\", forms: [\"x+x\", \"3x\"], solution: S}\n")),
              "forms: 3x does not have the value of 2x (CONT.26)"));
}

TEST_CASE("CONT.27 a stepped question is right only when every part is, and ends at the first wrong part")
{
    const json item = json::parse(R"j({"kind": "stepped", "parts": [
        {"kind": "number", "value": 2}, {"kind": "text", "accept": ["b"]}, {"kind": "choice", "options": ["u", "v"], "correct": 1}]})j");
    // Right, right, right: done and right after the last part.
    CHECK(!stepAfter(item, 0, true).done);
    CHECK(!stepAfter(item, 1, true).done);
    CHECK(stepAfter(item, 2, true).done);
    CHECK(stepAfter(item, 2, true).correct);
    // Right then wrong: it ends at part 2, wrong.
    CHECK(!checkPart(item, 1, "a", {}, false).correct);
    CHECK(stepAfter(item, 1, false).done);
    CHECK(!stepAfter(item, 1, false).correct);
    CHECK(!checkPart(item, 3, "x", {}, false).readable);
    CHECK(!checkAnswer(item, "2", {}, false).readable);
    CHECK(detail::expectedText(item, false) == "2; b; v");
    // Validation: at least two parts, each a gradable format.
    CHECK(has(errors(package(2, SOLID + "      - {id: t, kind: stepped, prompt: P, solution: S, parts: [{kind: number, prompt: A, value: 2}]}\n")),
              "at least 2 parts (CONT.27)"));
    CHECK(!errors(package(2, SOLID + "      - {id: t, kind: stepped, prompt: P, solution: S, parts: ["
                                     "{kind: number, prompt: A, value: 2}, {kind: selfrated, prompt: B, answer: b}]}\n"))
               .empty());
}

TEST_CASE("CONT.13 a small bank builds in format 2 with a style warning")
{
    const auto files = package(2, SOLID);
    CHECK(texts(files).empty());
    CHECK(has(texts(files, true), "style: a knowledge point has at least 10 items, this one has 3"));
    CHECK_NOTHROW(buildPack(files));
}

TEST_CASE("CONT.31 format 2: a worked example and a full solution are required")
{
    CHECK(has(errors(package(2, SOLID, false)),
              "error: topics/a.yaml: knowledgePoints[0].example: missing: every knowledge point has one worked example (CONT.31)"));
    CHECK(has(errors(package(2, SOLID + "      - {id: q, kind: text, prompt: P, accept: [x], solution: \" \"}\n")),
              "items[3].solution: empty: every question has a full solution (CONT.31)"));
    CHECK(has(errors(package(2, SOLID + "      - {id: q, kind: text, prompt: P, accept: [x]}\n")), "items[3].solution: missing"));
    // A pack that lost its example does not load.
    json pack = buildPack(package(2, SOLID));
    pack["topics"][0]["knowledgePoints"][0].erase("example");
    CHECK(has(loadErrors(pack), "knowledgePoints[0]: no worked example"));
    // Self-rated items are not part of format 2 (CONT.21); wrong-answer notes are (CONT.41).
    CHECK(has(errors(package(2, SOLID + "      - {id: q, kind: selfrated, prompt: P, answer: A, solution: S}\n")), "CONT.21"));
    CHECK(texts(package(2, SOLID + "      - {id: q, kind: choice, prompt: P, options: [x, y], correct: 0, solution: S,"
                                   " misconceptions: [{match: 1, feedback: F}]}\n"))
              .empty());
}

TEST_CASE("CONT.36 a format-1 pack loads with warnings naming each violation; format 2 does not load")
{
    const auto old = package(1, SOLID, false);
    const auto warnings = loadWarnings(buildPack(old));
    REQUIRE(warnings.size() == 1);
    CHECK(has(warnings, "warning: topics/a.yaml: knowledgePoints[0]: no worked example"));
    CHECK(has(warnings, "(format 1 allows this; format 2 does not)"));
    // The same pack marked as format 2 fails.
    json pack = buildPack(old);
    pack["format"] = 2;
    pack["courseTopics"] = json::array({"a"});
    pack["topics"][0]["module"] = "m";
    CHECK(has(loadErrors(pack), "no worked example"));
    // A knowledge point with nothing that can be asked fails in any format.
    const std::string selfrated = "      - {id: r1, kind: selfrated, prompt: P, answer: A, solution: S}\n"
                                  "      - {id: r2, kind: selfrated, prompt: P, answer: A, solution: S}\n"
                                  "      - {id: r3, kind: selfrated, prompt: P, answer: A, solution: S}\n";
    CHECK(has(errors(package(1, selfrated)), "no question that can be asked (CONT.31)"));
    json servedLess = buildPack(package(1, SOLID));
    for (json &i : servedLess["topics"][0]["knowledgePoints"][0]["items"]) {
        i = json{{"id", i["id"]}, {"kind", "selfrated"}, {"prompt", "P"}, {"answer", "A"}, {"solution", "S"}};
    }
    CHECK(has(loadErrors(servedLess), "error: topics/a.yaml: knowledgePoints[0].items: no question that can be asked"));
}

TEST_CASE("CONT.38 self-rated and multi-answer items load but are never asked")
{
    std::string bank;
    for (int i = 0; i < 8; ++i)
        bank += "      - {id: q" + std::to_string(i) + ", kind: text, prompt: P, accept: [x], solution: S}\n";
    bank += "      - {id: r, kind: selfrated, prompt: P, answer: A, solution: S}\n"
            "      - {id: m, kind: choice, prompt: P, options: [x, y, z], correct: [0, 2], solution: S}\n";
    const auto files = package(1, bank);
    const auto issues = texts(files);
    REQUIRE(issues.size() == 2);
    CHECK(has(issues, "items[8]: graded by the learner, so never asked (CONT.38)"));
    CHECK(has(issues, "items[9]: more than one right option, so never asked"));
    // CONT.13: the bank counts only what can be asked.
    CHECK(has(texts(files, true), "this one has 8"));
    const auto warnings = loadWarnings(buildPack(files));
    REQUIRE(warnings.size() == 2);
    CHECK(has(warnings, "items[8]: never asked"));
    CHECK(has(warnings, "items[9]: never asked"));
    CHECK(!served(json::parse(R"j({"kind": "selfrated"})j")));
    CHECK(served(json::parse(R"j({"kind": "text"})j")));
}

TEST_CASE("CONT.40 format-1 misconception notes are wrong-answer notes and load without a warning")
{
    const auto files = package(1, SOLID + "      - {id: c, kind: choice, prompt: P, options: [x, y, z], correct: 0, solution: S,"
                                          " misconceptions: [{match: 1, feedback: F}]}\n"
                                          "      - {id: n, kind: number, prompt: P, value: 4, solution: S,"
                                          " misconceptions: [{match: 5, feedback: G}]}\n");
    CHECK(texts(files).empty());
    const json pack = buildPack(files);
    CHECK(loadWarnings(pack).empty());
    const json c = itemOf(pack, "c");
    CHECK(checkAnswer(c, 1, {}, false).note == "F");
    CHECK(checkAnswer(c, 2, {}, false).note.empty()); // a wrong answer that matches no note
    CHECK(checkAnswer(c, 0, {}, false).note.empty());
    CHECK(checkAnswer(itemOf(pack, "n"), "5", {}, false).note == "G");
}

TEST_CASE("CONT.41 CONT.26 on an expression question with forms a note matches only an answer written as the note")
{
    // CONT.26: with forms the rule counts how the answer is written, so a note written for the
    // expanded form is not shown for another unlisted form of the same value (CONT.41).
    const json withForms = json::parse(R"j({"kind": "expression", "value": "(x+1)^2", "forms": ["(x+1)^2"],
        "misconceptions": [{"match": "x^2+2x+1", "feedback": "X"}, {"match": "x^2+1", "feedback": "W"}]})j");
    CHECK(checkAnswer(withForms, "x^2+2x+1", {}, false).note == "X");
    CHECK(checkAnswer(withForms, "x^2 + 2*x + 1", {}, false).note == "X"); // spacing and signs set aside
    CHECK(checkAnswer(withForms, "(x+1)*(x+1)", {}, false).note.empty());
    CHECK(checkAnswer(withForms, "1+2x+x^2", {}, false).note.empty());   // order counts
    CHECK(checkAnswer(withForms, "x^2+2x+1", {}, false).correct == false);
    CHECK(checkAnswer(withForms, "1+x^2", {}, false).note.empty());      // a wrong value too
    CHECK(checkAnswer(withForms, "x^2+1", {}, false).note == "W");
    // Without forms, a note matches any answer of its value, as before.
    const json noForms = json::parse(R"j({"kind": "expression", "value": "2x",
        "misconceptions": [{"match": "x^2+2x+1", "feedback": "X"}]})j");
    CHECK(checkAnswer(noForms, "(x+1)*(x+1)", {}, false).note == "X");
    CHECK(checkAnswer(noForms, "1+2x+x^2", {}, false).note == "X");
}

TEST_CASE("CONT.41 wrong-answer notes match a wrong option or a typed value, in format 2 too")
{
    const json choice = json::parse(R"j({"kind": "choice", "options": ["a", "b", "c"], "correct": 0,
        "misconceptions": [{"match": 2, "feedback": "C"}]})j");
    // The answer is an index as shown; the note belongs to the option, wherever it is shown.
    CHECK(checkAnswer(choice, 0, {2, 0, 1}, false).note == "C");
    CHECK(checkAnswer(choice, 2, {2, 0, 1}, false).note.empty());
    const json text = json::parse(R"j({"kind": "text", "accept": ["Oslo"], "caseSensitive": true,
        "misconceptions": [{"match": "Bergen", "feedback": "B"}]})j");
    CHECK(checkAnswer(text, " Ber gen", {}, false).note == "B"); // by the rule of CONT.26: spacing set aside
    CHECK(checkAnswer(text, "bergen", {}, false).note.empty());   // letter case counts here
    const json number = json::parse(R"j({"kind": "number", "value": "1/2",
        "misconceptions": [{"match": "1/3", "feedback": "T"}, {"match": 2, "feedback": "U"}]})j");
    CHECK(checkAnswer(number, "2/6", {}, false).note == "T"); // the same value, written another way
    CHECK(checkAnswer(number, "2", {}, false).note == "U");
    CHECK(checkAnswer(number, "0.333", {}, false).note.empty());
    const json expression = json::parse(R"j({"kind": "expression", "value": "x^2+2x", "forms": ["x(x+2)"],
        "misconceptions": [{"match": "x^2+2x", "feedback": "F"}, {"match": "x^2+2", "feedback": "E"}]})j");
    CHECK(checkAnswer(expression, "x^2 + 2*x", {}, false).note == "F"); // right value, not the asked form
    CHECK(checkAnswer(expression, "x^2+2", {}, false).note == "E");
    CHECK(checkAnswer(expression, "x(x+2)", {}, false).note.empty()); // right: no note
    // Notes belong to the parts of a stepped question.
    const json stepped = json::parse(R"j({"kind": "stepped", "parts": [{"kind": "number", "value": 2,
        "misconceptions": [{"match": 3, "feedback": "P"}]}, {"kind": "text", "accept": ["b"]}]})j");
    CHECK(checkPart(stepped, 0, "3", {}, false).note == "P");

    // Validation: a list of {match, feedback}, each match a wrong answer of the question's form.
    const std::string ok = "      - {id: q1, kind: choice, prompt: P, options: [x, y], correct: 0, solution: S,"
                           " misconceptions: [{match: 1, feedback: F}]}\n"
                           "      - {id: q2, kind: number, prompt: P, value: 2, solution: S, misconceptions: [{match: \"1/2\", feedback: F}]}\n"
                           "      - {id: q3, kind: text, prompt: P, accept: [a], solution: S, misconceptions: [{match: b, feedback: F}]}\n"
                           "      - {id: q4, kind: expression, prompt: P, value: \"2x\", solution: S, misconceptions: [{match: \"x^2\", feedback: F}]}\n"
                           "      - {id: q5, kind: stepped, prompt: P, solution: S, parts: [{kind: number, prompt: A, value: 2,"
                           " misconceptions: [{match: 3, feedback: F}]}, {kind: text, prompt: B, accept: [b]}]}\n";
    CHECK(texts(package(2, SOLID + ok)).empty());
    CHECK(has(errors(package(2, SOLID + "      - {id: q, kind: choice, prompt: P, options: [x, y], correct: 0, solution: S,"
                                        " misconceptions: [{match: 0, feedback: F}]}\n")),
              "option 0 is right: a note is for a wrong answer (CONT.41)"));
    CHECK(has(errors(package(2, SOLID + "      - {id: q, kind: choice, prompt: P, options: [x, y], correct: 0, solution: S,"
                                        " misconceptions: [{match: 2, feedback: F}]}\n")),
              "option 2 is out of range"));
    CHECK(has(errors(package(2, SOLID + "      - {id: q, kind: text, prompt: P, accept: [a], solution: S,"
                                        " misconceptions: [{match: \" a\", feedback: F}]}\n")),
              "is right: a note is for a wrong answer (CONT.41)"));
    CHECK(has(errors(package(2, SOLID + "      - {id: q, kind: number, prompt: P, value: 0.5, solution: S,"
                                        " misconceptions: [{match: \"1/2\", feedback: F}]}\n")),
              "is right: a note is for a wrong answer (CONT.41)"));
    CHECK(has(errors(package(2, SOLID + "      - {id: q, kind: number, prompt: P, value: 1, solution: S,"
                                        " misconceptions: [{match: two, feedback: F}]}\n")),
              "expected a number or a fraction"));
    CHECK(has(errors(package(2, SOLID + "      - {id: q, kind: expression, prompt: P, value: \"x\", solution: S,"
                                        " misconceptions: [{match: \"x+\", feedback: F}]}\n")),
              "expected an expression"));
    CHECK(has(errors(package(2, SOLID + "      - {id: q, kind: text, prompt: P, accept: [a], solution: S,"
                                        " misconceptions: [{match: b}]}\n")),
              "feedback: missing"));
    // A stepped question has its notes on its parts.
    CHECK(has(errors(package(2, SOLID + "      - {id: q, kind: stepped, prompt: P, solution: S, misconceptions: [],"
                                        " parts: [{kind: number, prompt: A, value: 2}, {kind: text, prompt: B, accept: [b]}]}\n")),
              "misconceptions: unknown field"));
}

namespace {

/** A select question with two blanks, the second with a note on a wrong option. */
const std::string SELECT = "      - {id: d, kind: select, prompt: \"Red and [[1]] make [[2]].\", solution: S, blanks: ["
                           "{options: [yellow, blue], correct: 0}, {options: [green, orange, purple], correct: 1,"
                           " misconceptions: [{match: 0, feedback: Green needs blue.}]}]}\n";

} // namespace

TEST_CASE("CONT.42 a select question has drop-down blanks in its text, answered at once and graded as one")
{
    const auto files = package(2, SOLID + SELECT);
    CHECK(texts(files).empty());
    const json pack = buildPack(files);
    CHECK(loadWarnings(pack).empty());
    const json d = itemOf(pack, "d");
    CHECK(served(d));
    // Right only when every blank holds its right option.
    detail::Checked c = checkAnswer(d, json::array({0, 1}), {}, false);
    CHECK(c.readable);
    CHECK(c.correct);
    CHECK(c.response == "yellow; orange");
    CHECK(c.note.empty());
    c = checkAnswer(d, json::array({0, 0}), {}, false);
    CHECK(!c.correct);
    CHECK(c.response == "yellow; green");
    CHECK(c.note == "Green needs blue."); // CONT.41: the note of the blank answered wrong
    CHECK(!checkAnswer(d, json::array({1, 1}), {}, false).correct);
    // Indices are into each blank's options as shown.
    CHECK(checkAnswer(d, json::array({1, 2}), {}, false, {{1, 0}, {2, 0, 1}}).correct);
    // Every blank needs an answer.
    CHECK(!checkAnswer(d, json::array({0}), {}, false).readable);
    CHECK(!checkAnswer(d, json::array({0, 3}), {}, false).readable);
    CHECK(!checkAnswer(d, 0, {}, false).readable);
    CHECK(detail::expectedText(d, false) == "yellow; orange");
    CHECK(detail::blankMarkers("a [[2]] b [[1]] [x] [[y]]") == std::vector<int>{2, 1});

    // Validation: each blank marked once, at least 2 options, one right option (CONT.24).
    auto bad = [](const std::string &select) { return errors(package(2, SOLID + select)); };
    CHECK(has(bad("      - {id: d, kind: select, prompt: \"[[1]]\", solution: S, blanks: []}\n"), "at least 1 blank (CONT.42)"));
    CHECK(has(bad("      - {id: d, kind: select, prompt: \"[[1]] [[1]]\", solution: S, blanks: [{options: [a, b], correct: 0}]}\n"),
              "mark each blank once where it belongs, [[1]] to [[1]] (CONT.42)"));
    CHECK(has(bad("      - {id: d, kind: select, prompt: \"no blank\", solution: S, blanks: [{options: [a, b], correct: 0}]}\n"),
              "prompt: mark each blank once"));
    CHECK(has(bad("      - {id: d, kind: select, prompt: \"[[1]] [[3]]\", solution: S, blanks: [{options: [a, b], correct: 0},"
                  " {options: [a, b], correct: 0}]}\n"),
              "[[1]] to [[2]]"));
    CHECK(has(bad("      - {id: d, kind: select, prompt: \"[[1]]\", solution: S, blanks: [{options: [a], correct: 0}]}\n"),
              "a blank needs at least 2 options (CONT.24)"));
    CHECK(has(bad("      - {id: d, kind: select, prompt: \"[[1]]\", solution: S, blanks: [{options: [a, b], correct: [0, 1]}]}\n"),
              "expected the index of the one right option (CONT.24)"));
    CHECK(has(bad("      - {id: d, kind: select, prompt: \"[[1]]\", solution: S, blanks: [{options: [a, b], correct: 2}]}\n"),
              "out of range"));
    CHECK(has(bad("      - {id: d, kind: select, prompt: \"[[1]]\", solution: S, blanks: [{options: [a, b], correct: 0,"
                  " misconceptions: [{match: 0, feedback: F}]}]}\n"),
              "option 0 is right: a note is for a wrong answer (CONT.41)"));
    CHECK(has(bad("      - {id: d, kind: select, prompt: \"[[1]]\", solution: S, blanks: [{options: [a, b], correct: 0}],"
                  " misconceptions: []}\n"),
              "misconceptions: unknown field"));
    // Format 1 took notes anywhere; on a select question itself they are never shown (CONT.40).
    CHECK(has(texts(package(1, SOLID + "      - {id: d, kind: select, prompt: \"[[1]]\", solution: S, blanks: [{options: [a, b], correct: 0}],"
                                       " misconceptions: [{match: 1, feedback: F}]}\n")),
              "misconceptions: never shown: the notes of a select question belong to its blanks"));
    // CONT.27: a select answer may be a part of a stepped question.
    CHECK(texts(package(2, SOLID + "      - {id: t, kind: stepped, prompt: P, solution: S, parts: [{kind: number, prompt: A, value: 2},"
                                   " {kind: select, prompt: \"x [[1]]\", blanks: [{options: [a, b], correct: 1}]}]}\n"))
              .empty());
}

TEST_CASE("CONT.26 a listed form or answer reads the same once spacing and sign typing are set aside, nothing else")
{
    const json factored = json::parse(R"j({"kind": "expression", "value": "x^2+2x", "forms": ["x(x+2)"]})j");
    CHECK(right(factored, "x*(x+2)"));  // a multiplication sign written
    CHECK(right(factored, "x·(x + 2)")); // or typed another way
    CHECK(!right(factored, "(x+2)x"));  // order counts
    CHECK(!right(factored, "(x)(x+2)")); // brackets count
    const json product = json::parse(R"j({"kind": "expression", "value": "6x", "forms": ["2*3x"]})j");
    CHECK(right(product, "2×3x"));
    CHECK(!right(product, "23x")); // a sign between two numbers is not left out
    const json minus = json::parse(R"j({"kind": "expression", "value": "3-x", "forms": ["3-x"]})j");
    CHECK(right(minus, "3 − x")); // the minus sign typed another way
    // A typed answer with no value is matched against the listed answers by the same rule: in
    // format 2, letter case counts unless the author sets it aside.
    const auto files = package(2, SOLID + "      - {id: w, kind: text, prompt: P, accept: [New York], solution: S}\n"
                                          "      - {id: v, kind: text, prompt: P, accept: [Oslo], caseSensitive: false,"
                                          " normalize: [punctuation], solution: S}\n");
    CHECK(texts(files).empty());
    const json pack = buildPack(files);
    CHECK(right(itemOf(pack, "w"), "New York"));
    CHECK(right(itemOf(pack, "w"), "NewYork"));
    CHECK(!right(itemOf(pack, "w"), "new york"));
    CHECK(right(itemOf(pack, "v"), "oslo!"));
    CHECK(!right(itemOf(pack, "v"), "Osló"));
}

TEST_CASE("CONT.48 format 1 keeps its tolerances and its letter-case leeway; format 2 refuses tolerances")
{
    const auto files = package(1, SOLID + "      - {id: w, kind: text, prompt: P, accept: [Oslo], solution: S}\n"
                                          "      - {id: r, kind: number, prompt: P, value: 200, relTolerance: 0.01, solution: S}\n"
                                          "      - {id: a, kind: number, prompt: P, value: 2.5, tolerance: 0.1, solution: S}\n"
                                          "      - {id: e, kind: number, prompt: P, value: 2.5, solution: S}\n");
    CHECK(texts(files).empty());
    const json pack = buildPack(files);
    CHECK(loadWarnings(pack).empty());
    CHECK(right(itemOf(pack, "w"), "oslo"));
    CHECK(right(itemOf(pack, "w"), "O slo"));
    CHECK(right(itemOf(pack, "r"), "201.5"));
    CHECK(!right(itemOf(pack, "r"), "203"));
    CHECK(right(itemOf(pack, "a"), "2.59"));
    CHECK(!right(itemOf(pack, "a"), "2.65"));
    CHECK(right(itemOf(pack, "e"), "5/2")); // no tolerance: exactly (CONT.26)
    CHECK(!right(itemOf(pack, "e"), "2.51"));
    // CONT.36: format 2 holds number questions to CONT.26 in full.
    CHECK(has(errors(package(2, SOLID + "      - {id: n, kind: number, prompt: P, value: 1, relTolerance: 0.1, solution: S}\n")),
              "relTolerance: unknown field"));
}

TEST_CASE("CONT.25 format 1 keeps a question marked not to be reordered; format 2 has no such mark")
{
    const std::string fixed = "      - {id: f, kind: choice, prompt: P, options: [a, b, c, d, e], correct: 4, shuffle: false, solution: S}\n";
    const json pack = buildPack(package(1, fixed + fixed.substr(0, 13) + "g" + fixed.substr(14) + SOLID));
    for (int seed = 1; seed <= 5; ++seed) {
        Runtime rt(pack, {{"seed", seed}});
        json s = rt.begin({{"kind", "placement"}}, 100);
        for (int guard = 0; guard < 10 && s["kind"] == "placement-question"; ++guard) {
            if (s["item"]["id"] == "f" || s["item"]["id"] == "g")
                CHECK(s["item"]["options"] == json::array({"a", "b", "c", "d", "e"}));
            s = rt.answer({{"dontKnow", true}}, 100);
        }
    }
    CHECK(has(errors(package(2, SOLID + fixed)), "shuffle: unknown field"));
}

namespace {

/** A stepped item: a number, then a choice, then a text part. */
const std::string STEPPED = "      - {id: t, kind: stepped, prompt: P, solution: S, parts: ["
                            "{kind: number, prompt: A, value: 2}, {kind: choice, prompt: B, options: [x, y, z], correct: 1},"
                            " {kind: text, prompt: C, accept: [c]}]}\n";

bool anyAnswered(const std::vector<std::string> &events)
{
    return std::any_of(events.begin(), events.end(),
                       [](const std::string &e) { return json::parse(e)["type"] == "answered"; });
}

/** The first lesson question, after the first diagnostic taken with "I don't know" throughout (PLACE.5, PLACE.14). */
json firstLessonQuestion(Runtime &rt, double now)
{
    for (json s = rt.begin({{"kind", "placement"}}, now); s["kind"] == "placement-question";)
        s = rt.answer({{"dontKnow", true}}, now);
    rt.proceed(now);
    json task;
    for (const json &t : rt.menu(now))
        if (t["kind"] == "lesson")
            task = t;
    REQUIRE(!task.is_null());
    json screen = rt.begin(task, now);
    for (int guard = 0; guard < 10 && screen["kind"] != "question"; ++guard)
        screen = rt.proceed(now);
    REQUIRE(screen["kind"] == "question");
    rt.takeEvents();
    return screen;
}

/** The index on screen of the option `text` in a choice part. */
int optionIndex(const json &part, const std::string &text)
{
    for (size_t k = 0; k < part["options"].size(); ++k)
        if (part["options"][k] == text)
            return int(k);
    FAIL("no option " << text);
    return -1;
}

} // namespace

TEST_CASE("CONT.12, CONT.27 a stepped item joins the uniform pick of its bank")
{
    const json pack = buildPack(package(2, STEPPED + SOLID));
    int stepped = 0, other = 0;
    for (int seed = 1; seed <= 40; ++seed) {
        Runtime rt(pack, {{"seed", seed}});
        const json screen = firstLessonQuestion(rt, 100);
        (screen["item"]["id"] == "t" ? stepped : other) += 1;
    }
    CHECK(stepped > 0);
    CHECK(other > stepped);
}

TEST_CASE("CONT.27 a stepped item is shown part by part, each after a right answer to the one before")
{
    const json pack = buildPack(package(2, STEPPED));
    const double now = 100;

    SUBCASE("all parts right")
    {
        Runtime rt(pack, {{"seed", 3}});
        json s = firstLessonQuestion(rt, now);
        REQUIRE(s["item"]["kind"] == "stepped");
        CHECK(s["item"]["prompt"] == "P");
        CHECK(s["item"]["part"] == 0);
        REQUIRE(s["item"]["parts"].size() == 1);
        CHECK(s["item"]["parts"][0]["kind"] == "number");
        CHECK(s["item"]["parts"][0]["prompt"] == "A");

        s = rt.answer({{"answer", "2"}}, now);
        CHECK(s["kind"] == "question");
        CHECK(s["item"]["part"] == 1);
        REQUIRE(s["item"]["parts"].size() == 2);
        CHECK(s["item"]["parts"][0]["response"] == "2");
        CHECK(!s["item"]["parts"][0].contains("correct")); // not told until the question is over
        CHECK(s["item"]["parts"][1]["options"].size() == 3);
        CHECK(!anyAnswered(rt.takeEvents())); // the question is still open

        s = rt.answer({{"answer", optionIndex(s["item"]["parts"][1], "y")}}, now);
        CHECK(s["item"]["part"] == 2);
        REQUIRE(s["item"]["parts"].size() == 3);
        CHECK(s["item"]["parts"][2]["kind"] == "text");
        CHECK(!anyAnswered(rt.takeEvents()));

        s = rt.answer({{"answer", "c"}}, now);
        CHECK(s["kind"] == "feedback");
        CHECK(s["correct"] == true);
        CHECK(s["response"] == "2; y; c");
        for (const json &p : s["item"]["parts"])
            CHECK(p["correct"] == true);
        CHECK(anyAnswered(rt.takeEvents())); // one answer for the whole question
    }

    SUBCASE("a wrong part ends the question")
    {
        Runtime rt(pack, {{"seed", 3}});
        json s = firstLessonQuestion(rt, now);
        s = rt.answer({{"answer", "2"}}, now);
        s = rt.answer({{"answer", optionIndex(s["item"]["parts"][1], "z")}}, now);
        CHECK(s["kind"] == "feedback");
        CHECK(s["correct"] == false);
        REQUIRE(s["item"]["parts"].size() == 2); // the third part is never shown
        CHECK(s["item"]["parts"][0]["correct"] == true);
        CHECK(s["item"]["parts"][1]["correct"] == false);
        CHECK(anyAnswered(rt.takeEvents()));
    }

    SUBCASE("in the diagnostic too")
    {
        Runtime rt(pack, {{"seed", 3}});
        json s = rt.begin({{"kind", "placement"}}, now);
        REQUIRE(s["kind"] == "placement-question");
        REQUIRE(s["item"]["kind"] == "stepped");
        const json number = s["number"];
        s = rt.answer({{"answer", "2"}}, now);
        CHECK(s["kind"] == "placement-question");
        CHECK(s["number"] == number); // the same question, its next part
        CHECK(s["item"]["part"] == 1);
        const auto events = rt.takeEvents();
        CHECK(std::none_of(events.begin(), events.end(),
                           [](const std::string &e) { return json::parse(e)["type"] == "placement-answered"; }));
    }
}

