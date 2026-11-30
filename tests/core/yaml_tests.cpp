// The YAML subset course packages are written in (spec/course-format.md, "YAML").
#include "doctest.h"

#include <omalearn/yaml.h>

using nlohmann::json;
using omalearn::parseYaml;
using omalearn::YamlError;

TEST_CASE("yaml: mappings, sequences and scalars")
{
    const json j = parseYaml("id: a.b\n"
                             "n: 3\n"
                             "x: -2.5\n"
                             "hex: 0x1F\n"
                             "yes: true\n"
                             "nothing: null\n"
                             "tilde: ~\n"
                             "empty:\n"
                             "quoted: \"3\"\n"
                             "single: 'it''s'\n"
                             "list:\n"
                             "  - one\n"
                             "  - two: 2\n"
                             "    three: 3\n"
                             "same:\n"
                             "- a\n"
                             "- b\n");
    CHECK(j["id"] == "a.b");
    CHECK(j["n"] == 3);
    CHECK(j["n"].is_number_integer());
    CHECK(j["x"] == -2.5);
    CHECK(j["hex"] == 31);
    CHECK(j["yes"] == true);
    CHECK(j["nothing"].is_null());
    CHECK(j["tilde"].is_null());
    CHECK(j["empty"].is_null());
    CHECK(j["quoted"] == "3");
    CHECK(j["single"] == "it's");
    CHECK(j["list"] == json::parse(R"(["one", {"two": 2, "three": 3}])"));
    CHECK(j["same"] == json::parse(R"(["a", "b"])"));
}

TEST_CASE("yaml: flow collections and plain text with punctuation")
{
    const json j = parseYaml("a: [1, two, {k: v, n: [x]}]\n"
                             "b: {}\n"
                             "c: []\n"
                             "d: Red and yellow make…\n"
                             "e: \"tab\\there \\u00e9\"\n"
                             "f: [\n  multi,\n  line\n]\n"
                             "g: a # comment\n"
                             "h: a#b\n");
    CHECK(j["a"] == json::parse(R"([1, "two", {"k": "v", "n": ["x"]}])"));
    CHECK(j["b"] == json::object());
    CHECK(j["c"] == json::array());
    CHECK(j["d"] == "Red and yellow make…");
    CHECK(j["e"] == "tab\there \xc3\xa9");
    CHECK(j["f"] == json::parse(R"(["multi", "line"])"));
    CHECK(j["g"] == "a");
    CHECK(j["h"] == "a#b");
}

TEST_CASE("yaml: block scalars and folded plain text")
{
    const json j = parseYaml("lit: |\n"
                             "  line one\n"
                             "    indented\n"
                             "\n"
                             "  last\n"
                             "fold: >\n"
                             "  one\n"
                             "  two\n"
                             "\n"
                             "  para\n"
                             "strip: |-\n"
                             "  x\n"
                             "keep: |+\n"
                             "  y\n"
                             "\n"
                             "plain: first\n"
                             "  second\n");
    CHECK(j["lit"] == "line one\n  indented\n\nlast\n");
    CHECK(j["fold"] == "one two\npara\n");
    CHECK(j["strip"] == "x");
    CHECK(j["keep"] == "y\n\n");
    CHECK(j["plain"] == "first second");
}

TEST_CASE("yaml: errors name the line")
{
    auto line = [](const char *text) {
        try {
            parseYaml(text);
        } catch (const YamlError &e) {
            return e.line;
        }
        return 0;
    };
    CHECK(line("a: 1\na: 2\n") == 2);         // duplicate key
    CHECK(line("a: 1\n\tb: 2\n") == 2);       // tab indentation
    CHECK(line("a: &x 1\n") == 1);            // anchors are not supported
    CHECK(line("a: [1, 2\n") >= 1);           // unclosed flow
    CHECK(line("a: b: c\n") == 1);            // ambiguous colon in plain text
    CHECK(line("a: \"open\n") >= 1);          // unclosed quote
    CHECK(line("---\na: 1\n") == 1);          // one document per file
    CHECK(line("a: 1\n b: 2\n") == 2);        // bad indentation
}
