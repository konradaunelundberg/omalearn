// Checking an answer against an item of a course pack (spec/course-format.md, "Item").
#pragma once

#include <nlohmann/json.hpp>

#include <string>
#include <vector>

namespace omalearn::detail {

using json = nlohmann::json;

struct Checked
{
    /** False when the input could not be read; then `issue` says why and nothing is marked. */
    bool readable = true;
    bool correct = false;
    std::string issue;
    /** The feedback of the misconception the answer matches, if any. */
    std::string misconception;
    /** The answer as the learner gave it, as text (chosen options by their text). */
    std::string response;
};

/** Does the course's language write decimals with a comma (nb, de, fr, ...)? */
bool decimalComma(const std::string &language);

/**
 * Checks `answer` against a choice, text or number item. For a choice it is an index
 * or a list of indices into the options as shown, which are `order` (shown position to
 * authored index).
 */
Checked checkAnswer(const json &item, const json &answer, const std::vector<int> &order, bool comma);

/** The correct answer as it should be shown. */
std::string expectedText(const json &item, bool comma);

/** The chance of answering right by luck: spec/course-format.md, "Item". None for typed answers. */
double guessChance(const json &item);

} // namespace omalearn::detail
