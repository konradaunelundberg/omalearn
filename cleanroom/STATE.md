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

## R1 Review (recurring job, 2026-12-02)

The 24h "simpler, cleaner, more effective" review (one code reviewer, one spec reviewer). The
mechanical check found no dangling statement or gap ids, every statement has a test line in its
area file, and every gap has one decisions row. Not yet named in `tests/` or `core/`: 271 of 447
ids, which is the queue still to build (SEL, REM, QUIZ, PLACE, FACT almost wholly). Q items and
A1 still come first; these go before the next I5 task they name, otherwise in this order.

- [x] **R1.3** (I, tools) `tools/cleanroom/check` gains: every statement or gap id cited in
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
- [x] **R1.10** (S) Spec tidying: G-XP.5 is cited by no statement (add it to the re-attempt and
  retake XP statement, XP.4-7); glossary "post-requisite" cites GRAPH.8 and "waiting lesson" cites
  REM.4, neither of which uses the term; glossary "local day" says "for XP display" but XP.22,
  XP.25, XP.31 compute with it; area term lists that repeat the glossary (`speed.md`) drop the
  repeats or the glossary points to them.
- [ ] **R1.11** (S) Gap texts that carry audit history: G-CONT.19 still argues required projects
  are unreleased while CONT.49-52 specify them; restate it as the current choice only (optional
  multisteps, 80% pass, no retake or remedial review) and move the history to the decisions "Why"
  column. Same pass over other "(A1 audit: ...)" asides (G-QUIZ.18, G-REP.10). No rule changes.
- [x] **R1.12** (S) `spec/method/README.md`: say that statements are ordered by subject and new ids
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


## Phase 2: Notes (one task per area, any order)


## Phase 3: Method spec (one per area, after its notes)


## Phase 4: Gap analysis (I)


## Phase 5: Implementation (I; filled in by I4.1)

Each task: conformance tests first (from the spec), then code, `bin/ci` green, `bin/golden` only
for intended changes.

The plan comes from `cleanroom/gap-analysis.md`. I5.2 to I5.13 build the new rules as pure
modules beside the old ones, with no runtime change, so goldens stay put. I5.14 to I5.18
switch the record, the runtime and the front ends over to them. I5.19 removes the old models,
and I5.20 is the simulation.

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

- [ ] **I5.46** XP after Q15/Q17 (XP.9, XP.10, XP.14, XP.15, XP.25): "graded task" covers every
  assessment and multistep; a practice test below 0.8 counts as failed for XP.14; a question left
  unanswered at the time limit is never rushed; skip checks, diagnostics and fact drills neither
  extend nor end a penalty run; the pace span starts at the first finished task of any kind. Check
  the xp module against each, fix what differs, add the new XP.14/XP.15/XP.25 test lines as tests.
- [ ] **I5.47** One speed state per task (Q19; SPEED.12, FIRE.22, G-SPEED.5): every speed a task's
  direct event and its flow read comes from the accuracies once the task's answers are counted;
  records created by those reads never feed each other's start. Snapshot the needed speeds before
  applying the events, then create missing records; add the SPEED.12 order test (B 0.6, C 0.8 in
  either read order).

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
- [x] Q15 (from I5.9) XP.14, XP.15: can course exams, their retakes, practice tests and multisteps
  be blown off, and do they extend or end a penalty run? XP.14 and XP.15 name only "lesson
  attempt, review or quiz", while XP.10 reaches every assessment through QUIZ.51 and CONT.47
  prices a multistep as a quiz. I5.9 treats all of them as quizzes (blown off possible; they
  extend or end runs).
  Answer: yes, all of them. The book's penalty is for blowing off any task, no kind exempt. New
  term "graded task" (lesson attempt, review, any assessment, multistep) used by XP.9, XP.10,
  XP.14, XP.15; XP.14 adds: a practice test counts as failed below 0.8, and a question left
  unanswered at the time limit is never rushed; XP.15 adds skip checks to what neither extends
  nor ends a run. "Task" now also lists multistep, skip check and fact drill. G-XP.6 extended
  (row updated). Code: I5.9 is right as described; check two points and fix if not: practice
  test below 0.8 counts as failed for XP.14, and unanswered timed-out questions are not rushed;
  a skip check must not end a run.
