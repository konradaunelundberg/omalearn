# Clean-room state

The queue for the clean-room rewrite (process: `cleanroom/README.md`). Each session takes the
first open task whose inputs exist. Mark `[x]` when done and add a line to the log.
Roles: **S** = spec agent (sees the sources), **I** = implementation agent (never sees them).

## A1 Fidelity audit (owner priority, `cleanroom/factory.md`; before the queue)

Re-check every row of `spec/method/decisions.md` and every `gap:` in `spec/method/` against the
sources; restore any sourced behaviour a gap dropped or narrowed (spec first, then I tasks).
One area per job; tick each when audited.

- [x] graph · [x] lessons · [x] repetition · [x] fire · [x] selection · [x] reviews ·
  [x] quizzes · [x] placement · [x] speed · [x] remediation · [x] xp · [x] content
  (start with content, xp: CONT.35 multistep, CONT.40 feedback, XP.24 goal are named examples)
- [x] **A1.facts** (S, after the remaining areas) Timed rapid-fire math-facts practice (found by the
  quizzes audit: podcast 7-1, jm post on math-facts practice) is sourced but specced nowhere: spec it
  (area file, statements, gaps in decisions.md) and file its I task. Inputs from the remediation
  audit: the FAQ's automaticity paragraph (after its layering answer) plans automaticity
  interventions with flashcard-style practice for learners who recalculate facts instead of
  retrieving them; CONT.34 still says "no timed fact drills" and must be reconciled.
- [x] **A1.skip** (S) Found by A1.facts: CONT.34 still leaves out the "I already know this" choice as
  planned, but the sources give it a rule (a couple of questions from the topic's last KP; credit
  if both are right). Re-check it against the Fidelity rules and spec it if sourced (statements,
  gaps in decisions.md), then file its I task. Also re-check CONT.34's coding questions the same way.

## R1 Review (recurring job, 2026-12-02)

The 24h "simpler, cleaner, more effective" review (one code reviewer, one spec reviewer). The
mechanical check found no dangling statement or gap ids, every statement has a test line in its
area file, and every gap has one decisions row. Not yet named in `tests/` or `core/`: 271 of 447
ids, which is the queue still to build (SEL, REM, QUIZ, PLACE, FACT almost wholly). Q items and
A1 still come first; these go before the next I5 task they name, otherwise in this order.

- [x] **R1.1** (I) One W-reach helper in `graph.h` for `flow.cpp reached()` and `speed.cpp
  receivers()` (FIRE.2-3, FIRE.16, SPEED.9-10), one `DUE_MEMORY` in `schedule.h` (REP.10), and
  shared method test fixtures for `method_flow_tests.cpp` and `method_speed_tests.cpp`; `bin/golden`
  writes atomically. No value changes. Before I5.10-I5.13 make further copies.
- [x] **R1.2** (orchestrator) I5.10 and I5.39 both claimed supplemental replay and PLACE.31-38:
  I5.10 now covers the first-diagnostic rules only.
- [ ] **R1.3** (I, tools) `tools/cleanroom/check` gains: every statement or gap id cited in
  `spec/`, `cleanroom/STATE.md`, `core/`, `tests/`, `apps/` (range ends included) is defined in
  `spec/method`; every gap is cited by at least one statement unless retired; every gap has
  exactly one `decisions.md` row; every statement has a test line; every `TEST_CASE` in
  `tests/core/method_*.cpp` names a statement id; no source citations (`book p.`, `jm:`,
  `podcast`) in `core/`, `tests/`, `apps/`. All pass today except the gap-cite rule (G-XP.5, see
  R1.10), so land R1.10 first or with it. Optional info line: ids not yet named in tests per area.
- [ ] **R1.4** (I) Golden snapshots for the new pure modules (`schedule`, `flow`, `speed`, `xp`,
  `taskrun`): seeded tables in a new `tests/core/method_golden_tests.cpp`, cases named `golden*`
  so `bin/golden` picks them up; one `bin/golden` that only adds keys. The old-model goldens go
  with I5.19, leaving the new engine otherwise unsnapshotted. After R1.1.
- [ ] **R1.5** (I) One task vocabulary before I5.14's reducer: `EventSource` (flow.h),
  `AnswerSource` (speed.h) and `XpTaskKind` (xp.h) become one `TaskKind` (the `AnswerSource` set)
  with `eventSource(TaskKind)` for flow, and `taskrun`/`xp` take the same answer struct
  `{correct, seconds}` (drop the `rights()` conversion in `method_xp_tests.cpp`). After I5.10 and
  Q15; no behaviour change.
- [ ] **R1.6** (orchestrator, STATE.md only) Split tasks too large for one job: I5.16 into (a)
  lesson and review flows plus resume, with goldens, (b) diagnostic and quiz flows, (c) CONT.38
  serving and the selfrate test changes; I5.39 into re-assessment, refresher, clean slate,
  supplemental replay (each with its record and screen parts); look at I5.37 and I5.38 the same
  way. Pair I5.44 and I5.45 (both small, `taskrun.cpp`) into one job.
- [ ] **R1.7** (orchestrator, STATE.md and `cleanroom/gap-analysis.md`) Record format 2 stays open
  for additive optional fields until I5.18 ships (I5.30, I5.36-I5.41 add fields; no v3 per task):
  say so in I5.15 and gap-analysis "record-format.md". Point I5.14's reducer tests at a new
  `tests/core/method_profile_tests.cpp`, and have I5.19 delete `tests/core/engine_tests.cpp` after
  moving its rng and still-valid graph cases into the method test files. Add a "tracked by" line
  (I5.30-I5.45) under each gap-analysis area.
- [ ] **R1.8** (I, docs) Interim `docs/ARCHITECTURE.md` model list: add `schedule`, `flow`,
  `speed`, `xp`, `taskrun` (one line each, statement families) and mark the old models "removed
  in I5.19". I6.1 still rewrites it.
- [ ] **R1.9** (S) Task-kind lists written before QUIZ.51 and CONT.45-52: XP.9, XP.10, XP.14,
  XP.15, glossary "source event" (cites FIRE.10), `fire.md` summary, test texts at CONT (multistep
  XP) and QUIZ.48 still say "lesson, review or quiz". Name the full set once (glossary term) and
  use it there; diagnostics and fact drills stay outside runs (XP.15). Do with Q15, which it
  answers.
- [ ] **R1.10** (S) Spec tidying: G-XP.5 is cited by no statement (add it to the re-attempt and
  retake XP statement, XP.4-7); glossary "post-requisite" cites GRAPH.8 and "waiting lesson" cites
  REM.4, neither of which uses the term; glossary "local day" says "for XP display" but XP.22,
  XP.25, XP.31 compute with it; area term lists that repeat the glossary (`speed.md`) drop the
  repeats or the glossary points to them.
- [ ] **R1.11** (S) Gap texts that carry audit history: G-CONT.19 still argues required projects
  are unreleased while CONT.49-52 specify them; restate it as the current choice only (optional
  multisteps, 80% pass, no retake or remedial review) and move the history to the decisions "Why"
  column. Same pass over other "(A1 audit: ...)" asides (G-QUIZ.18, G-REP.10). No rule changes.
- [ ] **R1.12** (S) `spec/method/README.md`: say that statements are ordered by subject and new ids
  may sit out of numeric order (as in `content.md`). Do with R1.10.

## Areas

`graph` knowledge graph: topics, knowledge points, prerequisites, key prerequisites, encompassings ·
`lessons` lessons and in-lesson mastery, failure handling · `repetition` the spaced-repetition
model per topic · `fire` implicit repetition: credit down, penalties up, weights, discounts ·
`selection` task selection, learning frontier, review compression · `reviews` review tasks ·
`quizzes` quizzes · `placement` diagnostic placement · `speed` learning speed and
personalisation · `remediation` what happens after failure · `xp` effort accounting, XP, goals ·
`content` how lessons and problems are written

## Phase 1: Sources

- [x] **S1.1** Index the book: chapter and section titles with page ranges into `cleanroom/sources.md`.
- [x] **S1.2** Run `tools/cleanroom/justinmath.py list`; pick every post about the method,
  learning science behind it, or Math Academy's system; list them in `cleanroom/sources.md`
  with a one-line summary each; fetch them.
- [x] **S1.3** Map sources to areas: for each area, which book sections and posts cover it.

## Phase 2: Notes (one task per area, any order)

- [x] **S2.graph** · [x] **S2.lessons** · [x] **S2.repetition** · [x] **S2.fire** ·
  [x] **S2.selection** · [x] **S2.reviews** · [x] **S2.quizzes** · [x] **S2.placement** ·
  [x] **S2.speed** · [x] **S2.remediation** · [x] **S2.xp** · [x] **S2.content**

## Phase 3: Method spec (one per area, after its notes)

- [x] **S3.graph** · [x] **S3.lessons** · [x] **S3.repetition** · [x] **S3.fire** ·
  [x] **S3.selection** · [x] **S3.reviews** · [x] **S3.quizzes** · [x] **S3.placement** ·
  [x] **S3.speed** · [x] **S3.remediation** · [x] **S3.xp** · [x] **S3.content**
