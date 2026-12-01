# Repetition

**Status:** complete

The per-topic spaced-repetition model: what a learner's schedule on one topic holds, how one
repetition event changes it, how long the next wait is, and when the topic is due. Where credit
comes from (lesson, review, quiz, or implicitly through the graph) is decided by other areas; this
area only says what the schedule does with an event once it arrives. Implicit credit flowing
through encompassings is the `fire` area; the learning speed is the `speed` area; the pass/fail
decision and quality of a review, quiz or lesson are the `reviews`, `quizzes` and `lessons`
areas; choosing which due topic to review is `selection`.

Terms used here:

- **schedule**: the repetition state of one topic for one learner (REP.4).
- **repetition event**: one update of a schedule, carrying a pass or fail and a quality (REP.9).
- **reps**: how many successful, well-timed repetitions the learner has built up on the topic; a
  real number, not a count of events.
- **memory**: the model's estimate of how well the learner still recalls the topic right now.
- **interval**: the ideal number of days to wait from the current repetition to the next.
- **days**: real-valued days between two times (time is an argument to the engine, never read
  from a clock).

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
credits it (PLACE.22); until then it is never due for review. A failed lesson does not create one.
A schedule is deleted only when its topic loses credit (PLACE.29, REM.16); a later lesson pass then
creates a fresh one by REP.6 (REM.19). [jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; gap: G-REP.1]

**REP.6** A lesson passed on a topic with no schedule is the topic's first repetition event,
applied to a starting state of
`reps` = 0 and `memory` = 0 with the lesson's own pass and quality; so the lesson's quality and
the learner's speed set the first interval. [book p. 410; jm:the-math-academy-way-faq; gap: G-REP.1]

**REP.7** Schedules span the learner's whole knowledge profile on one graph (GRAPH.3): a topic
stays scheduled for review after the learner moves to another course of the same graph. A
graph the learner is not taking a course of keeps its schedules as they are; none of its topics
is offered until the learner takes a course of that graph again, and then the usual due rules
apply. [book p. 409; jm:the-math-academy-way-faq; gap: G-REP.11]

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

**REP.13** Lessons, reviews and quiz answers all produce repetition events on their topic; the
areas that own them decide pass or fail. Implicit events from the graph arrive through the
`fire` area with their raw credit already weighted. [book p. 77, 288, 363; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures]

**REP.14** The raw credit of an event is positive on a pass and negative on a fail. On a pass its
size before any discount is `q`; on a fail it is −(1 − `q`). A better pass earns more, a worse
fail costs more. [book p. 373; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; jm:math-academy-podcast-1; gap: G-REP.6]

**REP.15** A pass done early earns only part of its raw credit. With current memory `m` (REP.9),
the credit is multiplied by min(1, (1 − `m`) / 0.5): full credit when `m` ≤ 0.5 (due or late),
none at `m` = 1, straight-line in between. Early credit is partial, not zero, so it still pushes
the next due date later than before. [book p. 363, 373, 410, 413; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; jm:the-math-academy-way-faq; gap: G-REP.7]

**REP.16** A fail is never discounted for being early; its raw credit counts in full whatever the
timing. [gap: G-REP.7]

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

**REP.20** The new `memory` is the current memory (REP.9) plus `credit`, kept between 0 and 1.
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

**REP.25** `reps` measures how far a topic is into its schedule: a passed lesson is a baseline,
and full mastery means many repetitions in, months later. This area defines no threshold on it.
[book p. 404; jm:the-math-academy-way-faq; gap: G-REP.10]

**REP.26** Only observed results move a schedule; nothing about the learner's mood, effort or
circumstances is an input. [book p. 264; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures]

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
the lesson-quality and speed effect the FAQ describes, with no extra mechanism.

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

**G-REP.7** The early discount: shape, threshold, and whether fails are discounted. Default chosen:
passes scale by min(1, (1 − m) / 0.5); fails are not discounted (REP.15, REP.16). Why: full credit
exactly when due (same threshold as G-REP.4), none right after a repetition, linear between; the
sources speak of early work being too early to count for full *credit*, and a fail shortly after a
repetition is evidence the memory was weaker than modelled, so softening it would hide that.

**G-REP.8** How `decay` grows with lateness. Sources: starts at 1 and grows as the event becomes
more overdue relative to the interval. Default chosen: max(1, days since last event / interval)
(REP.17). Why: it is the plain ratio "how overdue relative to the interval", equal to 1 when on
time, and large after a long break, which is the summer-slide case the sources name.

