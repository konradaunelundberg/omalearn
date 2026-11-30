// A reader for the part of YAML that course packages are written in. It is strict:
// whatever lies outside that part is an error with a line number, never a guess.
//
// Inside: block mappings and sequences, flow mappings and sequences, plain, single-quoted
// and double-quoted scalars, block scalars `|` and `>` with chomping and indentation
// indicators, comments, and the YAML 1.2 core schema for plain scalars (null, booleans,
// numbers).
//
// Outside: anchors, aliases, tags, directives, document markers, complex keys, plain
// scalars over several lines inside `[ ]` or `{ }`, tabs as indentation, duplicate keys,
// and the numbers JSON cannot hold (.inf, .nan).
#pragma once

#include <nlohmann/json.hpp>

#include <stdexcept>
#include <string>
#include <string_view>

namespace omalearn {

class YamlError : public std::runtime_error
{
public:
    YamlError(const std::string &message, int line, int column);
    /** What is wrong, without the position. */
    std::string message;
    /** Both count from 1. */
    int line = 0;
    int column = 0;
};

/** The value of a YAML document (UTF-8). An empty document is null. Throws `YamlError`. */
nlohmann::json parseYaml(std::string_view text);

} // namespace omalearn
