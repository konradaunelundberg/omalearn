// The runtime: one learner studying one course package (one graph), with the reviews of their other
// graphs on its menu (REP.7). It is the whole study flow behind a JSON
// boundary. Front ends show the screens it returns (spec/screens.md), send back what the
// learner did, and append the record lines it hands out (spec/record-format.md).
//
// Time is always an argument, in days (fractions are parts of a day, any fixed origin);
// randomness comes from the learner's seed. The runtime reads no clock and no file.
#pragma once

#include "omalearn/schedule.h"

#include <nlohmann/json.hpp>

#include <memory>
#include <span>
#include <string>
#include <vector>

namespace omalearn {

class Runtime
{
public:
    /**
     * `pack`: a built course pack. `learner`: what only the learner knows:
     * `{"seed": number}`, optional (a version-1 `level` is accepted and ignored). The seed is
     * used when the learner enrols; afterwards the record's seed is the one that counts.
     * Throws `CourseError` if the pack cannot be loaded.
     */
    explicit Runtime(const nlohmann::json &pack, const nlohmann::json &learner = {});
    ~Runtime();
    Runtime(const Runtime &) = delete;
    Runtime &operator=(const Runtime &) = delete;

    /**
     * The learner's other graphs (REP.7, SEL.8, G-REP.11): `[{course, pack, record}]`, one per
     * other course package the learner has a record of, with its id, its built pack (null or
     * absent when the pack is missing) and its record lines. Their due reviews join the menu, and
     * one begun there is recorded in its own graph's record (`takeOtherEvents`). A graph whose
     * pack is missing, or whose record does not load with it, is skipped. Call before `replay`,
     * and again with the records as they are now whenever they changed outside this runtime.
     * Throws std::invalid_argument for a value of another shape.
     */
    void otherGraphs(const nlohmann::json &graphs);
    /**
     * Rebuilds the learner from their whole record and returns `status(now, utcOffset)`. Throws
     * std::runtime_error on a bad record.
     */
    nlohmann::json replay(std::span<const std::string> recordLines, Day now, Day utcOffset = 0);
    /**
     * Progress, XP against the daily goal, pace and completion, each topic's state and schedule,
     * due reviews, and the league with its leaderboard. `utcOffset`: the learner's local time
     * minus UTC, in days, which says where their local days begin (XP.22, XP.24-26, XP.31).
     * `others`: the other members of the learner's league now, `[{name, weekXp}]`; without
     * them the learner is alone in it (XP.29-31). Throws std::invalid_argument on a bad list.
     */
    nlohmann::json status(Day now, Day utcOffset = 0, const nlohmann::json &others = nullptr) const;
    /**
     * Sets `{goal: n}`, the daily goal (XP.24), or `{leagues: bool}`, taking part in leagues or
     * not (XP.29); returns `status(now, utcOffset)`, with `issue` when a goal is refused. Throws
     * std::invalid_argument before enrolling or for any other input.
     */
    nlohmann::json set(const nlohmann::json &input, Day now, Day utcOffset = 0);
    /**
     * Settles the league of the learner's last local week (XP.32) with the other members it
     * held, `[{name, weekXp}]`, as their weeks ended; returns `status(now, utcOffset)`, with
     * `issue` when the learner is opted out or the week is settled already. With no others the
     * league of one settles with no move and nothing is recorded.
     */
    nlohmann::json settle(const nlohmann::json &others, Day now, Day utcOffset = 0);
    /** The tasks on offer now, best first. */
    nlohmann::json menu(Day now) const;
    /** Starts a task from the menu; returns its first screen. */
    nlohmann::json begin(const nlohmann::json &task, Day now);
    /** What the learner did on the current screen; returns the next screen. */
    nlohmann::json answer(const nlohmann::json &input, Day now);
    /** Continues past a screen that asks nothing (intro, example, feedback, summary). */
    nlohmann::json proceed(Day now);
    /** The current screen: the open task's, or the menu. */
    nlohmann::json screen(Day now) const;
    /** The open task, for the front end to keep beside the record (active.json); null if none. */
    nlohmann::json active() const;
    /**
     * After `replay`: the record has rebuilt any open task already; a task saved with `active()`
     * that fits it puts back the screen it was on, and one that does not is dropped. Returns
     * the current screen.
     */
    nlohmann::json resume(const nlohmann::json &active, Day now);
    /** Topics, prerequisites and each topic's state, for drawing. */
    nlohmann::json graph() const;
    /** The record lines produced since the last call, to append in order. */
    std::vector<std::string> takeEvents();
    /**
     * The lines produced since the last call for the other graphs' records (REP.7), as
     * `{course id: [lines]}`, to append in order to each of those records.
     */
    nlohmann::json takeOtherEvents();

private:
    struct State;
    std::unique_ptr<State> m;
};

} // namespace omalearn
