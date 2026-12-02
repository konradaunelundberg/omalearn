// Multistep tasks: when one is due and offered, how its run is kept, what its answers do at the
// end and what counts as done. Specification: spec/method/content.md (CONT.35, CONT.43-47,
// CONT.49-52), with XP.23, XP.26, XP.27, GRAPH.37 and SEL.23 where they meet it.
//
// Pure functions on values. Topics are indices into the course's graph; a multistep is an index
// into the course's list of multisteps, in course order (CONT.35).
#pragma once

#include "omalearn/flow.h"
#include "omalearn/graph.h"
#include "omalearn/schedule.h"
#include "omalearn/speed.h"

#include <optional>
#include <vector>

namespace omalearn {

/** Positive XP since the last multistep was added that makes the next one due (CONT.35, XP.23). */
inline constexpr int MULTISTEP_DUE_XP = 100;

/** A multistep as the engine reads it: its questions' linked topics in order, and its required mark. */
struct MultistepDef
{
    /** One topic per question, all different (CONT.30, CONT.31). */
    std::vector<int> topics;
    /** A required multistep (CONT.49); optional otherwise. */
    bool required = false;
};

/** One answer given in a multistep (CONT.44): right or wrong, its time in seconds and when it was given. */
struct MultistepAnswer
{
    bool correct = false;
    double seconds = 0;
    Day at = 0;
};

/** The multistep on the menu, waiting or under way (CONT.43), with its answers so far (CONT.44). */
struct MultistepRun
{
    int multistep = 0;
    /** The learner has begun it; a run not begun has no answers. */
    bool started = false;
    std::vector<MultistepAnswer> answers;
};

/** The learner's multistep state. */
struct MultistepState
{
    /** Positive XP since the last multistep was added to the menu, or since the start (CONT.35, XP.23). */
    int clockXp = 0;
    /** The one multistep on the menu (CONT.43): it stays until finished. */
    std::optional<MultistepRun> current;
    /** By multistep: an optional one finished (CONT.46) or a required one passed (CONT.52). Never undone (CONT.49). */
    std::vector<bool> done;
    /** By multistep: runs finished, passed or not. */
    std::vector<int> runs;
};

/** A new learner's multistep state for a course with `count` multisteps. */
MultistepState newMultistepState(int count);

/** Counts a finished task's XP award on the multistep clock (CONT.35, CONT.47, XP.23): positive awards only. */
void countMultistepXp(MultistepState &state, int award);

/**
 * Whether multistep `m` can be taken (CONT.35, CONT.50, CONT.51): not done (an optional one not
 * finished, a required one not passed) and every linked topic learned (`learned`, GRAPH.12).
 */
bool canTakeMultistep(const std::vector<MultistepDef> &defs, const MultistepState &state, int m,
                      const std::vector<bool> &learned);

/** The first multistep in course order that can be taken, if any (CONT.35). */
std::optional<int> firstTakableMultistep(const std::vector<MultistepDef> &defs, const MultistepState &state,
                                         const std::vector<bool> &learned);

/**
 * Adds the due multistep to the menu (CONT.35, CONT.43, CONT.51): when none is on the menu, the
 * clock holds at least 100 XP and one can be taken, the first such is added and the clock starts
 * again from 0. Returns whether one was added.
 */
bool addDueMultistep(const std::vector<MultistepDef> &defs, MultistepState &state, const std::vector<bool> &learned);

/**
 * The offer when selection offers nothing (CONT.51, SEL.23): with no multistep on the menu, the
 * first required multistep that can be taken is added at once, whatever the clock, and the
 * clock starts again. Returns whether one was added.
 */
bool addRequiredWhenIdle(const std::vector<MultistepDef> &defs, MultistepState &state, const std::vector<bool> &learned);

/** The multistep on the menu is begun (CONT.44); nothing when none is, or it is under way already. */
void startMultistep(MultistepState &state);

/**
 * The multistep under way got an answer (CONT.44). Returns whether it took it: refused when none
 * is under way or every question is answered.
 */
bool answerMultistep(const std::vector<MultistepDef> &defs, MultistepState &state, const MultistepAnswer &answer);

/** Whether the multistep under way has every question answered and so is finished (CONT.44). */
bool multistepComplete(const std::vector<MultistepDef> &defs, const MultistepState &state);

/** Whether a multistep with `right` of `questions` right passes (CONT.46): at least 80 percent. */
bool multistepPassed(int right, int questions);

/** What a finished multistep amounts to. */
struct MultistepResult
{
    int multistep = 0;
    int right = 0;
    int questions = 0;
    bool passed = false;
    bool required = false;
    /** The topics given a repetition event, in answer order (CONT.45). */
    std::vector<int> applied;
    /** The topics that lost conditional credit (PLACE.28), in the order lost. */
    std::vector<int> lostCredit;
    /** The topics given a passed event, explicit or implicit (REP.13), in the order given (QUIZ.41). */
    std::vector<int> passedEvents;
};

/**
 * Applies a finished multistep's answers (CONT.45, as QUIZ.31-33): one event per answer on the
 * question's linked topic, in answer order, each at its own time, passed with quality 1 when
 * right and failed with quality 0 when wrong, sent through the graph by `applySourceEvent`; then
 * its effect on conditional credit (PLACE.28-30). A topic without a schedule by its turn gives no
 * event. No remedial review comes of it (CONT.46, CONT.52). `speedOf` is read after the answers
 * are counted (`countMultistepAnswers`, SPEED.18).
 */
MultistepResult applyMultistepEvents(const Graph &graph, const LinkRows &weights, Schedules &schedules,
                                     std::vector<bool> &conditional, const MultistepDef &def,
                                     const std::vector<MultistepAnswer> &answers, const SpeedOf &speedOf);

/** Counts a multistep's answers on their linked topics for speed, as practice answers (SPEED.7, CONT.45). */
void countMultistepAnswers(const Graph &graph, const LinkRows &weights, SpeedState &speed, const MultistepDef &def,
                           const std::vector<MultistepAnswer> &answers);

/**
 * Ends the multistep under way (CONT.46, CONT.52): an optional one is done whatever the result; a
 * required one is done only when it passed, and otherwise can be taken again as a fresh run. It
 * leaves the menu either way. Throws std::logic_error when none is complete.
 */
void finishMultistep(const std::vector<MultistepDef> &defs, MultistepState &state, bool passed);

/** Required multisteps in the course, and how many are passed (CONT.49, XP.27). */
int requiredMultisteps(const std::vector<MultistepDef> &defs);
int passedRequiredMultisteps(const std::vector<MultistepDef> &defs, const MultistepState &state);

/** The question counts of the required multisteps not yet passed (XP.26). */
std::vector<int> unpassedRequiredQuestions(const std::vector<MultistepDef> &defs, const MultistepState &state);

/**
 * Whether the course is complete (GRAPH.37, CONT.49): every course topic learned and every
 * required multistep passed. `courseLearned` is the number of course topics learned of `courseTopics`.
 */
bool courseComplete(int courseLearned, int courseTopics, const std::vector<MultistepDef> &defs,
                    const MultistepState &state);

} // namespace omalearn
