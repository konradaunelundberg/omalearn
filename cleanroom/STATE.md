# Clean-room state

The queue for the clean-room rewrite (process: `cleanroom/README.md`). Each session takes the
first open task whose inputs exist. Mark `[x]` when done and add a line to the log.
Roles: **S** = spec agent (sees the sources), **I** = implementation agent (never sees them).

## Review findings

- [x] **R20261203-05.1** (S) CONT.23 drops a sourced reason for multiple choice: the source keeps multiple choice for long computations (an integral) because free response "can be less forgiving to small errors" and an answer matching no option tells the learner in the moment to check their work (jm:math-academy-podcast-7-part-1, the 13:33 passage, lines ~132-138). CONT.23 keeps only "typing the answer would be a burden", so a long computation with a short typed answer reads as free response; spec/lesson-style.md 5.2 (rewritten in e7a79cf) inherits the narrowing. Add the forgiveness reason to CONT.23 (multiple choice also where a long working makes small slips likely and an off-list result signals a slip), then align lesson-style 5.2.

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

## R2 Review (recurring job, 2026-12-03)

The 24h review (one code reviewer, one spec reviewer). Spot-checks of quizzes, remediation, facts
and placement against the sources found no disagreement and no gap the sources answer; the old
models are gone (I5.19 holds) and no learning logic sits in the front ends. In this order:

- [ ] **R2.2** (I, tools) `bin/ci` runs `apps/web/build` and `apps/web/test/run` when emsdk is
  present (note otherwise, as for Qt), and `ctest --parallel 3`. Defect: the web front end was
  untested by CI; a stale wasm failed 17 of 31 web tests with CI green. ctest 21 s to 12.6 s.
- [ ] **R2.3** (S) FACT.8 ignores the mastery floor: a floor topic with a schedule from another
  course gets fact drills, one without does not, though GRAPH.12 counts both learned. Make facts
  follow the floor as GRAPH.33, SEL.6, QUIZ.10 do (FACT.8, G-FACT.4, decisions row, glossary
  "eligible fact"); then an I line for the fact-practice task (I5.42).
- [ ] **R2.4** (S) SEL.7 (most recent lesson pass starts the 24 h hold) vs G-SEL.2 and its
  decisions row ("first passed"): they differ after a relearn (REM.19). Make them agree; check
  the sources for which pass.
- [ ] **R2.5** (S + tools) Gate check `wrong-options-unexplained`: `studio/README.md:123,135` rests
  it on CONT.18/CONT.41, which do not say it (CONT.18: one worked solution; CONT.41: optional
  per-wrong-answer notes, only the matching one shown); on by default yet the default genre
  (mathematics) turns it off. Cite it as a studio rule, make the default and the genre switches
  consistent; philosophy may rather use CONT.41 notes than rebuttals in the solution.
- [ ] **R2.6** (S, after R2.1) Make `spec/lesson-style.md` subject-neutral: move mathematics-only
  rules (1.1 and 2.3 examples, 4.3-4.7 displays and ranges, 5.5, 6.5-6.6, 8.3-8.5 LaTeX and
  spelling, 9 number templates) into `studio/genres/mathematics.md`; drop philosophy.md's
  exemption sentence; fix mathematics.md:3 "applies as it stands". Also philosophy.md:12-15: its
  five-move KP order makes 5 KPs typical and the moves are not one skill in rising difficulty
  (GRAPH.5, GRAPH.6, CONT.29): a topic picks 3-4 moves cumulatively, the last exercising the rest.
- [ ] **R2.7** (I) Remove production code only tests call, and test what the engine runs:
  `topicDistance`/`linksDown` (graph.cpp:475-507) duplicates `linkDistances`; `leagueMembers`,
  `weekEnded` (xp.cpp) unused by the runtime (test XP.30/XP.32 through `Runtime::settle`/`status`);
  `createRng` = `Rng(seed)`; menu.cpp re-defines `valueAt`/`contains` from util.h. `bin/golden`:
  only the two xp entries may change. About 70 lines, 4 public functions gone.
- [ ] **R2.8** (I, after R2.1, R2.6) Mechanical lesson-style rules as `style:` warnings in
  `omalearn course check` (validate.cpp near 374-415): KP title <= 10 words (2.4), explanation
  <= 120 (2.5), intro 60-160 words of prose and no headings/lists/tables/links (3.1, 3.5), 2-5
  example steps with goal <= 8 words (4.2), no two items in a KP share an answer (5.7, which says
  "checked by the generator" but nothing checks it). Mark them [checked]; tests on mock items.
  Gain: six reviewer-checklist items automatic. (Rule numbers as after R2.6.)
- [ ] **R2.9** (I, contract addition) One graph layout in the core: `graph()` adds `row`, `x` per
  topic and `rows`, `widest`; desktop `study.cpp:98-158` and web `graph.js:20-54` drop their two
  copies (which already differ in the root sort key). About 90 front-end lines for 40 in core,
  tested once. `spec/screens.md` `graph()`.
- [ ] **R2.10** (I) One data-folder module for CLI and desktop (`apps/common/datafolder.{h,cpp}`,
  std only): `lastCourse`, record lines, `otherGraphs`, append, atomic save, now twice in
  `apps/cli/main.cpp:337-457` and `apps/desktop/study.cpp:48-85,387-404` (they differ in
  blank-line and sort handling); removes the `omalearnMoveOldLayout` extern hack.
- [ ] **R2.11** (S) Duplicated decisions: G-SEL.3 decides what G-REV.5 does (a failed review's own
  review waits 24 h): retire G-SEL.3, SEL.8/SEL.9 cite REV.23 and G-REV.5, fix G-REM.1's mention
  and the decisions row. LES.3 restates GRAPH.5/GRAPH.6 (KP order, 3-4 count): cut to "any count
  runs the same", citing them.

Not filed: parsing each record line once instead of twice (`record.cpp:92-140`) until a timed
replay of a long record shows a gain; `desktop_tests::multistepRuns` (6.3 s) worth a profile.



- [ ] **R2.12** (I, tools; job 116) `tools/course/model-check` defects seen on a real course: (a) the
  solve parser takes the text after the first colon of the first line, so a reply that reasons
  first ("X (a → b): ... ANSWER: E ...") is reported "no answer" although its pick is the key;
  find `ANSWER:`/`AMBIGUOUS:` anywhere in the reply. (b) Findings are cut at 160/200 characters,
  so the reviewer (and a fixer) cannot see every flagged claim of a source check; print them
  whole. (c) The source check needs more than the $0.10 per-call default on long passages (half
  the calls failed); default `--max-budget-usd` to what a source call needs. Tests on the stub.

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

- [ ] **I5.39d** Supplemental replay (A1 audit, R1.6; PLACE.21, PLACE.31, PLACE.32, QUIZ.51,
  G-PLACE.17): replay every standing diagnostic answer and every assessment answer (QUIZ.51) on
  the graph since the first diagnostic or last clean slate, weighed by PLACE.16; targets are
  never-asked scope topics at replayed 0; ask if a pool topic reaches a target; at the end (or at
  once with no question) credit by PLACE.21 except topics that lost credit since. Record:
  assessment answers kept for replay, credit-loss times. Q50: an owed or unfinished supplemental
  diagnostic is an added task and holds back the course's lessons as the first one does (SEL.5,
  PLACE.32); it pauses across a course switch and resumes (PLACE.33); scope topics learned before
  it starts are not asked. Tests (PLACE.32, SEL.5 test lines). Depends on I5.12, I5.38b, I5.39c.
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
- [ ] **I5.48** Select and note follow-ups (Q44-Q46; CONT.36, CONT.40, CONT.41, CONT.42): a blank
  marker `[[n]]` inside TeX math (`$…$`, `$$…$$`) shows its drop-down in place in desktop and web,
  and blank options render as Markdown with math; a format-1 note whose `match` the format-1 rules
  grade right loads with a warning naming the item; add the CONT.40, CONT.41 (select notes in blank
  order) and CONT.42 (math blank and options) test lines as tests.
