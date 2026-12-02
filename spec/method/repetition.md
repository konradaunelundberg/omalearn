# Repetition

**Status:** complete

The per-topic spaced-repetition model: what a learner's schedule on one topic holds, how one
repetition event changes it, how long the next wait is, and when the topic is due. Where credit
comes from (a graded task, or implicitly through the graph) is decided by other areas; this
area only says what the schedule does with an event once it arrives. Implicit credit flowing
through encompassings is the `fire` area; the learning speed is the `speed` area; the pass/fail
decision and quality of each graded task are the `lessons`, `reviews`, `quizzes` and `content`
areas; choosing which due topic to review is `selection`.

Every term is defined once, in `glossary.md`.

## Statements

### The idea

**REP.1** A repetition is a successful review of a topic done at the right moment; a review done
too late risks a failure that sends the topic backwards, and a review done too early earns less
forward progress. [book p. 252–253; jm:memory-vs-time-graphs; jm:you-can-do-spaced-repetition-in-math]

**REP.2** The more repetitions a topic has built up, the longer the wait before the next one:
intervals expand with progress rather than staying equal. [book p. 251–252, 259; jm:memory-vs-time-graphs; jm:cognitive-science-of-learning-spaced-repetition]

**REP.3** Spacing adapts to the learner's results on each topic: good results lengthen the
waits, poor results shorten them. [book p. 264–267]

### State

**REP.4** Every learner has a separate schedule for every topic they have learned, holding:
`reps` (real, at least 0), `memory` (real, between 0 and 1), and `last` (the time of the most
recent repetition event on the topic). [book p. 251, 257–258, 363, 372–373; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures]

**REP.5** A topic with no schedule gets one when its lesson is passed (REP.6) or when a diagnostic
credits it (PLACE.22) or a skip check does (PLACE.44); until then it is never due for review. A failed lesson does not create one.
A schedule is deleted only when its topic loses credit (PLACE.29, REM.16, PLACE.37, PLACE.38), and a refresher's credit replaces it (PLACE.37); a later lesson pass then
creates a fresh one by REP.6 (REM.19). [jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; gap: G-REP.1]

**REP.6** A lesson passed on a topic with no schedule is the topic's first repetition event,
applied to a starting state of
`reps` = 0 and `memory` = 0 with the lesson's own pass and quality; so the lesson's quality and
the learner's speed set the first interval. [book p. 410; jm:the-math-academy-way-faq; gap: G-REP.1]

**REP.7** Reviews cover everything the learner has learned, not only the course they are taking:
every scheduled topic keeps becoming due by REP.10 and is offered for review after the learner
moves to another course, whether that course is in the same graph or in another one. Within one
graph, work on the new course can knock its due reviews out implicitly (FIRE.17); a topic of a
graph other than the enrolled course's can only be cleared by its own explicit review, since no
links join separate graphs. [book p. 409; jm:the-math-academy-way-faq; gap: G-REP.11]

### Interval and memory

**REP.8** The interval is a function of `reps` alone. At the anchor points it is: `reps` ≤ 1:
1 day; 2: 7 days; 3: 14 days; 4: 30 days; 5: 60 days; beyond 5 it doubles for each further unit
(6: 120, 7: 240, 8: 480). Between anchor points it is interpolated geometrically: for
`k` ≤ `reps` ≤ `k`+1, interval = I(k) · (I(k+1) / I(k))^(`reps` − k). There is no upper limit.
[book p. 252, 409; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; jm:you-can-do-spaced-repetition-in-math; gap: G-REP.2]

**REP.9** Memory halves every interval: at time `t`, the current memory is
`memory` · 0.5^(d / interval(`reps`)), where `d` is the days from `last` to `t` and `memory`,
`reps` are the values stored at the last event. [jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; gap: G-REP.3]

**REP.10** A topic is due when its current memory is at or below 0.5. With a memory of 1 after an
event, that is exactly one interval later; in general the due time is
`last` + interval(`reps`) · log2(`memory` / 0.5) when `memory` > 0.5, and `last` when not.
[book p. 373; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; gap: G-REP.4]

