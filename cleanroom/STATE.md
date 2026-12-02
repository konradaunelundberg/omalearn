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

- [x] **I5.18** (Q43: stepped parts on `quiz-question` and `placement-question` render with no right/wrong marks, CONT.27, G-CONT.27.) (I5.17 leftovers: desktop and web still offer "Don't know" on lesson, review and quiz questions (now an `issue`); no `openLesson` button (REV.10), no stepped part-by-part rendering, no summary band/blownOff, no status goal, pace, completion, progress, and no UTC offset passed to `status`/`replay`; the web quiz timer still sends `{dontKnow}` at the deadline (send a deadline input instead). I5.16a leftovers: web `taskLabel` and i18n
  still handle `start` and `mixWith`; I5.16b: desktop `MenuPage.qml` still labels `practice` and `mixWith`, which the runtime no longer sends. Q35: once no front end sends it, `begin({kind: "start"})`
  throws. Q38: `status()` drops `calibration` and `prediction`, with their displays. Q41: no "I don't know" button outside the diagnostic. I5.16c: dead selfrate/second-opinion UI: `SelfrateCard.qml`, `QuestionCard.qml` selfrated branch, `FeedbackCard.qml`, `claude/opinion.*`, `Study::secondOpinion`; web ratings UI in `apps/web/public/js/screens.js` and the rating i18n strings.) Front ends on screens 2: desktop QML (drop confidence, selfrate and the
  Claude second opinion; add the reference, stepped and expression items, and the XP goal
  and pace), web JS, and i18n strings. Files: `apps/desktop/`, `apps/web/`,
  `apps/desktop/i18n/`, `apps/web/public/i18n/`, `tests/desktop/`.
- [ ] **I5.19** (I5.18: `Runtime::secondOpinion` already gone; also remove the unused `calibration.h`/`calibration.cpp` and `docs/models/calibration.md`, and `Profile::mixWith` in `learner.h`/`learner.cpp`.) (Q42: add a test naming CONT.38/G-CONT.26: replaying `tests/fixtures/records/v1-colours.jsonl` keeps the `m1`/`m2` answers in the task's answers, question history and speed, and its recorded pass and XP.) Remove the old models (`belief`, `calibration`, `ladder`, `credit`,
  `planner`, and the old parts of `mastery`, `learner` and `engine`) and their tests, and
  make the remaining comments cite statement ids. Move the rng cases and the still-valid graph
  cases of `tests/core/engine_tests.cpp` into the method test files, then delete it (R1.7).
  Rerun `bin/golden` only if a snapshot still pointed at removed code. `tools/cleanroom/check`
  green.
- [ ] **I5.18a** (I5.18 leftovers) Desktop front end gaps: (1) 26 `tr()` strings in
  `apps/desktop/claude/ingest.cpp`, `claude/claude.cpp`, `claude/drafter.cpp`, `study.cpp`,
  `app.cpp` lack `apps/desktop/i18n/nb.json` entries, and no desktop test checks translations are
  complete (the web has one): add both (AGENTS.md rule). (2) `apps/desktop/claude/draft.md` line 13
  asks the drafter for `selfrated` items, which format 2 refuses (CONT.21) and the runtime never
  serves (CONT.38): drafts fail validation; fix the prompt. (3) Desktop tests never reach a
  review, the reference screen, a stepped item or a quiz timeout (fixture has no stepped items,
  real clock): add a small stepped item to a desktop fixture and drive those screens (REV.10,
  CONT.27, QUIZ.23). Files: `apps/desktop/`, `tests/desktop/`, `tests/fixtures/`.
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
- [ ] **I5.37a** Gravity and pulled lessons (A1 audit, R1.6; SEL.14, SEL.17, SEL.18, SEL.22,
  SEL.25, SEL.27, SEL.28, G-SEL.11): record format 2 holds per course gravity marks (at most 5,
  refused beyond, kept across course switches); v1 records keep loading. Inputs: add/remove a
  gravity mark. Menu order: kept tasks, pulled lessons (gravity topics and their unlearned
  ancestors on the frontier, under the SEL.7 hold and the review stretch), covering lessons,
  backlog reviews, remaining lessons. Screen for marking topics; `spec/record-format.md`,
  `spec/screens.md`, both i18n folders, tests. Depends on I5.10, I5.13, I5.34.
  Note (I5.14a): the pure pulled-lesson part of SEL.28 is built (`MenuState::gravity`, the course's
  marks); reuse it, and add the record, mark inputs, 5-mark limit, screen and i18n.
- [ ] **I5.37b** Test-prep mode and early reviews (A1 audit, R1.6; SEL.23, SEL.29, SEL.30,
  GRAPH.37, G-SEL.13): record format 2 holds per course test-prep mode (off by default); v1
  records keep loading. Input: switch test-prep mode. Early reviews (enrolled course, lowest memory
  first) take the menu place after backlog reviews and before remaining lessons. No promotion
  while test-prep mode is on. Early reviews are a third review kind (REV.3): marked early on the
  menu and in the record, run by the ordinary review rules (REV.4-REV.18), priced as early events
  (REV.21), worth 4 XP (XP.6), and a failed one never brings back the lesson (REV.24). Screen for
  the mode switch; `spec/record-format.md`, `spec/screens.md`, both i18n folders, tests. Depends
  on I5.37a. SEL.31 (review period) is I5.38a's.
- [ ] **I5.37c** Non-interference (A1 audit, R1.6; SEL.24, G-SEL.10): close lessons (same module
  or `interferesWith`, against lessons on the menu or passed within 3 days) go last when places
  are filled. Selection and its tests only. Depends on I5.13.
- [ ] **I5.38a** Course exams and review period (A1 audit, R1.6; QUIZ.39-46, QUIZ.51, SEL.1,
  SEL.31, REV.27, REP.13, SPEED.7, FIRE.10, XP.7, XP.10, XP.27, GRAPH.37, G-QUIZ.15-17,
  G-SEL.14): the record holds per learner and course the final-exam switch (off), midterm markers
  (progress values, k/(N+1) for N evenly spaced), spent markers, the optional start window, the
  review-period start with which course topics have had a passed event since, pending retakes and
  final passed; v1 records keep loading. Inputs: change the exam settings (learner, or directing
  parent/teacher as XP.24), start/answer/finish an assessment. Midterm due when progress first
  reaches a marker (one at a time, markers passed meanwhile spent); review period (SEL.31: reviews
  only, early reviews) while the final is on and the course is complete, final due once every
  course topic has a passed event since the period began (QUIZ.41); exam = one question per module
  holding an eligible topic, never fewer than a quiz, drawn by QUIZ.37, time = current time per
  question x count; pass at 0.9, misses become remedial reviews, no time recalibration; one
  optional midterm retake (gone when the next midterm is due), final retaken until passed; passing
  the final ends the period, completes the course and allows promotion (GRAPH.37). One assessment
  open at a time; answers are QUIZ.31-35 events; 1.5 XP per question. Screens
  (`spec/screens.md`), `spec/record-format.md`, both i18n folders, tests. Depends on I5.12, I5.34,
  I5.36, I5.37b.
