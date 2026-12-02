# Gap analysis: `core/` against `spec/method/` (I4.1)

The current core is an older design: an interval ladder with retrievability targets, a
Bayesian belief per topic, a value-per-minute planner, confidence ratings, contrast and mixed
reviews, follow-up re-tests and calibration. The method spec describes a different engine at
almost every point. What survives is the shell: the pure runtime behind JSON
(`core/include/omalearn/runtime.h`), event-sourced replay of the record, the course pack
builder and YAML reader, the graph's validation and max-product closure, and the
lesson/review state-machine style of `mastery.h`.

The plan, in short: write each area's rules as a new, pure module with its own
conformance tests, next to the old code (bin/ci stays green). Then combine them into one
learner reducer, move the record and the runtime over to it in a few integration tasks, and
delete the old models last. Old packs and records load throughout (see "Contract changes").

Verdicts: **keep** = conforms, at most small edits; **change** = the structure fits but rules
differ; **rewrite** = replace the model.

## graph: change

Now: `core/src/model/graph.cpp`, `core/include/omalearn/graph.h`,
`core/src/course/validate.cpp`, `core/src/model/learner.cpp` (`compileCourse`). Validates
cycles, self links, duplicates and key prerequisites that are not ancestors (GRAPH.9,
GRAPH.17). Builds a max-product closure of weights, so FIRE.6 is mostly there already.

Misses or contradicts:
- An unweighted prerequisite gets weight 0.3, but GRAPH.26 says such a pair passes no credit.
  Explicit weights on prerequisites are not pinned in the closure (GRAPH.23, FIRE.6
  precedence). A 0.05 reach cutoff drops small weights, but FIRE.6 has no cutoff.
- Prerequisites must be in the course, so there are no foundations (GRAPH.34) and no outside
  floor (GRAPH.33: the floor lies outside the course, and its ancestors are on it too). There
  is no hole check (GRAPH.31).
- Key prerequisites are optional. GRAPH.16 requires them on topics that have prerequisites.
- Nothing checks that weights are not reversed (simpler topic a descendant, GRAPH.29), or
  that `core` is closed under ancestors (GRAPH.35). Modules are optional, but GRAPH.32 needs
  a partition (leaf topics, PLACE.18).
- `strand`, `level`, `lessonMinutes` and `interferesWith` drive teaching (ordering,
  interference, diversity, contrast), but SEL.24 says selection has no measure of similarity.
  Readiness, frontier and learned (GRAPH.10 to GRAPH.12) must also count placed, conditional
  and floor topics.
- The learner profile is per course (one record per course), but GRAPH.2, REP.7 and FIRE.17
  share one profile across courses (Q1).