**REP.11** Being due is all this area decides; whether a due topic is reviewed explicitly, knocked
out implicitly, or waits is the `selection` and `fire` areas. A due topic is never left waiting
indefinitely for an implicit chance. [jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures]

### One repetition event

**REP.12** A repetition event on a topic carries: the time, whether it passed, and a quality `q`
between 0 and 1, the fraction of the event's questions answered correctly. Only right/wrong per
question feeds it; the time taken and any use of reference material do not change the update.
[book p. 372–373, 409; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; jm:math-academy-podcast-1; gap: G-REP.5]

**REP.13** Lessons, reviews (remedial ones included), answers in quizzes and the other
assessments (QUIZ.51) and multistep answers (CONT.45) all produce repetition events on their topic; the areas that own them decide pass or
fail. Implicit events from the graph arrive through the
`fire` area with their raw credit already weighted. Fact drills produce events only on fact
schedules, never on a topic (FACT.10, FACT.21). [book p. 77, 288, 363; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures]

**REP.14** The raw credit of an event is positive on a pass and negative on a fail. On a pass its
size before any discount is `q`; on a fail it is −(1 − `q`). A better pass earns more, a worse
fail costs more. [book p. 373; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; jm:math-academy-podcast-1; gap: G-REP.6]

**REP.15** An event done early counts for only part of its raw credit. With current memory `m`
(REP.9), the raw credit is multiplied by min(1, (1 − `m`) / 0.5): in full when `m` ≤ 0.5 (due or
late), not at all at `m` = 1, straight-line in between. Early credit on a pass is partial, not
zero, so it still pushes the next due date later than before. [book p. 363, 373, 410, 413; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; jm:the-math-academy-way-faq; gap: G-REP.7]

**REP.16** The discount of REP.15 shrinks the size of the raw credit whatever its sign, so it
applies to fails as well as passes: a fail before the topic is due moves it back by less, a fail
at or after the due time counts in full, and a fail later than one interval is made larger by
`decay` (REP.17). [book p. 373; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; gap: G-REP.7]

**REP.17** The overdue factor `decay` is 1 unless the event comes later than the interval:
`decay` = max(1, d / interval(`reps`)), with `d` the days since `last`. It only applies to fails.
[book p. 373; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; gap: G-REP.8]

**REP.18** The new `reps` is max(0, `reps` + `speed` · `decay`^`failed` · `credit`), where
`credit` is the raw credit after REP.15, `failed` is 1 on a fail and 0 on a pass, and `speed` is
the learner's speed on the topic, which the `speed` area always gives (SPEED.16 to SPEED.18; 1 for
a learner with no answers yet, SPEED.17). A pass
never feels `decay`; `reps` never goes below 0. [book p. 372–373; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures]

**REP.19** Speed scales every event both ways: at speed 2 a full-credit pass is worth 2
repetitions, at speed 0.5 it is worth half of one, and fails move back by the same factor.
[book p. 263, 373; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; jm:cognitive-science-of-learning-spaced-repetition]

**REP.20** The new `memory` is the current memory (REP.9) plus `credit`, kept between 0 and 1
(at most 0.5 for partial implicit credit on a due topic, FIRE.28).
[jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; gap: G-REP.3]

**REP.21** After the update, `last` becomes the event's time, and the next interval is
interval(new `reps`). [book p. 372–373; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures]

**REP.22** A failed review that leaves memory at or below 0.5 leaves the topic due at once; a
failure never makes the next wait longer. (When its next explicit review may be served is REV.23.) [book p. 253, 264–267; jm:spaced-repetition-might-as-well-be-called-wait-training; gap: G-REP.4]

### Consequences and limits

**REP.23** Lateness matters most early: the same number of days late costs much more memory on a
short interval than on a long one, so after a few repetitions the schedule tolerates imprecise
timing. This follows from REP.9; no extra rule. [book p. 408; jm:the-math-academy-way-faq]

**REP.24** A long break followed by failed reviews can take `reps` to 0, putting the topic back on
the 1-day interval. This area has no separate trigger to re-teach a topic. [book p. 373; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; gap: G-REP.9]