**G-REP.9** When a forgotten topic is re-taught. The book says severe forgetting may need
re-teaching; a later reply recommends a new diagnostic after long breaks. Default chosen: no
re-teach trigger here; failures with large `decay` lower `reps` toward 0 and short intervals do the
work (REP.24). Re-learning and diagnostics belong to `remediation` and `placement`. Why: no
mechanism for the trigger is described.

**G-REP.10** Thresholds on `reps` for showing baseline versus full mastery. Not given. Default
chosen: none in this area (REP.25). Why: display only; nothing in the method's decisions uses it.

**G-REP.11** Learners who use more than one graph. The sources assume a single graph holding every
course, so one profile covers all of a learner's courses, and reviews of an earlier course go on
in the background, mostly cleared implicitly by later courses that build on it. They say nothing
about separate graphs that share no topics. Default chosen: each graph is a world of its own,
with its own profile (GRAPH.3); everything the method says about earlier courses (REP.7,
FIRE.17, SEL.8, QUIZ.10) applies to courses of the same graph; a graph not being studied keeps
its schedules and offers nothing until the learner comes back to it, when overdue topics are
handled by the ordinary rules (REP.10, REP.22, SEL.8). Why: with no shared topics or links,
nothing in one graph can credit the other, so mixing its reviews into an unrelated course's
menu is a mechanism the sources never describe; courses meant to build on one another belong
in one graph, as the sources intend. A learner-wide menu over several graphs is left open.

## Tests

Unless stated, speed 1, `reps` and `memory` from the stated state, times in days.

- REP.1: given `reps` 2, `memory` 1, `last` 0, when a perfect pass comes at day 1, then `reps`
  rises by less than 1; when it comes at day 7, by exactly 1.
- REP.2: interval(1) < interval(2) < interval(3) < interval(4) < interval(5) < interval(6).
- REP.3: from the same state at its due time, a perfect pass gives a later next due date and a
  fail an earlier one than the current interval would.
- REP.4: a new schedule after a lesson has `reps` ≥ 0, `memory` in [0, 1] and `last` equal to the
  lesson's time; two learners, or two topics, have independent schedules.
- REP.5: a topic whose lesson was failed, or never taken, has no schedule and is never due.
- REP.6: a perfect lesson at time 0 gives `reps` 1, `memory` 1, due at day 1; a lesson passed with
  `q` 0.6 gives `reps` 0.6, `memory` 0.6, due at day log2(1.2) ≈ 0.263; at speed 3 a perfect lesson
  gives `reps` 3 and due at day 14.
- REP.7: after the learner switches to another course of the same graph, a topic from the old
  course still becomes due on schedule and is offered; while the learner takes a course of a
  different graph, no topic of the first graph is offered, and on the learner's return a topic
  whose due date passed meanwhile is due.
- REP.8: interval(0) = interval(1) = 1; interval(2) = 7; interval(5) = 60; interval(7) = 240;
  interval(2.5) = 7 · 2^0.5 ≈ 9.90; interval(1.5) = 7^0.5 ≈ 2.65.
- REP.9: `reps` 2, `memory` 1, `last` 0: current memory at day 7 is 0.5, at day 14 is 0.25, at
  day 3.5 is about 0.707.
- REP.10: `reps` 3, `memory` 1, `last` 10: not due at day 23.9, due at day 24; with `memory` 0.4
  it is due at day 10.
- REP.11: a due topic with no implicit event stays due (it does not become not-due over time).
- REP.12: two reviews with the same right/wrong answers but different times taken, or one with
  the reference opened, give identical updates.
- REP.13: a quiz answer on a topic updates that topic's schedule like a review with the same pass
  and quality.
- REP.14: at due time, a pass with `q` 0.8 adds 0.8 to `reps`; a fail with `q` 0.4 subtracts 0.6;
  a fail with `q` 0 subtracts 1.
- REP.15: `reps` 2, `memory` 1, `last` 0, perfect pass at day 3 (memory ≈ 0.743): credit ≈ 0.514,
  new `reps` ≈ 2.514, new `memory` 1, next due ≈ day 3 + 10.0 = 13.0, later than the old due day
  7.
- REP.16: `reps` 2, `memory` 1, `last` 0, fail with `q` 0 at day 1: `reps` becomes 1, not
  reduced by any discount.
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
