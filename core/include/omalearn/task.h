// The one task vocabulary the method modules share: the kinds of task a learner does and one
// graded answer. `speed`, `flow`, `xp` and `taskrun` all take these.
#pragma once

namespace omalearn {

/**
 * The kind of a task, and so where an answer or repetition event comes from. The set is the one
 * SPEED.7 tells apart; XP prices each kind (XP.5-8, XP.34, FACT.22, CONT.47) and FIRE.10 says which
 * give source events (`givesSourceEvents`).
 */
enum class TaskKind {
    /** A lesson attempt (LES.11-19). */
    Lesson,
    /** A review, remedial ones included (REV.13-19). */
    Review,
    /** A multistep (CONT.45-52); priced and banded as a quiz (CONT.47). */
    Multistep,
    /** An original quiz or a retake (QUIZ.51). */
    Quiz,
    /** A course exam or its retake (QUIZ.51); XP prices it as a quiz (XP.7). */
    Exam,
    /** A practice test (QUIZ.51): no pass or fail of its own; XP passes it at a score of 0.8 (XP.10). */
    PracticeTest,
    /** A placement diagnostic (PLACE.4-34). */
    Diagnostic,
    /** An "I already know this" skip check (PLACE.40-47). */
    SkipCheck,
    /** A fact drill (FACT.21, FACT.22). */
    FactDrill,
};

/**
 * Whether a task of `kind` is a graded task, the only kind whose explicit repetition events send
 * flow (FIRE.10, QUIZ.51): lessons, reviews, every assessment and multisteps. Diagnostics, skip
 * checks and fact drills are not (PLACE.22, FACT.10).
 */
constexpr bool givesSourceEvents(TaskKind kind)
{
    return kind != TaskKind::Diagnostic && kind != TaskKind::SkipCheck && kind != TaskKind::FactDrill;
}

/**
 * One graded answer: right or wrong (a question left unanswered is wrong), and its answer time in
 * seconds (XP.13). Only right or wrong is evidence for a task's run (LES.7, REV.12).
 */
struct TaskAnswer
{
    bool correct = false;
    double seconds = 0;
};

} // namespace omalearn