**REP.25** `reps` measures how far a topic is into its schedule: a passed lesson is baseline
mastery, enough to build on, and full mastery means many repetitions in, months later, so a
finished course normally still holds many topics short of full mastery. REP.27 shows it.
[book p. 404; jm:the-math-academy-way-faq]

**REP.26** Only observed results move a schedule; nothing about the learner's mood, effort or
circumstances is an input. [book p. 264; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures]

**REP.27** The learner's view of their knowledge profile shades every learned topic by its
progress from baseline to full mastery: progress = min(1, max(0, (`reps` − 1) / 4)), 0 (light)
at `reps` 1 or below, 1 (dark) at `reps` 5 or above, straight-line between. It follows `reps`
both ways, so failures that lower `reps` lighten it. A topic on the enrolled course's mastery
floor (GRAPH.33) is shown at full mastery, since the method treats it as completely mastered.
Full mastery is the dark end of this one shade, progress 1; no other threshold and no separate
mark or fill singles out mastered topics (REP.25).
[book p. 404; jm:the-math-academy-way-faq; gap: G-REP.10]

## Gaps

The sources publish the structure of the update and say the exact functions are proprietary and
far longer (jm:the-tip-of-math-academys-technical-iceberg); they name the interval lengths, the
penalty for inaccuracy and the early discount as the free parameters
(jm:paper-idea-a-theory-of-optimal-learning-efficiency-in-hierarchical-knowledge-structures).
Each default below is the simplest choice that fits the published structure.

**G-REP.1** Whether the lesson counts as a repetition and what state it leaves. The sources talk
of the "repetition 1 interval" right after a lesson and say lesson quality moves it, and say review
tasks come after the lesson. Default chosen: the passed lesson is the first event on a zero state
(REP.5, REP.6); a failed lesson creates no schedule. Why: it reuses the one update rule and gives
the lesson-quality and speed effect the FAQ describes, with no extra mechanism. Q34: a review
on a topic with no schedule (possible only in an old record replayed under the rebuilt schedules)
creates none and moves nothing; its answers still enter the question history (LES.26) and the
speed evidence, and its XP stays (XP.22). Why: a review teaches nothing new and is only for learned
topics (REV.1), so a lesson pass or a credit is the only way in (REP.5); dropping it would discard
answers and XP that happened.

**G-REP.2** The interval as a function of `reps`. Only illustrations exist: a day, a week, several
weeks, then years for a word; a back-of-envelope ladder of about 1 day, 1 week, 2 weeks, 1 month,
2 months; "review it tomorrow" after learning; intervals reaching a year or more. Default chosen:
anchors 1, 7, 14, 30, 60 days at `reps` 1–5, doubling after, geometric interpolation for
fractional `reps`, 1 day at or below `reps` 1 (REP.8). Why: it is the only concrete ladder in the
sources, it expands, it reaches a year by `reps` 8, and interpolation handles real-valued credit.

**G-REP.3** The order of the two steps in the published memory line (add credit, then decay by
days since the last repetition), and whether memory has a ceiling. Default chosen: memory decays
from the last event to now, then the credit is added, kept within 0 and 1 (REP.9, REP.20). Why:
the days are defined as time since the previous repetition, so decay belongs between events; a
ceiling of 1 makes "one interval after a full repetition" the due moment, so memory and interval
do not count the same progress twice.

**G-REP.4** How low memory must fall for the topic to be due. Default chosen: 0.5 (REP.10, REP.22).
Why: with half-life decay, 0.5 is exactly one interval after a full repetition, matching the
definition of interval as the ideal wait.

**G-REP.5** The quality measure of an event. The sources use accuracy only and plan, as of
2025-10, to add reference reliance and timing later; that plan is not the method in use. Default
chosen: `q` is the fraction correct (REP.12); timing and reference use are not inputs. Why: it is
the signal the sources describe as current, and it needs nothing beyond right or wrong per
question.

**G-REP.6** The size of the raw credit from quality. Sources give only the direction (better pass,
bigger gain; worse fail, bigger loss) and imply a clean on-time pass at speed 1 is worth one
repetition. Default chosen: +`q` on a pass, −(1 − `q`) on a fail (REP.14). Why: linear, bounded by
1, and a perfect pass is exactly one repetition.