Tracked by (after the A1 audit, beyond the area's own I5 task): I5.32, I5.33, I5.34, I5.35, I5.37b, I5.38a, I5.39a.

## lessons: change

Now: `core/include/omalearn/mastery.h`, `core/src/model/mastery.cpp`,
`core/src/runtime/tasks.cpp`. A knowledge point (KP) passes on a run of 2 correct answers
whose guess chance is at most 0.05. It fails at 5 questions or 3 misses. A clean lesson gets
a grade. "Try first" skips the example when belief is high. Lessons use the first items of
a bank, there is "I don't know", and answers carry a confidence rating.

Misses or contradicts:
- LES.12: 2 correct answers, not necessarily in a row, and no guess bound. LES.13: fail at
  the 4th wrong answer, not the 3rd. LES.18: any KP fail ends the attempt (already true).
- LES.19: the attempt must record its reach. A pass gives q, the fraction right (REP.12),
  not a grade.
- LES.2: every KP shows its worked example before its questions; there is no try-first.
- LES.7, LES.9: right or wrong is the only evidence. No confidence, no "I don't know".
- LES.10, LES.24, LES.26, CONT.12: questions are drawn at random from the bank with the seed,
  excluding questions already asked anywhere (one shared history). The first items are not
  served in order.
- LES.21, LES.22: an unfinished attempt resumes where it stopped, with its answers still
  counting. Today it lives only in `active.json`, which may be lost.

Tracked by (after the A1 audit, beyond the area's own I5 task): I5.35, I5.42, I5.43, I5.45.

## repetition: rewrite

Now: `core/include/omalearn/ladder.h`, `core/src/model/ladder.cpp`,
`core/include/omalearn/memory.h`. Rungs on a ratio-3 ladder starting at 2 days, with
retrievability 0.9 per interval, grades 1 to 4, a lapse that keeps 0.3 of the height, and a
lapse count that cuts the implicit share.

Misses or contradicts: the whole model. REP.4 (`reps`, `memory`, `last`), REP.8 (the 1, 7, 14,
30, 60-day ladder with geometric interpolation), REP.9 and REP.10 (memory halves per interval,
due at 0.5), REP.12 to REP.18 (q, raw credit, the early-pass discount, decay on fails only,
speed scaling), REP.20 to REP.22, REP.5 and REP.6 (start state), and PLACE.22 (placement start
state). No grades and no lapse counter (REP.26).

Tracked by (after the A1 audit, beyond the area's own I5 task): I5.36, I5.38a, I5.39a, I5.42, I5.43.

## fire: rewrite

Now: `core/include/omalearn/credit.h`, `core/src/model/credit.cpp`, and the closure in
`graph.cpp`. A pass reviews encompassed topics by their share. A fail touches only its own
topic. Contrast reviews give partner credit, and lapses cut how much implicit credit a topic
takes.

Misses or contradicts: FIRE.3 and FIRE.9 (penalties flow up to advanced topics with the same
weights). FIRE.18 to FIRE.20 (speed below 1 blocks incoming credit only). FIRE.21 (raw credit
W · q, or −W · (1 − q)). FIRE.22 and FIRE.23 (applied with REP.15 to REP.18). FIRE.24 (order:
source first). FIRE.12 (one flow per source event; one per quiz answer, QUIZ.32). FIRE.15 and
FIRE.16 (no schedule created, W = 0 untouched). FIRE.6 precedence and no cutoff (see graph).
The contrast credit and lapse cut go.

Tracked by (after the A1 audit, beyond the area's own I5 task): I5.38a, I5.44, I5.47.

## selection: rewrite

Now: `core/include/omalearn/planner.h`, `core/src/model/planner.cpp`. A value-per-minute score
with retrievability debt, jitter, interference, strand diversity, level evenness, a menu of 4,
a lesson after 3 reviews, and retries after 2 tasks or about 30 minutes.

Misses or contradicts: SEL.4 (at most 3 lessons and 3 reviews). SEL.5 to SEL.7 (frontier,
enrolled course plus foundations, waiting and remedial lessons excluded, the 24 h prerequisite
throttle). SEL.10 to SEL.16 (predicted outcome, knock-outs, gain, covering lessons, then a
greedy cover of the backlog by reviews). SEL.17 (tier, knock-outs, descendants, gain, id).
SEL.18 to SEL.21. SEL.22 (the menu is sticky: the previous menu carries over). SEL.23.
SEL.24 and SEL.25 (no similarity, results only). SEL.26 (added tasks listed first, in the
order added). SEL.19's counter exists (`reviewsSinceLesson`) but must count remedial and
post-quiz reviews and ignore quizzes.

Tracked by (after the A1 audit, beyond the area's own I5 task): I5.32, I5.34, I5.36, I5.37a-c, I5.38a, I5.42, I5.43.

## reviews: rewrite

Now: `mastery.h` (`reviewAnswer`), `planner.cpp` (mixed reviews), `tasks.cpp`. A review passes
at 3 correct with a guess bound and fails at 2 misses. There are contrast and mixed
multi-topic reviews, "unsure" caps the grade, and sure misses owe follow-up re-tests.

Misses or contradicts: REV.1 (exactly one topic). REV.13, REV.16 and REV.17 (3 to 5 questions;
pass at 3 correct with the last two right; fail as soon as a pass is impossible). REV.19
(one event, q = fraction right). REV.6 to REV.8 (fresh questions from the shared history, the
least-asked KP first). REV.10 (the lesson open for reference). REV.22 (resume). REV.23 (24 h
before the next explicit review after a fail). REV.25 to REV.27 (remedial reviews and
conditional credit). No grades, confidence, mixing or follow-ups.

Tracked by (after the A1 audit, beyond the area's own I5 task): I5.35, I5.37b, I5.38a.

## quizzes: rewrite

Now: `planner.h` (`quizEvery` 150 minutes, at least 10 topics, an overdue rule),
`core/src/runtime/tasks.cpp` (practice quizzes, the deadline, time-up), and
`learner.h` (`QUIZ_QUESTION_MINUTES`, `quizWeight` 0.5).

Misses or contradicts: QUIZ.6 to QUIZ.8 (due after 100 XP, at least 5 eligible topics, a
quiz-only menu after 30 XP). QUIZ.10 to QUIZ.15 (eligibility, 10 questions on 10 topics,
fresh questions). QUIZ.17, QUIZ.18 and QUIZ.25 (one clock at 90 s per question, adapted
within 60 to 120 s). QUIZ.19 and QUIZ.20 (no "I don't know", no feedback until the end).
QUIZ.24 (pass at 0.8). QUIZ.26 to QUIZ.30 (remedial reviews, then one retake). QUIZ.31 to
QUIZ.33 (one full repetition event per answer, not half a review; conditional credit).
QUIZ.34 (assessment accuracy). QUIZ.36. Practice quizzes are not in the method (QUIZ.6, QUIZ.9)
and go.

Tracked by (after the A1 audit, beyond the area's own I5 task): I5.32, I5.38a, I5.38b, I5.39d, I5.40.

## placement: rewrite

Now: `core/include/omalearn/belief.h`, `core/src/model/belief.cpp`,
`core/src/runtime/placement.cpp`. Bayesian belief with slip, guess and decline rates, a prior
from the learner's stated level, 12 to 60 questions, up to 2 asks per topic, and a memory
lasting by belief. Belief keeps updating after placement.

Misses or contradicts: PLACE.4 to PLACE.12 (scope, the minimal-cover pool, span, asking the
least-settled topic, stopping when nothing can inform). PLACE.13 (a question from the last KP,
one per topic, PLACE.34). PLACE.15 to PLACE.20 (balances, the time weight above 180 s, leaf
and encompassing evidence). PLACE.21 and PLACE.22 (placed or conditional, reps = b, memory
1). PLACE.28 to PLACE.30 (conditional credit lost fast, firm at the first pass). PLACE.5
(automatic diagnostic as an added task). PLACE.31 and PLACE.32 (supplemental diagnostic).
PLACE.33 (pause, not "stop"). PLACE.3 (no stated level, no belief after the diagnostic).

Tracked by (after the A1 audit, beyond the area's own I5 task): I5.32, I5.34, I5.39a-d, I5.42, I5.43, I5.45.

## speed: rewrite (new)

Now: none. `belief.cpp` and the lapse counter play a similar role.

Misses: SPEED.1 to SPEED.25. Two running accuracies per topic (SPEED.6, SPEED.8, alpha 0.1),
spread by W (SPEED.9 to SPEED.11), a neighbourhood prior (SPEED.13), speed =
max(0.5, accuracy / 0.8) (SPEED.16), read after the task's answers are counted (SPEED.18).

Tracked by (after the A1 audit, beyond the area's own I5 task): I5.32, I5.38a, I5.40, I5.42, I5.43, I5.47.

## remediation: rewrite

Now: `learner.h` (`LessonTrouble`, `FollowUp`), `planner.cpp` (`remedialValue`, retry after
2 tasks or 0.02 days, re-tests), `learner.cpp`.

Misses or contradicts: REM.4 and REM.5 (a 24 h pause from the last answer). REM.9 (a plateau
is reach not above the previous failed attempt). REM.11 to REM.13 (one remedial review per
scheduled key prerequisite, as added tasks). REM.15 (return conditions). REM.16 to REM.19 (a
failed remedial review strips credit and brings a remedial lesson). REM.20 (no attempt cap).
REM.22 and REM.23. The follow-up re-tests after sure misses are not in the method (REM.2,
REM.3) and go.

Tracked by (after the A1 audit, beyond the area's own I5 task): I5.39a, I5.41, I5.42, I5.43.

## xp: rewrite

Now: `core/src/runtime/record.cpp` (`earned`: lesson minutes or 3.5 per review, 0 for a failed
task, right quiz answers × 1.875), and `screens.cpp` (total and today, by UTC day).

Misses or contradicts: XP.4 to XP.8 (nominal XP: 4 per KP, review 4, quiz 1.5 per question,
diagnostic 1 per question). XP.9 to XP.11 (six bands). XP.13 to XP.18 (rushed answers, blown-off
tasks, penalty runs, the newcomer ramp). XP.22 (the total may fall). XP.23 (positive awards
only, as the quiz clock). XP.24 to XP.27 (goal 40 per local day, pace over 28 local days,
completion date, progress share). XP.28 (no streaks).

Tracked by (after the A1 audit, beyond the area's own I5 task): I5.30, I5.32, I5.37b, I5.38a, I5.38b, I5.39a, I5.40, I5.41, I5.42, I5.43, I5.46.

## content: change

Now: `core/src/course/validate.cpp`, `core/src/course/pack.cpp`, `core/src/runtime/check.cpp`
(answer checking), `tasks.cpp` (picking). Item kinds `choice` (several right options allowed,
at least 3 options), `text`, `number` (with tolerance) and `selfrated`. There are
misconceptions, at least 3 items per KP, and lessons take the first items.

Misses or contradicts: CONT.21 (no self-grading, so `selfrated` cannot be served). CONT.22
and CONT.27 (stepped questions). CONT.24 (exactly one right option, at least 2 options).
CONT.25 (option order from the seed: already shuffled, check that it uses the seed). CONT.26
(exact numeric value, and expressions by sample points). CONT.12 (random seeded pick).
CONT.13 (warn below 10). CONT.31 (load errors: no example, empty bank, no solution, no right
answer; conflicts with loading old packs, Q2). CONT.29 (no diagnostic items: the diagnostic
uses the last KP). CONT.35 (multistep not served; the format has none, so nothing to do).
CONT.18 (one solution; misconception feedback is extra text, Q2).

Tracked by (after the A1 audit, beyond the area's own I5 task): I5.31, I5.32, I5.35, I5.41, I5.42, I5.43, I5.45.

## Shell: keep

`core/include/omalearn/runtime.h` (the pure JSON API, time and seed as arguments), replay
(`core/src/runtime/record.cpp`), `core/src/course/yaml.cpp`, `pack.cpp`, `sha256.cpp`,
`core/include/omalearn/rng.h`. `core/include/omalearn/calibration.h` and its `predicted`
logging are outside the method (SEL.25, LES.7) and go with the old models.

## Contract changes

### `spec/course-format.md` (format 2; format-1 packs keep loading)

- `course.yaml` `topics` lists the course's own topics only. Topic files of the pack that are
  not listed are graph topics outside the course: foundations (GRAPH.34) or floor
  (GRAPH.33). In format 1 the floor topics stay in `topics` and are read as outside the
  course, as the core already treats them.
- `prerequisites[].weight` and `encompasses[].weight` are explicit weights (GRAPH.22,
  GRAPH.23). Format 2: no weight means no explicit weight (GRAPH.26). Format 1: a missing
  prerequisite weight reads as 0.3, the explicit default that format documented, so old
  packs keep their credit.
- New validation: no hole in the course (GRAPH.31). A weight's simpler topic is not a
  descendant of its advanced topic (GRAPH.29). `core` is closed under ancestors (GRAPH.35).
  Key prerequisites are required when the topic has prerequisites (GRAPH.16). The floor is
  closed under ancestors (GRAPH.33). These are errors for format 2 and warnings for format 1.
- `module`: format 2 requires it. In format 1 a missing module means the topic's own
  single-topic module (GRAPH.32, used by PLACE.18 and SPEED.13).
- `strand`, `level`, `lessonMinutes` and `interferesWith` still load but no longer drive
  teaching (SEL.24). `level` may still order the topics shown by `graph()`.
- Items: `choice` has at least 2 options and exactly one right option (CONT.24), with order
  from the seed (CONT.25). `number` is compared by exact value (CONT.26), and in format 1 the
  tolerance is still honoured. New `expression` free response (sample points, listed forms;
  CONT.26) and `stepped` (parts; CONT.27). `selfrated` and multi-answer `choice` load in
  format 1 but are not served (CONT.21, CONT.24). A KP is served from its remaining items.
- Banks: fewer than 10 items is a warning (CONT.13). The format-1 minimum of 3 stays an error.
  "Lessons use the first ones" goes (CONT.12). A KP without a worked example, or an item
  without a solution, is an error in format 2 and a warning in format 1 (CONT.31, Q2).
- `misconceptions` loads; whether it is still shown depends on Q2 (CONT.18).

### `spec/record-format.md` (version 2; version-1 records keep replaying)

The header becomes `version: 2`. Readers accept 1 and 2, and an old reader refuses 2 (the
existing rule). New or changed events, from the "Contract needs" list in
`spec/method/README.md`:
- `asked` `{task, topic, item}` when a question is shown. This is the history LES.26 needs.
- `started` `{task}` when a task begins. With `asked` and `answered` it rebuilds an
  unfinished lesson, review, diagnostic or quiz on replay (LES.22, REV.22, PLACE.33,
  QUIZ.18, QUIZ.23). `active.json` becomes a cache.
- `menu` `{tasks}` whenever the menu offered changes (SEL.22, SEL.26). Without it a replayed
  menu would depend on when front ends asked.
- `answered`: `seconds` is kept (XP.13). `confidence`, `selfRating`, `rating`,
  `secondOpinion`, `kept`, `misconception` and `predicted` are no longer written.
- `placement-answered`: adds `seconds` (PLACE.16) and `dontKnow`. `guess` and `pace` are no
  longer written. `placed` gains nothing: balances, placed and conditional marks are derived
  on replay (PLACE.21).
- `finished`: lesson `{passed, reach}` (LES.19). Review `{topic, passed, remedial?}`. Quiz
  `{answers, retake?, timeUp}`. Each gets `xp` (the award) plus `nominal`, `band` and `blownOff`
  (XP.4, XP.10, XP.17). q is derived from the task's `answered` events (REP.12).
- Diagnostics: `diagnostic-started` `{supplemental?}` (PLACE.5, PLACE.31). A paused diagnostic
  is rebuilt from `started` and `asked` events.
- Everything else (schedules, accuracies, waiting lessons, remedial reviews, quiz counters,
  the time per question, penalty runs, conditional marks) is derived on replay, not stored.

Replaying a version-1 record: `placement-answered` counts as weight 1, and `declined` counts
as "I don't know". `placed` ends the diagnostic. `answered` fills the question history and
the speed answers (using `correct` as it counted). `finished` keeps its recorded pass or fail,
with q taken from its `answered` events. `stuckAt` is the reach. An old mixed review is
already one `finished` per topic. Every v1 quiz counts as an original quiz with no retake. Old
`xp` values stay in the total (XP.22). There is no menu history (no carried-over tasks), and
no unfinished task, since a v1 `active.json` is dropped as stale. Schedules are rebuilt under
the new rules, which is intended.

Version 2 stays open for additive optional fields until I5.18 ships: I5.30 and I5.36-I5.41
add fields to it, never a version 3 per task. Readers give a missing field its default (R1.7).

### `spec/screens.md` (version 2)

- Calls take a local UTC offset with `now` (XP.24 to XP.26 need local days and weekdays). `now`
  stays days since the Unix epoch, as front ends already pass it. `menu()` may produce a
  `menu` record event.
- `question`: input `{answer}` only. `confidence`, `dontKnow` and `showExample` go (LES.7,
  LES.2). Reviews get `{openLesson: true}`, which returns the lesson's intro and examples for
  reference and records nothing (REV.10). `selfrate` and `secondOpinion()` go (CONT.21).
- `example`: always shown before a KP's questions (LES.2). New `stepped` item parts and an
  `expression` item kind.
- `placement-question`: `{dontKnow}` stays (PLACE.14). `{stop}` becomes a pause (PLACE.33).
- `quiz-question`: no `dontKnow` (QUIZ.19). There is no feedback until the `summary` (QUIZ.20).
- Menu: kinds `lesson`, `review` (with `remedial`), `remedial-lesson`, `quiz` (with `retake`)
  and `diagnostic`, with `xp` (nominal) instead of `minutes` (XP.4). Added tasks come first
  (SEL.26). Mixed and contrast reviews and `practice` quizzes go.
- `summary`: `xp`, `band`, and `blownOff` with the penalty applied (XP.17). The quiz `score`
  is a fraction with `passed` (QUIZ.24), and a quiz no longer "always passes".
- `status()`: `xp {total, today, goal: 40}`, `pace`, `completion`, `progress` (XP.24 to
  XP.27), and `due` from REP.10. Per topic it gives `reps`, `memory`, `dueAt`, `speed` and
  `placed: "firm"|"conditional"`. `belief`, `retrievability`, `calibration` and `prediction`
  go. Topic state `mastered` becomes the floor, or an interval of at least 30 days by REP.8.

### `spec/lesson-style.md` (pure text, method rules)

- 2.1: 2 to 4 KPs becomes "usually 3 or 4, 2 and 5 at the extremes" (GRAPH.6).
- 2.6: at least 6 items, default 8, becomes at least 10 (LES.4, CONT.13).
- 3.5: intro images are allowed when a diagram helps (CONT.9).
- 5.2: drop "the first two items are the pair a learner sees". A KP asks until 2 right or
  fails (LES.11 to LES.13), at random from the bank (CONT.12), and the bank also serves
  reviews, quizzes and the diagnostic's last KP (REV.5, QUIZ.15, CONT.29).
- 5.1 already bars `selfrated` from maths. Add that the last KP's items must work as
  diagnostic questions (CONT.29).