- [x] **S3.cross** Read all areas together: consistent terms (`spec/method/glossary.md`), no
  contradictions, every gap in `spec/method/decisions.md`. Carry-overs: G-LES.5 vs content's
  pool-picking gap; GRAPH.23 needs fire to define derived weights; GRAPH gap 8 (conditionally
  placed = learned) vs placement; GRAPH gap 12 (core flag) only if selection uses it; REP.18's
  speed default 1 has no gap row; implicit credit off below speed 1 must land in fire or speed;
  REP.5 placement start state; LES.19 "further progress" for remediation; REP.22 failed review
  stays due: answered (G-SEL.3, G-REV.5, 1 day), check remediation's retry delay matches;
  sources.md says lessons interleave (book: blocked). From S3.fire/selection/reviews: tiny credit
  on an exactly-due topic knocks it out (FIRE.25 + REP.10) vs book p. 413; implicit penalties
  via REP.20 may be harsh; quiz events send flow (G-FIRE.5) and one remedial review per missed
  topic (REV.27): quizzes should cite, not restate; REV.25 vs remediation; placement must say
  how a failed review removes conditional credit (REV.26) and that floor topics have no schedule
  (G-FIRE.6); G-REV.4 may reuse lesson questions (book: never) vs content pool gap and G-LES.5;
  selection uses the core flag (SEL.17, keep G-GRAPH.12); SEL.19 review counter counts remedial
  and post-quiz reviews; tier-vs-knockout order in SEL.17; menu state (previous menu, reviews
  since last lesson) must enter the record format. From S3.quizzes/placement/speed: REV.27's
  "several misses per topic" cannot happen with one quiz question per topic (QUIZ.13), reword its
  test; quiz trigger (100 XP, G-QUIZ.1) and quiz-only menu after 30 XP (QUIZ.8) need xp amounts
  and must fit SEL.4/SEL.22; one wrong quiz answer = raw credit -1 (REP.14 q=0) plus a remedial
  review, may be harsh; do quiz retakes count as assessment answers for speed (QUIZ.34, SPEED.6);
  speed 1 sits at 80% accuracy so FIRE.18's block flips often, and a failed task's own answers
  lower the speed that scales its penalty (G-SPEED.10); placed topics end with reps near 1 so a
  review backlog lands 1 day after the diagnostic; a failed lesson KP strips conditional credit
  from its key prerequisites at the first failure (PLACE.28) vs remediation's second-failure
  reviews; REV.24 vs PLACE.30 must read consistently; PLACE.19 uses FIRE.6 weights for evidence
  (a different mechanism from flow, glossary); selection must rank the diagnostic task (PLACE.5);
  record format must hold placed/conditional marks, all diagnostic answers and a paused
  diagnostic; whether diagnostic questions count as already answered (REV.6, G-LES.5); glossary
  terms: accuracy record, assessment answer, practice answer.
  From S3.remediation/xp/content: SEL.5 must exclude a topic whose returned or remedial lesson
  remediation already offers (REM.7, G-REM.2, outside SEL.4's places); REP.5 "first" lesson pass
  vs REM.19 re-creating a schedule after lost credit; SEL.19 counter reset by returned/remedial
  lessons; QUIZ.6/QUIZ.8 should cite XP.23 (positive awards only), say whether retakes and the
  diagnostic's XP (XP.8) move the quiz counters; XP.27 progress set by the diagnostic vs book
  "rises only on lessons"; G-XP.11 learner-editable daily goal vs the project's no-settings rule;
  multistep tasks (CONT.30) have no owner area (serve, pass) or should be dropped; CONT.12 seeded
  random pick on top of LES.10/24, REV.6-7; diagnostic questions now drawn from the last KP's
  bank (G-CONT.10) and REV.6/LES.24 "already answered"; small banks (G-CONT.4) make G-REV.4 reuse
  likelier; record format must hold XP award, band, answer times, penalty counters, daily goal;
  glossary: waiting lesson, failed KP, plateau, returned lesson, remedial lesson, base XP, band.
  spec/lesson-style.md contradicts the method (2.1 KP cap 4 vs 5, 2.6 >= 6 items vs 10, 3.5 no
  intro images vs CONT.9, 5.2 first-two-items pair vs adaptive picking): fix it in I4.1/I6.

## Phase 4: Gap analysis (I)

- [x] **I4.1** Compare `core/` with `spec/method/` area by area. For each area: keep, change or
  rewrite, with the statement ids involved. Add the resulting Phase 5 tasks below, smallest
  safe order first. Also list what in `spec/` contracts (course format, record format, screens)
  must change.

## Phase 5: Implementation (I; filled in by I4.1)

Each task: conformance tests first (from the spec), then code, `bin/ci` green, `bin/golden` only
for intended changes.

The plan comes from `cleanroom/gap-analysis.md`. I5.2 to I5.13 build the new rules as pure
modules beside the old ones, with no runtime change, so goldens stay put. I5.14 to I5.18
switch the record, the runtime and the front ends over to them. I5.19 removes the old models,
and I5.20 is the simulation.

- [x] **I5.1** Fix `spec/lesson-style.md` to match the method: 2.1 (GRAPH.6), 2.6 (LES.4,
  CONT.13), 3.5 (CONT.9), 5.2 (LES.11-13, CONT.12, REV.5, QUIZ.15), and add a last-KP note
  (CONT.29). This is text only. Also align any `[checked]` rule in `core/src/course/validate.cpp`
  that enforces the old numbers, which today means none beyond the items minimum of 3.
- [x] **I5.2** Graph validation and course format 2 (GRAPH.16, GRAPH.29, GRAPH.31-35;
  format-1 rules in gap-analysis "Contract changes"). Pack topics outside the course
  (foundations, floor), modules, explicit weights without the 0.3 default in format 2, and
  format-1 warnings. Files: `spec/course-format.md`, `core/src/course/validate.cpp`,
  `core/src/course/pack.cpp`, `core/src/model/graph.cpp`, `core/include/omalearn/graph.h`,
  `tests/core/course_tests.cpp`. Old packs build and load unchanged.
- [x] **I5.3** Graph queries for the new engine (GRAPH.10-13, GRAPH.19, GRAPH.32 leaves,
  GRAPH.34 foundations), and effective weights W by FIRE.6-8: explicit weights take
  precedence and there is no cutoff. Add these as new functions, keeping the old closure until
  I5.19. Files: `core/src/model/graph.cpp`, `graph.h`, new tests `tests/core/method_graph_tests.cpp`.
- [x] **I5.4** Content formats (CONT.22, CONT.24-27, CONT.13, CONT.31 as format-2 errors):
  single-answer choice, exact numeric value, an `expression` kind checked at sample points,
  `stepped` items, and selfrated and multi-answer items marked unserved. Files:
  `core/src/runtime/check.cpp`, `core/src/course/validate.cpp`, `spec/course-format.md`, tests.
  Depends on Q2 for the format-1 behaviour.
- [x] **I5.5** Repetition model (REP.4-26, PLACE.22 start state): a pure `schedule` module
  (interval, memory, due, apply event with q, speed and decay). Files: new
  `core/include/omalearn/schedule.h`, `core/src/model/schedule.cpp`, tests.
  A1 audit: the early discount applies to fails too (REP.15-16); repetition events also come from
  multistep answers (REP.13); a profile progress value per topic, `(reps-1)/4` clamped 0..1,
  mastery floor = 1 (REP.27).
- [x] **I5.6** Speed (SPEED.1-22, SPEED.27): accuracy records, propagation by W, the neighbourhood
  prior, and speed. A1 audit: speed = odds ratio within 0.5..2 (SPEED.14, SPEED.16), the topic
  difficulty slowdown (SPEED.15, 1 without a figure), the learner's overall accuracy as the prior
  fallback (SPEED.13, SPEED.27); difficulty figure and efficiency display are I5.40. Pure. Files: new `core/include/omalearn/speed.h`,
  `core/src/model/speed.cpp`, tests. Depends on I5.3.
- [x] **I5.7** Flow (FIRE.1-28): one function that applies a source event and its implicit
  credit or penalty through W, with the FIRE.18 block and knock-outs (FIRE.25: only W = 1 knocks
  out a due topic; FIRE.28: partial credit on a due topic caps memory at 0.5, REP.20); every REP.13
  event sends flow, including multistep and retake answers (FIRE.10, A1 audit). Files: new
  `core/include/omalearn/flow.h`, `core/src/model/flow.cpp`, tests. Depends on I5.3, I5.5
  and I5.6.
- [x] **I5.8** Task run rules: the lesson KP and attempt machine (LES.11-19, reach, q), the
  review machine (REV.13-19), and the question picker over one shared history (LES.10,
  LES.24, LES.26, REV.6-8, QUIZ.15, PLACE.13, CONT.12, CONT.25). These are new functions
  beside `mastery.h`. Files: `core/include/omalearn/mastery.h` (new section) or a new
  `tasks.h`, `core/src/model/`, tests.
- [x] **I5.9** XP (XP.3-33): nominal XP, bands, rushed and blown-off tasks, penalty runs and
  the ramp, the positive-award clock, pace, completion and progress. A1 audit additions: the
  daily goal as a setting (XP.24: whole number from 1, 40 until set, change holds at once,
  invalid values refused), and the weekly leagues (XP.29-33: opt-out, tiers from 1, week XP
  net of penalties over Monday-Sunday local days, settlement of a league from its members'
  week XP with top/bottom quarter rounded up). Local days are given as an offset argument.
  Pure. Files: new `core/include/omalearn/xp.h`, `core/src/model/xp.cpp`, tests.
- [ ] **I5.10** Placement (PLACE.4-34), the first-diagnostic rules: scope, minimal-cover pool,
  span, next topic, stopping, balances with time weights, crediting, conditional loss and
  firming. Diagnostic kinds, re-assessment, refresher, clean slate and supplemental replay
  (PLACE.31-38) are I5.39's (R1.2). Pure. Files: new `core/include/omalearn/placement.h`,
  `core/src/model/placement.cpp`, tests. Depends on I5.3 and I5.5.
- [ ] **I5.11** Remediation (REM.4-23): waiting lessons, pause and return, plateau detection,
  remedial reviews and lessons, and credit loss from a failed remedial review. A1 audit: a
  remedial review goes on the menu the moment it is created, even within 24 hours of the topic's
  own failed review; REV.23's wait holds only scheduled and early reviews (REM.13, REV.23,
  G-REM.8). Pure state and transitions. Files: new `core/include/omalearn/remediation.h`,
  `core/src/model/remediation.cpp`, tests. Depends on I5.5 and I5.8.
- [ ] **I5.12** Quizzes (QUIZ.6-38, REV.27): the due rule, the quiz-only menu, topic draw,
  clock and expiry, scoring, time-per-question adaptation, remedial reviews and retakes, and
  per-answer events with conditional loss (QUIZ.33). A1 audit: eligible topics come from every
  graph the learner has learned in, skipping a graph whose pack is missing (QUIZ.10, G-QUIZ.6);
  the draw spreads across modules (QUIZ.37: each pick uniform among topics of the least-used
  modules, modules of different graphs distinct); confusion marks play no part (QUIZ.38); XP
  earned in any assessment does not count toward the 100 XP clock (QUIZ.6). Pure. Files: new
  `core/include/omalearn/quiz.h`, `core/src/model/quiz.cpp`, tests. Depends on I5.7, I5.9
  and I5.10.