**G-REP.7** The early discount: its shape and threshold. The sources say the size of the raw
credit is discounted when the event comes early, that is when memory is still high, without
limiting this to passes. Default chosen: every event, pass or fail, scales by
min(1, (1 − m) / 0.5) (REP.15, REP.16). Why: full weight exactly when due (same threshold as
G-REP.4), none right after a repetition, linear between.

**G-REP.8** How `decay` grows with lateness. Sources: starts at 1 and grows as the event becomes
more overdue relative to the interval. Default chosen: max(1, days since last event / interval)
(REP.17). Why: it is the plain ratio "how overdue relative to the interval", equal to 1 when on
time, and large after a long break, which is the summer-slide case the sources name.

**G-REP.9** When a forgotten topic is re-taught. The book says severe forgetting may need
re-teaching; a later reply recommends a new diagnostic after long breaks. Default chosen: no
re-teach trigger here; failures with large `decay` lower `reps` toward 0 and short intervals do the
work (REP.24). Re-learning and diagnostics belong to `remediation` and `placement` (the learner's
refresher and clean slate, PLACE.36 to PLACE.38). Why: no
mechanism for the trigger is described.

**G-REP.10** How the knowledge profile's baseline-to-full-mastery shading reads `reps`. The
sources describe light topics just after completion and dark ones at full mastery, which lies far
into the repetitions and takes months, but give no scale. Default chosen: straight-line from
`reps` 1 (a perfect lesson at speed 1) to `reps` 5 (REP.27). Why: 5 is the last rung of the only
concrete interval ladder in the sources and the "repetition 5" they use as a far-along example;
at speed 1 it is reached about two months after the lesson.

**G-REP.11** Learners who use more than one graph. The sources assume a single graph holding every
course and say every learned topic goes on being reviewed after the learner switches course,
explicitly whenever the new work cannot knock it out. They say nothing about separate graphs
that share no topics. Default chosen: the same holds across graphs (REP.7, SEL.8): due topics of
any graph the learner has learned in are review candidates, cleared only by their own explicit
reviews (and by implicit credit inside their own graph); a graph whose content the learner no
longer has cannot be asked about and is skipped until it is back. Why: it keeps the sourced
promise that nothing learned stops being reviewed; separate graphs only lose the knock-outs that
links would give, which the sources already expect for courses with few encompassings.
Which graphs (Q62): every other course the learner has a record of; one never enrolled in or with
nothing learned has no schedule and adds nothing. Content gone (Q61): a graph counts as missing
both when its course pack is gone and when the pack present can no longer rebuild the record (the
course changed in a way the record cannot follow); either way its topics cannot be asked about, so
it is skipped until a pack that fits is back, and nothing in its record is changed. Its XP, goal
and league events still count (XP.35), since reading them needs no content. Telling the learner
(Q63): the learner is shown which graphs are skipped, since the promise that learned topics keep
being reviewed is broken for them until the content returns and only the learner can restore it.
Before enrolment (Q64): a course not yet enrolled in offers only its diagnostic (PLACE.5, SEL.8);
the other graphs' reviews stay on their own menus and appear here from enrolment on.

## Tests

Unless stated, speed 1, `reps` and `memory` from the stated state, times in days.

- REP.1: given `reps` 2, `memory` 1, `last` 0, when a perfect pass comes at day 1, then `reps`
  rises by less than 1; when it comes at day 7, by exactly 1.
- REP.2: interval(1) < interval(2) < interval(3) < interval(4) < interval(5) < interval(6).
- REP.3: from the same state at its due time, a perfect pass gives a later next due date and a
  fail an earlier one than the current interval would.
- REP.4: a new schedule after a lesson has `reps` ≥ 0, `memory` in [0, 1] and `last` equal to the
  lesson's time; two learners, or two topics, have independent schedules.
- REP.5: a topic whose lesson was failed, or never taken, has no schedule and is never due. A
  passed review replayed from a version-1 record on a topic with no schedule leaves it with none,
  while its answers are in the question history and its XP in the total.