- [x] Q16 (from I5.9) XP.25: the test text says a learner who began on a Monday 3 days ago with
  90 XP has pace 30, but Monday 3 days ago makes today Thursday (4 weekdays, pace 22.5). Which is
  meant? I5.9's test uses Monday to Wednesday (pace 30).
  Answer: the statement is right, the test text was wrong. XP.25 test rewritten: first task on
  Monday, 90 XP, pace 30 on Wednesday and 22.5 on Thursday; Saturday/Sunday case made explicit.
  Code: no change (I5.9's Monday-Wednesday test matches).
- [x] Q17 (from I5.9) XP.25, XP.26: what is the pace span for a learner with no finished task yet?
  I5.9 uses today alone (pace 0, no completion estimate).
  Answer: today alone, pace 0, no estimate; now said in XP.25 with a test line. G-XP.12 extended
  (row updated). Code: no change for this case. Note: "first finished task" now covers every
  task kind, multisteps, skip checks and fact drills included; check I5.9 does too.
- [x] Q18 (from I5.9) XP.29, XP.30, XP.32: is a week's league membership fixed when the week starts
  or decided at settlement? It matters for a learner who opts out or back in mid-week.
  `settleLeague` takes the member list it is given, so the answer only changes who builds it.
  Also (from I5.9, no answer needed unless the spec disagrees): `Day` is counted from 1970-01-01
  UTC with the local offset as an argument in days; `spec/record-format.md` should say so when the
  runtime adopts the XP module (I5.15).
  Answer: decided when used, not fixed at the week's start (the sources move learners by where
  they end the week and let them opt out at will). XP.30 now says: the league holds whoever of
  the tier takes part at the moment; opting out mid-week leaves it at once, opting in joins the
  current week with the whole week XP; settlement uses those taking part when it settles. Test
  lines added; G-XP.15 extended (row updated). Code: no change in `settleLeague`; I5.15 builds
  the member list from the learners taking part at settlement. `Day`: the method spec only needs
  local calendar days and Monday-Sunday weeks, so it says nothing on the encoding; I5.15 should
  document it in spec/record-format.md as planned (1970-01-01 was a Thursday, mind weekday
  arithmetic; a whole-day offset cannot express zones like UTC+5:30, so derive the local day
  from a minute offset if the runtime has one).
- [x] Q19 (from R1 review) SPEED.12, SPEED.17: `topicSpeed()` creates a topic's speed record
  lazily, and `flow.h SpeedOf` fixes the order it asks for speeds, so a flow's results could depend
  on which record is created first. Must a flow read every speed from the state before the event
  (as `countAnswer` does for starts)?
  Answer: yes. Sources silent (book p. 302, 371 only call the start a prediction from what is
  known); the Q12 rule extends. SPEED.12 now says every speed read for one task's repetition
  events, direct and implicit, comes from one state (accuracies once the task's answers are
  counted, SPEED.18), and a record created by one read never feeds another read's prediction; new
  SPEED.12 test (B, C read in either order give 0.6 and 0.8). FIRE.22 points to it; G-SPEED.5 and
  its decisions row extended. SPEED.17 unchanged. Code: change needed unless it already snapshots:
  before a task's events are applied, take the speed (or the starting prediction) of every topic the
  direct event and its flow will need from the accuracy state after the answers are counted, then
  create the missing records; add the SPEED.12 order test (both read orders equal).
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
- 2026-12-02 Q15-Q18 answered (xp): every assessment and multistep can be blown off and extends or ends runs ("graded task"; practice test failed below 0.8; unanswered timed-out questions never rushed; skip checks outside runs); XP.25 test fixed (Mon-Wed pace 30); no finished task gives today alone, pace 0; league membership is decided when used (opt in/out mid-week), G-XP.6/12/15 extended. Code: I5.46 filed; Day encoding left to I5.15.
- 2026-12-02 Q19 answered (speed): all speeds one task's events read come from one state (accuracies after its answers), lazily created records never feed each other (SPEED.12 sentence and test, FIRE.22, G-SPEED.5 extended; sources silent, Q12 rule extended). Code: I5.47 filed.
- 2026-12-02 R1.10, R1.12 (spec, 3e24ffb): G-XP.5 cited by XP.5 and XP.7 (re-checked: sources still silent on re-attempt XP); glossary is now the one place terms are defined (13 area term lists replaced by a pointer; graded task, finished, answer time, tier, alpha, odds, week moved in; post-requisite cites GRAPH.11/13, waiting lesson REM.7/15/17, local day/week covers XP.22-31); README says statements are ordered by subject. No rule changes. Note for R1.9: "week" is defined only in the glossary, and its "task" entry lists skip check.
- 2026-12-02 R1.3 (tools, ad7821e): `tools/cleanroom/check` now also fails on undefined cited ids (range ends included) in spec/, STATE.md, core/, tests/, apps/; uncited or unretired gaps; gaps without exactly one decisions row; statements without a test line; method TEST_CASEs naming no id; source citations in code. All pass; info lines list ids not yet named in tests per area (e.g. SEL 31/31, REM 30/30, FACT 24/24 unbuilt).