- [ ] **I5.13** Selection (SEL.1-26): candidates, predicted outcome, knock-outs, gain,
  covering lessons, greedy reviews, ranking, the reviews-since-lesson counter, the sticky
  menu, and added tasks. Pure, over the learner state. Implicit knock-outs need W = 1 (SEL.10,
  SEL.11, SEL.16 tests changed in the A1 fire audit). Files: new
  `core/include/omalearn/menu.h`, `core/src/model/menu.cpp`, tests. Depends on I5.3, I5.5,
  I5.7 and I5.11.
- [ ] **I5.14** The learner reducer: one pure `apply(state, event)` combining I5.5-I5.13
  into the new learner state, with whole-session conformance tests (lesson pass, then the due
  review is knocked out by a later lesson; plateau, then remedial review, then return; quiz,
  then remedial reviews, then retake; diagnostic, then conditional loss). Files: new
  `core/include/omalearn/profile.h`, `core/src/model/profile.cpp`, `tests/core/engine_tests.cpp`
  (new cases).
- [ ] **I5.15** Record format 2 (`spec/record-format.md`): the new events (`asked`,
  `started`, `menu`, `diagnostic-started`), the changed fields, and v1 replay mapped onto the
  reducer as in gap-analysis "Contract changes". Files: `spec/record-format.md`,
  `core/src/runtime/record.cpp`, `core/src/runtime/state.h`, `tests/core/runtime_tests.cpp`,
  with a v1 record fixture that must keep replaying. This task adds the reader for v1 and
  v2 into the reducer, tested at reducer level. The runtime keeps writing v1 and running the
  old flow until I5.16.
- [ ] **I5.16** Switch the runtime to the reducer: menu from I5.13, lesson, review,
  diagnostic and quiz flows from I5.8, I5.10 and I5.12, resume from the record, and XP from
  I5.9. Then rerun `bin/golden` and check every changed value against the cited statements.
  Files: `core/src/runtime/*.cpp`, `core/include/omalearn/runtime.h`,
  `core/include/omalearn/engine.h`, `tests/core/runtime_tests.cpp`, `tests/golden/engine.json`.
  Screens keep their version-1 shapes: inputs the method drops, such as `confidence`, are
  accepted and ignored. Desktop and CLI tests that assert old teaching behaviour are updated
  here. From here the runtime serves no format-1 selfrated or multi-answer item (CONT.38, via
  `served()`); the core, desktop and web tests that drive selfrating are changed with it (Q6).
- [ ] **I5.17** Screens version 2 (`spec/screens.md`) in the core and CLI: inputs, the menu
  kinds, `summary` XP band, `status()` goal, pace, completion and progress, the review
  reference (REV.10), and the local UTC offset. Stepped items are shown part by part and join
  the uniform pick of their bank like any other question (CONT.12, CONT.27), dropping the interim
  rule that serves one only when its KP has nothing else, and its note in
  `spec/course-format.md` (Q10). Old inputs stay accepted until I5.18, so
  `bin/ci` stays green. Files: `spec/screens.md`,
  `core/src/runtime/screens.cpp`, `apps/cli/main.cpp`, `tests/cli/`.
- [ ] **I5.18** Front ends on screens 2: desktop QML (drop confidence, selfrate and the
  Claude second opinion; add the reference, stepped and expression items, and the XP goal
  and pace), web JS, and i18n strings. Files: `apps/desktop/`, `apps/web/`,
  `apps/desktop/i18n/`, `apps/web/public/i18n/`, `tests/desktop/`.
- [ ] **I5.19** Remove the old models (`belief`, `calibration`, `ladder`, `credit`,
  `planner`, and the old parts of `mastery`, `learner` and `engine`) and their tests, and
  make the remaining comments cite statement ids. Rerun `bin/golden` only if a snapshot still
  pointed at removed code. `tools/cleanroom/check` green.
- [ ] **I5.30** Daily goal and leagues in the contracts and front ends (A1 audit, XP.24,
  XP.29-33): record fields for the goal, the league opt-out and the tier; an input to set the
  goal and to opt out or back in; `status()` showing the goal and the leaderboard. Decide in
  `spec/record-format.md` where the other league members' week XP comes from (one record holds
  one learner; XP.32 settles nothing in a league of one). Files: `spec/record-format.md`,
  `spec/screens.md`, `core/src/runtime/`, `apps/`, i18n, tests. Depends on I5.9, I5.15, I5.17.
- [ ] **I5.31** Content formats restored by the A1 audit (CONT.18, CONT.22, CONT.24-27,
  CONT.36-37, CONT.40-42, CONT.48): a `select` item kind with drop-down blanks inside the
  prompt, graded as one (CONT.42), also allowed as a `stepped` part (CONT.27); wrong-answer
  notes on any item or part, matched by option or by value (CONT.41), in format 2 too, with
  format-1 `misconceptions` read as notes and no longer warned about (CONT.40), shown after
  grading beside the solution (at quiz end for quizzes; with the right answer when a format-1
  item has no solution, CONT.37); one fixed option order per item and per blank, drawn from the
  item's identity, not the session seed, with format-1 `shuffle: false` kept (CONT.25);
  value-less typed answers and form matching that ignores spacing and operator-sign typing,
  a left-out multiplication sign included, while order, brackets and case count (CONT.26; the
  `text` kind stays a format-2 kind; its `caseSensitive`/`normalize` are the author's short way
  of listing variants, so in format 2 they set nothing aside beyond spacing unless written, and
  in format 1 the old default of ignoring case stays, CONT.48); format-1 `tolerance`/`relTolerance` honoured (CONT.48) and refused in format 2
  (CONT.36). Files: `spec/course-format.md` (drop "the only feedback an answer gets"),
  `spec/screens.md` and `spec/record-format.md` (the `misconception` field is shown and
  written again), `core/src/course/validate.cpp`, `core/src/course/pack.cpp`,
  `core/src/runtime/check.cpp`, `core/src/runtime/screens.cpp`, `apps/desktop/`, `apps/web/`,
  i18n, tests and `tests/fixtures/course`. Depends on I5.4, I5.8 (picker), I5.17 and I5.18 for
  the screens.