- [ ] **I5.38b** Practice tests (A1 audit, R1.6; QUIZ.47-51, XP.10, XP.23, G-QUIZ.18):
  course-pack mark with full question count, time limit and score table
  (`spec/course-format.md`, QUIZ.47); the record holds practice-test XP since the last one and the
  latest estimated score; due every 500 XP of other tasks while the course is enrolled, never
  forced; topics from the course and lower courses, time scaled when fewer topics; no pass or
  retake; misses become remedial reviews; estimated score (scaled, round half up) shown in place
  of the progress share, "no estimate yet" before the first; 1.5 XP per question, one assessment
  open at a time (as I5.38a). Screens, `spec/record-format.md`, both i18n folders, tests. Depends
  on I5.38a.
- [ ] **I5.39a** Diagnostic kinds and re-assessment (A1 audit, R1.6; PLACE.4, PLACE.5,
  PLACE.10-12, PLACE.24, PLACE.29, PLACE.33-35, PLACE.39, G-PLACE.1, G-PLACE.2, G-PLACE.18;
  GRAPH.12, REP.5, REM.21, XP.27 aligned). Diagnostic kinds first / refresher / supplemental.
  First diagnostic automatic on enrolling in a course with no course topic learned and after a
  clean slate, never on promotion; a paused diagnostic survives a course switch and resumes on
  return. Re-assessment (PLACE.35): a wrong answer (not "I don't know") on A while a right answer
  on a descendant of A stands is re-asked once, before anything else, with an unasked question;
  the new answer replaces the old and balances are recomputed from standing answers; the stop rule
  waits for it. Placement shown as progress (PLACE.39); no accuracy score. Only conditional-marked
  topics are removed by PLACE.28-29. Record (`spec/record-format.md`, old records load): diagnostic
  kind, replaced answers. Tests. Depends on I5.10, I5.34.
- [ ] **I5.39b** Refresher diagnostic (A1 audit, R1.6; PLACE.36, PLACE.37, G-PLACE.19): learner
  input; scope includes learned topics (floor excluded); at its end each scope topic gets v = (reps
  before, 0 if unlearned, + final balance) / 2; v > 0 sets reps v, memory 1, last = end, placed at
  v >= 1 else conditional (replacing schedule and mark); v <= 0 removes credit; no flow. Screen to
  ask for a refresher (`spec/screens.md`), both i18n folders, record kind, tests. Depends on
  I5.39a.
- [ ] **I5.39c** Clean slate (A1 audit, R1.6; PLACE.38, G-PLACE.20): learner input; wipes every
  topic state of the course's graph plus per-topic remediation state, unfinished tasks there and
  stored diagnostic answers; XP, question history and flags kept; then a first diagnostic. Record:
  clean-slate time per graph. Screen to ask for a clean slate, with a confirmation; both i18n
  folders, tests. Depends on I5.39a.
- [ ] **I5.39d** Supplemental replay (A1 audit, R1.6; PLACE.21, PLACE.31, PLACE.32, QUIZ.51,
  G-PLACE.17): replay every standing diagnostic answer and every assessment answer (QUIZ.51) on
  the graph since the first diagnostic or last clean slate, weighed by PLACE.16; targets are
  never-asked scope topics at replayed 0; ask if a pool topic reaches a target; at the end (or at
  once with no question) credit by PLACE.21 except topics that lost credit since. Record:
  assessment answers kept for replay, credit-loss times. Tests. Depends on I5.12, I5.38b, I5.39c.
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
  fixture). Depends on I5.5, I5.9, I5.13, I5.39a, I5.41.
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
  topic starts at once. Pause/resume like a diagnostic (Q39: a question shown and unanswered at the pause counts as asked, the resumed check picks afresh; at most 2 answers, each question new to the check; Q40: XP counts answered questions only, XP.34). Questions count
  as asked; answers stay out of accuracy (SPEED.7) and the review count (SEL.19); 1 XP per question
  asked at the end, no bands or penalties; task history kind "skip check". Record
  (`spec/record-format.md`, old records load): the unfinished check with its questions and
  answers, finished checks, a topic's origin "skip check". Screens (`spec/screens.md`): the choice
  on a lesson, the check's question and feedback screens; both i18n folders. Tests: PLACE.40-47,
  XP.34 cases. Depends on I5.8, I5.9, I5.11, I5.13, I5.39a, I5.41.