- [ ] **I5.49** Per-course multisteps and the holistic offer (Q51, Q53; CONT.35, CONT.49, GRAPH.40):
  (a) each entry of format-2 `courses:` may list its own `multisteps` (same fields as now);
  top-level `multisteps` keep loading and belong to the first course, so old packs are unchanged.
  Only the enrolled course's multisteps are served by CONT.35 and the CONT.51 immediate offer; a
  required one counts only in its own course's completion, progress and estimate; one already on
  the menu or under way stays until finished after a course change or promotion. (b) Holistic mode
  is offered only when the course allows it and has at least one holistic topic; otherwise the
  switch is not shown and the input is refused. `spec/course-format.md` (replace the "listed at
  the top only, beside the first course" rule), `spec/screens.md` if the switch's presence changes,
  fixture `tests/fixtures/sequence`, CLI, desktop and web, tests (CONT.35, GRAPH.40 test lines).

- [ ] **I5.50** Flags everywhere and reference mode around quizzes (Q55, Q56; LES.27, LES.28,
  G-LES.10, G-LES.11): (a) a flag can be sent on any content item on screen in every task, not only
  lessons: a review's question and solution, a multistep's context, question and solution, a quiz
  question while its clock runs and the end-of-quiz solutions, a diagnostic question, a fact drill
  question, and the introduction and worked examples in reference mode opened from the menu or from
  a review or multistep; a flag changes no outcome, event, score, schedule or XP and neither stops
  nor adds to a quiz clock. (b) Reference mode is refused from the menu while a started quiz's clock
  still runs after the learner left it, until the quiz ends; a paused diagnostic keeps allowing it
  (as I5.35 built; add the test). `spec/screens.md` (flag input on these screens),
  `spec/record-format.md` if a flag's item naming needs the new item kinds, CLI, desktop and web,
  both i18n folders if text changes, tests (LES.27 and LES.28 test lines).
- [ ] **I5.51** Learner-wide XP and full mastery (Q58-Q60, Q64, Q65; XP.35, G-XP.17, SEL.8,
  SEL.15, SEL.19, REP.27): (a) XP, the daily goal, pace and the league are the learner's: `status`
  reads the `xp` of every `finished`, and the `goal`, `leagues` and `league-settled` events, from
  this record and every record given to `otherGraphs` (skipped ones too), merged by `at` (this
  record first at equal times): `xp.total`, `today`, `goalMet`, `pace`, the league's `weekXp`,
  tier and opt-out, and `settle`'s "settled already", all across graphs; new events still go to
  this record; the quiz clocks (QUIZ.6, QUIZ.8, QUIZ.48) count only this record's awards. A lone
  record is unchanged. (b) Topic state `mastered` is the mastery floor or progress 1 (`reps` ≥ 5),
  not a 30-day interval; front ends show no separate mastered fill (`manual/02-studying.md` too);
  run `bin/golden` and check each changed state. (c) Tests for the XP.35, SEL.8 (pre-enrolment and
  owed diagnostic), SEL.15 (another graph's due topic starts a stretch) and SEL.19 (counts per
  menu) test lines, and the REP.27 test line on `reps` 4. `spec/record-format.md`,
  `spec/screens.md` as changed; CLI, desktop and web; i18n if text changes.

- [ ] **I5.52** Tests for the Q67-Q69 answers (FIRE.9, FIRE.18, FIRE.27, LES.25): the FIRE.9 chain
  test (A fails at day 7, B-D due with ≈ −0.586; D passed with A-C at speed ≥ 1 knocks them out), the
  FIRE.18 flip test (speed just under then just over 1), and `tests/sim` reporting a learner under
  90% first try as outside the LES.25 yardstick and reviews after the last lesson apart from FIRE.27's
  count. Gain: four new test lines checked; engine unchanged unless a test fails.

- [ ] **I5.53** The Q70-Q76 answers (GRAPH.37, SEL.31, QUIZ.40, QUIZ.42, QUIZ.43, QUIZ.45, QUIZ.46):
  (a) a course with the final exam on is complete only once a final is passed: `status`
  `courses[].complete` false during the review period (`exams.reviewPeriod` marks the instruction
  phase done), choosing a course in its review period does not promote; a passed final is kept, so a
  topic lost and relearned afterwards completes the course again with no new period or final, and
  switching the final on for such a course starts none; (b) a final running when its period ends
  (a topic lost credit during it) counts if passed and earns no retake if failed; (c) tests for the
  new test lines: SEL.31 (lost topic mid-period, fresh count), QUIZ.40 (markers set below progress,
  passed while in another course), QUIZ.42 (due exam with nothing eligible), QUIZ.43 (window kept
  for the next exam, other course's exam off the menu), QUIZ.45 (final retake topics), QUIZ.46.
  `spec/screens.md` (`complete`), CLI/desktop/web if they show completion. Engine unchanged except
  (a) and, if not built so, (b).
- [ ] **I5.54** Progress with a review-period share (R20261202-13.1; XP.27, G-XP.18, GRAPH.37,
  SEL.31, QUIZ.46; re-check QUIZ.40, QUIZ.50). Progress units: one per course topic plus one per
  required multistep; instruction share = done units / all units. Final off or a final passed:
  progress = instruction share. Final on, none passed: 0.97 x instruction share + 0.02 x review
  share, where review share is 0 outside a review period and, inside one, the fraction of course
  topics with a passed explicit or implicit repetition event since the period began (the QUIZ.41
  count): 97% at the end of the instruction phase, 99% exactly when the final is due, 100% on a
  pass. Instruction phase done and completion read learned topics, passed multisteps and passed
  finals, never progress = 1. Midterm markers keep reading progress. Tests name XP.27 (final-on
  figures), GRAPH.37 (all learned, progress 97%, phase done), SEL.31 (reviews raise progress in
  the period), QUIZ.46 (pass gives 100%). `bin/golden` only if goldens use a final-on course.
- [ ] **I5.55** The Q77-Q82 answers (QUIZ.48, QUIZ.49, QUIZ.50, G-QUIZ.18, PLACE.35,
  G-PLACE.18, PLACE.26, PLACE.37, G-PLACE.19). (a) QUIZ.48: the 500 XP practice-test count runs only while the marked course is enrolled and is kept across a
  change of course (no reset on enrolment); a test due when the learner moves away stays due, off
  the menu, and is back on return. Record replay follows the same rule. Tests: 300 XP in the marked
  course, 400 in another, back: 199 more give no test, 200 give one; a due test leaves the menu on a
  change of course and returns, still due, on coming back. (b) Tests only, as built: QUIZ.49 a due
  test with no eligible topic is off the menu and refused, then on it with 1 question once one
  topic is eligible; QUIZ.50 replaying a record after the author changes the table value shows the
  new value, and with the mark removed the progress share. (c) Q80, test only, as built: PLACE.35
  with a one-question last knowledge point on A: A wrong, then a descendant right, re-asks A with
  that same question, and its new answer replaces the old. (d) Q81, test only, as built: PLACE.37
  r is the reps at the refresher's end (T at reps 3 at its start, a review passed during the pause
  leaving reps 4, b = 1 gives 2.5). (e) Q82, test only, as built: PLACE.26 a refresher with every
  course topic learned by lesson and T (reps 1) answered wrong once removes T's credit and offers
  its lesson again; its supplemental half (no learned topic in scope) lands with I5.39d.
  `bin/golden` only if goldens change.

- [ ] **I5.56** The Q83-Q87 answers (PLACE.38, G-PLACE.20, SPEED.12, GRAPH.33). (a) Q86, change: a
  clean slate is accepted with a task open on another graph; that task stays unfinished and resumes
  with its answers (LES.22, REV.22); begun tasks holding a topic of the wiped graph are dropped unrun
  (no events, remedial reviews or retake); drop the "Finish the open task first." refusal and its
  strings if unused. (b) Tests only, as built: Q83 accuracies (0.6, 0.9) and overall accuracy
  unchanged by a clean slate; Q84 a waiting quiz whose eligible topics are all on the graph leaves by
  QUIZ.52 with no retake, one with an eligible topic of another graph stays, a due practice test stays
  due off the menu until the new diagnostic credits a course topic; Q85 a floor topic with an earlier
  schedule loses it, stays learned, the diagnostic does not ask it, and a course topic whose only
  prerequisite is it is a lesson candidate after the diagnostic. Tests name PLACE.38 (and SPEED.12,
  GRAPH.33). `bin/golden` only if goldens change.
  (c) Q87, change (PLACE.36, PLACE.37, G-PLACE.19): a refresher is accepted while a task is begun on
  any graph; that task stays unfinished and resumes with its answers (LES.22, REV.22), a quiz under
  way keeps its clock (QUIZ.18). Keep refusing while a first, supplemental or refresher diagnostic
  of the same course is owed or not ended; one paused on another course does not block. At the
  refresher's end a begun review of a topic it leaves unlearned, and a begun lesson attempt of a
  topic it credits, are dropped unrun with no event; any other begun task resumes (a review of a
  re-credited topic applies its event to the new schedule, reps = v; a quiz, exam or practice test
  under way applies events at its end only to topics learned then, its score counting every
  answer). Drop the open-task refusal and its strings if unused. Tests from the PLACE.36 and
  PLACE.37 test lines (review resumed after a refresher; no second diagnostic while one is
  owed/paused; course B's paused diagnostic does not block A; v = 0 drops a begun review of T, v = 2
  keeps it and its pass applies at reps 2; crediting L drops a begun lesson attempt of L).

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

- [x] Q44 (from I5.31) CONT.42: the spec does not say how a blank is marked in a select prompt;
  the code uses `[[n]]`, counted from 1 (`spec/course-format.md`). Confirm or give the marking.
  Answer: `[[n]]` confirmed, counted from 1 in the order of `blanks`. The marking is a file detail
  the sources do not touch (no gap); what they do say (podcast 7-1, 34:00-35:46) is that blanks
  sit in the flow of the text or inside typeset mathematics (a system with its brace, matrix
  entries) and that an option may itself be mathematics. So a marker may stand inside TeX math,
  and blank options are Markdown with TeX math, like choice options (were plain text). CONT.42
  (one clause) and its test line, `spec/course-format.md` (`select` row) and `spec/screens.md`
  (`prompt`, `blanks`) changed. Old packs load as before (plain text is valid Markdown).
  Code: yes, new I5.48 (markers inside `$…$`/`$$…$$`, options rendered as Markdown with math).
- [x] Q45 (from I5.31) CONT.41: when several blanks of a select question are wrong and have notes,
  the code shows all their notes, joined by a blank line. All, or only the first?
  Answer: all, in blank order. Sources silent on several notes; the feedback they ask for says, for
  a problem answered wrong, what to do differently
  (jm:the-biggest-lever-you-can-pull-to-make-learning-fun-is-to-not-overwhelm-the-learner), and
  each wrong blank is its own foreseen slip, so showing only the first would leave the others
  without it. CONT.41 (one sentence) and its test line, G-CONT.5 and its row,
  `spec/course-format.md` and `spec/screens.md` (`misconception`: in blank order) changed.
  Code: no (I5.31 shows them all, joined by a blank line); I5.48 adds the CONT.41 select test.
- [x] Q46 (from I5.31) CONT.41, CONT.48: in format 1 a note whose match is a right answer is
  allowed (never shown, no error; format 2 refuses it), and select questions are accepted in
  format 1 too. Intended?
  Answer: (a) not an error, yes, but a warning. A note is for a wrong answer (CONT.41) and such a
  note can never show; format-1 breaks load as warnings naming the item (CONT.36), as notes on a
  stepped or select question itself already do. Format 1 cannot refuse it: its tolerance and case
  leeway (CONT.48) make some notes right that the author meant for wrong answers. (b) yes: format 1
  is a package without `format` and differs only where listed; every kind and field of format 2
  (`expression`, `stepped`, `select`) may be used in it, as I5.4 already did for `expression` and
  `stepped`. CONT.40 (two sentences) and its test line, CONT.36 (range now CONT.37 to CONT.40),
  G-CONT.16 and its row, `spec/course-format.md` ("Format 1": kinds sentence, note bullet) changed.
  No pack change. Code: yes, new I5.48 (the load warning).
- [x] Q47 (from I5.32) CONT.51, SEL.23: "when selection offers nothing" is read as: the menu, as
  worked out, has no selected lesson and no selected review (SEL.23's own outcome); added tasks
  (a waiting quiz or retake, a returned or remedial lesson, the owed diagnostic) do not stop the
  required multistep being added at once. Should any added task hold it back instead?
  Answer: the reading is right; no added task holds it back. Sources silent on this case; a
  required multistep is a course unit like a topic (jm:math-academy-podcast-1), and a topic's
  lesson is offered beside a waiting quiz or remedial lesson rather than after it; the multistep is
  only an offer that hides nothing (CONT.43), so it costs the added tasks nothing. CONT.51 (one
  sentence) and its test line, G-CONT.23 and its row changed. Code: no; I5.32b adds the CONT.51
  test case with a quiz waiting.
- [x] Q48 (from I5.32) CONT.44, CONT.45: a multistep's answers are counted for speed (SPEED.7)
  when it ends, just before its events are applied, as a quiz's are; nothing of an unfinished
  multistep counts. Confirm, or should each answer count for speed as it is given?
  Answer: confirmed. Sources give no moment; speed is read at each event after its task's answers
  are counted (SPEED.18) and the events wait for the end (QUIZ.31 as CONT.45), so one moment serves
  both; counting as given would let an unfinished run move speeds while its events are held back. A
  multistep never counts a question as unanswered (every one is asked; it resumes). CONT.45 (two
  sentences) and its test line, G-CONT.18 and its row changed. Code: no; I5.32b adds the CONT.45
  test (unfinished run moves no accuracy).
- [x] Q49 (from I5.34) GRAPH.37, GRAPH.38: choosing a course that is already complete and has a
  next course promotes the learner at once (built so). Intended, or may the learner stay in it?
  Answer: intended; the learner stays by test-prep mode. The sources make test-prep mode the way to
  keep working in a finished course instead of being promoted (book p. 451), so a complete course
  promotes unless that mode is on (or it is in its review period, SEL.31). For that to work on
  going back, test-prep mode may be switched for any course the learner could choose, not only the
  enrolled one, and is read when the course is chosen. GRAPH.37 (two sentences) and its test line,
  SEL.29 (one sentence) and its test line, G-GRAPH.14, G-SEL.13 and their rows changed. Code: yes,
  I5.37b widened.
- [x] Q50 (from I5.34) PLACE.31, PLACE.5: does an owed supplemental diagnostic block the course's
  lessons as the first diagnostic does? Now only computed (`supplementalDue`), blocks nothing
  (running it is I5.39d).
  Answer: yes. Sources silent on blocking; the supplemental is given to bring an out-of-date
  profile back up to date (book p. 380), the tutor example assesses before teaching when holistic
  mode widens the scope (book p. 457), it runs by the rules of any diagnostic (PLACE.32), and it is a
  handful of questions. It is an added task; while owed or unfinished no lesson of the course is
  offered; it pauses and resumes as PLACE.33; a topic learned before it starts is out of its scope.
  PLACE.32 (three sentences) and its test line, SEL.5 (one sentence) and its test line, G-PLACE.17
  and its row changed. Code: yes, I5.39d widened.
- [x] Q51 (from I5.34) GRAPH.40: the holistic switch shows whenever the course allows it, even
  when the course has no holistic topics (no lower course). Should it be offered only when there
  are holistic topics?
  Answer: yes, only when the course has holistic topics. The sources define the mode only by the
  lower-grade gaps it fills (book p. 457); with no holistic topics (no lower course, or lower
  courses adding nothing beyond the course, foundations and floor) it would change nothing. It is
  then not offered and cannot be switched on. GRAPH.40 (one sentence) and its test line, G-GRAPH.15
  and its row changed. Code: yes, new I5.49.
- [x] Q52 (from I5.34) PLACE.5, PLACE.33: returning to a course whose first diagnostic is still
  owed, after learning one of its topics elsewhere (e.g. holistic mode): still owed? Built: no,
  unless a diagnostic was paused there.
  Answer: the build is right. PLACE.5 is judged each time the learner enters the course: an
  unstarted first diagnostic is no longer owed once a course topic is learned anywhere (Q32's
  reason: it finds the frontier of a learner with no profile on the course), while a started one
  resumes on return (PLACE.33; the sources' learner quits a diagnostic part way, changes course and
  comes back). PLACE.5 (one sentence) and its test line, G-PLACE.1 and its row changed. Code: no.
- [x] Q53 (from I5.34) GRAPH.37, CONT.49: in a package of several courses, which course do the
  multisteps belong to? Built: the first (they hold back only its completion, count only in its
  progress, and are still offered in later courses). Should `courses[i]` list its own
  multisteps, or should they stop being offered once the learner moves on?
  Answer: both. Each course holds its own multisteps (CONT.30: a course holds them; the sources
  serve them in the courses that have them and tie required projects to one course,
  jm:the-future-of-multistep-tasks-on-math-academy, jm:math-academy-podcast-1). Only the enrolled
  course's are served (CONT.35); a required one counts in its own course's completion and progress
  only; after promotion or a course change the old course's are no longer served until the learner
  returns, but one already on the menu stays until finished (CONT.43). CONT.35 (three sentences)
  and its test line changed; no gap. Code: yes, new I5.49.
- [x] Q54 (from Q49 answer, spec) PLACE.5, GRAPH.37: a podcast passage (4-1, about 1:13) says learners
  promoted into a test-prep course place out of much of it. Re-read: does promotion start a diagnostic
  in the new course (PLACE.5 now rules that out), or is it only credit already earned? Notes in
  `cleanroom/notes/graph.md`.
  Answer: only credit already earned; promotion starts no diagnostic. The passage (podcast 4-1,
  1:12:57-1:13:01, jm:math-academy-podcast-4-part-1) names no test: learners can enter the test-prep
  course only by finishing the fundamentals course, which was built to bring them most of the way,
  so they arrive already past most of its 250-300 topics and work only the thin layer of hardest
  topics near its leaves. No source puts a diagnostic after promotion (book p. 409 speaks only of
  reviews carrying over). The mechanism is the shared topic state the spec already has: a topic
  learned in one course counts as learned in every course containing it (GRAPH.2, book pp. 72-73).
  How much is credited is just the overlap; the sources give no share beyond "a large part". PLACE.5
  (one sentence widened, podcast 4-1 cited) and its test line, GRAPH.37 (one sentence widened) and a
  new test line, G-PLACE.1 and G-GRAPH.14 texts and rows changed. Code: no (no behaviour changed: the
  widened sentences follow from GRAPH.2 and the existing PLACE.5 rule; the two new test lines are
  added to open I5.39a).
- [x] Q55 (from I5.35) LES.27, G-LES.10, PLACE.33: does "refused during diagnostics" also cover a
  diagnostic paused on the menu? I5.35 read "during" as "while answering it", so reference mode
  opens from the menu while a diagnostic is paused.
  Answer: I5.35's reading is right. The sources ask for a diagnostic taken without outside help but
  say breaks are fine (book p. 443, pp. 447-448); nothing speaks of reference mode during a pause.
  A pause holds no question open (PLACE.33), and refusing it while paused would take reference mode
  from the reviews and other-course lessons the learner may do meanwhile, which the sources always
  allow (REV.10, book p. 464). So a diagnostic blocks it only while being answered. Same check for
  quizzes: a quiz blocks it from start to end, also when left with its clock running (QUIZ.16,
  QUIZ.18). LES.27 (two sentences, book p. 443 cited) and its test line, G-LES.10 text and row
  changed. Code: yes, test only for the paused diagnostic; the quiz-left case may need a fix (new
  I5.50 (b)).
- [x] Q56 (from I5.35) LES.28, G-LES.11: are flags allowed outside lessons (a review's or
  multistep's question or solution, reference mode opened from the menu)? I5.35 offers flags only on
  lesson screens and asides over a lesson; reviews, multisteps and the menu refuse them.
  Answer: yes, everywhere. The one source (book p. 428, jm:the-math-academy-way-faq) invites a flag
  whenever the learner finds content that could be explained better and names no task; "while
  working in a lesson" was a narrowing. LES.28 now covers any content item on screen, in any task
  (lesson, review, multistep, quiz and its end solutions, diagnostic, fact drill) or in reference
  mode opened from anywhere; still never evidence. LES.28 and its test line, G-LES.11 text and row
  changed. Code: yes, new I5.50 (a).
- [x] Q57 (from I5.35) LES.8: must "continue" be its own input, or is `proceed()` after the
  feedback screen enough? I5.35 used `proceed()` and says so in `spec/screens.md`.
  Answer: `proceed()` is enough. The sources (book p. 428, FAQ) require only that the learner moves
  on by their own act once they have understood the solution, never on a timer; they are silent on
  the control. What matters is that giving an answer always returns the result and solution screen,
  never the next question. LES.8 (two sentences) and its test line changed; no gap. Code: no.

- [x] Q58 (from I5.36) REP.7: a review of another graph begun from this course's menu writes to
  that graph's record, so its XP counts only there. Should it count toward this course's daily goal
  and league?
  Answer: yes. The sources tie XP, the daily target, pace and the weekly leagues to the student
  (book pp. 152-153, 309-310, 387) and never split them by course; they assume one graph. So XP,
  the goal, pace and the league standing are the learner's, across every graph, whichever menu a
  task was begun from; a goal change, opt-out and settled week hold for all graphs. Only the quiz
  clocks stay per graph, so one piece of work brings at most one quiz due. New XP.35 and test
  line, new G-XP.17 (text and row); `spec/record-format.md` (the runtime reads `xp`, `goal`,
  `leagues`, `league-settled` from every `otherGraphs` record, skipped ones too, merged by `at`;
  new events still go to the studied course's record; a lone record is unchanged) and
  `spec/screens.md` (`status` xp, pace, league). Code: yes (I5.51 (a)).
- [x] Q59 (from I5.36) SEL.19: does a finished review of another graph count in this course's
  review stretch? Built: yes ("every finished review task of any kind").
  Answer: yes. The forced lesson every ~3 reviews (book p. 406) counts the learner's reviews on the
  dashboard they use, and the review served this menu's backlog. The sources have one dashboard,
  so the gap is only whose count: each course's menu counts its own graph's tasks plus reviews of
  other graphs begun from it (also counted in their own graph); tasks begun from another graph's
  own menu do not count here. SEL.19 (one sentence) and its test line, G-SEL.7 text and row
  changed. Code: test only (I5.51 (c)).
- [x] Q60 (from I5.36) SEL.15, SEL.18: is another graph's due topic part of this course's backlog,
  so it can start a review stretch that holds back new lessons? Built: yes, and a learner who skips
  that review sees no new lessons.
  Answer: yes. Selection works over the whole profile (book pp. 409-410, FAQ), due work no lesson
  can knock out gets its explicit review at once (p. 421), and lessons are forced only every ~3
  reviews (p. 406); a topic of another graph is like one accepting no implicit credit (SEL.13).
  Holding lessons back until the review is done is the method's intent (tasks are not left to be
  avoided, p. 422). SEL.15 (two sentences) and its test line, G-REP.11 text and row. Code: test
  only (I5.51 (c)).
- [x] Q61 (from I5.36) G-REP.11: should a record that no longer replays with its present pack be
  skipped like a missing pack? Built: yes.
  Answer: yes. Sources silent. A pack that cannot rebuild the record means the content learned is
  not there to ask about, the same case as a missing pack; skipping keeps this course usable and
  changes nothing in that record. Its XP and league events still count (XP.35), needing no pack.
  G-REP.11 text and row, `spec/screens.md` (`graphs` `missing`). Code: no (beyond I5.51 (a)).
- [x] Q62 (from I5.36) SEL.8: which graphs count as the learner's? Built: every other course with a
  record in the data folder; unenrolled ones have no schedules, so they add nothing.
  Answer: as built. A record is one learner's (`spec/record-format.md`), and the sources review
  everything learned on the system (book p. 409, FAQ); a record with nothing learned has no
  schedule and adds no review. G-REP.11 text. Code: no.
- [x] Q63 (from I5.36) G-REP.11: should the learner be told that a graph is skipped? Built: a
  notice on the menu and in `status`.
  Answer: yes, as built. Sources silent; the sourced promise is that every learned topic keeps
  being reviewed (FAQ), and only the learner can bring the content back, so they must know it is
  broken for that graph. Nothing else changes. G-REP.11 text, `spec/screens.md` (`graphs`). Code:
  no.
- [x] Q64 (from I5.36) REP.7: may a review of another graph be begun before the learner enrolls in
  this course? Built: no; the menu shows only the diagnostic then (PLACE.5).
  Answer: as built. The diagnostic is the first task in a course (PLACE.5), and before enrolment
  the learner has not moved to it; the reviews stay on their own graphs' menus. From enrolment on,
  with the diagnostic owed or paused, they are offered beside it (PLACE.5 blocks only lessons;
  REV.10, book p. 464). SEL.8 (one sentence) and its test line, G-REP.11 text. Code: test only
  (I5.51 (c)).
- [x] Q65 (from I5.36) REP.27: front ends now shade topics by `progress` instead of the earlier
  learned and mastered fills. Should "mastered" still be shown separately?
  Answer: no. The sources give one shade, light just after the lesson to dark at full mastery,
  which is months of repetitions in (book p. 404, FAQ); REP.25 has no mastery flag. Full mastery
  is the dark end, progress 1. The contract's `mastered` state used a 30-day interval (`reps` 4),
  a threshold no source gives; it now means the mastery floor or progress 1, so state and shade
  agree. REP.27 (one sentence) and test line, G-REP.10 row, `spec/screens.md` (Topic states).
  Code: yes (I5.51 (b)).
- [x] Q66 (from I5.36) SEL.22: may a `menu` event in this course's record list another graph's
  review (with `course`)? Built: yes, for reading only (`spec/record-format.md`).
  Answer: yes, as built. Such a review is offered on this menu (SEL.8) and kept like any task
  (SEL.22, book p. 422), so the menu as offered lists it; replay works the menu out again and
  never acts on `tasks`, so nothing depends on it. No change. Code: no.
- [x] Q67 (from I5.20) LES.25, FIRE.27: what learner do the yardsticks assume, and over what span
  does FIRE.27's "about one review per topic" count? Built (`tests/sim`, `docs/simulation.md`):
  independent right answers with p 0.8; the count runs until the last lesson passes (1.04 at p 0.8),
  since afterwards nothing knocks reviews out (3.36 over 90 days). LES.25 fails at p 0.7 (93.8%
  first try) and p 0.6 (83.7%; 97.4% within two).
  Answer: the sources say. Both yardsticks are averages over the method's real learners using it as
  intended (book pp. 305, 384, 397); a perfect learner would need fewer reviews (book p. 384), and a
  learner failing more than 1 lesson in 10 is the sign of misuse (book p. 431, REM.28), outside the
  yardsticks: p 0.6 (83.7%) is such a learner; p 0.7 is a weaker-than-average learner, not a course
  fault. The per-topic count runs while the course is being learned, first lesson to last topic
  learned ("courses can be learned with", book p. 384; lessons assumed never to run out); the
  per-lesson figure is over a long profile with lessons still coming (book p. 406); time after
  lessons stop is counted by neither. LES.25, FIRE.27 sentences and test lines. No gap. Code: no
  (the simulation already counts over this span).
- [x] Q68 (from I5.20) SPEED.9, SPEED.10, FIRE.18: propagation lifts credit receivers' speed (right
  answers travel down, wrong ones up): mean receiver speed 1.55 at p 0.8 and 1.22 at p 0.6, so
  FIRE.18 blocks 6.7% and 42% of credit. Near speed 1 (0.9-1.1) 45% of offers are blocked, and a
  learner at p 0.8 sees about 2.3 block/allow flips in 90 days. Is the upward bias as the sources
  describe, and do they give anything that steadies FIRE.18 near 1?
  Answer: yes, as built. The drift is the sourced one-way propagation (book p. 370: right answers
  down, wrong ones up; logic of book p. 364), so components of work done well run fast and take
  credit; the sim's independent answers make it look larger than for a real learner, whose success
  above implies skill below. The sources give FIRE.18 as a plain switch ("whenever" speed < 1, book
  pp. 263-264) with recency weighting (SPEED.8) as the only smoothing; no hysteresis or band, so
  none is added. SPEED.9 and FIRE.18 now say this, with test lines. Code: no.
- [x] Q69 (from I5.20) FIRE.9, REP.16, REP.22: one failed review on a low topic made up to 4 topics
  of a 5-topic chain due at once; at p 0.6 the backlog grows (46% of reviews fail, 16 reviews per
  topic in 90 days, topics due per morning 0.66 -> 2.1 over two weeks). Do the sources limit how far
  implicit penalties reach or how many reviews they may make due at once?
  Answer: no limit, as built. Penalties climb as many layers as the graph goes ("growing trees",
  book p. 365); no cap on reach or on topics made due appears anywhere. What the sources give
  against the pile is already specced: the early discount (REP.16), speed scaling of losses
  (REP.19, SPEED.10 lowers advanced topics' speed after failures below), compression with full
  knock-outs (SEL.16, FIRE.25: one pass high in a full chain clears it), and review stretches that
  hold lessons back while a backlog lasts (SEL.18-SEL.20, book pp. 405-406, which calls such spells
  normal). A learner failing 46% of reviews is outside the method's yardsticks (REM.28, no engine
  action). FIRE.9 now states the unlimited reach and the clearing path, with a test line. Code: no.
- [x] Q70 (from I5.38a) SEL.31, QUIZ.41: if a course topic stops being learned during the review
  period (it loses its credit), the course is no longer complete. As built, the period ends with
  its passed-event tally and any due final or final retake. Once the course is complete again, it
  restarts with a fresh tally. Is that intended, or should the period (and the tally) survive?
  Answer: intended, as built. The sources order the phases, instruction then a pure review period
  then the final (podcast 6-3); a lost topic needs its lesson, which the period never offers, so the
  period ends with its count and any waiting final or final retake, and the next end of the
  instruction phase starts a fresh one: the final follows a review of the whole course after its
  last topic was learned. Added: a final already running when the period ends still counts if
  passed and earns no retake if failed (QUIZ.46). SEL.31, QUIZ.46 sentences and tests, G-SEL.14,
  G-QUIZ.16 rows. Code: yes (test the running-final case, I5.53).
- [x] Q71 (from I5.38a) QUIZ.43: the start window is kept per course with the exam settings. It
  applies to every due exam and retake of that course until someone changes it. Should it instead
  belong to one due exam and lapse once that exam is taken?
  Answer: no, as built. The sources want exams sat in class, never begun at home unscheduled
  (podcast 1: available from Thursday, 11:15 to 12:15, view, edit, postpone; podcast 9); a window
  kept per course until changed means one that has ended holds the next exam until the adult sets
  its time, which is their per-exam scheduling, whereas a lapsing window would open the next exam to
  any start. QUIZ.43 sentence and test, G-QUIZ.15 row. Code: no.
- [x] Q72 (from I5.38a) QUIZ.42, QUIZ.52: as built, a due exam (or retake) with no eligible course
  topic stays due. It is not shown, and starting it is refused until a topic is eligible again
  (one learned within the last day is not eligible, QUIZ.10). Should it be withdrawn instead?
  Answer: no, as built (stays due, off the menu, not startable, back once a topic is eligible). An
  exam is due because of the course (a marker, the period), not a topic count; the lack is brief
  (24 hours, or until a lost topic's lesson); withdrawing a final would bring it straight back
  (QUIZ.41) and a midterm would lose the adult's marker; exams never hold the menu (QUIZ.43), the
  reason QUIZ.52 withdraws quizzes. QUIZ.42 sentence and test, G-QUIZ.17 row. Code: no.
- [x] Q73 (from I5.38a) QUIZ.40, QUIZ.41: only the enrolled course's due exams are offered, and
  markers are judged against that course's progress only. Should a course's due exams (and its
  final) also be offered while the learner studies another course?
  Answer: no, as built. Progress (XP.27), the period's early reviews (SEL.30) and practice tests
  (QUIZ.48, FAQ: every 500 XP in the prep course) all belong to the enrolled course; a course's due
  exams wait off the menu until it is enrolled again. QUIZ.43 sentence and test, G-QUIZ.15 row.
  Code: no.
- [x] Q74 (from I5.38a) QUIZ.40: a marker set at or below the course's progress is spent at once,
  as is one changed or re-set below it. So is a marker passed while the learner is in another
  course: it is spent on returning, and one midterm comes if any marker was newly reached. Is
  that intended?
  Answer: yes, as built. Markers look ahead from when they are set (QUIZ.40 "set before that
  moment"; podcast 9 sets them for the class ahead of time); a late start ("a 50% mark, fine at
  53%") is a due midterm waiting, which it does. Markers passed while away count together on
  return (one midterm, as markers reached together). QUIZ.40 sentences and test, G-QUIZ.15 row.
  Code: no.
- [x] Q75 (from I5.38a) QUIZ.45: a final retake whose original topics are all no longer eligible
  (QUIZ.27) cannot be built. As built, it stays pending but is not shown. That conflicts with
  "stays on the menu until taken". Should it be rebuilt from the course's eligible topics instead?
  Answer: no rebuild. A final retake asks the original final's topics (QUIZ.27; "take the final
  again", podcast 6-3). All of them are course topics, so one losing its schedule ends the period
  (Q70), which takes the retake off the menu; while the period lasts the case cannot arise, and the
  Q72 rule covers it anyway. QUIZ.45 sentences and test, G-QUIZ.17 row. Code: no.
- [x] Q76 (from I5.38a) QUIZ.46, GRAPH.37: during the review period, `courses[].complete` in
  `status` still means every course topic is learned, with a separate `exams.reviewPeriod` flag.
  Promotion waits for the final. Should `complete` instead stay false until the final is passed?
  Answer: yes. The source says 100% now marks the end of the instruction phase, one grade of
  finishing a course (podcast 6-3). GRAPH.37 now separates the instruction phase being done (every
  topic learned, required multisteps passed) from the course being complete (that plus, with the
  final on, a passed final, kept for good: a lost topic relearned later completes it again with no
  new period or final). The review period runs from the end of the instruction phase (SEL.31);
  choosing a course in its review period does not promote. GRAPH.37, SEL.31, QUIZ.46, glossary,
  G-GRAPH.14 and tests. Code: yes (I5.53).
- [x] Q77 (from I5.38b) QUIZ.48, QUIZ.49: a practice test can be due while no topic of the course
  or its lower courses is eligible yet (QUIZ.10: a schedule at least 24 hours old), and QUIZ.49 then
  gives it no question. As built it stays due but is not shown on the menu until a topic is
  eligible. Is that right, or should it be shown (and
  refused), or not become due at all until a topic is eligible?
  Answer: as built. The sources are silent; the course exam rule (QUIZ.42) is reused: a due
  practice test is never withdrawn, waits off the menu and cannot be started while no topic of the
  course or its lower courses is eligible, and is back with one question per eligible topic once
  one is. In practice rare, since the test-prep course is reached after its lower course (FAQ;
  podcast 7-1). QUIZ.49 sentence and test line, G-QUIZ.18 text and row. Code: test only (I5.55).
- [x] Q78 (from I5.38b) QUIZ.48: the count runs "since the course became the enrolled course". As
  built a practice test waiting when the learner moves to another course is dropped, and coming
  back starts the count from 0 again, so 500 XP are needed again. Is a waiting test meant to go
  with the change of course, or to wait there for the learner's return?
  Answer: it waits. "Every 500 XP" is the course's own cadence (FAQ), so the count is of XP (XP.23)
  earned on other tasks while that course is enrolled, since its last practice test ended; time
  in another course neither adds to it nor resets it, and the count goes on from where it stood on
  return. A test due when the learner moves away stays due, off the menu, until the course is
  enrolled again, as a course exam does (QUIZ.43). QUIZ.48 sentences and test line (300 + 200 XP
  around 400 in another course), G-QUIZ.18 text and row, README state list. Code: yes (I5.55).
- [x] Q79 (from I5.38b) QUIZ.47, QUIZ.50: the record keeps no estimate; replay computes each
  practice test's estimate from the course's `practiceTest` mark in the current pack, so an author
  who changes the score table (or the full count) changes past estimates too, and a mark removed
  leaves no estimate (status then has none, as for an unmarked course). Is that intended, or should
  the record keep the estimated score as it was given?
  Answer: as built, intended. The estimate is a display read from the recorded number right and
  number of questions through the course's current mark, as progress is read from state through
  the current graph; only right or wrong per question is kept, a corrected table gives a better
  estimate, and a course whose mark is removed shows its progress share like any unmarked course.
  QUIZ.50 sentence and test line, G-QUIZ.18 text and row. Code: test only (I5.55).
- [x] Q80 (from I5.39a) PLACE.35: a re-assessment is asked "with a question not yet asked". When
  the topic's bank holds only one item that can be served, no such question exists. As built, the
  history picker shows that same item again (it was shown longest ago). Should the re-assessment
  be skipped instead, so the first answer stands?
  Answer: as built, re-ask. The sources give only "detect and re-assess" and name slips as the
  risk; a slip is caught by a second try of the same question just as well, since the diagnostic
  shows no answer or solution (PLACE.2), while skipping leaves the conflict standing. Every other
  exhausted bank reuses the question asked longest ago (G-PLACE.7, G-LES.5, G-REV.4), so the
  re-assessment uses PLACE.13's rule and is never skipped for want of a fresh question. PLACE.35
  sentence and test line, G-PLACE.18 text and row. Code: test only (I5.55).
- [x] Q81 (from I5.39b) PLACE.37: r is the topic's reps "before the refresher", but lessons and
  reviews can run while a refresher waits paused on the menu (SEL.5 holds back lessons only for
  an automatic diagnostic). As built, r is the reps the topic holds at the refresher's end, so
  work done meanwhile counts. Should it be the reps held when the refresher started?
  Answer: as built, the reps at the end. The sources average the new diagnostic into the profile
  the learner has (book p. 441; FAQ), and that profile holds the reviews and lessons done while the
  refresher waited; the refresher's credit replaces the schedule, so taking the starting value
  would throw that evidence away. A topic that lost its credit meanwhile has r = 0, one learned
  meanwhile has its new reps. PLACE.37 sentence and test line (reps 3, a review to 4, b = 1 gives
  2.5), G-PLACE.19 text and row. Code: test only (I5.55).
- [x] Q82 (from I5.39b) PLACE.26, PLACE.36: PLACE.26's test line says a diagnostic the learner
  asks for with every course topic learned has no course topic in scope and changes no state,
  but a refresher (the diagnostic a learner asks for) puts learned topics in scope (PLACE.36) and
  can lower them (PLACE.37). As built, the refresher follows PLACE.36/37 and PLACE.26's test is
  left as it was. Does PLACE.26's test line mean a supplemental diagnostic only?
  Answer: no; the test line was stale, written before the A1 audit gave the learner's own
  diagnostic learned topics (G-PLACE.2 reversed). The diagnostic a learner asks for is the
  refresher, and PLACE.26 is the book's point (p. 379-380) that a learner who passed a course's
  lessons may place lower on its diagnostic, expected and not corrected for: the refresher lowers
  or removes a learned topic as PLACE.37 gives, nothing added back for the passed lessons. A
  supplemental diagnostic still never touches learned topics (PLACE.4, PLACE.24). PLACE.26
  sentence and test line rewritten (refresher: T at reps 1 answered wrong loses its credit; a
  supplemental one changes no learned topic). Code: test only (I5.55; supplemental half with
  I5.39d).
- [x] Q83 (from I5.39c) PLACE.38, SPEED.6: are per-topic speed records part of the "topic state" a
  clean slate wipes? Built: kept, since SPEED.12 says they change only through SPEED.8.
  Answer: as built, kept. The sources wipe the knowledge profile (book p. 441), and the book names
  knowledge profile and learning speed as separate traits of a learner (p. 326); speed measures how
  fast the learner learns (SPEED.1), which a break's forgetting does not change, and the diagnostic
  that follows gives no speed evidence (SPEED.7). Accuracy records and the overall accuracy stay.
  PLACE.38 and SPEED.12 sentence and test line, G-PLACE.20 text and row. Code: test only (I5.56).
- [x] Q84 (from I5.39c) PLACE.38: do "unfinished tasks" include quizzes, exams, practice tests and
  retakes that are due but not begun? Built: only begun tasks are dropped; waiting ones are left to
  their own rules (e.g. QUIZ.52).
  Answer: as built, no. The sources wipe the profile, not the task list; every waiting assessment
  already has a rule for topics losing their schedule, so the wipe needs no new one: a quiz or retake
  with no eligible topic leaves by QUIZ.52 (one with an eligible topic of another graph stays), the
  final and its retakes leave with the review period (SEL.31, QUIZ.45), a midterm, exam retake or
  practice test stays due off the menu until a topic is eligible again (QUIZ.42, QUIZ.49). A task
  begun and not ended that holds a topic of the graph is dropped unrun: no events, remedial reviews
  or retake. PLACE.38 sentence and test lines, G-PLACE.20 text and row. Code: test only (I5.56);
  check that a dropped begun quiz or exam gives no event or retake.
- [x] Q85 (from I5.39c) PLACE.38, GRAPH.33: do mastery-floor topics stay learned after a clean slate,
  given that every topic of the graph becomes unlearned? Built: the floor rule still applies.
  Answer: as built, yes. The floor is set by the course: its topics count as mastered for anyone
  taking it (book p. 369; FAQ), and the diagnostic that follows never assesses them (GRAPH.34), so
  wiping it would leave the learner unable to start lessons on top of material nobody tests. A floor
  topic loses any schedule it held from an earlier course and stays treated as learned while the
  course is taken. PLACE.38 and GRAPH.33 sentence and test line, G-PLACE.20 text and row. Code: test
  only (I5.56).
- [x] Q86 (from I5.39c) PLACE.38: may a clean slate be asked while a review of another graph is
  open? Built: refused with "Finish the open task first." (the course's own open task is dropped).
  Answer: change, yes. The sources put the clean slate in the settings and note learners click around
  at will (podcast 5-1); the spec keeps an unfinished task and resumes it (LES.22, REV.22), and a
  clean slate leaves every other graph unchanged. So the request is accepted at any time: begun tasks
  of the wiped graph are dropped, a begun review (or other task) of another graph stays unfinished
  and resumes with its answers. Refusing adds a precondition the sources and spec do not have.
  PLACE.38 sentence and test line, G-PLACE.20 text and row. Code: change (I5.56).

- [x] Q87 (from job 109, Q86) PLACE.36, LES.22, REV.22: I5.39b refuses a refresher diagnostic while a
  task is open (and while a diagnostic is owed or open). By the Q86 answer (unfinished tasks are kept
  and resumed, the request never refused for them), should the refresher be accepted with a task
  open, the open task kept to resume? Built: refused.
  Answer: change for the open task, as built for the diagnostic. The sources let the learner trigger
  a refresher whenever they choose (book p. 441, p. 445-446) and note learners click around (podcast
  5-1); unfinished tasks are kept (LES.22, REV.22). So the request is accepted with any task begun:
  the refresher goes on the menu (SEL.26), the begun task stays and resumes (a quiz's clock runs on,
  QUIZ.18). A course has one diagnostic at a time: while a first, supplemental or refresher
  diagnostic of the course is owed or not ended, no second one is added and the one there is taken;
  a diagnostic paused on another course does not block. New (the case was already reachable through
  a paused refresher): when the refresher ends, a begun review of a topic it leaves unlearned is
  dropped unrun with no event (REV.1, as REM.31), and so is a begun lesson attempt of a topic it
  credits (SEL.5); other begun tasks resume, a review re-credited applies its event to the new
  schedule, a timed assessment under way applies events at its end only to topics learned then,
  each answer still scored. PLACE.36 and PLACE.37 sentences and test lines, G-PLACE.19 text and row.
  Code: change (I5.56).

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

  GRAPH.2; PLACE.5, GRAPH.37 widened, test lines to I5.39a). Code: no.
  lesson, review and multistep, refused in quizzes and diagnostics (LES.27, G-LES.10, REV.10,
  CONT.44); lesson screens list direct and key prerequisites (GRAPH.15); look-back and worked
  example as unrecorded asides (LES.9); feedback stays until proceed (LES.8); `flag` input and record
  event replaying to no change (LES.28, G-LES.11, CONT.20); CLI, desktop, web, i18n; map node
  placement bug fixed (helpers clashed with QQuickItem members). Goldens unchanged. Q55-Q57 filed.
  (book p. 443; LES.27, G-LES.10), and a quiz left with its clock running refuses it (QUIZ.16,
  QUIZ.18). Q56: flags on any content item in any task and in reference mode (book p. 428; LES.28,
  G-LES.11 widened). Q57: `proceed()` is enough (LES.8 test line widened). New I5.50 builds Q55/Q56.
  every other graph on the menu (REP.7, SEL.8), run, credited and recorded only in their own graph
  (`takeOtherEvents`), missing or unreplayable packs skipped and shown (G-REP.11), asides during
  such a review routed to its graph; `progress` shading per topic (REP.27); contracts, CLI,
  desktop, web, i18n, tests. Goldens unchanged. Q58-Q66 filed.
  the learner's across graphs, quiz clocks per graph (new XP.35, G-XP.17). Q59, Q60, Q62-Q64, Q66
  as built (SEL.8, SEL.15, SEL.19, G-SEL.7, G-REP.11 clarified). Q61: unfitting pack = missing.
  Q65: `mastered` state = progress 1, no separate fill (REP.27). New I5.51.
  `tests/fixtures/sim` 5 topics, `build/tests/omalearn_sim`, short run in `core_tests`); report in
  `docs/simulation.md`. At p 0.8: 99.0% first-try passes (LES.25), 1.04 reviews per lesson while
  learning (FIRE.27), fewer with weights; diagnostic leaves ~2.7-3.5 topics due on day 2 (PLACE.22).
  SPEED.15 and PLACE.40-47 not built yet, not measured. Goldens unchanged. Q67-Q69 filed.
  course, kept across course switches, v1 records load without marks; SEL.27), `set` input
  `{gravity:{topic,on}}` for the current course's topics, menu pulls marked topics and their
  unlearned ancestors (SEL.22, SEL.28, SEL.25, SEL.17, G-SEL.11); CLI `sooner`, desktop and web
  map marking, i18n, contracts, tests. Goldens unchanged. No questions.
- 2026-12-02 job 97: I5.37b (I, a96943f): per-course test-prep mode in record format 2 (`test-prep`
  event, off by default, v1 records load), `set {testPrep:{course,on}}` for any course but a
  promotion-only one, no promotion while on (SEL.29, GRAPH.37); early reviews as a third review
  kind, enrolled course, lowest memory first, after backlog reviews and before lessons, marked
  `early`, 4 XP, a fail never brings back the lesson (SEL.23, SEL.30, G-SEL.13, REV.3/4/21/23/24,
  XP.6); CLI `testprep`, desktop and web course switch, i18n, contracts, tests. Goldens unchanged.
  No questions.
- 2026-12-02 job 98: I5.37c (I, 3cf2d98): non-interference was already built by I5.13 (`buildMenu` closeness,
  `CLOSE_LESSON_DAYS`); checked against SEL.24, SEL.18, SEL.26, SEL.28, G-SEL.10, PLACE.47 and added
  12 subcases (strict 3-day bound, placed topics not passed, whole-session run, kept/pulled/remedial
  lessons count, review stretch, never barred). Tests only; goldens unchanged. No questions.
- 2026-12-02 job 99: I5.38a (I, 8c4fe6e): course exams in the core (`exam.h`): per-course final switch (off),
  midterm markers k/(N+1), spent markers, start window, review period (reviews and early reviews only)
  with the passed-since tally, final due when every course topic has passed since; one question per
  module (QUIZ.37 draw), pass at 0.9, misses to remedial reviews, one optional midterm retake, final
  retaken until passed, promotion held until then, 1.5 XP per question; `exams` record event, `set
  {exams}`, menu task `exam`, CLI `final`/`midterms`/`examwindow`, desktop and web switch and labels,
  i18n, contracts, 12 tests. Goldens unchanged. Questions Q70-Q76 filed.
- 2026-12-02 Q70-Q76 (spec): answered the I5.38a exam questions. As built: Q70 (period ends with a lost topic, restarts fresh; new: a running final still counts), Q71 (window per course until changed), Q72 (exam with no eligible topic stays due, hidden), Q73 (enrolled course only), Q74 (markers), Q75 (no rebuild). Q76 changed: `complete` waits for a passed final (instruction phase vs complete, GRAPH.37, SEL.31, QUIZ.46); passed final kept for good (G-GRAPH.14, G-QUIZ.16). I5.53 added to build it.
- 2026-12-02 job 101: I5.38b (I, a2dea42): practice tests: pack mark `practiceTest {questions, minutes, scores}` (QUIZ.47, format 2), due after 500 XP of other tasks, reset on test end or course change, never forced (QUIZ.48, XP.23); one question per topic from the course and lower courses with the module draw, time scaled when fewer topics (QUIZ.49); no pass or retake, misses to remedial reviews, estimate scaled and rounded half up shown in place of progress, "no estimate yet" before (QUIZ.50); shared assessment slot, 1.5 XP per question (QUIZ.51, XP.10); `practice.h`, `PracticeStarted`, menu task `practice`; contracts, CLI, desktop, web, nb i18n; 10 core tests plus desktop and web. Estimate recomputed on replay, not stored (Q79). Goldens unchanged; bin/ci, web tests and check green. Q77-Q79 filed.
- 2026-12-02 job 102: R20261202-13.1 (S): progress with the final exam on is 0.97 x instruction share + 0.02 x review-period share (QUIZ.41 coverage), 100% on a passed final (XP.27, new gap G-XP.18); instruction phase done no longer reads progress (GRAPH.37, SEL.31, QUIZ.46). I5.54 added to build it. Open: XP.26 completion estimate ignores the review period (possible follow-up finding).
- 2026-12-02 job 103: Q77-Q79 (spec): answered the I5.38b practice-test questions. Q77 as built (due test with no eligible topic waits off the menu, QUIZ.49); Q78 changed: the 500 XP count runs only while the course is enrolled and survives a change of course, a due test waits for return (QUIZ.48); Q79 as built (estimate read through the current mark, QUIZ.50). G-QUIZ.18 text and row. I5.55 added.
- 2026-12-02 job 104: I5.39a (I, c9033d1): diagnostic kind recorded (first, refresher, supplemental; only first runs until I5.39b/d), first diagnostic automatic on enrolling with no course topic learned, never on promotion (fixed: return after promotion revived an owed diagnostic); PLACE.35 re-assessment (wrong answer under a standing right descendant re-asked once, first, new answer replaces, stop rule waits); placed screen carries `progress` (PLACE.39); record `kind`, `reassess`, `replaces`, old records replay as run. Rebased onto main (SummaryCard.qml conflict with the QUIZ.50 estimate merged). Goldens unchanged; bin/ci (one flaky desktop failure, green on rerun), web tests, check green. Q80 filed.
- 2026-12-02 job 105: Q80 (spec): answered the I5.39a question as built: a re-assessment with no fresh question re-asks the one asked longest ago, even the same one, never skipped (PLACE.35 via PLACE.13; slip is the named risk and no answer was shown, PLACE.2; same reuse as G-PLACE.7, G-LES.5, G-REV.4). PLACE.35 sentence and test line, G-PLACE.18 text and row. Code: test only, added to I5.55 (c).
- 2026-12-02 job 106: I5.39b (I, 6165cae): refresher diagnostic on learner input (`set {refresher: true}`, refused before enrolling, with a task open, or while a diagnostic is owed/open), waits on the menu as the first task, holds back no lesson; scope includes learned topics, floor excluded (PLACE.36); at the end v = (reps + balance)/2 places (v >= 1), places conditionally (0 < v < 1) or removes credit (v <= 0), replacing schedule and mark, no flow (PLACE.37, G-PLACE.19). CLI `refresher`, desktop and web button, both i18n, screens.md and record-format.md. Goldens unchanged; bin/ci, web tests, check green. Q81 (reps before vs at end) and Q82 (PLACE.26 test line vs refresher) filed.
- 2026-12-02 job 107: Q81-Q82 (spec, 8685d13): both as built. Q81: PLACE.37's r is the topic's reps as the refresher ends, so pause work counts (G-PLACE.19). Q82: PLACE.26's test line was stale after the A1 reversal of G-PLACE.2; rewritten so a refresher can lower learned topics, a supplemental still cannot. Tests go to I5.55 (widened to Q77-Q82).
- 2026-12-02 job 108: I5.39c (I, 834515b): clean slate (PLACE.38, G-PLACE.20): `set {cleanSlate:true}` wipes the course graph's topic states, schedules, remediation state, begun tasks, diagnostic answers; XP, question history, flags and other graphs kept; clean-slate time recorded per graph (`clean-slate` record event, old records load); first diagnostic owed again (PLACE.5). Confirm step in CLI, desktop and web, nb strings. Goldens unchanged; bin/ci green (pre-existing flaky desktop test failed once, R1.flaky filed), web tests, check green. Q83-Q86 filed.
- 2026-12-02 job 109: Q83-Q86 (spec): clean slate (PLACE.38, G-PLACE.20). Q83 speed accuracies kept (book p. 326: speed and profile are separate traits; SPEED.12). Q84 due unbegun tasks follow their own rules (QUIZ.52, QUIZ.42/45/49, SEL.31); begun tasks holding a wiped topic dropped with no event or retake. Q85 floor still treated as learned (GRAPH.33/34). Q86 changed: a begun task of another graph no longer blocks the request; it stays and resumes (LES.22, REV.22). Tests and the Q86 code go to new I5.56. Q87 filed (same question for the refresher refusal).
- 2026-12-02 job 110: Q87 (spec): change, a refresher is accepted with a task begun on any graph, the task kept and resumed (book p. 441, 445-446; podcast 5-1; LES.22, REV.22); still one diagnostic per course at a time (refused while one is owed or open, G-PLACE.19). New PLACE.37 rule for begun tasks at the refresher's end (review of an uncredited topic and lesson of a credited topic dropped unrun; others resume). PLACE.36/37 sentences and test lines, G-PLACE.19 text and row. Code: I5.56 (c).
- 2026-12-02 job 111: R1.flaky (I, 2680c93): `steppedQuestionAndReference` used a random seed and the wall clock; with some combinations the stepped item came only inside a quiz (`quiz-question`, not counted by the test), so it timed out. Test-only `Study::setFixed(days, seed)` holds clock and seed; test uses 20000.25 and seed 0. 0 failures in 25 runs (was 2 in 16). Engine and goldens unchanged; bin/ci green.
- 2026-12-02 job 112: Studio built (course work with a deadline, 421912e): `studio/README.md` (process: time budget by simulation, graph, lessons, gate, review, simulated study, release, fixes keeping topic ids), `studio/genres/mathematics.md` and `philosophy.md`, `studio/QUEUE.md`; `tools/course/gate` (course check plus 13 deterministic item checks, waivers in `gate.yaml` beside `course.yaml`), `tools/course/model-check` (options-only, solve, source via budget-capped `claude -p`; opt-in, stub-tested only), `tools/course/studytime` (new `omalearn_studytime` on `tests/sim`, which now answers every item kind and counts XP minutes, XP.1). 24 gate tests in bin/ci; goldens and core unchanged. `key-position` checks fixed-order items only (CONT.25 shuffles). Not yet: model checks never run on a live model; stem-grammar is English a/an only; select blanks get only duplicate and answer-in-example checks.
- 2026-12-02 job 113: course work with a deadline (private queue; logged there). Public repo unchanged.
- 2026-12-02 job 114: course work with a deadline (private queue; logged there; stopped early by the token guard). Public repo unchanged.
- 2026-12-03 job 115: R2 review (recurring 24h job): code and spec reviewed (spot-checks of QUIZ, REM, FACT, PLACE against the sources: no disagreement; old models gone, no logic in front ends). Filed R2.1-R2.11. R2.1 done (e7a79cf): lesson-style formats per CONT.22/23 (no choice/text alternation, selfrated refused everywhere), no shuffle (CONT.25), wrong-answer notes allowed (CONT.41), small banks a warning (CONT.13), course-format every task draws from the bank (CONT.12); README resolved-contradictions block removed. Rule numbers unchanged. Code: no.
- 2026-12-03 job 116: course work with a deadline (private queue; logged there). Two tools defects found on the way and fixed. (17cc53f): `tools/course/studytime` aborted ("sim: no option to choose") on a valid course whose topics reuse item ids, since a quiz screen names no topic and the sim took the last item with that id anywhere; the sim now matches the shown prompt and options, regression test on `tests/fixtures/simrepeat`. And (d4a61db) `tools/course/model-check` lost every finding when one `claude -p` call failed (empty message: the error is in the stdout JSON); it now retries once, reports an unchecked question as an open finding with the reason, and prints findings as it goes.
- 2026-12-03 job 117: R20261203-05.1 (S): confirmed; CONT.23 now also keeps multiple choice where a long working makes a small slip likely (an off-list result flags it at once), test line widened; lesson-style 5.2 aligned. No decisions row or code follows (no gate rule encodes the old reason).