- [ ] **I5.32** Multistep tasks (A1 audit; CONT.30, CONT.31, CONT.35, CONT.43-47, SPEED.7,
  PLACE.28, PLACE.30): a `multisteps` list in the course pack, in course order, each a context
  and ordered questions of any item kind with a linked topic, an answer and a solution; load
  errors and warnings of CONT.31; the due rule on the positive-XP clock since the last one was
  added (XP.23), only when one is takable, added to the menu as an added task that knocks out
  nothing (CONT.46, an exception to SEL.26's knock-out counting) and does not move SEL.19; the
  run (context, every question in order, right/wrong and solution after each, lesson reference,
  no clock, resume); per-answer events applied at the end as a quiz's (QUIZ.31-33) with
  conditional loss and firming; practice answers for speed; pass at 80 percent; XP 1.5 per
  question banded as a quiz. Required multisteps (Q11; CONT.49-52, XP.26, XP.27, GRAPH.37): a
  `required` mark in the pack; course completion, promotion, progress and the completion
  estimate count them; their prerequisites are their linked topics; served by the same rule,
  plus an immediate offer when selection offers nothing (SEL.23); a failed one returns as a
  fresh run until passed; a pass is never undone. Record: the multistep XP clock, the open
  multistep with answers, the finished ones and which required ones are passed. Files: `spec/course-format.md`, `spec/record-format.md`, `spec/screens.md`,
  new `core/include/omalearn/multistep.h`, `core/src/model/multistep.cpp`,
  `core/src/runtime/`, `apps/`, i18n, tests and a fixture course with multisteps. Depends on
  I5.5, I5.6, I5.7, I5.9, I5.10, I5.13, I5.15, I5.17, I5.18.
- [ ] **I5.33** Core marks over the whole graph (A1 audit; GRAPH.35, GRAPH.30, GRAPH.41): the core
  closure covers every ancestor of a core topic, foundations and floor topics included, not only
  the course's own topics (format-2 error, format-1 warning); a format-2 course of two or more
  topics that is all core or all supplemental loads with a warning naming the course (format 1: no
  warning). Files: `spec/course-format.md` (`core` row and validation list),
  `core/src/course/validate.cpp`, `tests/core/course_tests.cpp`. Depends on I5.2.
- [ ] **I5.34** Course sequences, promotion and holistic mode (A1 audit; GRAPH.37-40, PLACE.31,
  G-GRAPH.14, G-GRAPH.15): a package that defines several courses over its one graph, each with an
  optional next course, a promotion-only mark and a not-holistic mark (decide the shape in
  `spec/course-format.md`; one-course packages load unchanged); validation of next-course links (no
  cycle, a course of the graph); graph queries for lower courses and holistic topics; foundations
  widened by the holistic topics while the mode is on, so the diagnostic scope, lesson candidates
  and the foundation tier follow; completion and promotion in the reducer (on along the sequence,
  none while test-prep mode is on once selection defines it, G-SEL.11); direct enrolment refused for
  a promotion-only course; switching holistic mode on runs the PLACE.31 check. Record: one profile
  per graph across its courses, the enrolled course, holistic mode per course. Screens: choosing a
  course, switching holistic mode, the promotion shown. Files: `spec/course-format.md`,
  `spec/record-format.md`, `spec/screens.md`, `core/src/course/`, `core/src/model/graph.cpp`,
  `graph.h`, `core/src/runtime/`, `apps/`, i18n, tests and a fixture package with two courses.
  Depends on I5.3, I5.10, I5.13, I5.14, I5.15, I5.17, I5.18.
- [ ] **I5.35** Lesson reference mode, look-back and content flags (A1 audit; LES.8, LES.9,
  LES.27, LES.28, G-LES.10, G-LES.11, REV.10, CONT.20, CONT.44). Core and CLI: a reference screen
  for a learned topic (introduction and every KP's worked example, no questions), refused during
  quizzes and diagnostics, reachable from the menu, a review and a multistep (this replaces the
  I5.17 review reference); in a lesson, the topic's direct prerequisites and the current KP's key
  prerequisites (GRAPH.15) listed, each openable in reference mode, learned or not; in-lesson
  look-back to the introduction, the worked examples of the current and earlier KPs and the
  solutions answered so far; the solution screen stays until a `continue` input; a `flag` input
  (content item id and the learner's text). Record format 2: a `flag` event (item, text, time) that
  replays to no state change; v1 records stay valid. Tests: opening reference or sending a flag
  leaves outcome, credit, schedule and XP identical. Front ends and i18n: reference view,
  prerequisite links, look-back, flag form. Files: `spec/screens.md`, `spec/record-format.md`,
  `core/src/runtime/`, `apps/`, both i18n folders, `tests/`. Depends on I5.3, I5.8, I5.15, I5.17,
  I5.18.
- [ ] **I5.20** Simulation (Owner request): a seeded whole-course run through the runtime
  with simulated learners at several accuracies (around 0.8 especially). Report: review load
  per lesson and storms from implicit penalties (REP.20, FIRE.9), from harsh quiz misses
  (QUIZ.33, REV.27, REP.14), and from the post-diagnostic backlog (PLACE.22); how often
  FIRE.18 flips at speed near 1; and lesson pass rates against LES.25 and FIRE.27. Files: a
  test or `tools/` script, and findings as a question to the spec if a yardstick fails.
- [ ] **I5.36** Reviews across graphs (A1 audit; REP.7, SEL.8, G-REP.11): menu review candidates
  include due topics of every graph the learner has schedules in, cleared only within their own
  graph; skip a graph whose pack is missing; record/contract and front ends updated; plus showing
  knowledge-profile shading (REP.27) in the front ends.
- [ ] **I5.37** Gravity, test-prep mode and non-interference in selection (A1 audit; SEL.14,
  SEL.17, SEL.18, SEL.22-25, SEL.27-30, GRAPH.37, G-SEL.10, G-SEL.11, G-SEL.13): record format 2
  holds per course gravity marks (at most 5, refused beyond, kept across course switches) and
  test-prep mode (off by default); v1 records keep loading. Inputs: add/remove a gravity mark,
  switch test-prep mode. Menu order: kept tasks, pulled lessons (gravity topics and their unlearned
  ancestors on the frontier, under the SEL.7 hold and the review stretch), covering lessons, backlog
  reviews, early reviews in test-prep mode (enrolled course, lowest memory first), remaining
  lessons. Close lessons (same module or `interferesWith`, against lessons on the menu or passed
  within 3 days) go last when places are filled. No promotion while test-prep mode is on. Screens
  for marking topics and the mode switch; `spec/record-format.md`, `spec/screens.md`, both i18n
  folders, tests. Early reviews are a third review kind (REV.3): marked early on the menu and in
  the record, run by the ordinary review rules (REV.4-REV.18), priced as early events (REV.21),
  worth 4 XP (XP.6), and a failed one never brings back the lesson (REV.24). Depends on I5.10,
  I5.13, I5.34. SEL.31 (review period) is I5.38's.
- [ ] **I5.38** Course exams, review period and practice tests (A1 audit; QUIZ.39-51, SEL.1,
  SEL.31, REV.27, REP.13, SPEED.7, FIRE.10, XP.7, XP.10, XP.23, XP.27, GRAPH.37, G-QUIZ.15-18,
  G-SEL.14): the record holds per learner and course the final-exam switch (off), midterm markers
  (progress values, k/(N+1) for N evenly spaced), spent markers, the optional start window, the
  review-period start with which course topics have had a passed event since, pending retakes,
  final passed, practice-test XP since the last one and the latest estimated score; v1 records
  keep loading. Inputs: change the exam settings (learner, or directing parent/teacher as XP.24),
  start/answer/finish an assessment. Midterm due when progress first reaches a marker (one at a
  time, markers passed meanwhile spent); review period (SEL.31: reviews only, early reviews) while
  the final is on and the course is complete, final due once every course topic has a passed event
  since the period began (QUIZ.41); exam = one question per module holding an eligible topic,
  never fewer than a quiz, drawn by QUIZ.37, time = current time per question x count; pass at
  0.9, misses become remedial reviews, no time recalibration; one optional midterm retake (gone
  when the next midterm is due), final retaken until passed; passing the final ends the period,
  completes the course and allows promotion (GRAPH.37). Practice tests: course-pack mark with
  full question count, time limit and score table (`spec/course-format.md`, QUIZ.47); due every
  500 XP of other tasks while the course is enrolled, never forced; topics from the course and
  lower courses, time scaled when fewer topics; no pass or retake; misses become remedial reviews;
  estimated score (scaled, round half up) shown in place of the progress share, "no estimate yet"
  before the first. One assessment open at a time; answers are QUIZ.31-35 events; 1.5 XP per
  question. Screens (`spec/screens.md`), `spec/record-format.md`, both i18n folders, tests.
  Depends on I5.12, I5.34, I5.36, I5.37.
- [ ] **I5.39** Placement restored by the A1 audit (PLACE.4, PLACE.5, PLACE.10-12, PLACE.21,
  PLACE.24, PLACE.29, PLACE.31-39, G-PLACE.1, G-PLACE.2, G-PLACE.17-20; GRAPH.12, REP.5, REM.21,
  XP.27 aligned). Diagnostic kinds first / refresher / supplemental. First diagnostic automatic on
  enrolling in a course with no course topic learned and after a clean slate, never on promotion;
  a paused diagnostic survives a course switch and resumes on return. Re-assessment (PLACE.35): a
  wrong answer (not "I don't know") on A while a right answer on a descendant of A stands is
  re-asked once, before anything else, with an unasked question; the new answer replaces the old
  and balances are recomputed from standing answers; the stop rule waits for it. Refresher
  (PLACE.36-37): learner input; scope includes learned topics (floor excluded); at its end each
  scope topic gets v = (reps before, 0 if unlearned, + final balance) / 2; v > 0 sets reps v,
  memory 1, last = end, placed at v >= 1 else conditional (replacing schedule and mark); v <= 0
  removes credit; no flow. Clean slate (PLACE.38): learner input; wipes every topic state of the
  course's graph plus per-topic remediation state, unfinished tasks there and stored diagnostic
  answers; XP, question history and flags kept; then a first diagnostic. Supplemental replay
  (PLACE.31-32): replay every standing diagnostic answer and every assessment answer (QUIZ.51) on
  the graph since the first diagnostic or last clean slate, weighed by PLACE.16; targets are
  never-asked scope topics at replayed 0; ask if a pool topic reaches a target; at the end (or at
  once with no question) credit by PLACE.21 except topics that lost credit since. Placement shown
  as progress (PLACE.39); no accuracy score. Only conditional-marked topics are removed by
  PLACE.28-29. Record (`spec/record-format.md`, old records load): diagnostic kind, replaced
  answers, assessment answers kept for replay, clean-slate time per graph, credit-loss times.
  Screens (`spec/screens.md`): ask for a refresher, ask for a clean slate (with a confirmation),
  both i18n folders, tests. Depends on I5.10, I5.12, I5.34, I5.38.
- [ ] **I5.40** Speed restored by the A1 audit (SPEED.3, SPEED.15-17, SPEED.25-27; QUIZ.35, README
  contract needs). Course pack (`spec/course-format.md`, old packs load): an optional difficulty
  figure per topic, strictly between 0 and 1, read into SPEED.15's slowdown; validation rejects
  values outside (0, 1). Record (`spec/record-format.md`, old records load): the learner's two
  overall accuracies (SPEED.27), starting at 0.8 when absent. Learning efficiency percentage
  (SPEED.26): pass rate x mean of assessment and practice shares over the XP.25 span, whole
  percent, none with no finished pass/fail task; shown beside pace in `spec/screens.md`, both
  i18n folders; no teaching decision reads it, and no pace multiplier is computed (SPEED.25).
  Tests: SPEED.15-17, SPEED.26, SPEED.27 cases. Depends on I5.6, I5.9.
- [ ] **I5.41** Task history and content report (A1 audit; REM.28-30, XP.21, CONT.32, G-REM.9-11).
  Task history: the record keeps per finished task its kind (lesson, scheduled/remedial/early
  review, quiz or retake, course exam, practice test, multistep, diagnostic), topics, outcome where
  it has one, XP award and start and finish times (`spec/record-format.md`; old records load, with
  what they already hold). A screen lists them newest first with penalties as negative XP
  (`spec/screens.md`, both i18n folders); no figure, threshold or alert is computed and no
  decision reads it. Content report: a tool for authors that reads any number of learners'
  records for one course pack and lists per topic first lesson attempts and passes, learners
  passing within two attempts, per KP attempts reaching and failing at it, per question answers
  (any task) and right answers; topics under 95% first-try or 99% two-try first, lowest first.
  Tests: REM.29, REM.30 cases. Depends on I5.8, I5.9, I5.11.
- [ ] **I5.42** Timed fact practice (A1.facts; FACT.1-24, G-FACT.1-14; CONT.34, LES.7, SEL.1, REM.29,
  PLACE.38, SPEED.7, XP.15, REP.13 aligned). Course pack (`spec/course-format.md`, old packs load):
  optional ordered fact sets per topic, each up to 10 facts (prompt, answer in a CONT.22 format, id)
  with an optional per-asking time limit (default 5 s). Validation fails on a fact in two sets, an
  empty set or a fact without an answer; more than 10 facts is a warning. Core: a fact is eligible
  once its topic has a schedule, on any graph; each practised fact has its own schedule under the
  REP rules with its topic's speed. While a drill can be built, one drill is an added task; when
  started it is a review drill (up to 10 due facts, lowest memory first) or else an introducing
  drill (one set's new facts alone; ancestor topics first, then topic id, then author order). Each
  asking is timed; wrong or late is a miss; a miss returns after two other askings, filled by
  already-right facts. The drill ends only when every fact's latest asking is right, and resumes if
  left. At the end, one event per fact (pass when the first asking was right, quality the share
  right). Drill answers change nothing else (no topic event, speed, remediation or bank history); a
  finished drill gives 1 XP with no bands or penalty and no effect on runs; it is listed in the task
  history as a fact drill; a clean slate wipes the graph's fact schedules. Record
  (`spec/record-format.md`, old records load): fact schedules, the unfinished drill with its order,
  askings and answer times. Screens (`spec/screens.md`): drill asking with countdown, right/wrong
  with the right answer after a miss; both i18n folders; tests for FACT.1-24 (small fact-set
  fixture). Depends on I5.5, I5.9, I5.13, I5.39, I5.41.
- [ ] **I5.43** "I already know this" skip check (A1.skip; PLACE.40-47, XP.34, G-PLACE.21-25,
  G-XP.16; CONT.34, LES.9, LES.26, REP.5, SEL.7, SEL.19, SPEED.7, REM.29, README contract needs
  aligned). Core: every lesson task on the menu (new, pulled, covering, returned, remedial) with no
  attempt under way offers "I already know this" beside starting it; never inside an attempt. The
  check asks up to 2 different questions from the topic's last KP (CONT.12 pick, never-asked
  first by LES.24/LES.26), no example, hint, "I don't know" or clock, with LES.8 feedback after
  each; the first wrong answer ends it failed. Passed (both right): the topic gets diagnostic
  credit at balance 1 (schedule reps 1, memory 1, last = second answer; no speed scaling, no flow,
  no conditional mark), counts as learned, its lesson leaves the menu, a waiting lesson on it ends;
  it never holds a post-requisite back under SEL.7 and is no lesson pass for SEL.24. Failed:
  nothing changes (no credit, flow, failure, PLACE.28 or remediation) and a lesson attempt on the
  topic starts at once. Pause/resume like a diagnostic (the shown question stays). Questions count
  as asked; answers stay out of accuracy (SPEED.7) and the review count (SEL.19); 1 XP per question
  asked at the end, no bands or penalties; task history kind "skip check". Record
  (`spec/record-format.md`, old records load): the unfinished check with its questions and
  answers, finished checks, a topic's origin "skip check". Screens (`spec/screens.md`): the choice
  on a lesson, the check's question and feedback screens; both i18n folders. Tests: PLACE.40-47,
  XP.34 cases. Depends on I5.8, I5.9, I5.11, I5.13, I5.39, I5.41.
- [ ] **I5.44** FIRE.9 test (Q13): tighten the existing FIRE.9 test to the example in
  `spec/method/fire.md` (A at day 7: credit ≈ −0.293, `reps` ≈ 2.707, `memory` ≈ 0.414, due; at
  day 14: `reps` 2.5, `memory` 0). Test only; the flow code already follows FIRE.22. Depends on
  I5.7.
- [ ] **I5.45** Diagnostic question picker (Q14): the diagnostic draws its question for a topic
  from the topic's last KP (`diagnosticKp`, PLACE.13) with the same rule as re-attempts and skip
  checks: never-asked questions first, then the one shown longest ago, the pick among those by the
  session seed (CONT.12, LES.24, LES.26); the showing goes into the one shared question history.
  Tests: the PLACE.13 cases (q10 when q1..q9 were shown; q1 when all ten were, q1 oldest; every
  question at some seed when none were) and the new LES.26 case (a skip check's question is not
  repeated by a later diagnostic). Depends on I5.8.

## Phase 6: Sweep (I)

- [ ] **I6.1** Rewrite `docs/ARCHITECTURE.md` and `docs/models/` from the new code; remove what no
  longer applies; point `docs/problems/` readers to `spec/method/`.
- [ ] **I6.2** Update `manual/` and `README.md`.

## Questions from implementation to spec

Format: `- [ ] Q<n> (from I<task>) <statement id>: <question>`; the spec agent answers
by changing the spec and ticking the question.

- [x] Q1 (from I4.1) GRAPH.2, REP.7, FIRE.17, SEL.8, QUIZ.10: these assume one profile per
  learner across courses on one graph. OmaLearn keeps one record per course, and each pack is
  its own graph, so topic ids are not shared between packs. Does the method conform when each
  course pack is a separate graph and profile, so that "earlier courses" exist only inside one
  pack? Or must a learner-wide profile over a shared graph be built? The plan (I5.2 to I5.20)
  assumes the first, and leaves the second for a later phase.
- [x] Q2 (from I4.1) CONT.31, CONT.21, CONT.24, CONT.18, GRAPH.16: existing format-1 packs
  break several of these. They have KPs without a worked example, items without a solution,
  `selfrated` items, multi-answer `choice`, KPs without key prerequisites, and
  `misconceptions` feedback. The project rule says old packs keep loading. Should the spec
  confirm, for format-1 packs only, the following? These violations are load warnings, not
  errors. `selfrated` and multi-answer items are not served, like CONT.35. A KP with no key
  prerequisites gives a plateau no remedial reviews, so REM.15 waits only on time and
  readiness. Is showing an authored misconception note beside the one solution allowed by
  CONT.18 and CONT.20, or dropped?
- [x] Q3 (from I5.2) GRAPH.32, GRAPH.34, PLACE.18, SPEED.13: GRAPH.32 partitions only a
  course's topics into modules, but foundations (GRAPH.34) are in the diagnostic's scope, where
  PLACE.18 spreads credit among the leaf topics of a module, and SPEED.13 counts a topic's
  module mates. Do topics outside the course belong to modules? I5.2 lets a format-2 topic
  outside the course name a `module` optionally (not required), and the plan treats one without
  a module as a module of its own, as format 1 does for every topic.
  Answer: yes, optionally. GRAPH.32 now partitions the graph's topics; course topics must name a
  module, outside topics may, and one with none is a module on its own (G-GRAPH.11; PLACE.18 and
  SPEED.13 say so). I5.2's behaviour matches.

- [x] Q4 (from I5.3) GRAPH.13, PLACE.9: "on a path between them" does not say whether the path
  follows link direction. I5.3's `topicDistance` uses the shortest directed path either way and
  gives no distance when neither topic is an ancestor of the other (siblings). Is that right, or
  do siblings (or any connected pair) have a distance?
  Answer: directed. GRAPH.13 now defines distance only between a topic and an ancestor, as the
  shortest chain of direct prerequisite links followed in their direction, the same either way
  round; siblings and other pairs have none, even if an undirected route joins them (G-GRAPH.7
  amended, glossary; PLACE.9 says ancestors and descendants at any distance). I5.3's behaviour
  matches.
- [x] Q5 (from I5.3) GRAPH.32: are module names graph-wide (two topics naming the same `module`
  share it, as I5.3's `moduleOf` assumes) or scoped per course?
  Answer: graph-wide. One name is one module across the graph, whatever courses its topics are in;
  a shared topic keeps its one module (GRAPH.32, G-GRAPH.11 amended, glossary; course-format.md
  module row says so). I5.3's behaviour matches.

- [x] Q6 (from I5.4) CONT.38: the runtime still serves format-1 selfrated and multi-answer
  items (removing them breaks the selfrate tests in core, desktop and web); `served()` exists
  and I5.16-I5.18 plan to drop them. Confirm that staging, or must they stop now?
  Answer: the staging is fine; CONT.38 is the end state, not a deadline. I5.16 (widened) makes the
  runtime stop serving them, with the core, desktop and web tests; I5.18 drops the selfrate UI.
- [x] Q7 (from I5.4) CONT.22: is the `text` kind (free answer matched against a list of accepted
  answers) an allowed format-2 format? I5.4 kept it.
  Answer: yes. A typed answer with no value is free response (CONT.22, CONT.26), matched against
  the author's list by CONT.26's rule. Case, punctuation and accents are set aside only where the
  author asks (a short way of listing variants); format 1 keeps its old case default (CONT.48,
  G-CONT.8, G-CONT.13). Code: I5.31 (widened).
- [x] Q8 (from I5.4) CONT.26: how strict is a "required form"? I5.4 compares the text with
  spaces removed and operator signs unified, so `x(x+2)` matches but `(x+2)x` does not unless
  listed.
  Answer: that strict. Only spacing and how an operator sign is typed are set aside, a written or
  left-out multiplication sign included (`x*(x+2)` matches `x(x+2)`); order, brackets and case
  count, and the value must also agree (CONT.26, G-CONT.8, tests). I5.4 matches; the left-out
  sign goes with I5.31 if not already so.
- [x] Q9 (from I5.4) CONT.25: format 1 still honours `shuffle: false` (right option fixed in
  place). Should format-1 packs ignore it?
  Answer: no, keep honouring it: CONT.25 (as amended in A1) keeps a format-1 question marked not
  to be reordered in its written order (G-CONT.13); format 2 has no such mark (CONT.36). Every
  other question gets one fixed order from its identity, not the seed: I5.31.
- [x] Q10 (from I5.4) CONT.27: stepped items need screens 2 (I5.17) to show part by part; until
  then the runtime serves a stepped item only when its KP has nothing else. Acceptable?
  Answer: yes as an interim only. The method has stepped questions as ordinary bank members
  picked uniformly (CONT.11, CONT.12, CONT.27); I5.17 (widened) ends the restriction.
- [x] Q11 (from A1 content) CONT.46: jm:math-academy-podcast-1 (2025-10) says projects become
  required units counting toward completion; the audit read this as planned (coding-project
  courses, unreleased per a 2026-02 source). Re-check whether required multisteps/projects are
  current; if so, CONT.46 and G-CONT.19 change.
  Answer: restored. The podcast describes required projects as a finished engine feature (units
  like topics, each must be passed, counted in completion and progress, nodes in the graph); the
  course using it being unreleased does not keep it out of a course-agnostic engine. A course may
  mark a multistep required (CONT.49); its prerequisites are its linked topics (CONT.50); served
  by CONT.35's rule plus an immediate offer when selection offers nothing (CONT.51); a failed one
  returns as a fresh run until passed (CONT.52). XP.26, XP.27, GRAPH.37 and the glossary count
  them; CONT.46 and G-CONT.19 now cover optional multisteps; gaps G-CONT.21-24. Code: I5.32
  (widened).
- [x] Q12 (from I5.6) SPEED.12, SPEED.13: one answer can land on several topics that have no
  record yet (the answered topic and neighbours it flows to). In what order are those records
  created, and does a starting prediction see records made or moved by the same answer? I5.6 chose:
  every new record starts from the state before the answer (overall accuracy read before it moves),
  then the answer applies to all; pinned by the test "SPEED.12 records created by one answer all
  start from the state before it".
  Answer: sources silent; I5.6's choice is the spec. SPEED.12 now states that every record created
  by one answer predicts from the state before it (neighbours and overall accuracy), then the
  answer moves all; gap G-SPEED.5 extended. Code: no change.

- [x] Q13 (from I5.7) FIRE.9, REP.16, FIRE.22: FIRE.9's test example (w(A, B) = 0.5, A at
  (3, 1, 0), B fails with q 0 at day 7) expects A at reps 2.5 and memory ~0.207, the undiscounted
  penalty. But at day 7 A's memory is 0.707, so A is not due, and REP.16 and FIRE.22 (A1 audit)
  discount early fails too: credit ~-0.293, reps ~2.707, memory ~0.414. Which is right? The code
  follows the statements (via `applyCredit`); the test checks only what both readings share.
  Answer: the statements are right, the example was stale (written before the A1 audit reversed the
  fail exemption of G-REP.7). The sources discount the size of any early repetition's raw credit,
  negative credit flowing up included, and the receiver's own memory decides (FIRE.22). FIRE.9 now
  says so and its example gives credit ≈ −0.293, `reps` ≈ 2.707, `memory` ≈ 0.414 (due at day 7),
  plus the full −0.5 at day 14; no gap changes. Code: no change; the FIRE.9 test should pin these
  values (I5.44).

- [x] Q14 (from I5.8) PLACE.13, CONT.12, LES.26: which questions may a diagnostic draw from the
  last KP's bank? CONT.12 draws "from the questions the rules of its area allow" and lists no
  placement rule, so read literally the diagnostic draws from the whole bank; but LES.26 puts
  diagnostic showings in the one history, and PLACE.41 gives the skip check LES.24's rule
  (never-asked first) explicitly. A learner can meet the diagnostic after questions of that bank
  were shown (a later diagnostic or one after skip checks). Does the diagnostic draw uniformly
  from the whole bank, or never-asked first like LES.24? I5.8 gives `diagnosticKp` (PLACE.13) and
  `pickQuestion` (never-asked first), but no diagnostic question picker until this is answered.
  Answer: never-asked first, then oldest shown, like LES.24. The sources say nothing about which
  instance a repeated diagnostic shows, but they change questions on a re-attempt (book p. 313),
  keep review questions different from the lesson's (book p. 464), want questions different every
  time (jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures) and allow a
  diagnostic retake any time (book p. 445–446); so the rule every other task uses applies, not a
  new one. PLACE.13 now states it with a test, LES.26 lists PLACE.13 and PLACE.41 as readers of the
  history (new skip-check-then-diagnostic test), CONT.12 lists them; G-PLACE.7 extended, decisions
  row updated. Code: I5.45.
- [ ] Q15 (from I5.9) XP.14, XP.15: can course exams, their retakes, practice tests and multisteps
  be blown off, and do they extend or end a penalty run? XP.14 and XP.15 name only "lesson
  attempt, review or quiz", while XP.10 reaches every assessment through QUIZ.51 and CONT.47
  prices a multistep as a quiz. I5.9 treats all of them as quizzes (blown off possible; they
  extend or end runs).
- [ ] Q16 (from I5.9) XP.25: the test text says a learner who began on a Monday 3 days ago with
  90 XP has pace 30, but Monday 3 days ago makes today Thursday (4 weekdays, pace 22.5). Which is
  meant? I5.9's test uses Monday to Wednesday (pace 30).
- [ ] Q17 (from I5.9) XP.25, XP.26: what is the pace span for a learner with no finished task yet?
  I5.9 uses today alone (pace 0, no completion estimate).
- [ ] Q18 (from I5.9) XP.29, XP.30, XP.32: is a week's league membership fixed when the week starts
  or decided at settlement? It matters for a learner who opts out or back in mid-week.
  `settleLeague` takes the member list it is given, so the answer only changes who builds it.
  Also (from I5.9, no answer needed unless the spec disagrees): `Day` is counted from 1970-01-01
  UTC with the local offset as an argument in days; `spec/record-format.md` should say so when the
  runtime adopts the XP module (I5.15).
- [ ] Q19 (from R1 review) SPEED.12, SPEED.17: `topicSpeed()` creates a topic's speed record
  lazily, and `flow.h SpeedOf` fixes the order it asks for speeds, so a flow's results could depend
  on which record is created first. Must a flow read every speed from the state before the event
  (as `countAnswer` does for starts)?
  R1 spec reviewer's reading of Q15-Q18 (to check against the sources, not to copy): Q15 follows from XP.10 and
  CONT.47 (all assessments and multisteps can be blown off and extend or end runs; see R1.9);
  Q16: the statement is right and the test text is wrong (Monday to Wednesday, pace 30); Q17
  follows from XP.25 "at least 1" and XP.26 (today alone, pace 0, no estimate); Q18: XP.30's
  "each week" fixes members at the week's start, and mid-week opt-out/opt-in needs a small gap.

## Owner

Nothing here needs the owner. The A1 fidelity audit of all twelve areas is complete (the sources
decided every point): `spec/method/decisions.md` and the gap texts in each area file give the
sourced reason for every gap kept, changed, reversed or restored, and the "A1 audit" lines in the
Log below list what each area restored and which I tasks (I5.30-I5.41, plus widened ones) build
it. A1.facts specced timed fact practice (`spec/method/facts.md`, I5.42). A1.skip specced
the "I already know this" skip check (PLACE.40-47, XP.34, I5.43). The review-storm concern
(REP.20, QUIZ.33, REV.27), the steeper speed curve (SPEED.3) and lucky-guess skip passes
(PLACE.40, PLACE.44: full credit, offered on re-attempts) go to the I5.20 simulation.

Note for when course work opens:
From I5.1: `courses/math-6-en` (dividing-fractions) now warns "at least 10 items" per KP (it has 8; LES.4, CONT.13).
  The factory may not write course content, so it was left as is: add 2 items per KP (or change `tools/lessons/dividing_fractions.py`, `KINDS` and the 9s in `_pick`) when course work opens.

## Log

- 2026-12-01 Set up the clean-room process. Prior work committed in be87988 and frozen.
- 2026-12-01 S1.1 book indexed (chapters and sections with page ranges; page-marker note) in sources.md.
- 2026-12-01 S1.2 188 justinmath.com posts fetched and listed with areas. Key: jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures, jm:the-math-academy-way-faq, jm:how-math-academy-creates-its-knowledge-graph. 17 posts are book-draft chapters: cite the book first. Thin on placement, selection, reviews. Factory set up (bin/factory, cleanroom/factory.md).
- 2026-12-01 S1.3 sources mapped to the 12 areas in sources.md ("Sources by area", primaries marked). Thin: lessons pass rule, reviews content, selection algorithm, quiz numbers, placement stopping, speed estimate, XP thresholds. The FAQ post (2026-10) supersedes book pp. 397-468.
- 2026-12-01 S2.graph S2.lessons S2.repetition notes written (git-ignored). Lessons: pass rule is 2 correct within at most 5 questions per knowledge point (jm:math-academy-podcast-4-part-2, FAQ post); retry after a delay; remediation after a second failure with no progress. Repetition: update formula only in the 2023 post (book p. 374 blank in the text copy); interval(repNum), due threshold, rawDelta size and initial state are gaps. Graph: weight combination from knowledge-point links and the explicit-weight distance are gaps. To fix in S3.cross: sources.md summary of book pp. 278-280 says lessons interleave, but the book says they are blocked; sources.md dates the book 2024 but the title page says updated 2026-08-13.
- 2026-12-01 S2.fire S2.selection S2.reviews notes written (git-ignored); sources.md area mappings corrected (fire, selection, reviews). Fire: credit down on pass, penalty up on fail, many layers, scaled by weight; learning speed below 1 turns off incoming credit (book pp. 263-264); gaps: weight combination along/across paths, penalty size, early-credit discount shape, per-task vs per-answer flow. Selection: compression order (cover due reviews, fend off upcoming, climb evenly), a lesson at least ~25% of the time and forced every ~3 reviews; no scoring algorithm, horizon or thresholds given. Reviews: 3-5 questions (~4), adaptive, from the lesson bank, mixed knowledge points, answer order matters (book pp. 413-414); gaps: exact pass and early-stop rule, retry after failed review.
- 2026-12-01 S2.quizzes S2.placement S2.speed notes written (git-ignored); sources.md mappings for the three areas corrected. Quizzes: all learned topics, one per question, timed, closed book, no hints, unanswered = wrong, aim ~80-85%, each miss triggers a review, low score earns a retake; gaps: trigger, length, time limit, topic choice, retake threshold, schedule effect. Placement: 20-60 questions, per-topic +/- balance (right raises topic and prerequisites, wrong lowers topic and post-requisites), positive balance becomes repetitions, ask where least sure (FAQ post); gaps: question choice formula, stopping rule, propagation amounts. Speed: per-topic ratio of learner ability (recency-weighted accuracy spread through the graph; quiz and non-quiz averaged) to topic difficulty, scales credit, below 1 no implicit credit, timing never used; gaps: accuracy-to-speed formula, recency weights, bounds; topic difficulty needs many learners, default neutral.
- 2026-12-01 S2.remediation S2.xp S2.content notes written (git-ignored); sources.md area lists extended for all three. Remediation: failed lesson pauses that path, retry ~1 day later with new questions (targets 95% first try, 99% within two); second failure with no progress brings remedial reviews on the key prerequisites of the stuck knowledge point, a failed remedial review brings that prerequisite's lesson; credit removed slowly when evidence is strong, fast for barely-credited placement topics; never lower the bar (no hints, no re-explanation); gaps: retry delay, third+ failures, KP with no key prerequisites, repeated failed reviews, quiz retake threshold. XP: 1 XP ~ 1 focused minute, fixed per task, six award levels (bonus to negative), penalties only for a pattern of rushing/guessing with a newcomer ramp (later podcast), pace = XP per weekday (baseline 40), progress counts lessons not XP; gaps: XP per task type, award thresholds, rushing detection, default daily goal, pace window. Content: lesson = intro + usually 3-4 KPs of rising difficulty, each a worked example and 2-5 adaptive questions from a pool of 10+ with full solutions (reviews draw from the same pool), 1-2 minute problems, solution shown after every answer, formats multiple choice / free response / dynamic select; gaps: pool size and picking, dynamic-select scoring, format choice, free-response equivalence; several spec/lesson-style.md rules (>=6 items, 5 options) are not in the sources. Phase 2 complete.
- 2026-12-01 S3.graph S3.lessons S3.repetition specs written (GRAPH.1-36, LES.1-25, REP.1-26; 31 gap rows in decisions.md). Lessons: KP passes at 2nd correct, fails at 4th wrong, any KP fail fails the lesson, no partial credit. Repetition: reps/memory/last per topic, interval ladder 1/7/14/30/60 days then doubling, due at memory <= 0.5. Departures worth the owner's skim: G-REP.7 (early-pass discount applies to passes only, the source discounts both), G-REP.2 (ladder from an informal reply), G-GRAPH.1 (key prerequisites must be ancestors), G-LES.7 (resume unfinished attempt). Cross-area doubts added to S3.cross.
- 2026-12-01 S3.fire S3.selection S3.reviews specs written (FIRE.1-27, SEL.1-25, REV.1-27; 29 gap rows, 60 total). Fire: derived weight = explicit pair weight else strongest path product (G-FIRE.1), implicit raw credit = W x source raw credit, speed < 1 blocks incoming credit only, flow never creates a schedule. Selection: menu of up to 3 lessons and 3 reviews, greedy cover of due topics by knock-out, lesson forced after 3 reviews during a backlog, 24 h prerequisite throttle and 24 h wait after a failed review. Reviews: 3-5 questions, pass = 3 correct with the last two correct, stop when settled, q = fraction right. Owner skim: G-FIRE.1, G-SEL.1, G-SEL.6, G-REV.1. Doubts added to S3.cross.
- 2026-12-01 S3.quizzes S3.placement S3.speed specs written (QUIZ.1-36, PLACE.1-34, SPEED.1-25; 43 gap rows, 103 total). Quizzes: due after 100 XP outside quizzes with >= 5 eligible topics, 10 questions one per topic, one clock at 90 s/question calibrated 60-120 s toward 80-85%, pass 0.8 else one retake; each answer is a repetition event. Placement: minimal-cover pool, ask the least-settled topic, stop when nothing can inform a topic at 0, balance >= 1 placed, (0,1) conditional, reps = balance; conditional credit lost on any failure at or above it, firm at first passed review or right quiz answer. Speed: per topic, max(0.5, accuracy/0.8), accuracy = mean of quiz and practice running averages spread by W, default 1, difficulty neutral. Owner skim: G-QUIZ.1, G-QUIZ.5, G-PLACE.4-6, G-PLACE.9, G-SPEED.1, G-SPEED.7. Doubts added to S3.cross.
- 2026-12-01 S3.remediation S3.xp S3.content specs written (REM.1-28, XP.1-28, CONT.1-34; 34 gap rows, 137 total). Remediation: failed lesson waits 24 h, plateau = reach not above the previous attempt, then remedial reviews on scheduled key prerequisites; failed remedial review strips that topic's credit and brings its lesson back; no attempt cap. XP: lesson 4/KP, review 4, quiz 1.5/question, diagnostic 1/question; bands 1.5/1/0.75/0.25/0 from pass and wrong count; rushed = wrong under 15 s, 3 in a failed task = penalty -10 then -20 with newcomer ramp; goal 40/day. Content: banks >= 10 (warning below), seeded random pick, one solution per question, stepped questions = one answer, free response by value or sample points. Phase 3 area specs complete. Owner skim: G-REM.6, G-REM.7, G-XP.1, G-XP.4, G-XP.6, G-XP.11, G-CONT.8, G-CONT.9. Doubts added to S3.cross.
- 2026-12-01 S3.cross spec made consistent: spec/method/glossary.md added (placement "reach" renamed "span"); all carry-over doubts resolved in place (new LES.26 shared question history, SEL.26 menu slots for diagnostic/quiz/remedial tasks, CONT.35 no multistep tasks; G-REV.8 retired; new gaps G-LES.9, G-SEL.12, G-CONT.12); all waits 24 h; "Contract needs" list for record/course format and spec/lesson-style.md fixes in spec/method/README.md (for I4.1). Owner skim items under Owner. Doubts for I: FIRE.18 flips often at speed ~1, post-diagnostic review backlog, LES.26 needs record support.
- 2026-12-01 I4.1 gap analysis in cleanroom/gap-analysis.md (5999d1f): graph, lessons, content change; repetition, fire, selection, reviews, quizzes, placement, speed (new), remediation, xp rewrite; runtime shell keeps. Contract changes: course format 2, record version 2 (v1 replays), screens version 2, lesson-style fixes. 20 Phase 5 tasks (I5.1-I5.20: new pure modules beside the old, then one reducer, switch-over, removal, simulation). Q1 (one profile per course vs shared graph) and Q2 (format-1 packs: warnings vs errors, unserved items) filed for the spec agent.
- 2026-12-01 Q1 Q2 answered. Q1: one profile per graph, separate graphs share no state and never credit each other; "earlier courses" = earlier courses of the same graph; an unstudied graph keeps its schedules and offers nothing (REP.7, GRAPH.2, FIRE.17, SEL.8, QUIZ.10, glossary; G-REP.11). Plan I5.2-I5.20 stands. Q2: format-1 packs load with warnings (CONT.36-40): missing example/solution tolerated, selfrated and multi-answer items never served, no key prerequisites = no remedial reviews (REM.15 waits on time and readiness), misconception notes dropped; a KP with nothing servable still fails (G-CONT.13-16). Doubts for I: check whether any real format-1 pack has a KP with only selfrated/multi-answer items (would stop loading); one-course packs leave GRAPH.33's mastery floor without lower-course topics.
- 2026-12-01 I5.1 spec/lesson-style.md matches the method (2-5 KPs, >= 10 items, diagrams allowed, KP bank served at random to lessons/reviews/quizzes, new 5.8 last-KP items work as diagnostic questions); validate.cpp style warnings moved to 2-5 KPs and 10 items, with a limits test. The agent's edit to courses/math-6-en was reverted (no course production); the warning is noted for the owner. spec/method/README.md marks the lesson-style contradictions resolved.
- 2026-12-01 I5.2 course format 2 and graph validation (f23e6aa): format 2 lists only course topics (others are floor or foundations), modules required, no weight = no explicit weight; new weight-reversed check (GRAPH.29) and validateCourse (GRAPH.16, 31, 33, 35), errors in format 2, warnings in format 1 (CONT.36, CONT.39). Goldens unchanged. Q3 filed (modules for topics outside the course).
- 2026-12-01 Q3 answered: modules partition the whole graph; course topics must name one, outside topics (foundations) may, none = a module of its own with no mates (GRAPH.32, G-GRAPH.11 amended, PLACE.18, SPEED.13, glossary; course-format.md module row says so). I5.2 code already matches. Open doubt: a topic shared by two courses of one graph has one module, not one per course.
- 2026-12-01 I5.3 graph queries and effective weights (a85e373): learnedTopics (GRAPH.12, 33), isReady, knowledgeFrontier, topicDistance, topicKeyPrerequisites, moduleOf/isLeaf (GRAPH.32, Q3), courseFoundations (GRAPH.34), effectiveWeights W with explicit weights pinned and no cutoff (FIRE.6-8); 10 tests in tests/core/method_graph_tests.cpp on real format-2 packs; old closure untouched, goldens unchanged. Doubts filed as Q4 (GRAPH.13 direction) and Q5 (module name scope); frontier restriction to course scope left to selection (I5.13).
- 2026-12-01 Q4 Q5 answered: distance exists only between a topic and its ancestor, along directed prerequisite links, none for siblings (GRAPH.13, G-GRAPH.7, PLACE.9 "however far away"); module names are graph-wide, a shared topic has one module (GRAPH.32, G-GRAPH.11, course-format.md module row). I5.3 code already matches; no code change.
- 2026-12-01 I5.4 content formats (991a3c3): single-answer choice, exact numbers (fractions), new `expression` (12 sample points, optional forms) and `stepped` kinds, `served()`; format-2 errors for CONT.31/24/21/26/27, format-1 warnings (CONT.37-40); misconception notes no longer shown or recorded (CONT.40, may be revisited by A1); goldens unchanged. Q6-Q10 filed; A1 tracker added from the owner's factory.md.
- 2026-12-01 A1 audit xp (committed separately, recovered from an interrupted job): daily goal setting (XP.24), weekly leagues XP.29-33 restored, G-XP.7/9/10/13 kept with sourced reasons; I5.9 widened, I5.30 filed.
- 2026-12-01 A1 audit content: multisteps restored (CONT.30/35/43-47, G-CONT.12/18-20), wrong-answer notes (CONT.41, G-CONT.5/16), select questions (CONT.42, G-CONT.17), fixed option order per question (CONT.25, G-CONT.7), typed short answers (CONT.26), format-1 tolerance (CONT.48); SPEED.7, PLACE.28/30 touched; other G-CONT rows kept with reasons. I5.31, I5.32 filed; Q11 filed. Doubts: multistep 80% pass and 1.5 XP/question borrowed from quizzes; next multistep can be due at once after a long-waiting one; I5.31 must reconcile `text` caseSensitive/normalize with CONT.26 (see Q7, Q8).
- 2026-12-01 A1 audit graph: restored course sequences and promotion (GRAPH.37-38; FAQ, book pp. 409/451, podcast 4-1), holistic mode (GRAPH.39-40; book p. 457, FAQ) with PLACE.31 widened, core marks closed over all ancestors plus a balance warning (GRAPH.35, GRAPH.41, GRAPH.30); G-GRAPH.12 changed, G-GRAPH.14-16 added, G-GRAPH.1-11/13 kept with sourced reasons; glossary and README contract needs updated. I5.33, I5.34 filed. Test-prep mode (G-SEL.11) left for the selection audit; GRAPH.37 only refers to it.
- 2026-12-01 Q6-Q11 answered: Q6 staging kept, I5.16 stops format-1 selfrated/multi-answer; Q7 `text` kind allowed in format 2, case/punctuation ignored only where the author asks (CONT.26, CONT.48); Q8 required form = spacing and sign spelling only, explicit or implied multiplication equal; Q9 format 1 keeps `shuffle: false`; Q10 interim only, I5.17 ends it; Q11 reversed under the fidelity rule: required multisteps restored (CONT.49-52, G-CONT.21-24, XP.26-27, GRAPH.37), I5.32 widened.
- 2026-12-01 A1 audit lessons: reference mode (LES.27, G-LES.10) and content flags (LES.28, G-LES.11) restored; LES.7-9 widened (untimed, solution stays, look-back to intro, earlier KPs, answered solutions, prerequisites); G-LES.1-9 kept with sourced reasons; CONT.20/44, REV.10 aligned; I5.35 filed.
- 2026-12-01 A1 audit repetition: early discount covers fails (REP.15-16, G-REP.7 changed); reviews across graphs (REP.7, SEL.8, REV.21, FIRE.22; G-REP.11 reversed); mastery shading restored (REP.27, G-REP.10); REP.13 adds remedial and multistep events; G-REP.1-6/8/9 kept with sourced reasons. I5.5 widened, I5.36 filed.
- 2026-12-01 A1 audit fire: knock-outs need W = 1 and partial credit leaves a due topic due (FIRE.25, new FIRE.28, G-FIRE.8; book p. 413); FIRE.10 covers every REP.13 event (G-FIRE.5 widened); G-FIRE.1-7 kept; SEL.10/11/16 tests and REP.20 aligned; I5.7, I5.13 widened
- 2026-12-01 A1 audit selection: gravity (SEL.27-28, G-SEL.11 reversed), test-prep mode (SEL.29-30, G-SEL.13), review period before final exams (SEL.31, G-SEL.14, inactive until quizzes audit), non-interference by module/confusion marks over 3 days (SEL.24, G-SEL.10 changed); SEL.14/17/18/22/23/25 widened, GRAPH.37 holds; G-SEL.1-9/12 kept with sourced reasons. I5.37 filed.
- 2026-12-01 A1 audit reviews: early reviews of test-prep mode and the review period made a third review kind under the same rules (REV.2-4, REV.21, REV.24; G-REV.6-7 widened; glossary, XP.6 aligned); G-REV.1-5/9-11 kept with sourced reasons; no source mixes confusable topics inside a review. I5.37 widened.
- 2026-12-02 A1 audit quizzes: course exams (QUIZ.39-46, G-QUIZ.15-17; midterms at progress markers, optional final after a reviews-only period, pass 0.9, retakes) and SAT-style practice tests (QUIZ.47-50, G-QUIZ.18) restored, SEL.31 active (G-SEL.14); quizzes draw from every graph (QUIZ.10, G-QUIZ.6) spread across modules (QUIZ.37); confusion marks unused (QUIZ.38, G-QUIZ.14); assessments defined (QUIZ.51) and SEL.1, REV.27, REP.13, SPEED.7, FIRE.10, XP.7/10/23/27, glossary, README aligned; G-QUIZ.1-5/7-13 kept. I5.12 widened, I5.38 filed.
- 2026-12-02 A1 audit placement: learner-triggered refresher diagnostic averaged into the profile (PLACE.36-37, G-PLACE.2 reversed, G-PLACE.19) and clean slate (PLACE.38, G-PLACE.20; book p. 441); suspect answers re-assessed (PLACE.35, G-PLACE.18 reversed; book p. 376); supplemental exams replay quiz and exam answers too (G-PLACE.17 changed); first diagnostic after a clean slate, not on promotion (G-PLACE.1 changed); placement shown as progress (PLACE.39); PLACE.4/10-12/21/24/29/34 widened; G-PLACE.3-16 kept. GRAPH.12, REP.5, REM.21, XP.27, glossary aligned. I5.39 filed.
- 2026-12-02 A1 audit speed: speed = odds(accuracy)/odds(0.8) within 0.5..2 (SPEED.3/14/16; G-SPEED.1, 7 changed; book p. 263 2x example); topic difficulty restored as an optional pooled figure in the pack (SPEED.15/17/21, G-SPEED.6 reversed); overall accuracy (SPEED.27, G-SPEED.13) and learning efficiency display (SPEED.26, G-SPEED.12) added; throttle loosening stays a plan only (SPEED.19, G-SPEED.11); G-SPEED.2-4/8-11 kept. I5.6 widened, I5.40 filed. Owner list: stale placement entry fixed.
- 2026-12-02 A1 audit remediation: remedial reviews served at once, never held by REV.23's 24-hour wait (REM.13, G-REM.8 changed, REV.23/G-REV.5 aligned); task history for learners and adults to read the misuse signs (REM.29, G-REM.10) and authors' content report at topic/KP/question level (REM.30, G-REM.11) restored; G-REM.1-7 and 9 kept; glossary plateau wording fixed. I5.11 widened, I5.41 filed. A1 area audit complete (A1.facts remains); Owner section summarised.
- 2026-12-02 A1.facts: timed fact practice specced as new area `facts` (FACT.1-24, G-FACT.1-14): per-topic fact sets, timed askings (5 s default), misses re-asked spaced until right, one schedule per fact under REP rules, review-before-introducing drills as one added task, 1 XP, no topic effects; SAT rapid-fire practice runs as fact drills (G-FACT.3); CONT.34 reconciled, LES.7, SEL.1, REM.29, PLACE.38, SPEED.7, XP.15, REP.13 aligned; 6 jm sources added; I5.42 and A1.skip filed.
- 2026-12-02 A1.skip: "I already know this" skip check specced (PLACE.40-47, XP.34, G-PLACE.21-25, G-XP.16; book p. 447, FAQ, 2024-09 post): offered on every menu lesson, up to 2 last-KP questions, both right gives placed diagnostic credit at balance 1 with no flow, first wrong answer ends it and starts the lesson; CONT.34 reconciled; coding questions stay out (G-CONT.25: no source says how code answers are judged). LES.9, LES.26, REP.5, SEL.7, SEL.19, SPEED.7, REM.29 updated. I5.43 filed. A1 audit queue empty.
- 2026-12-02 I5.5 pure `schedule` module (schedule.h/.cpp, 28 tests named by REP.1-27 and PLACE.22): interval, memory, due, raw credit, early discount (fails too), overdue decay, applyCredit for W-weighted flow, lesson and placed start states, profile progress (REP.27); no runtime change, goldens untouched. Left to later tasks: REP.7 (I5.13/I5.36), REP.11 knock-out (I5.7/I5.13), event sources REP.13 (I5.14/I5.32), schedule deletion REP.5 (I5.10/I5.11), speed values (I5.6), FIRE.18/FIRE.28 caps (I5.7). Unspecced guard: an event dated before `last` counts as 0 days. 366ad12.
- 2026-12-02 I5.6 pure `speed` module (speed.h/.cpp, 27 tests named by SPEED.1-22, SPEED.27): assessment and practice accuracies (mean = topic accuracy), answer sources per SPEED.7, step 0.1 x W flow to neighbours, neighbourhood prior with overall-accuracy fallback, speed = odds(a)/odds(0.8) x difficulty slowdown within 0.5..2; no runtime change, goldens unchanged; Q12 filed (record creation order). c78bd88
- 2026-12-02 Q12 answered: records created by one answer all predict from the state before it, then the answer moves them all (SPEED.12 sentence and test, G-SPEED.5 extended, decisions row; sources silent, book p. 302, 371 call the start a prediction from what is known); confirms I5.6, no code change
- 2026-12-02 I5.7 pure `flow` module (flow.h/.cpp, 27 tests named by FIRE.1-26, FIRE.28): applySourceEvent applies the source event then implicit credit/penalty through W, passes through unscheduled topics, speed < 1 blocks credit not penalties, partial credit caps a due topic's memory at 0.5, knock-outs reported; FIRE.27 left to I5.20; goldens unchanged; Q13 filed (FIRE.9 example vs early-fail discount) (bcc81a0)
- 2026-12-02 Q13 answered: implicit penalties to a not-yet-due topic take its early discount (REP.16, FIRE.22; book p. 373 discounts any early rawDelta); FIRE.9 sentence added and example corrected (≈ −0.293, reps ≈ 2.707, memory ≈ 0.414); no gap change; I5.44 filed to pin the FIRE.9 test
- 2026-12-02 I5.8 pure `taskrun` module (taskrun.h/.cpp, 32 tests named by LES.10-26, REV.6-19, QUIZ.15, PLACE.13, CONT.12, CONT.25): lesson attempt replay with reach, further progress and the pass event (q = right/asked), review pass/fail machine and event, one shared question history with never-asked-first then oldest-shown picking, review/quiz/diagnostic KP choice, per-question option order; no runtime change, goldens unchanged; Q14 filed (diagnostic question draw) (58dbead)
- 2026-12-02 Q14 answered: a diagnostic picks from the last KP by LES.24's rule (never-asked first, then oldest shown, seeded among those allowed), not uniformly from the bank; PLACE.13, LES.26, CONT.12 updated, G-PLACE.7 extended (sources silent on repeat diagnostics; book p. 313, 464, 445-446, jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures); I5.45 filed (diagnostic question picker)
- 2026-12-02 I5.9 pure `xp` module (xp.h/.cpp, 28 tests named by XP.3-32): nominal XP, bands, rushed and blown-off, penalty runs and ramp with full penalty, diagnostic and fact-drill XP, day/clock XP by local day, daily goal setting (XP.24), pace, completion estimate, progress, weekly leagues and settlement; no runtime change, goldens unchanged; runtime-level XP.12/18/21/33 and XP.27 display left to I5.14-I5.17; Q15-Q18 filed. b982cbf
- 2026-12-02 R1 review (recurring 24h job): code and spec reviewed; no dangling ids, 271 of 447 ids still unbuilt (the queue). Filed R1.1-R1.12 and Q19; R1.2 done (I5.10 narrowed to the first diagnostic, replay and PLACE.31-38 left to I5.39). R1.1 done in 92da2b3: one `reachedTopics` W-reach helper in graph.h for flow and speed, one `DUE_MEMORY` in schedule.h, shared `tests/core/method_support.h`, `bin/golden` keeps the old file if a run fails; no value changes (golden unchanged), bin/ci green.