- [ ] **I5.44+I5.45** (one job, R1.6; both `taskrun`)
  **I5.44** FIRE.9 test (Q13): tighten the existing FIRE.9 test to the example in
  `spec/method/fire.md` (A at day 7: credit ≈ −0.293, `reps` ≈ 2.707, `memory` ≈ 0.414, due; at
  day 14: `reps` 2.5, `memory` 0). Test only; the flow code already follows FIRE.22. Depends on
  I5.7.
  **I5.45** Diagnostic question picker (Q14): the diagnostic draws its question for a topic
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
  Also (R1.9): flow (FIRE.10) and REM.24 failed-event penalties fire for answers in every
  assessment of QUIZ.51 (course exam and its retake, practice test), not only quizzes and retakes,
  and their shown questions go into the LES.26 history; add the widened FIRE.10, REM.24 and
  LES.26 test lines.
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
- [x] Q20 (from I5.10) PLACE.8, PLACE.11: what is "the course's topic order" over the pool
  candidates, which include foundations outside the course? `course.yaml` orders only the course's
  own topics (spec/course-format.md), and the pack lists the rest by id. Candidates: course order
  then foundations in graph (topological) order; foundations first; or the graph's topological
  order for all. `diagnosticPool` and `nextDiagnosticTopic` take the order from the caller (the
  candidate list, and the pool in that order), so the answer only changes how I5.14 builds it.
  Answer: the sources give no order over a course and its foundations (gap). The diagnostic order
  (PLACE.6, G-PLACE.4) is the course's own topics as `course.yaml` lists them, then foundations by
  ascending topic id (the pack's order, floor excluded); PLACE.8's pass and PLACE.11's last
  tie-break use it, and G-PLACE.5 now says so.

- [x] Q21 (from I5.11) REM.13, REM.16, REM.23: an open remedial review from a quiz (REV.27) that a
  plateau then takes over ("that review serves as the remedial one"): does failing it take credit
  by REM.16? Built: yes, once it serves the plateau it counts as from the plateau.
  Answer: yes, built reading confirmed. Book p. 417 has failing the plateau's remedial reviews bring
  the lesson, whatever put the review on the menu. REM.13 now says any review serving a plateau (one
  REM.11 made, a scheduled review or a quiz's remedial review already there, either order) is that
  plateau's for REM.15 and REM.16; REM.16, REM.23, REV.25 and G-REM.8 (+ decisions row) follow; new
  REM.13, REM.16, REM.23 test lines. Code: none if a scheduled review taken over counts too (else
  fix in I5.11's module); I5.14 adds the whole-session tests.
- [x] Q22 (from I5.11) REM.7, REM.15, SEL.5: a returned lesson "stays on the menu until an attempt
  at it is finished", but a prerequisite or key prerequisite can lose credit after it returned
  (PLACE.29, REM.16), so it is no longer ready. Does it stay on the menu? Built: the REM.15
  conditions are re-checked every time, so it drops off (keeps GRAPH.11, SEL.5).
  Answer: it drops off, built reading confirmed. Lessons are only started on the frontier (book
  p. 79, GRAPH.11); "stays" (a gap, G-REM.2) guards against selection, not REM.15. REM.7 now says it
  leaves the menu while a condition fails and returns when all hold again; G-REM.2 and its row
  extended; new REM.7 test line. Code: none; I5.13 must re-check REM.15 each time it builds the menu.
- [x] Q23 (from I5.11) REM.17: "is not itself paused": the 24-hour pause only, or waiting in
  general (paused or not yet returned)? Built: waiting in general; the literal reading would bring
  P back as a remedial lesson after its own 24 hours with its own plateau reviews still open,
  against REM.15.
  Answer: waiting in general, built reading confirmed. P's failures follow the lesson rules (REM.18,
  book p. 417) and remedial reviews come before a re-attempt (book p. 467). REM.17 now says "not
  itself a waiting lesson" and offers P until an attempt is finished; a failed P returns only by
  REM.15/REM.7. G-REM.6 and its row extended; new REM.17 test line. Code: none.
- [x] Q24 (from I5.11) REM.15, REV.27, PLACE.29: an open remedial review whose topic loses its
  schedule before it is served (e.g. a conditional topic losing credit because an ancestor
  failed): is the review dropped, and does it still count as pending for the waiting lesson?
  Built: it stays open and pending, so the lesson cannot return until it is finished; I5.13 and
  I5.14 need the answer.
  Answer: dropped, and no longer pending (built reading corrected). A review needs a schedule (REV.1,
  as REV.27 already says for quizzes; PLACE.38 drops them too); keeping it would block the lesson
  for good. New REM.31: the review leaves the menu unrun and holds back neither REM.15 nor QUIZ.28
  (both amended); the lesson still waits for the topic to be learned again (it is a key
  prerequisite). Note that conditional plateau targets lose credit at the plateau itself (PLACE.28),
  so order of REM.11 and PLACE.28 must not matter. G-REM.5 and row extended; REM.31 test. Code:
  yes, in I5.14 (drop open remedial reviews of a topic when it loses its schedule; REM.15 and the
  retake check ignore them), with the REM.31 tests.

- [x] Q25 (from I5.12) QUIZ.33, PLACE.29: QUIZ.33 says a wrong quiz answer on a conditionally
  placed topic is not applied; PLACE.29 says the failed event is first handled as usual
  (repetition and FIRe), then the credit removed, and the CONT.45 test also gives B a failed
  event. Does that wrong answer send its failed event and implicit penalty to prerequisites
  before the credit goes, or nothing? Built: QUIZ.33 literally (no event, no flow; the topic and
  its conditional descendants lose credit); the other answer is a two-line change in
  `applyQuizEvents`.
  Answer: the failed event and its flow first, then the credit goes (built reading corrected).
  Book p. 448 treats quiz and multistep questions as the same mechanism as any failed task, per
  question, so PLACE.29's order holds for all. QUIZ.33 rewritten to say so (removal right after
  the event, before the next answer's); PLACE.29 and CONT.45 already agreed; new QUIZ.33 test
  (penalty reaches an encompassing lesson-learned topic, then X loses credit), PLACE.29 and CONT.45
  test lines extended. G-PLACE.15 and its row extended. Code: yes, the two-line change in
  `applyQuizEvents`, carried by I5.14 (note added there).
- [x] Q26 (from I5.12) QUIZ.27, QUIZ.2: a retake asks the same topics. If one lost its schedule
  since the original (PLACE.29, REM.16) and is unlearned, is it still asked or left out? Built:
  still asked, but its answer gives no event (no schedule).
  Answer: left out (built reading corrected). A quiz asks only learned topics (QUIZ.2 and its
  test); the lost topic comes back through its lesson. QUIZ.27 now asks those of the original's
  topics eligible by QUIZ.10 when the retake starts, with the limit and score over the questions
  asked; new QUIZ.27 test line (T3 lost: 9 questions). G-QUIZ.10 and its row extended. Code: yes,
  in the quiz module's retake draw, carried by I5.14.
- [x] Q27 (from I5.12) QUIZ.14, QUIZ.6: when a waiting quiz is started with fewer than 5 eligible
  topics, or none (topics can lose their schedule meanwhile), what happens? Built: draws from
  whatever is eligible; with none the start is refused and the quiz keeps waiting, so after
  30 XP the menu could offer only a quiz that cannot start.
  Answer: fewer than 5 is fine, built reading confirmed (QUIZ.14 now says "however few" at the
  start; the 5 is only for becoming due). With none, sources silent: new QUIZ.52, a waiting quiz or
  retake with nothing eligible leaves the menu unrun (QUIZ.8's hold goes with it; no events,
  reviews, retake or calibration change; the QUIZ.6 count runs on, so a new quiz is due when it
  holds again). G-QUIZ.3 and its row extended; new QUIZ.14 test line and QUIZ.52 test. Code: yes,
  the removal instead of a refused start, carried by I5.14 (I5.13's menu must not offer it).
- [x] Q28 (from I5.12) QUIZ.29: is an earned retake not yet on the menu (remedial reviews
  unfinished or 24 hours not passed) also removed when the next original quiz becomes due?
  Built: yes, `addQuiz` drops any pending retake.
  Answer: yes, built reading confirmed. Sources silent (book p. 293 gives one retake, nothing on
  its life span); one rule for an offered and a pending retake is the simplest. QUIZ.29 now says
  so; QUIZ.29 test extended; G-QUIZ.10 and its row extended. Code: none.
- [x] Q29 (from I5.13) SEL.14, SEL.22, SEL.26: does an added review (a remedial review) count as
  already knocking out its topics when covering lessons are chosen? SEL.14 says "not yet knocked
  out by lessons already chosen", SEL.22 makes kept tasks (reviews too) count there, and SEL.26
  names only SEL.15 and SEL.16. Built: yes, like a kept review, so no covering lesson is chosen
  only for a topic a remedial review already does; the other reading is a one-line change in
  `buildMenu`.
  Answer: yes for an added review, built reading confirmed; but a kept review must not count there
  (built reading corrected for kept reviews). Book p. 421 says reviews leave the menu when new
  lessons open up that knock them out, and a due review a lesson can knock out gets only the
  lesson; an added (remedial) review stays until finished (REM.13; assigned at once, book p. 417),
  so a lesson chosen for its topic would spare no review. SEL.14 now lists what counts as already
  knocked out (lessons on the menu of every kind, added reviews; not kept reviews, which SEL.22 then
  withdraws); SEL.22 and SEL.26 say the same; SEL.14 and SEL.26 test lines extended. G-SEL.12 and
  its row extended. Code: yes, in `buildMenu` kept reviews no longer count in SEL.14 and are checked
  after the lessons, carried by I5.14 (note added there).
- [x] Q30 (from I5.13) SEL.18, SEL.22, SEL.24: three readings to confirm. (a) SEL.22 keeps a
  non-covering lesson only outside a review stretch, but the stretch depends on the backlog, which
  depends on the lessons kept. Built: judged on the backlog after added and still-valid kept
  lessons, before new covering lessons; SEL.18's fill is judged after them. (b) A kept review
  "knocks out at least one backlog topic": built as one not already covered by an added review or
  an earlier kept review, so two reviews never stand for one topic. (c) SEL.24's "lesson on the
  menu" includes returned and remedial lessons (added tasks). Built: yes.
  Answer: (a) mostly confirmed, one correction. Sources silent on the order; SEL.18 now says each
  step judges the stretch on the backlog as it then stands (kept and pulled lessons before new
  covering lessons, the fill after them), as built. Correction: a kept lesson withdrawn for the
  stretch is kept after all, in the previous menu's order while places remain, before the fill
  takes new candidates, when the covering lessons end the stretch (book p. 422 keeps offered
  tasks; the stretch no longer holds by its own definition). Kept reviews are judged on the
  backlog after all lessons (book p. 421). (b) confirmed: book p. 421 never offers a redundant
  review; earlier means the previous menu's order. (c) confirmed: the diverse spread of book p. 422
  is the whole menu's. SEL.18, SEL.22, SEL.24, SEL.26 changed; SEL.18, SEL.22, SEL.24 test lines
  extended; G-SEL.8, G-SEL.12 and rows extended. Code: yes, the restore of stretch-withdrawn kept
  lessons and judging kept reviews after the lessons in `buildMenu`, carried by I5.14 (note added).

- [x] Q31 (from the Q30 answer) SEL.18, SEL.22, SEL.28: during a review stretch a pulled (gravity)
  lesson that knocks out nothing is skipped before the covering lessons are chosen. If those
  covering lessons then end the stretch, should it come back with its SEL.28 priority (like a
  stretch-withdrawn kept lesson does by SEL.22), or enter the fill only by SEL.17 rank as now
  specced?
  Answer: it comes back with its SEL.28 priority (spec corrected). Sources silent on the order
  within one working-out; the podcasts ask for the pull "as quickly as possible" (podcast 1,
  podcast 7-2), the stretch was the only thing holding it back and no longer holds by its own
  definition, and SEL.22 already does the same for kept lessons. When the fill finds the stretch
  over: kept lessons withdrawn for it first (kept tasks precede new choices), then the skipped
  pulled lessons in SEL.17 order with close ones last, then the other candidates, while places
  remain. SEL.18, SEL.22, SEL.28 changed; SEL.18 and SEL.28 test lines extended; G-SEL.11 and its
  row extended. Code: yes, in `buildMenu` the skipped pulled lessons go before the fill when the
  stretch ends, carried by I5.14 (note added).

- [x] Q32 (from I5.15) PLACE.5, PLACE.4: a version-1 record enrolled without a placement test
  (the learner skipped it) has no diagnostic answers. Replay now leaves the first diagnostic owed
  (PLACE.5), so a learner with only v1 lessons and reviews is offered it again. Should a v1
  learner who already has scheduled topics still owe it, or count as having done it?
  Answer: neither quite; it stops being owed (spec corrected). The owed first diagnostic of a v1
  record without `placement` lapses for good as soon as replay leaves a topic of the course itself
  learned (GRAPH.12; in v1 a passed lesson), and stays lapsed if that topic later loses credit; a
  v1 record with no course topic learned still owes it. Not "done": no diagnostic credit or answers
  are invented. Sources: the diagnostic finds the frontier of a learner with no profile yet (book
  p. 79, p. 214) and the estimate then improves through lessons (p. 214); PLACE.5 owes none to a
  learner with a course topic learned, and a refresher stays on request (PLACE.36). Record-format
  v1 `enrolled` bullet changed; G-PLACE.1, its row and the PLACE.5 test line extended. Code: yes,
  replay clears the owed first diagnostic when a v1 course topic becomes learned, carried by I5.16a
  (note added).
- [x] Q33 (from I5.15) QUIZ.9, QUIZ.27, QUIZ.29: replay takes every version-1 quiz as an
  original quiz (never a retake). Built: a failing v1 quiz earns a retake by QUIZ.27, and the
  next v1 quiz takes its place and drops it (QUIZ.29). Is earning a retake from an old quiz
  intended, or should a v1 quiz earn none?
  Answer: intended (confirmed). A failing v1 quiz is an original quiz and earns its retake by
  QUIZ.27, offered by QUIZ.28 and dropped by QUIZ.29: the retake exists to recheck failed material
  after its remedial reviews (book p. 293, 404), the v1 material was failed the same, and the
  retake is only an offer. Earning none would drop sourced behaviour. Record-format v1 quiz bullet,
  G-QUIZ.10, its row and the QUIZ.27 test line extended. Built: yes.
- [x] Q34 (from I5.15) REV.1, REP.12: a version-1 review can land on a topic that has no
  schedule under the rebuilt schedules (the v1 result differed from the new rules earlier).
  Built: its answers count for speed and its recorded XP stays, nothing else. Should it instead
  give the topic a schedule (as a lesson pass would), or be dropped entirely?
  Answer: neither; as built (confirmed). A review teaches nothing new and is only for learned
  topics (REV.1), and only a lesson pass or a credit creates a schedule (REP.5), so it gives none;
  dropping it would discard answers (question history, LES.26; speed) and an award (XP.22) that
  happened. Record-format v1 bullet gives the reasons; G-REP.1, its row and the REP.5 test line
  extended. Built: yes (question history included, as the record format already said).
- [x] Q35 (from I5.16a) PLACE.5: version-1 front ends offer a `start` task ("begin without
  placement"). Built: before enrolling the menu offers only `placement`, and beginning
  `{kind: "start"}` begins the first diagnostic like `placement` (`spec/screens.md`, menu). Is
  that right, or should `start` be refused now that the method has no way in without the
  diagnostic?
  Answer: right for now (confirmed), refused with screens version 2. The method has no way into a
  course's lessons past the first diagnostic (PLACE.5; book p. 79, p. 214: every new learner is
  placed on joining), and taking `start` as an old spelling of `placement` keeps that: it never
  skips, it only keeps version-1 front ends working. It is never offered. `spec/screens.md` menu
  bullet says so. No method statement changed. Code: yes, later: I5.18 makes `begin({kind:
  "start"})` throw (a task not on the menu) once the front ends no longer send it (note added).
- [x] Q36 (from I5.16a) SEL.22, SEL.26: the runtime writes a `menu` event when the menu worked out
  at `now` (MenuAsked) differs from the reducer's last menu. The reducer lays the menu out again
  itself when a task finishes, so a finished task is followed by no `menu` event; one is written
  only when time alone changed what is offered (a review come due, SEL.7's 24 hours passed), at
  the next `begin`, `proceed` to the menu or `resume`. `spec/record-format.md` says `menu` is
  written "whenever what is offered changes". Is a change made by a finished task meant to be
  written too (it would be for reading only, since replay re-lays it the same)?
  Answer: no; as built (contract clarified). The record keeps what the learner did and was
  offered and derives the rest on replay; a menu laid out again at an event that ends a task is
  derived from that event, so writing it adds nothing, and the `at` of a `menu` event matters only
  where time alone changed the offer (SEL.22 keeps what was on the previous menu). A redundant
  `menu` event would be harmless. Sources silent (a record matter, not the method); SEL.22 and
  SEL.26 unchanged. `spec/record-format.md` `menu` rewritten to say this. Code: no.
- [x] Q37 (from I5.16a) PLACE.33, LES.26: a diagnostic question shown and then paused with
  `{stop: true}` writes no event (version 2 has no `asked` for diagnostic questions), so it is
  not in the question history and the resumed diagnostic shows the same question again. Should a
  shown diagnostic question count as asked (LES.26: "shown to them in any task"), which needs an
  event for it?
  Answer: yes, it counts as asked, and the resumed diagnostic picks again rather than showing it
  once more (spec clarified). LES.26 counts a question shown in a diagnostic; PLACE.33 keeps
  answers and asked questions, not an open question, so PLACE.11 and PLACE.13 pick afresh and the
  history steers PLACE.13 to another question of the topic while its bank has one. This rests on
  the diagnostic being done without outside help and with quick, timed answers (book p. 443,
  p. 378, PLACE.16): a question seen across a pause would measure neither. Record: `asked` takes
  `task: "diagnostic"` (version 2, an added value; older v2 records count answered diagnostic
  questions by `placement-answered` as before). PLACE.33 and its test line, PLACE.46 wording (the
  skip check keeps its shown question, as G-PLACE.25 chose), G-PLACE.1 and its row,
  `spec/record-format.md` `asked` changed. Code: yes, in I5.16b (note added): write `asked` for a
  shown diagnostic question, replay it into the history, re-pick on resume.
- [x] Q38 (from I5.16a) LES.7: `status()` still reports `calibration` (by confidence) and
  `prediction`, read only from version-1 records' `confidence` and `predicted`; the method records
  neither. Keep them for old records until screens version 2 (I5.17), or drop them now?
  Answer: keep them until screens version 2, then drop them (confirmed staging). The method asks
  for no confidence and makes no prediction for the learner to see: only right or wrong, plus
  time, counts (LES.7; the sources' learner data). The report is not a teaching decision, so
  keeping it a little longer changes nothing in the method, and dropping it breaks no old record:
  the reducer never reads `confidence` or `predicted`, which stay unread fields of version 1.
  `spec/screens.md` `status()` and the `spec/record-format.md` v1 note say so. Code: yes, I5.18
  drops `calibration` and `prediction` from `status()` with the front ends' displays of them (note
  added), and I5.19 removes the old `calibration` model as already planned.
- [x] Q39 (from the Q37 answer) PLACE.46, G-PLACE.25: a paused skip check keeps a shown question
  as the question asked, while a paused diagnostic now counts it as asked and picks afresh (Q37,
  on the timing argument of book p. 443, p. 378). Does the same reasoning apply to the skip check,
  or do the sources support keeping its question open?
  Answer: the same rule applies; nothing in the sources supports holding the question open. The
  sources say nothing about pausing a skip check. They frame it as the learner's evidence of a
  topic for the knowledge profile, the diagnostic's own kind (book p. 447), and diagnostic evidence
  is given without outside resources (book p. 443). A question seen across a pause could be looked
  up, so it would not show present knowledge. The timing half of Q37's reason does not apply (the
  check runs no clock, PLACE.41), but this half does, and one rule for a question left open at a
  pause matches the diagnostic (G-PLACE.1) and fact drills (G-FACT.11). So a question shown and left
  unanswered at the pause counts as asked (LES.26) and the resumed check picks afresh; an answer
  given stands. PLACE.46 and its test line, PLACE.41 wording (at most 2 answers; each question
  differs from those already shown in the check), G-PLACE.25 and its row changed. No contract
  change (the check's record and screens are still to be written in I5.43). Code: yes, in I5.43
  (note added).

- [x] Q40 (from the Q39 answer) XP.8, XP.34, LES.26: since Q37/Q39 a diagnostic or skip-check
  question shown and left unanswered at a pause counts as asked, and XP.8/XP.34 give 1 XP per
  question asked, so pausing and resuming earns XP for questions never answered. Do the sources
  support XP for a question shown but not answered, or does "asked" for XP mean answered?
  Answer: answered; a question only shown earns no XP (spec clarified). The sources never price
  the diagnostic or the skip check (G-XP.2, G-XP.16 stay gaps), but they define XP as minutes of
  focused work done (book p. 309, p. 388, p. 435) and shape every award so that no route earns XP
  without effort (book p. 312–313); paying for a question merely shown would let each pause and
  resume add XP. So "asked" stays wide for the question history (LES.26) while XP counts answers,
  "I don't know" included. XP.8, XP.34 and their test lines, G-XP.2, G-XP.16 and their rows,
  PLACE.33 and PLACE.46 wording ("no XP"), and `spec/record-format.md` `asked` (earns no XP; the
  award counts `placement-answered`) changed; no format change, old records load as before.
  Code: yes, in I5.16b (diagnostic) and I5.43 (skip check) (notes added).
- [x] Q41 (from I5.16b) QUIZ.19: `spec/screens.md` gives `quiz-question` the inputs "as for
  `question`", which include `{dontKnow: true}`, and the runtime takes it in a quiz as a wrong
  answer; QUIZ.19 says a quiz has no "I don't know" answer. Should screens version 1 refuse
  `dontKnow` in a quiz now (an issue on the screen, as for an unreadable answer), or keep
  accepting it as wrong until screens version 2 (I5.17) drops it from the quiz inputs?
  Answer: refuse it; no staging. The sources remove the "I don't know" button from quizzes on
  purpose (book p. 464–465): offered, it is used to dodge work or to give up on questions the
  learner could have answered, and the learner is told to give a best guess instead (book p. 427).
  Taking `dontKnow` as a wrong answer is exactly that button, so keeping it until version 2 would
  run the method's named failure meanwhile. The same passage removes it from every task but the
  diagnostic, which LES.9 and REV.9 already say, so `question` refuses it too. A refused
  `dontKnow` gets `issue` and the same screen, nothing marked; in a quiz the clock runs on
  (QUIZ.18) and an unanswered question counts wrong only when the limit ends the quiz (QUIZ.22).
  Not a gap. QUIZ.19 (one sentence: nothing stands in for an answer; cites book p. 427) and its
  test line; `spec/screens.md` (`question`, `quiz-question`, the `issue` list) changed. No record
  change: a quiz answer already recorded as wrong from an old `dontKnow` loads as before.
  Code: yes, in I5.17 (core and CLI refuse it; tests that send it change with it) and I5.18
  (front ends drop the button outside the diagnostic) (notes added).
- [x] Q42 (from I5.16c) CONT.38: CONT.38 says self-rated and multi-answer items give no repetition
  events, XP or speed answers. Replaying a v1 record still counts its old `answered` events on such
  items (e.g. `m1`/`m2` in `tests/fixtures/records/v1-colours.jsonl`) as repetitions, XP and speed
  answers, since the reducer never looks at item kind. Should v1 replay ignore answers on items no
  longer served, or do past answers stand, with CONT.38 only about serving from now on?
  Answer: past answers stand; CONT.38 rules serving from now on and does not reach back. The
  sources say nothing about records from an earlier engine. Version-1 replay already keeps each
  old task's recorded pass and XP (XP.22, G-REP.1), so the answers behind them stay too: they join
  the question history (LES.26), the task's answers (q, REP.12) and speed. Dropping them would make
  replay depend on what the current pack serves and could leave a recorded task with no answers.
  Gap G-CONT.26. CONT.38 (two sentences) and its test line, `spec/method/decisions.md` and
  `spec/record-format.md` (version-1 `answered`, one sentence) changed. No record change.
  Code: no (the reducer already counts them, never looking at item kind; the v1 fixture's
  `m1`/`m2` already replay this way).
- [x] Q43 (from I5.17) CONT.27, QUIZ.20, PLACE.13: CONT.27 shows a stepped question's next part
  only after a right answer to the one before. In a quiz (QUIZ.20: not told during the quiz
  whether an answer was right) and in the diagnostic (no feedback), that tells the learner each
  part was right, and a wrong part shows itself by the question ending early. I5.17 does CONT.27
  as written everywhere: the next part after a right one, the next question after a wrong one,
  with no `correct` shown in a quiz or the diagnostic until the end. Is that right, or should a
  quiz or diagnostic show every part whatever the answers (scoring the whole at the end), or not
  ask stepped questions at all?
  Answer: right as I5.17 does it. The sources give the format one behaviour, the next part only
  after a right one (podcast 7-1, 32:10), and use it to test topics whose final answer is obvious;
  they never discuss it inside a quiz or the diagnostic. Showing every part whatever the answers
  would be new behaviour and a later part can show the earlier part's result; leaving the format
  out would leave such topics untested by quizzes and the diagnostic. So stepped questions are
  asked there and unfold as anywhere; no part is marked, no solution is shown until the quiz ends
  (none in the diagnostic), "I don't know" on any diagnostic part ends it wrong. The learner can
  infer a part was right from the next appearing; no solution or explanation is given mid-test.
  Gap G-CONT.27. CONT.27, QUIZ.20, PLACE.13 (one sentence each) and their test lines,
  `spec/method/decisions.md`, `spec/screens.md` (stepped item: no part carries `correct` on
  `quiz-question` or `placement-question`) changed. No record change.
  Code: core no (I5.17 already does it); I5.18 (front ends render stepped parts in a quiz and the
  diagnostic with no right/wrong marks) (note added).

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

- 2026-12-02 Q21-Q24 answered (remediation): Q21 any review serving a plateau (REM.11, scheduled, or REV.27 quiz remedial) counts as the plateau's for REM.15/REM.16 (REM.13, REV.25, G-REM.8); Q22 a returned lesson leaves the menu while a REM.15 condition fails and comes back when they hold (REM.7, G-REM.2); Q23 REM.17 "not paused" = not a waiting lesson at all (G-REM.6); Q24 corrects the built reading: new REM.31, a remedial review whose topic loses its schedule is dropped unrun and no longer blocks REM.15 or the QUIZ.28 retake (G-REM.5); code change carried by I5.14
- 2026-12-02 I5.12 pure quiz module (quiz.h/.cpp, 54 tests naming QUIZ.4, 6-15, 17-19, 21-35, 37, 38, REV.27): due rule and 30 XP window, eligible topics across graphs (missing pack skipped), module-spread draw, clock and expiry, scoring, time-per-question, remedial reviews and retakes (REM.31 included), conditional loss; QUIZ.16/20 go to screens (I5.16), QUIZ.36 to I5.13; record needs schedule-start times (noted in I5.15); Q25-Q28 filed; 3fe5a90
- 2026-12-02 Q25-Q28 answered (quizzes): Q25 a wrong quiz answer on a conditionally placed topic sends its failed event and penalty first, then the credit goes (QUIZ.33 rewritten to match PLACE.29, CONT.45 tests explicit, G-PLACE.15); Q26 a retake asks only the original topics still eligible (QUIZ.27, G-QUIZ.10); Q27 a quiz starts with however few eligible topics, and one with none leaves the menu unrun (QUIZ.14, new QUIZ.52, G-QUIZ.3); Q28 built reading confirmed, pending retake dropped when the next quiz is due (QUIZ.29). Code: Q25-Q27 fixes noted under I5.14.
- 2026-12-02 I5.13 pure selection module (menu.h/.cpp, method_menu_tests.cpp naming SEL.1-26, REM.7, REM.15, REM.31, QUIZ.52): predicted pass with knock-outs and gain via schedule/flow (W = 1 for implicit knock-outs), lesson candidates (frontier, 24 h hold, waiting/remedial excluded), review candidates across graphs, added tasks (remedial reviews/lessons, returned lessons re-checked against REM.15, quiz/retake only while eligible), sticky menu, covering lessons, greedy reviews, ranking with close lessons last, review counter; no runtime change, goldens unchanged; SEL.27-31 left to I5.37/I5.38; Q29-Q30 filed. a3ea222
- 2026-12-02 Q29-Q30 answered (selection): Q29 an added (remedial) review counts as knocked out for SEL.14 (confirmed), a kept review does not, so a new covering lesson is chosen and the kept review withdrawn (corrected, book p. 421); Q30 (a) stretch judged step by step on the backlog as it stands (confirmed) and stretch-withdrawn kept lessons are kept after all when covering lessons end the stretch (corrected), (b) and (c) confirmed; SEL.14, 18, 22, 24, 26, G-SEL.8, G-SEL.12 and rows updated; three buildMenu changes noted under I5.14; Q31 filed (pulled lesson priority after a stretch ends).
- 2026-12-02 Q31 answered (selection): a pulled (gravity) lesson skipped for a review stretch comes back with its SEL.28 priority when the covering lessons end the stretch, after the restored kept lessons and before the fill (corrected; sources silent on order, gravity pull "as quickly as possible", jm:math-academy-podcast-1); SEL.18, SEL.22, SEL.28, G-SEL.11 and row updated; buildMenu change noted under I5.14.
- 2026-12-02 I5.14a (I, 0daac8e; I5.14 split into a: module fixes, b: reducer): quiz QUIZ.33 failed event before credit loss, QUIZ.27 `retakeTopics`, QUIZ.52 `withdrawUnaskable` (start with nothing eligible now removes), QUIZ.14/29 tests; menu reordered (kept lessons, pulled, covering, kept reviews judged after lessons, new reviews, fill), SEL.14 kept reviews do not knock out, SEL.22 withdrawn kept lesson restored, SEL.26 bug fixed (added reviews leave the backlog), SEL.28 pulled lessons via new `MenuState::gravity` (pure part of I5.37a); 387 core cases, goldens unchanged, no questions
- 2026-12-02 I5.14b (I, 197b251): learner reducer `profile.h`/`profile.cpp`, pure `apply(Profile, ProfileEvent)` over the enrolled course (asked, lesson/review finished, diagnostic started/answered, quiz started/answered, menu asked); rule order SPEED.18, event+flow, PLACE.28-30/REM.16, remediation, XP, menu; quiz limit/due/withdraw around timed events; Q24 via schedule diff and new `dropRemedialReview` (REM.31); PLACE.6 pool order (Q20); 12 whole-session cases (the four named sessions, REM.13/16, REM.31); no runtime or golden change, no questions. Left to later tasks: cross-graph (I5.36), diagnostic menu offer (I5.16b), gravity (I5.37a), refresher/clean slate (I5.39), started events (I5.15), difficulty (I5.40).
- 2026-12-02 I5.15 (I, 25407ec): record format 2 in `spec/record-format.md` (events `menu`, `started`, `asked`, `diagnostic-started`; optional fields default); `RecordReader`/`replayRecord` (`record.h`, `replay.cpp`) read v1 and v2 into the reducer; reducer gains open task (`TaskStarted`/`TaskAnswered`), `DiagnosticEnded`, `QuizEnded`, `RecordedQuiz`, v1 `RecordedResult` kept over replayed answers, `Profile::scheduledAt` (QUIZ.10); v1 fixture `tests/fixtures/records/v1-colours.jsonl`; 412 core cases, goldens unchanged; Q32-Q34 filed; supplemental `diagnostic-started` (PLACE.31) left to I5.39d, runtime switch to I5.16a.
- 2026-12-02 Q32-Q34 answered (v1 replay): Q32 corrected, a v1 record without placement stops owing the first diagnostic for good once a course topic is learned (book p. 79, 214; G-PLACE.1; code in I5.16a); Q33 confirmed, a failing v1 quiz earns its retake (QUIZ.27-29); Q34 confirmed, a v1 review on an unscheduled topic gives no schedule but keeps its answers and XP (REV.1, REP.5, XP.22); record-format v1 bullets, G-QUIZ.10, G-REP.1 and rows extended.
- 2026-12-02 I5.16a (I, b251018 + 9d31198): runtime on the reducer: every record replayed through `RecordReader`, runtime writes v2 (continued v1 gets a second header), menu from selection (placement only before enrolling, PLACE.5), lessons LES.2-26 (confidence accepted and ignored, LES.7), reviews REV.8-17, XP.3-14 on `finished`, resume from the record (LES.22, REV.22, QUIZ.18), `mastered` by REP.8, `belief` gone; diagnostic/quiz minimally ported (rest in I5.16b); Q32 built; quiz time-up summary bug fixed; mixed/contrast reviews and old practice quiz removed (REV.1; practice tests in I5.38b); runtime_tests rewritten (18 whole sessions), CLI/web tests updated, seed-dependent CLI check fixed on review; 414 core cases, goldens unchanged (golden does not drive Runtime); Q33/Q34 ticked; Q35-Q38 filed. The agent once ran desktop_tests outside ctest, which may have called a real `claude` binary once.
- 2026-12-02 Q35-Q38 answered (I5.16a follow-ups): Q35 `start` is an old spelling of `placement`, never skips the diagnostic, refused in I5.18 (PLACE.5; screens.md); Q36 no `menu` event for a change an ending task makes, replay derives it (record-format clarified; code no); Q37 a shown diagnostic question counts as asked (`asked` with `task: "diagnostic"`) and a resumed diagnostic picks afresh (PLACE.33, PLACE.46 wording, G-PLACE.1, book p. 443, p. 378; code in I5.16b); Q38 calibration/prediction status kept until screens 2, dropped in I5.18 (LES.7; old records unaffected).
- 2026-12-02 Q39 answered (placement): a paused skip check counts a shown, unanswered question as asked and picks a new one on resume, as the diagnostic does (Q37; book p. 447, p. 443; G-PLACE.1, G-FACT.11); PLACE.41, PLACE.46, G-PLACE.25 and its decisions row updated; code in I5.43. Q40 filed (XP for a question shown but unanswered at a pause).
- 2026-12-02 Q40 answered (xp): diagnostic and skip-check XP count questions answered ("I don't know" included); a question shown and left unanswered at a pause counts as asked (LES.26) but earns no XP (book p. 309, p. 312-313, p. 435; G-XP.2, G-XP.16); XP.8, XP.34, PLACE.33, PLACE.46, record-format `asked` note, decisions rows updated; code in I5.16b and I5.43.
- 2026-12-02 I5.16b (I, e4b7f80): diagnostic on the reducer fully checked against I5.10/I5.12; a shown diagnostic question writes `asked` (task diagnostic) and joins the history on replay without double counting `placement-answered` (Q37, LES.26); a resumed diagnostic, with or without a save, picks afresh (PLACE.33); XP counts answers only, paused question earns none (Q40, XP.8; code already right, tests added); quiz flow QUIZ.9-23 audited, no change; no old practice/mixed/contrast path left in the core runtime; goldens unchanged (they do not drive the runtime); screens.md one sentence on resume; Q41 filed (dontKnow in a quiz); leftovers: selfrated fallback (I5.16c), desktop `practice`/`mixWith` labels (I5.18).
- 2026-12-02 Q41 answered (quizzes): `dontKnow` is refused with `issue` on `quiz-question` and `question` now, nothing marked, no staging (book p. 464–465, p. 427; QUIZ.19, LES.9, REV.9); QUIZ.19 and its test line, screens.md changed; no record change; code in I5.17 (core, CLI) and I5.18 (front ends).
- 2026-12-02 I5.16c (I, e7ba1f6): runtime serves no format-1 selfrated or multi-answer item anywhere (one `pickItem` over `served()`, CONT.38); diagnostic rating input, `selfrate` stage/screen (and the quiz model-answer leak), `{keep}` and rating/opinion fields removed; `secondOpinion()` a no-op until I5.19; old records/saves on unserved items re-ask from the same KP or are dropped; core, desktop, web tests check no selfrated/multiple item is ever served; goldens unchanged. Q42 filed (v1 replay of answers on unserved items); leftovers noted on I5.17, I5.18, I5.19.
- 2026-12-02 Q42 answered (content): answers a record already holds on items no longer served (self-graded, several-right) stand on replay: question history, task answers, speed, recorded outcome and XP (G-CONT.26); CONT.38 and its test line, decisions.md, record-format.md changed; no record change; code: no.
- 2026-12-02 I5.17 (I, ac96317): screens 2 in core and CLI: stepped items in the uniform pick, shown part by part everywhere (CONT.12, CONT.27; Q10 interim rule and note gone); `multiple` and several-right guess chance gone (CONT.24, CONT.38); `dontKnow` refused on `question`/`quiz-question` (Q41; LES.9, REV.9, QUIZ.19); review `reference` screen via `openLesson` (REV.10, LES.27); menu `xp`, `remedial`; summary `band`, `blownOff`, quiz `right`/share `score`/QUIZ.24 `passed`; `status(now, utcOffset)` with goal 40, today, pace, completion, progress (XP.22, XP.24-27); CLI to match; goldens unchanged. Front-end leftovers moved to I5.18. Q43 filed (stepped parts reveal right/wrong in quizzes and the diagnostic).
- 2026-12-02 Q43 answered (content): stepped questions stay in quizzes, course exams and the diagnostic and unfold as CONT.27 (next part after a right one, end at the first wrong); no part marked and no solution until the quiz ends (none in the diagnostic); "I don't know" on a diagnostic part ends it wrong (G-CONT.27); CONT.27, QUIZ.20, PLACE.13, decisions.md, screens.md changed; no record change; code: core none (I5.17 already does this), front-end marks to I5.18.
- 2026-12-02 I5.18 (I, 674f8f2): desktop and web on screens 2: selfrate, confidence, ratings and second opinion removed (Runtime::secondOpinion, claude/opinion.*, SelfrateCard.qml); "Don't know" only in the diagnostic (Q41); stepped parts unmarked on quiz/placement questions (Q43, CONT.27); openLesson and reference back (REV.10); quiz deadline sends `{answer:""}` (QUIZ.23, screens.md); summary band/blownOff, menu goal/pace/progress/completion with UTC offset (XP.10, XP.17, XP.22, XP.24-27); `begin({kind:"start"})` throws (Q35); calibration/prediction gone from status and CLI (Q38); new web screens tests; leftovers queued as I5.18a and in I5.19.
