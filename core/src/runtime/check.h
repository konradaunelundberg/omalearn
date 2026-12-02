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
    /** The answer as the learner gave it, as text (chosen options by their text). */
    std::string response;
    /**
     * CONT.41: the wrong-answer note a wrong answer matches, or "". A select question's notes of
     * the blanks it got wrong are joined with a blank line.
     */
    std::string note;
};

/** Does the course's language write decimals with a comma (nb, de, fr, ...)? */
bool decimalComma(const std::string &language);

/**
 * Can the item be asked (CONT.21, CONT.24, CONT.38)? Not one graded by the learner
 * (`selfrated`), nor a choice with other than exactly one right option.
 */
bool served(const json &item);

/**
 * Checks `answer` against a choice, select, text, number or expression item, or one part of a
 * stepped item (CONT.22). For a choice it is an index or a list of indices into the options
 * as shown, which are `order` (shown position to authored index); for a select question a list
 * of one index per blank into that blank's options as shown, `blankOrders` (CONT.42). Empty
 * orders mean the written order. A wrong answer may bring a note (CONT.41).
 */
Checked checkAnswer(const json &item, const json &answer, const std::vector<int> &order, bool comma,
                    const std::vector<std::vector<int>> &blankOrders = {});

/** Part `part` of a stepped item, checked as an item of its own (CONT.27). */
Checked checkPart(const json &item, size_t part, const json &answer, const std::vector<int> &order, bool comma,
                  const std::vector<std::vector<int>> &blankOrders = {});

/**
 * The blank markers of a select question's prompt (CONT.42), `[[1]]`, `[[2]]`, ..., by their
 * numbers (from 1) in the order they appear.
 */
std::vector<int> blankMarkers(const std::string &prompt);

/** Where a stepped question stands after a part was answered (CONT.27). */
struct Step
{
    /** The question is over: a part was wrong, or the last part was right. */
    bool done = false;
    /** The whole question counts as right: every part was. */
    bool correct = false;
};

/** CONT.27: after part `part` of a stepped item was answered right or wrong. */
Step stepAfter(const json &item, size_t part, bool correct);

/**
 * What is wrong with an expression item's `value` and `forms` (CONT.26), or "" when nothing:
 * each must read as an expression in the course's notation, `value` must have a value at
 * some sample point, and every form the same value as `value`.
 */
std::string expressionIssue(const json &item, bool comma);

/** The correct answer as it should be shown. */
std::string expectedText(const json &item, bool comma);

/** The chance of answering right by luck: spec/course-format.md, "Item". None for typed answers. */
double guessChance(const json &item);

} // namespace omalearn::detail