- REP.6: a perfect lesson at time 0 gives `reps` 1, `memory` 1, due at day 1; a lesson passed with
  `q` 0.6 gives `reps` 0.6, `memory` 0.6, due at day log2(1.2) ≈ 0.263; at speed 3 a perfect lesson
  gives `reps` 3 and due at day 14.
- REP.7: after the learner switches to another course of the same graph, a topic from the old
  course still becomes due on schedule and is offered; while the learner takes a course of a
  different graph, a due topic of the first graph is still offered as an explicit review, and no
  lesson or review in the second graph changes its schedule.
- REP.8: interval(0) = interval(1) = 1; interval(2) = 7; interval(5) = 60; interval(7) = 240;
  interval(2.5) = 7 · 2^0.5 ≈ 9.90; interval(1.5) = 7^0.5 ≈ 2.65.
- REP.9: `reps` 2, `memory` 1, `last` 0: current memory at day 7 is 0.5, at day 14 is 0.25, at
  day 3.5 is about 0.707.
- REP.10: `reps` 3, `memory` 1, `last` 10: not due at day 23.9, due at day 24; with `memory` 0.4
  it is due at day 10.
- REP.11: a due topic with no implicit event stays due (it does not become not-due over time).
- REP.12: two reviews with the same right/wrong answers but different times taken, or one with
  the reference opened, give identical updates.
- REP.13: a quiz answer or a multistep answer on a topic updates that topic's schedule like a
  review with the same pass and quality.
- REP.14: at due time, a pass with `q` 0.8 adds 0.8 to `reps`; a fail with `q` 0.4 subtracts 0.6;
  a fail with `q` 0 subtracts 1.
- REP.15: `reps` 2, `memory` 1, `last` 0, perfect pass at day 3 (memory ≈ 0.743): credit ≈ 0.514,
  new `reps` ≈ 2.514, new `memory` 1, next due ≈ day 3 + 10.0 = 13.0, later than the old due day
  7.
- REP.16: `reps` 2, `memory` 1, `last` 0, fail with `q` 0 at day 1 (memory ≈ 0.906): the
  discount is ≈ 0.189, `reps` ≈ 1.811, new `memory` ≈ 0.717, next due ≈ day 3.52, earlier than
  the old due day 7; the same fail at day 7 gives `reps` 1 and `memory` 0.
- REP.17: `reps` 2, `last` 0: fail with `q` 0 at day 21 gives `decay` 3 and `reps` max(0, 2 − 3)
  = 0; the same fail at day 7 gives `decay` 1 and `reps` 1; a perfect pass at day 21 gives `reps`
  3.
- REP.18: `reps` 0.3, fail with `q` 0 on time: `reps` is 0, not negative.
- REP.19: at due time, a perfect pass at speed 2 adds 2 to `reps`; at speed 0.5 adds 0.5; a fail
  with `q` 0 at speed 2 subtracts 2.
- REP.20: current memory 0.5, perfect pass: new `memory` 1 (not 1.5); current memory 0.5, fail
  with `q` 0: new `memory` 0.
- REP.21: after a perfect pass at day 7 from `reps` 2, `last` is 7 and the next due is day 21.
- REP.22: `reps` 3, `memory` 1, `last` 0, fail with `q` 0.4 at day 14: `reps` 2.4, `memory` 0,
  due at day 14.
- REP.23: two days late on interval 1 leaves memory 0.5 · 0.5^2 = 0.125; two days late on
  interval 60 leaves about 0.489.
- REP.24: `reps` 4, `last` 0, fail with `q` 0 at day 150: `reps` 0, next interval 1 day, due at once;
  no re-teach is triggered.
- REP.25: `reps` only grows through passes and is readable from the schedule; no state flag marks
  mastery.
- REP.26: the update is a function of the stored schedule, the event (time, pass, `q`) and speed
  only.
- REP.27: progress is 0 at `reps` 0.6 and at 1, 0.5 at `reps` 3, 1 at `reps` 5 and at 8; a topic at
  `reps` 3 that fails back to 2 drops from 0.5 to 0.25; a mastery-floor topic with no schedule
  shows 1. A topic at `reps` 4 (a 30-day interval) is not yet at full mastery: progress 0.75;
  a topic at `reps` 5 and a mastery-floor topic are the only ones shown as fully mastered.
