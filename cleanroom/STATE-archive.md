# Clean-room state: archive

Finished tasks and old log lines moved out of `STATE.md` by `bin/factory`. Read only when you need the history.

## Archived 2026-12-02 01:56

### A1 Fidelity audit (owner priority, `cleanroom/factory.md`; before the queue)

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

### R1 Review (recurring job, 2026-12-02)

- [x] **R1.1** (I) One W-reach helper in `graph.h` for `flow.cpp reached()` and `speed.cpp
  receivers()` (FIRE.2-3, FIRE.16, SPEED.9-10), one `DUE_MEMORY` in `schedule.h` (REP.10), and
  shared method test fixtures for `method_flow_tests.cpp` and `method_speed_tests.cpp`; `bin/golden`
  writes atomically. No value changes. Before I5.10-I5.13 make further copies.
- [x] **R1.2** (orchestrator) I5.10 and I5.39 both claimed supplemental replay and PLACE.31-38:
  I5.10 now covers the first-diagnostic rules only.

### Phase 1: Sources

- [x] **S1.1** Index the book: chapter and section titles with page ranges into `cleanroom/sources.md`.
- [x] **S1.2** Run `tools/cleanroom/justinmath.py list`; pick every post about the method,
  learning science behind it, or Math Academy's system; list them in `cleanroom/sources.md`
  with a one-line summary each; fetch them.
- [x] **S1.3** Map sources to areas: for each area, which book sections and posts cover it.

### Phase 2: Notes (one task per area, any order)

- [x] **S2.graph** · [x] **S2.lessons** · [x] **S2.repetition** · [x] **S2.fire** ·
  [x] **S2.selection** · [x] **S2.reviews** · [x] **S2.quizzes** · [x] **S2.placement** ·
  [x] **S2.speed** · [x] **S2.remediation** · [x] **S2.xp** · [x] **S2.content**

### Phase 3: Method spec (one per area, after its notes)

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

### Phase 4: Gap analysis (I)

- [x] **I4.1** Compare `core/` with `spec/method/` area by area. For each area: keep, change or
  rewrite, with the statement ids involved. Add the resulting Phase 5 tasks below, smallest
  safe order first. Also list what in `spec/` contracts (course format, record format, screens)
  must change.

### Phase 5: Implementation (I; filled in by I4.1)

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

### Log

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

## Archived 2026-12-02 02:01

### Log

- 2026-12-01 A1 audit lessons: reference mode (LES.27, G-LES.10) and content flags (LES.28, G-LES.11) restored; LES.7-9 widened (untimed, solution stays, look-back to intro, earlier KPs, answered solutions, prerequisites); G-LES.1-9 kept with sourced reasons; CONT.20/44, REV.10 aligned; I5.35 filed.
- 2026-12-01 A1 audit repetition: early discount covers fails (REP.15-16, G-REP.7 changed); reviews across graphs (REP.7, SEL.8, REV.21, FIRE.22; G-REP.11 reversed); mastery shading restored (REP.27, G-REP.10); REP.13 adds remedial and multistep events; G-REP.1-6/8/9 kept with sourced reasons. I5.5 widened, I5.36 filed.

## Archived 2026-12-02 02:08

### R1 Review (recurring job, 2026-12-02)

- [x] **R1.3** (I, tools) `tools/cleanroom/check` gains: every statement or gap id cited in
  `spec/`, `cleanroom/STATE.md`, `core/`, `tests/`, `apps/` (range ends included) is defined in
  `spec/method`; every gap is cited by at least one statement unless retired; every gap has
  exactly one `decisions.md` row; every statement has a test line; every `TEST_CASE` in
  `tests/core/method_*.cpp` names a statement id; no source citations (`book p.`, `jm:`,
  `podcast`) in `core/`, `tests/`, `apps/`. All pass today except the gap-cite rule (G-XP.5, see
  R1.10), so land R1.10 first or with it. Optional info line: ids not yet named in tests per area.
- [x] **R1.10** (S) Spec tidying: G-XP.5 is cited by no statement (add it to the re-attempt and
  retake XP statement, XP.4-7); glossary "post-requisite" cites GRAPH.8 and "waiting lesson" cites
  REM.4, neither of which uses the term; glossary "local day" says "for XP display" but XP.22,
  XP.25, XP.31 compute with it; area term lists that repeat the glossary (`speed.md`) drop the
  repeats or the glossary points to them.
- [x] **R1.12** (S) `spec/method/README.md`: say that statements are ordered by subject and new ids
  may sit out of numeric order (as in `content.md`). Do with R1.10.

### Log

- 2026-12-01 A1 audit fire: knock-outs need W = 1 and partial credit leaves a due topic due (FIRE.25, new FIRE.28, G-FIRE.8; book p. 413); FIRE.10 covers every REP.13 event (G-FIRE.5 widened); G-FIRE.1-7 kept; SEL.10/11/16 tests and REP.20 aligned; I5.7, I5.13 widened
- 2026-12-01 A1 audit selection: gravity (SEL.27-28, G-SEL.11 reversed), test-prep mode (SEL.29-30, G-SEL.13), review period before final exams (SEL.31, G-SEL.14, inactive until quizzes audit), non-interference by module/confusion marks over 3 days (SEL.24, G-SEL.10 changed); SEL.14/17/18/22/23/25 widened, GRAPH.37 holds; G-SEL.1-9/12 kept with sourced reasons. I5.37 filed.

## Archived 2026-12-02 02:14

### R1 Review (recurring job, 2026-12-02)

- [x] **R1.4** (I) Golden snapshots for the new pure modules (`schedule`, `flow`, `speed`, `xp`,
  `taskrun`): seeded tables in a new `tests/core/method_golden_tests.cpp`, cases named `golden*`
  so `bin/golden` picks them up; one `bin/golden` that only adds keys. The old-model goldens go
  with I5.19, leaving the new engine otherwise unsnapshotted. After R1.1.

### Log

- 2026-12-01 A1 audit reviews: early reviews of test-prep mode and the review period made a third review kind under the same rules (REV.2-4, REV.21, REV.24; G-REV.6-7 widened; glossary, XP.6 aligned); G-REV.1-5/9-11 kept with sourced reasons; no source mixes confusable topics inside a review. I5.37 widened.

## Archived 2026-12-02 02:17

### R1 Review (recurring job, 2026-12-02)

- [x] **R1.6** (orchestrator, STATE.md only) Split tasks too large for one job: I5.16 into (a)
  lesson and review flows plus resume, with goldens, (b) diagnostic and quiz flows, (c) CONT.38
  serving and the selfrate test changes; I5.39 into re-assessment, refresher, clean slate,
  supplemental replay (each with its record and screen parts); look at I5.37 and I5.38 the same
  way. Pair I5.44 and I5.45 (both small, `taskrun.cpp`) into one job.

### Log

- 2026-12-02 A1 audit quizzes: course exams (QUIZ.39-46, G-QUIZ.15-17; midterms at progress markers, optional final after a reviews-only period, pass 0.9, retakes) and SAT-style practice tests (QUIZ.47-50, G-QUIZ.18) restored, SEL.31 active (G-SEL.14); quizzes draw from every graph (QUIZ.10, G-QUIZ.6) spread across modules (QUIZ.37); confusion marks unused (QUIZ.38, G-QUIZ.14); assessments defined (QUIZ.51) and SEL.1, REV.27, REP.13, SPEED.7, FIRE.10, XP.7/10/23/27, glossary, README aligned; G-QUIZ.1-5/7-13 kept. I5.12 widened, I5.38 filed.

## Archived 2026-12-02 02:19

### R1 Review (recurring job, 2026-12-02)

- [x] **R1.7** (orchestrator, STATE.md and `cleanroom/gap-analysis.md`) Record format 2 stays open
  for additive optional fields until I5.18 ships (I5.30, I5.36-I5.41 add fields; no v3 per task):
  say so in I5.15 and gap-analysis "record-format.md". Point I5.14's reducer tests at a new
  `tests/core/method_profile_tests.cpp`, and have I5.19 delete `tests/core/engine_tests.cpp` after
  moving its rng and still-valid graph cases into the method test files. Add a "tracked by" line
  (I5.30-I5.45) under each gap-analysis area.

### Log

- 2026-12-02 A1 audit placement: learner-triggered refresher diagnostic averaged into the profile (PLACE.36-37, G-PLACE.2 reversed, G-PLACE.19) and clean slate (PLACE.38, G-PLACE.20; book p. 441); suspect answers re-assessed (PLACE.35, G-PLACE.18 reversed; book p. 376); supplemental exams replay quiz and exam answers too (G-PLACE.17 changed); first diagnostic after a clean slate, not on promotion (G-PLACE.1 changed); placement shown as progress (PLACE.39); PLACE.4/10-12/21/24/29/34 widened; G-PLACE.3-16 kept. GRAPH.12, REP.5, REM.21, XP.27, glossary aligned. I5.39 filed.

## Archived 2026-12-02 02:21

### R1 Review (recurring job, 2026-12-02)

- [x] **R1.8** (I, docs) Interim `docs/ARCHITECTURE.md` model list: add `schedule`, `flow`,
  `speed`, `xp`, `taskrun` (one line each, statement families) and mark the old models "removed
  in I5.19". I6.1 still rewrites it.

### Log

- 2026-12-02 A1 audit speed: speed = odds(accuracy)/odds(0.8) within 0.5..2 (SPEED.3/14/16; G-SPEED.1, 7 changed; book p. 263 2x example); topic difficulty restored as an optional pooled figure in the pack (SPEED.15/17/21, G-SPEED.6 reversed); overall accuracy (SPEED.27, G-SPEED.13) and learning efficiency display (SPEED.26, G-SPEED.12) added; throttle loosening stays a plan only (SPEED.19, G-SPEED.11); G-SPEED.2-4/8-11 kept. I5.6 widened, I5.40 filed. Owner list: stale placement entry fixed.

## Archived 2026-12-02 02:24

### R1 Review (recurring job, 2026-12-02)

- [x] **R1.9** (S) Task-kind lists written before QUIZ.51 and CONT.45-52: XP.9, XP.10, XP.14,
  XP.15, glossary "source event" (cites FIRE.10), `fire.md` summary, test texts at CONT (multistep
  XP) and QUIZ.48 still say "lesson, review or quiz". Name the full set once (glossary term) and
  use it there; diagnostics and fact drills stay outside runs (XP.15). Do with Q15, which it
  answers.

### Log

- 2026-12-02 A1 audit remediation: remedial reviews served at once, never held by REV.23's 24-hour wait (REM.13, G-REM.8 changed, REV.23/G-REV.5 aligned); task history for learners and adults to read the misuse signs (REM.29, G-REM.10) and authors' content report at topic/KP/question level (REM.30, G-REM.11) restored; G-REM.1-7 and 9 kept; glossary plateau wording fixed. I5.11 widened, I5.41 filed. A1 area audit complete (A1.facts remains); Owner section summarised.

## Archived 2026-12-02 02:30

### R1 Review (recurring job, 2026-12-02)

- [x] **R1.11** (S) Gap texts that carry audit history: G-CONT.19 still argues required projects
  are unreleased while CONT.49-52 specify them; restate it as the current choice only (optional
  multisteps, 80% pass, no retake or remedial review) and move the history to the decisions "Why"
  column. Same pass over other "(A1 audit: ...)" asides (G-QUIZ.18, G-REP.10). No rule changes.

### Log

- 2026-12-02 A1.facts: timed fact practice specced as new area `facts` (FACT.1-24, G-FACT.1-14): per-topic fact sets, timed askings (5 s default), misses re-asked spaced until right, one schedule per fact under REP rules, review-before-introducing drills as one added task, 1 XP, no topic effects; SAT rapid-fire practice runs as fact drills (G-FACT.3); CONT.34 reconciled, LES.7, SEL.1, REM.29, PLACE.38, SPEED.7, XP.15, REP.13 aligned; 6 jm sources added; I5.42 and A1.skip filed.

## Archived 2026-12-02 02:40

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.10** Placement (PLACE.4-34), the first-diagnostic rules: scope, minimal-cover pool,
  span, next topic, stopping, balances with time weights, crediting, conditional loss and
  firming. Diagnostic kinds, re-assessment, refresher, clean slate and supplemental replay
  (PLACE.31-38) are I5.39a-d's (R1.2). Pure. Files: new `core/include/omalearn/placement.h`,
  `core/src/model/placement.cpp`, tests. Depends on I5.3 and I5.5.

### Log

- 2026-12-02 A1.skip: "I already know this" skip check specced (PLACE.40-47, XP.34, G-PLACE.21-25, G-XP.16; book p. 447, FAQ, 2024-09 post): offered on every menu lesson, up to 2 last-KP questions, both right gives placed diagnostic credit at balance 1 with no flow, first wrong answer ends it and starts the lesson; CONT.34 reconciled; coding questions stay out (G-CONT.25: no source says how code answers are judged). LES.9, LES.26, REP.5, SEL.7, SEL.19, SPEED.7, REM.29 updated. I5.43 filed. A1 audit queue empty.

## Archived 2026-12-02 02:43

### Log

- 2026-12-02 I5.5 pure `schedule` module (schedule.h/.cpp, 28 tests named by REP.1-27 and PLACE.22): interval, memory, due, raw credit, early discount (fails too), overdue decay, applyCredit for W-weighted flow, lesson and placed start states, profile progress (REP.27); no runtime change, goldens untouched. Left to later tasks: REP.7 (I5.13/I5.36), REP.11 knock-out (I5.7/I5.13), event sources REP.13 (I5.14/I5.32), schedule deletion REP.5 (I5.10/I5.11), speed values (I5.6), FIRE.18/FIRE.28 caps (I5.7). Unspecced guard: an event dated before `last` counts as 0 days. 366ad12.

## Archived 2026-12-02 02:59

### R1 Review (recurring job, 2026-12-02)

- [x] **R1.5** (I) One task vocabulary before I5.14's reducer: `EventSource` (flow.h),
  `AnswerSource` (speed.h) and `XpTaskKind` (xp.h) become one `TaskKind` (the `AnswerSource` set)
  with `eventSource(TaskKind)` for flow, and `taskrun`/`xp` take the same answer struct
  `{correct, seconds}` (drop the `rights()` conversion in `method_xp_tests.cpp`). After I5.10 and
  Q15; no behaviour change.

### Log

- 2026-12-02 I5.6 pure `speed` module (speed.h/.cpp, 27 tests named by SPEED.1-22, SPEED.27): assessment and practice accuracies (mean = topic accuracy), answer sources per SPEED.7, step 0.1 x W flow to neighbours, neighbourhood prior with overall-accuracy fallback, speed = odds(a)/odds(0.8) x difficulty slowdown within 0.5..2; no runtime change, goldens unchanged; Q12 filed (record creation order). c78bd88

## Archived 2026-12-02 03:07

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.11** Remediation (REM.4-23): waiting lessons, pause and return, plateau detection,
  remedial reviews and lessons, and credit loss from a failed remedial review. A1 audit: a
  remedial review goes on the menu the moment it is created, even within 24 hours of the topic's
  own failed review; REV.23's wait holds only scheduled and early reviews (REM.13, REV.23,
  G-REM.8). Pure state and transitions. Files: new `core/include/omalearn/remediation.h`,
  `core/src/model/remediation.cpp`, tests. Depends on I5.5 and I5.8.

### Log

- 2026-12-02 Q12 answered: records created by one answer all predict from the state before it, then the answer moves them all (SPEED.12 sentence and test, G-SPEED.5 extended, decisions row; sources silent, book p. 302, 371 call the start a prediction from what is known); confirms I5.6, no code change

## Archived 2026-12-02 03:12

### Log

- 2026-12-02 I5.7 pure `flow` module (flow.h/.cpp, 27 tests named by FIRE.1-26, FIRE.28): applySourceEvent applies the source event then implicit credit/penalty through W, passes through unscheduled topics, speed < 1 blocks credit not penalties, partial credit caps a due topic's memory at 0.5, knock-outs reported; FIRE.27 left to I5.20; goldens unchanged; Q13 filed (FIRE.9 example vs early-fail discount) (bcc81a0)

## Archived 2026-12-02 03:24

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.12** Quizzes (QUIZ.6-38, REV.27): the due rule, the quiz-only menu, topic draw,
  clock and expiry, scoring, time-per-question adaptation, remedial reviews and retakes, and
  per-answer events with conditional loss (QUIZ.33). A1 audit: eligible topics come from every
  graph the learner has learned in, skipping a graph whose pack is missing (QUIZ.10, G-QUIZ.6);
  the draw spreads across modules (QUIZ.37: each pick uniform among topics of the least-used
  modules, modules of different graphs distinct); confusion marks play no part (QUIZ.38); XP
  earned in any assessment does not count toward the 100 XP clock (QUIZ.6). Pure. Files: new
  `core/include/omalearn/quiz.h`, `core/src/model/quiz.cpp`, tests. Depends on I5.7, I5.9
  and I5.10.

### Log

- 2026-12-02 Q13 answered: implicit penalties to a not-yet-due topic take its early discount (REP.16, FIRE.22; book p. 373 discounts any early rawDelta); FIRE.9 sentence added and example corrected (≈ −0.293, reps ≈ 2.707, memory ≈ 0.414); no gap change; I5.44 filed to pin the FIRE.9 test

## Archived 2026-12-02 03:29

### Log

- 2026-12-02 I5.8 pure `taskrun` module (taskrun.h/.cpp, 32 tests named by LES.10-26, REV.6-19, QUIZ.15, PLACE.13, CONT.12, CONT.25): lesson attempt replay with reach, further progress and the pass event (q = right/asked), review pass/fail machine and event, one shared question history with never-asked-first then oldest-shown picking, review/quiz/diagnostic KP choice, per-question option order; no runtime change, goldens unchanged; Q14 filed (diagnostic question draw) (58dbead)

## Archived 2026-12-02 03:40

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.13** Selection (SEL.1-26): candidates, predicted outcome, knock-outs, gain,
  covering lessons, greedy reviews, ranking, the reviews-since-lesson counter, the sticky
  menu, and added tasks. Pure, over the learner state. Implicit knock-outs need W = 1 (SEL.10,
  SEL.11, SEL.16 tests changed in the A1 fire audit). Files: new
  `core/include/omalearn/menu.h`, `core/src/model/menu.cpp`, tests. Depends on I5.3, I5.5,
  I5.7 and I5.11.

### Log

- 2026-12-02 Q14 answered: a diagnostic picks from the last KP by LES.24's rule (never-asked first, then oldest shown, seeded among those allowed), not uniformly from the bank; PLACE.13, LES.26, CONT.12 updated, G-PLACE.7 extended (sources silent on repeat diagnostics; book p. 313, 464, 445-446, jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures); I5.45 filed (diagnostic question picker)

## Archived 2026-12-02 03:46

### Log

- 2026-12-02 I5.9 pure `xp` module (xp.h/.cpp, 28 tests named by XP.3-32): nominal XP, bands, rushed and blown-off, penalty runs and ramp with full penalty, diagnostic and fact-drill XP, day/clock XP by local day, daily goal setting (XP.24), pace, completion estimate, progress, weekly leagues and settlement; no runtime change, goldens unchanged; runtime-level XP.12/18/21/33 and XP.27 display left to I5.14-I5.17; Q15-Q18 filed. b982cbf

## Archived 2026-12-02 03:49

### Log

- 2026-12-02 R1 review (recurring 24h job): code and spec reviewed; no dangling ids, 271 of 447 ids still unbuilt (the queue). Filed R1.1-R1.12 and Q19; R1.2 done (I5.10 narrowed to the first diagnostic, replay and PLACE.31-38 left to I5.39). R1.1 done in 92da2b3: one `reachedTopics` W-reach helper in graph.h for flow and speed, one `DUE_MEMORY` in schedule.h, shared `tests/core/method_support.h`, `bin/golden` keeps the old file if a run fails; no value changes (golden unchanged), bin/ci green.

## Archived 2026-12-02 04:13

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.14a** (split from I5.14) Q25-Q31 fixes in the pure quiz and menu modules, below,
  with their tests (done, 0daac8e).

### Log

- 2026-12-02 Q15-Q18 answered (xp): every assessment and multistep can be blown off and extends or ends runs ("graded task"; practice test failed below 0.8; unanswered timed-out questions never rushed; skip checks outside runs); XP.25 test fixed (Mon-Wed pace 30); no finished task gives today alone, pace 0; league membership is decided when used (opt in/out mid-week), G-XP.6/12/15 extended. Code: I5.46 filed; Day encoding left to I5.15.

## Archived 2026-12-02 04:28

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.14b** The learner reducer (Q25-Q31 module fixes already done in I5.14a): one pure `apply(state, event)` combining I5.5-I5.13
  into the new learner state, with whole-session conformance tests (lesson pass, then the due
  review is knocked out by a later lesson; plateau, then remedial review, then return; quiz,
  then remedial reviews, then retake; diagnostic, then conditional loss). Files: new
  `core/include/omalearn/profile.h`, `core/src/model/profile.cpp`, new
  `tests/core/method_profile_tests.cpp` (R1.7). The pool candidates and pool are passed in the
  diagnostic order of PLACE.6 (course topics as listed, then foundations by topic id; Q20).
  Note (R1.5): the old `learner.h` still declares its own `omalearn::TaskKind`; a file including
  both it and `task.h` will not compile, so rename the old enum until I5.19 removes it.
  Q24: when a topic loses its schedule (PLACE.29, PLACE.37, PLACE.38), drop its open remedial
  reviews; they no longer hold back the returned lesson (REM.15) or the retake (QUIZ.28); REM.31
  tests, and the REM.13/REM.16 test with a scheduled review serving a plateau (Q21).
  Q25-Q28 (fix in the I5.12 quiz module, test here and there): a wrong answer on a conditional
  topic applies its failed event and flow, then removes the credit (QUIZ.33); a retake asks only
  the original topics still eligible at its start (QUIZ.27); a waiting quiz or retake with no
  eligible topic leaves the menu unrun, lifting QUIZ.8's hold (QUIZ.52); QUIZ.14, QUIZ.29 tests.
  Q29-Q30 (fix in the I5.13 menu module, test there): kept reviews do not count as knocked out
  in SEL.14 (added reviews and all menu lessons do) and are checked against the backlog after all
  lessons; a kept lesson withdrawn for the stretch is kept after all when covering lessons end it
  (SEL.22); SEL.14, SEL.18, SEL.22, SEL.24, SEL.26 test lines.
  Q31 (same module): pulled lessons skipped for the stretch come back, after the restored kept
  lessons and before the fill, when covering lessons end it (SEL.28); SEL.18, SEL.28 test lines.

### Log

- 2026-12-02 Q19 answered (speed): all speeds one task's events read come from one state (accuracies after its answers), lazily created records never feed each other (SPEED.12 sentence and test, FIRE.22, G-SPEED.5 extended; sources silent, Q12 rule extended). Code: I5.47 filed.

## Archived 2026-12-02 04:45

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.15** Record format 2 (`spec/record-format.md`): the new events (`asked`,
  `started`, `menu`, `diagnostic-started`), the changed fields, and v1 replay mapped onto the
  reducer as in gap-analysis "Contract changes". Files: `spec/record-format.md`,
  `core/src/runtime/record.cpp`, `core/src/runtime/state.h`, `tests/core/runtime_tests.cpp`,
  with a v1 record fixture that must keep replaying. This task adds the reader for v1 and
  v2 into the reducer, tested at reducer level. The runtime keeps writing v1 and running the
  old flow until I5.16a. Format 2 stays open for additive optional fields until I5.18 ships
  (R1.7): I5.30 and I5.36-I5.41 add fields to version 2, never a version 3 per task; readers
  give a missing field its default. From I5.12: the record must also give, per topic, when its
  current schedule began (QUIZ.10's 24-hour rule; `QuizGraph` in `quiz.h` takes it).
  From I5.14b: the reducer (`profile.h`) decides pass or fail by replaying a task's answers, so a
  v1 record's stored result may differ; replay must keep v1 records loading (test one where they
  differ). Add a `started` event for unfinished tasks; the reducer has none yet.

### Log

- 2026-12-02 R1.10, R1.12 (spec, 3e24ffb): G-XP.5 cited by XP.5 and XP.7 (re-checked: sources still silent on re-attempt XP); glossary is now the one place terms are defined (13 area term lists replaced by a pointer; graded task, finished, answer time, tier, alpha, odds, week moved in; post-requisite cites GRAPH.11/13, waiting lesson REM.7/15/17, local day/week covers XP.22-31); README says statements are ordered by subject. No rule changes. Note for R1.9: "week" is defined only in the glossary, and its "task" entry lists skip check.

## Archived 2026-12-02 04:49

### Log

- 2026-12-02 R1.3 (tools, ad7821e): `tools/cleanroom/check` now also fails on undefined cited ids (range ends included) in spec/, STATE.md, core/, tests/, apps/; uncited or unretired gaps; gaps without exactly one decisions row; statements without a test line; method TEST_CASEs naming no id; source citations in code. All pass; info lines list ids not yet named in tests per area (e.g. SEL 31/31, REM 30/30, FACT 24/24 unbuilt).

## Archived 2026-12-02 05:28

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.16a** Switch the runtime to the reducer, part 1 (R1.6): menu from I5.13, lesson and
  review flows from I5.8, XP from I5.9, resume from the record. Then rerun `bin/golden` and check
  every changed value against the cited statements. Files: `core/src/runtime/*.cpp`,
  `core/include/omalearn/runtime.h`, `core/include/omalearn/engine.h`,
  `tests/core/runtime_tests.cpp`, `tests/golden/engine.json`. Screens keep their version-1 shapes:
  inputs the method drops, such as `confidence`, are accepted and ignored. Desktop and CLI tests
  that assert old lesson or review behaviour are updated here. Q32: replay of a version-1 record
  enrolled without `placement` clears the owed first diagnostic once a course topic becomes
  learned (passed lesson), for good (`spec/record-format.md`, Version 1; PLACE.5 test line).

### Log

- 2026-12-02 R1.4 (tests, 0bcb6d7): golden snapshots for the pure modules in `tests/core/method_golden_tests.cpp` (schedule, flow, speed, xp, taskrun; seeded tables, cases name their REP/FIRE/SPEED/XP/LES/REV ids); shared `golden.h/.cpp` helper moved out of engine_tests so both files write one engine.json; bin/golden added 5 keys, no existing value changed.

## Archived 2026-12-02 05:33

### Log

- 2026-12-02 R1.6 (orchestrator, STATE.md only): split I5.16 into a (menu, lesson/review flows, XP, resume, goldens), b (diagnostic and quiz flows), c (CONT.38 serving, selfrate tests); I5.37 into a (gravity, pulled lessons), b (test-prep mode, early reviews), c (non-interference); I5.38 into a (course exams, review period), b (practice tests); I5.39 into a (kinds, re-assessment), b (refresher), c (clean slate), d (supplemental replay); I5.44 and I5.45 paired into one job; dependents repointed.

## Archived 2026-12-02 05:36

### Log

- 2026-12-02 R1.7 (orchestrator, STATE.md and gap-analysis.md): record format 2 stays open for additive optional fields until I5.18 (I5.15 and gap-analysis say so); I5.14 tests go to a new `method_profile_tests.cpp`; I5.19 moves engine_tests' rng and graph cases into the method files and deletes it; each gap-analysis area lists the later I5 tasks that track it.

## Archived 2026-12-02 05:40

### Log

- 2026-12-02 R1.8 (docs, 58f53f0): `docs/ARCHITECTURE.md` has an interim "Models" section: `schedule` (REP), `flow` (FIRE), `speed` (SPEED), `xp` (XP), `taskrun` (LES/REV) with their ids; `belief`, `calibration`, `ladder`, `credit`, `planner` and old parts of `mastery`/`learner`/`engine` marked removed in I5.19; I6.1 still rewrites it.

## Archived 2026-12-02 05:48

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.16b** Switch the runtime to the reducer, part 2 (R1.6): diagnostic and quiz flows from
  I5.10 and I5.12 on the reducer, version-1 screen shapes kept; rerun `bin/golden` and check every
  changed value; desktop and CLI tests that assert old diagnostic or quiz behaviour updated.
  Depends on I5.16a. Note from I5.16a: the diagnostic and quiz were already ported minimally onto the
  reducer there (the record is shared); check them fully against I5.10/I5.12 here. Q37: a shown
  diagnostic question writes `asked` (`task: "diagnostic"`), joins the question history on replay,
  and a resumed diagnostic picks its next question afresh (PLACE.33). Q40: the diagnostic's XP
  counts answered questions (`placement-answered`), never `asked` ones (XP.8). The old practice
  quiz and mixed/contrast reviews are gone from the runtime (REV.1); practice tests come back in I5.38b.

### Log

- 2026-12-02 R1.9 (spec): "source event" defined as an explicit event from a graded task (not diagnostics, skip checks or fact drills); FIRE.10, G-FIRE.5, REP intro, REM.24, LES.26 and G-LES.9, and the CONT.30 and QUIZ.48 tests use the full set (any assessment, multisteps); no rule changes. Code check added to I5.46.

## Archived 2026-12-02 05:51

### Log

- 2026-12-02 R1.11 (spec): gap texts state only the current choice and its sourced reason; G-CONT.19 no longer calls required projects unreleased (points to CONT.49-52); about 90 "(A1 audit: ...)"-style asides removed across 11 area files, history kept or added in the decisions "Why" column (G-CONT.25, G-GRAPH.5/14/15, G-QUIZ.6, G-SEL.14, G-XP.1); G-PLACE.2 Why restated as its current reason; no rule, number or id changed.

## Archived 2026-12-02 06:02

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.16c** Serving (R1.6; CONT.38, Q6): from here the runtime serves no format-1 selfrated or
  multi-answer item (via `served()`; note from I5.16b: the diagnostic and quiz still fall back to
  selfrated items, and a quiz `selfrate` screen shows the model answer before the quiz ends); the core, desktop and web tests that drive selfrating are
  changed with it. Depends on I5.16a.

### Log

- 2026-12-02 I5.10 pure `placement` module (placement.h/.cpp, 32 tests; 6b7bfd8): first-diagnostic scope, minimal-cover pool (new `linkDistances` in graph.h), span, next topic, stopping, time-weighted balances, crediting via `placedSchedule`, conditional loss and firming; PLACE.4-34 tested except parts owned by I5.39 (refresher/supplemental, PLACE.5, 31-32, PLACE.35 interplay), I5.45 (PLACE.13), runtime (PLACE.27, 33 course switch) and PLACE.26 (nothing to code). Q20 filed (topic order over foundations). No runtime change, goldens unchanged.

## Archived 2026-12-02 06:05

### Log

- 2026-12-02 Q20 answered (placement): diagnostic order = course topics as listed, then foundations by ascending id (PLACE.6, used by PLACE.8 pass and PLACE.11 last tie-break; G-PLACE.4 extended, decisions row; sources silent); I5.14 builds the candidates in that order

## Archived 2026-12-02 06:21

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.17** Screens version 2 (`spec/screens.md`) in the core and CLI: inputs, the menu
  kinds, `summary` XP band, `status()` goal, pace, completion and progress, the review
  reference (REV.10), and the local UTC offset. Stepped items are shown part by part and join
  the uniform pick of their bank like any other question (CONT.12, CONT.27), dropping the interim
  rule that serves one only when its KP has nothing else, and its note in
  `spec/course-format.md` (Q10). Q41: `{dontKnow: true}` on `question` and `quiz-question` is
  refused with `issue` (only the diagnostic takes it), with the tests that send it. I5.16c leftovers: drop `multiple` from the item screen and `guessChance`'s several-right branch; the CLI's `multiple` handling and "how sure?" prompt. Other old inputs stay accepted until I5.18, so
  `bin/ci` stays green. Files: `spec/screens.md`,
  `core/src/runtime/screens.cpp`, `apps/cli/main.cpp`, `tests/cli/`.

### Log

- 2026-12-02 R1.5 (I, 6506d4e): one `TaskKind` (9 kinds, new `task.h`) for flow, speed, xp and taskrun, `givesSourceEvents` (FIRE.10: false for diagnostics, skip checks, fact drills; flow refuses them), one `TaskAnswer {correct, seconds}` for taskrun and xp (`rights()` dropped); xp throws for SkipCheck until I5.43 builds XP.34; new tests FIRE.10, XP.10 exam banding, LES.7/REV.12 timing; goldens unchanged. First run branched from a stale base and was rebased.

## Archived 2026-12-02 06:25

### Log

- 2026-12-02 I5.11 pure `remediation` module (remediation.h/.cpp, method_remediation_tests.cpp; 3dfacff): waiting lessons and 24 h pause, plateau detection, remedial reviews (on the menu at once, one per topic, quiz entry point), remedial lessons, return, credit loss from a failed plateau review; REM.1-23, G-REM.6-8, REV.23 tested; menu placement left to I5.13, event application and fresh schedule to I5.14; goldens unchanged; Q21-Q24 filed

## Archived 2026-12-02 06:46

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.18** (Q43: stepped parts on `quiz-question` and `placement-question` render with no right/wrong marks, CONT.27, G-CONT.27.) (I5.17 leftovers: desktop and web still offer "Don't know" on lesson, review and quiz questions (now an `issue`); no `openLesson` button (REV.10), no stepped part-by-part rendering, no summary band/blownOff, no status goal, pace, completion, progress, and no UTC offset passed to `status`/`replay`; the web quiz timer still sends `{dontKnow}` at the deadline (send a deadline input instead). I5.16a leftovers: web `taskLabel` and i18n
  still handle `start` and `mixWith`; I5.16b: desktop `MenuPage.qml` still labels `practice` and `mixWith`, which the runtime no longer sends. Q35: once no front end sends it, `begin({kind: "start"})`
  throws. Q38: `status()` drops `calibration` and `prediction`, with their displays. Q41: no "I don't know" button outside the diagnostic. I5.16c: dead selfrate/second-opinion UI: `SelfrateCard.qml`, `QuestionCard.qml` selfrated branch, `FeedbackCard.qml`, `claude/opinion.*`, `Study::secondOpinion`; web ratings UI in `apps/web/public/js/screens.js` and the rating i18n strings.) Front ends on screens 2: desktop QML (drop confidence, selfrate and the
  Claude second opinion; add the reference, stepped and expression items, and the XP goal
  and pace), web JS, and i18n strings. Files: `apps/desktop/`, `apps/web/`,
  `apps/desktop/i18n/`, `apps/web/public/i18n/`, `tests/desktop/`.

### Log

- 2026-12-02 Q21-Q24 answered (remediation): Q21 any review serving a plateau (REM.11, scheduled, or REV.27 quiz remedial) counts as the plateau's for REM.15/REM.16 (REM.13, REV.25, G-REM.8); Q22 a returned lesson leaves the menu while a REM.15 condition fails and comes back when they hold (REM.7, G-REM.2); Q23 REM.17 "not paused" = not a waiting lesson at all (G-REM.6); Q24 corrects the built reading: new REM.31, a remedial review whose topic loses its schedule is dropped unrun and no longer blocks REM.15 or the QUIZ.28 retake (G-REM.5); code change carried by I5.14

## Archived 2026-12-02 06:59

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.19** (I5.18: `Runtime::secondOpinion` already gone; also remove the unused `calibration.h`/`calibration.cpp` and `docs/models/calibration.md`, and `Profile::mixWith` in `learner.h`/`learner.cpp`.) (Q42: add a test naming CONT.38/G-CONT.26: replaying `tests/fixtures/records/v1-colours.jsonl` keeps the `m1`/`m2` answers in the task's answers, question history and speed, and its recorded pass and XP.) Remove the old models (`belief`, `calibration`, `ladder`, `credit`,
  `planner`, and the old parts of `mastery`, `learner` and `engine`) and their tests, and
  make the remaining comments cite statement ids. Move the rng cases and the still-valid graph
  cases of `tests/core/engine_tests.cpp` into the method test files, then delete it (R1.7).
  Rerun `bin/golden` only if a snapshot still pointed at removed code. `tools/cleanroom/check`
  green.

### Log

- 2026-12-02 I5.12 pure quiz module (quiz.h/.cpp, 54 tests naming QUIZ.4, 6-15, 17-19, 21-35, 37, 38, REV.27): due rule and 30 XP window, eligible topics across graphs (missing pack skipped), module-spread draw, clock and expiry, scoring, time-per-question, remedial reviews and retakes (REM.31 included), conditional loss; QUIZ.16/20 go to screens (I5.16), QUIZ.36 to I5.13; record needs schedule-start times (noted in I5.15); Q25-Q28 filed; 3fe5a90

## Archived 2026-12-02 07:11

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.18a** (I5.18 leftovers) Desktop front end gaps: (1) 26 `tr()` strings in
  `apps/desktop/claude/ingest.cpp`, `claude/claude.cpp`, `claude/drafter.cpp`, `study.cpp`,
  `app.cpp` lack `apps/desktop/i18n/nb.json` entries, and no desktop test checks translations are
  complete (the web has one): add both (AGENTS.md rule). (2) `apps/desktop/claude/draft.md` line 13
  asks the drafter for `selfrated` items, which format 2 refuses (CONT.21) and the runtime never
  serves (CONT.38): drafts fail validation; fix the prompt. (3) Desktop tests never reach a
  review, the reference screen, a stepped item or a quiz timeout (fixture has no stepped items,
  real clock): add a small stepped item to a desktop fixture and drive those screens (REV.10,
  CONT.27, QUIZ.23). Files: `apps/desktop/`, `tests/desktop/`, `tests/fixtures/`.

### Log

- 2026-12-02 Q25-Q28 answered (quizzes): Q25 a wrong quiz answer on a conditionally placed topic sends its failed event and penalty first, then the credit goes (QUIZ.33 rewritten to match PLACE.29, CONT.45 tests explicit, G-PLACE.15); Q26 a retake asks only the original topics still eligible (QUIZ.27, G-QUIZ.10); Q27 a quiz starts with however few eligible topics, and one with none leaves the menu unrun (QUIZ.14, new QUIZ.52, G-QUIZ.3); Q28 built reading confirmed, pending retake dropped when the next quiz is due (QUIZ.29). Code: Q25-Q27 fixes noted under I5.14.

## Archived 2026-12-02 07:23

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.30** Daily goal and leagues in the contracts and front ends (A1 audit, XP.24,
  XP.29-33): record fields for the goal, the league opt-out and the tier; an input to set the
  goal and to opt out or back in; `status()` showing the goal and the leaderboard. Decide in
  `spec/record-format.md` where the other league members' week XP comes from (one record holds
  one learner; XP.32 settles nothing in a league of one). Files: `spec/record-format.md`,
  `spec/screens.md`, `core/src/runtime/`, `apps/`, i18n, tests. Depends on I5.9, I5.15, I5.17.

### Log

- 2026-12-02 I5.13 pure selection module (menu.h/.cpp, method_menu_tests.cpp naming SEL.1-26, REM.7, REM.15, REM.31, QUIZ.52): predicted pass with knock-outs and gain via schedule/flow (W = 1 for implicit knock-outs), lesson candidates (frontier, 24 h hold, waiting/remedial excluded), review candidates across graphs, added tasks (remedial reviews/lessons, returned lessons re-checked against REM.15, quiz/retake only while eligible), sticky menu, covering lessons, greedy reviews, ranking with close lessons last, review counter; no runtime change, goldens unchanged; SEL.27-31 left to I5.37/I5.38; Q29-Q30 filed. a3ea222

## Archived 2026-12-02 08:14

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.31** Content formats restored by the A1 audit (CONT.18, CONT.22, CONT.24-27,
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

### Log

- 2026-12-02 Q29-Q30 answered (selection): Q29 an added (remedial) review counts as knocked out for SEL.14 (confirmed), a kept review does not, so a new covering lesson is chosen and the kept review withdrawn (corrected, book p. 421); Q30 (a) stretch judged step by step on the backlog as it stands (confirmed) and stretch-withdrawn kept lessons are kept after all when covering lessons end the stretch (corrected), (b) and (c) confirmed; SEL.14, 18, 22, 24, 26, G-SEL.8, G-SEL.12 and rows updated; three buildMenu changes noted under I5.14; Q31 filed (pulled lesson priority after a stretch ends).

## Archived 2026-12-02 08:20

### Review findings

- [x] **R20261202-08.1** (I) An expression question's wrong-answer notes ignore its required form: `checkAnswer` (core/src/runtime/check.cpp, kind "expression") matches a note by `sameValue` only, so when the question lists `forms`, every answer of the expected value in an unlisted form gets the note written for one particular form (e.g. a note for the expanded `x^2+2x+1` on a question whose form is `(x+1)^2` is also shown for `(x+1)*(x+1)` or `1+2x+x^2`). CONT.41 matches a typed answer "equal to a given value by the rule of CONT.26", and CONT.26 includes the form rule when the question states one. Change: on a question with `forms`, a note matches only an answer that has the note's value and reads the same as the note by the `written` rule; add a core test.

### Log

- 2026-12-02 Q31 answered (selection): a pulled (gravity) lesson skipped for a review stretch comes back with its SEL.28 priority when the covering lessons end the stretch, after the restored kept lessons and before the fill (corrected; sources silent on order, gravity pull "as quickly as possible", jm:math-academy-podcast-1); SEL.18, SEL.22, SEL.28, G-SEL.11 and row updated; buildMenu change noted under I5.14.

## Archived 2026-12-02 08:25

### Log

- 2026-12-02 I5.14a (I, 0daac8e; I5.14 split into a: module fixes, b: reducer): quiz QUIZ.33 failed event before credit loss, QUIZ.27 `retakeTopics`, QUIZ.52 `withdrawUnaskable` (start with nothing eligible now removes), QUIZ.14/29 tests; menu reordered (kept lessons, pulled, covering, kept reviews judged after lessons, new reviews, fill), SEL.14 kept reviews do not knock out, SEL.22 withdrawn kept lesson restored, SEL.26 bug fixed (added reviews leave the backlog), SEL.28 pulled lessons via new `MenuState::gravity` (pure part of I5.37a); 387 core cases, goldens unchanged, no questions

## Archived 2026-12-02 08:45

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.32** Multistep tasks (A1 audit; CONT.30, CONT.31, CONT.35, CONT.43-47, SPEED.7,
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

### Log

- 2026-12-02 I5.14b (I, 197b251): learner reducer `profile.h`/`profile.cpp`, pure `apply(Profile, ProfileEvent)` over the enrolled course (asked, lesson/review finished, diagnostic started/answered, quiz started/answered, menu asked); rule order SPEED.18, event+flow, PLACE.28-30/REM.16, remediation, XP, menu; quiz limit/due/withdraw around timed events; Q24 via schedule diff and new `dropRemedialReview` (REM.31); PLACE.6 pool order (Q20); 12 whole-session cases (the four named sessions, REM.13/16, REM.31); no runtime or golden change, no questions. Left to later tasks: cross-graph (I5.36), diagnostic menu offer (I5.16b), gravity (I5.37a), refresher/clean slate (I5.39), started events (I5.15), difficulty (I5.40).

## Archived 2026-12-02 08:48

### Log

- 2026-12-02 I5.15 (I, 25407ec): record format 2 in `spec/record-format.md` (events `menu`, `started`, `asked`, `diagnostic-started`; optional fields default); `RecordReader`/`replayRecord` (`record.h`, `replay.cpp`) read v1 and v2 into the reducer; reducer gains open task (`TaskStarted`/`TaskAnswered`), `DiagnosticEnded`, `QuizEnded`, `RecordedQuiz`, v1 `RecordedResult` kept over replayed answers, `Profile::scheduledAt` (QUIZ.10); v1 fixture `tests/fixtures/records/v1-colours.jsonl`; 412 core cases, goldens unchanged; Q32-Q34 filed; supplemental `diagnostic-started` (PLACE.31) left to I5.39d, runtime switch to I5.16a.

## Archived 2026-12-02 09:02

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.32b** Multistep follow-ups (I5.32 leftovers; CONT.43, CONT.44, CONT.46, CONT.49, CONT.52):
  the web front end (`apps/web/public/js/screens.js`, `public/i18n`): menu label and detail for
  `multistep`, the `multistep-context` screen, the context above multistep questions with the
  open-the-lesson button, the step counter, the summary note for a required multistep not passed,
  nb strings; a desktop test and a web test that drive a whole multistep run (optional and
  required, a failed required one returning) on `tests/fixtures/multistep`. Q47/Q48 need no code
  change; add core tests for the widened CONT.51 test line (required multistep added at once with a
  quiz waiting and no lesson or review) and CONT.45 test line (an unfinished run moves no speed
  accuracy; finished, its answers are counted before its events).

### Log

- 2026-12-02 Q32-Q34 answered (v1 replay): Q32 corrected, a v1 record without placement stops owing the first diagnostic for good once a course topic is learned (book p. 79, 214; G-PLACE.1; code in I5.16a); Q33 confirmed, a failing v1 quiz earns its retake (QUIZ.27-29); Q34 confirmed, a v1 review on an unscheduled topic gives no schedule but keeps its answers and XP (REV.1, REP.5, XP.22); record-format v1 bullets, G-QUIZ.10, G-REP.1 and rows extended.

## Archived 2026-12-02 09:10

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.33** Core marks over the whole graph (A1 audit; GRAPH.35, GRAPH.30, GRAPH.41): the core
  closure covers every ancestor of a core topic, foundations and floor topics included, not only
  the course's own topics (format-2 error, format-1 warning); a format-2 course of two or more
  topics that is all core or all supplemental loads with a warning naming the course (format 1: no
  warning). Files: `spec/course-format.md` (`core` row and validation list),
  `core/src/course/validate.cpp`, `tests/core/course_tests.cpp`. Depends on I5.2.

### Log

- 2026-12-02 I5.16a (I, b251018 + 9d31198): runtime on the reducer: every record replayed through `RecordReader`, runtime writes v2 (continued v1 gets a second header), menu from selection (placement only before enrolling, PLACE.5), lessons LES.2-26 (confidence accepted and ignored, LES.7), reviews REV.8-17, XP.3-14 on `finished`, resume from the record (LES.22, REV.22, QUIZ.18), `mastered` by REP.8, `belief` gone; diagnostic/quiz minimally ported (rest in I5.16b); Q32 built; quiz time-up summary bug fixed; mixed/contrast reviews and old practice quiz removed (REV.1; practice tests in I5.38b); runtime_tests rewritten (18 whole sessions), CLI/web tests updated, seed-dependent CLI check fixed on review; 414 core cases, goldens unchanged (golden does not drive Runtime); Q33/Q34 ticked; Q35-Q38 filed. The agent once ran desktop_tests outside ctest, which may have called a real `claude` binary once.

## Archived 2026-12-02 09:44

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.34** Course sequences, promotion and holistic mode (A1 audit; GRAPH.37-40, PLACE.31,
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

### Log

- 2026-12-02 Q35-Q38 answered (I5.16a follow-ups): Q35 `start` is an old spelling of `placement`, never skips the diagnostic, refused in I5.18 (PLACE.5; screens.md); Q36 no `menu` event for a change an ending task makes, replay derives it (record-format clarified; code no); Q37 a shown diagnostic question counts as asked (`asked` with `task: "diagnostic"`) and a resumed diagnostic picks afresh (PLACE.33, PLACE.46 wording, G-PLACE.1, book p. 443, p. 378; code in I5.16b); Q38 calibration/prediction status kept until screens 2, dropped in I5.18 (LES.7; old records unaffected).

## Archived 2026-12-02 09:51

### Log

- 2026-12-02 Q39 answered (placement): a paused skip check counts a shown, unanswered question as asked and picks a new one on resume, as the diagnostic does (Q37; book p. 447, p. 443; G-PLACE.1, G-FACT.11); PLACE.41, PLACE.46, G-PLACE.25 and its decisions row updated; code in I5.43. Q40 filed (XP for a question shown but unanswered at a pause).

## Archived 2026-12-02 09:54

### Log

- 2026-12-02 Q40 answered (xp): diagnostic and skip-check XP count questions answered ("I don't know" included); a question shown and left unanswered at a pause counts as asked (LES.26) but earns no XP (book p. 309, p. 312-313, p. 435; G-XP.2, G-XP.16); XP.8, XP.34, PLACE.33, PLACE.46, record-format `asked` note, decisions rows updated; code in I5.16b and I5.43.

## Archived 2026-12-02 10:21

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.35** Lesson reference mode, look-back and content flags (A1 audit; LES.8, LES.9,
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

### Log

- 2026-12-02 I5.16b (I, e4b7f80): diagnostic on the reducer fully checked against I5.10/I5.12; a shown diagnostic question writes `asked` (task diagnostic) and joins the history on replay without double counting `placement-answered` (Q37, LES.26); a resumed diagnostic, with or without a save, picks afresh (PLACE.33); XP counts answers only, paused question earns none (Q40, XP.8; code already right, tests added); quiz flow QUIZ.9-23 audited, no change; no old practice/mixed/contrast path left in the core runtime; goldens unchanged (they do not drive the runtime); screens.md one sentence on resume; Q41 filed (dontKnow in a quiz); leftovers: selfrated fallback (I5.16c), desktop `practice`/`mixWith` labels (I5.18).

## Archived 2026-12-02 10:25

### Log

- 2026-12-02 Q41 answered (quizzes): `dontKnow` is refused with `issue` on `quiz-question` and `question` now, nothing marked, no staging (book p. 464–465, p. 427; QUIZ.19, LES.9, REV.9); QUIZ.19 and its test line, screens.md changed; no record change; code in I5.17 (core, CLI) and I5.18 (front ends).

## Archived 2026-12-02 10:53

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.36** Reviews across graphs (A1 audit; REP.7, SEL.8, G-REP.11): menu review candidates
  include due topics of every graph the learner has schedules in, cleared only within their own
  graph; skip a graph whose pack is missing; record/contract and front ends updated; plus showing
  knowledge-profile shading (REP.27) in the front ends.

### Log

- 2026-12-02 I5.16c (I, e7ba1f6): runtime serves no format-1 selfrated or multi-answer item anywhere (one `pickItem` over `served()`, CONT.38); diagnostic rating input, `selfrate` stage/screen (and the quiz model-answer leak), `{keep}` and rating/opinion fields removed; `secondOpinion()` a no-op until I5.19; old records/saves on unserved items re-ask from the same KP or are dropped; core, desktop, web tests check no selfrated/multiple item is ever served; goldens unchanged. Q42 filed (v1 replay of answers on unserved items); leftovers noted on I5.17, I5.18, I5.19.

## Archived 2026-12-02 11:01

### Log

- 2026-12-02 Q42 answered (content): answers a record already holds on items no longer served (self-graded, several-right) stand on replay: question history, task answers, speed, recorded outcome and XP (G-CONT.26); CONT.38 and its test line, decisions.md, record-format.md changed; no record change; code: no.

## Archived 2026-12-02 11:23

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.20** Simulation (Owner request): a seeded whole-course run through the runtime
  with simulated learners at several accuracies (around 0.8 especially). Report: review load
  per lesson and storms from implicit penalties (REP.20, FIRE.9), from harsh quiz misses
  (QUIZ.33, REV.27, REP.14), and from the post-diagnostic backlog (PLACE.22); how often
  FIRE.18 flips at speed near 1; and lesson pass rates against LES.25 and FIRE.27. Files: a
  test or `tools/` script, and findings as a question to the spec if a yardstick fails.

### Log

- 2026-12-02 I5.17 (I, ac96317): screens 2 in core and CLI: stepped items in the uniform pick, shown part by part everywhere (CONT.12, CONT.27; Q10 interim rule and note gone); `multiple` and several-right guess chance gone (CONT.24, CONT.38); `dontKnow` refused on `question`/`quiz-question` (Q41; LES.9, REV.9, QUIZ.19); review `reference` screen via `openLesson` (REV.10, LES.27); menu `xp`, `remedial`; summary `band`, `blownOff`, quiz `right`/share `score`/QUIZ.24 `passed`; `status(now, utcOffset)` with goal 40, today, pace, completion, progress (XP.22, XP.24-27); CLI to match; goldens unchanged. Front-end leftovers moved to I5.18. Q43 filed (stepped parts reveal right/wrong in quizzes and the diagnostic).

## Archived 2026-12-02 11:28

### Log

- 2026-12-02 Q43 answered (content): stepped questions stay in quizzes, course exams and the diagnostic and unfold as CONT.27 (next part after a right one, end at the first wrong); no part marked and no solution until the quiz ends (none in the diagnostic); "I don't know" on a diagnostic part ends it wrong (G-CONT.27); CONT.27, QUIZ.20, PLACE.13, decisions.md, screens.md changed; no record change; code: core none (I5.17 already does this), front-end marks to I5.18.

## Archived 2026-12-02 11:44

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.37a** Gravity and pulled lessons (A1 audit, R1.6; SEL.14, SEL.17, SEL.18, SEL.22,
  SEL.25, SEL.27, SEL.28, G-SEL.11): record format 2 holds per course gravity marks (at most 5,
  refused beyond, kept across course switches); v1 records keep loading. Inputs: add/remove a
  gravity mark. Menu order: kept tasks, pulled lessons (gravity topics and their unlearned
  ancestors on the frontier, under the SEL.7 hold and the review stretch), covering lessons,
  backlog reviews, remaining lessons. Screen for marking topics; `spec/record-format.md`,
  `spec/screens.md`, both i18n folders, tests. Depends on I5.10, I5.13, I5.34.
  Note (I5.14a): the pure pulled-lesson part of SEL.28 is built (`MenuState::gravity`, the course's
  marks); reuse it, and add the record, mark inputs, 5-mark limit, screen and i18n.

### Log

- 2026-12-02 I5.18 (I, 674f8f2): desktop and web on screens 2: selfrate, confidence, ratings and second opinion removed (Runtime::secondOpinion, claude/opinion.*, SelfrateCard.qml); "Don't know" only in the diagnostic (Q41); stepped parts unmarked on quiz/placement questions (Q43, CONT.27); openLesson and reference back (REV.10); quiz deadline sends `{answer:""}` (QUIZ.23, screens.md); summary band/blownOff, menu goal/pace/progress/completion with UTC offset (XP.10, XP.17, XP.22, XP.24-27); `begin({kind:"start"})` throws (Q35); calibration/prediction gone from status and CLI (Q38); new web screens tests; leftovers queued as I5.18a and in I5.19.

## Archived 2026-12-02 11:59

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.37b** Test-prep mode and early reviews (A1 audit, R1.6; SEL.23, SEL.29, SEL.30,
  GRAPH.37, G-SEL.13): record format 2 holds per course test-prep mode (off by default); v1
  records keep loading. Input: switch test-prep mode. Early reviews (enrolled course, lowest memory
  first) take the menu place after backlog reviews and before remaining lessons. No promotion
  while test-prep mode is on. Early reviews are a third review kind (REV.3): marked early on the
  menu and in the record, run by the ordinary review rules (REV.4-REV.18), priced as early events
  (REV.21), worth 4 XP (XP.6), and a failed one never brings back the lesson (REV.24). Screen for
  the mode switch; `spec/record-format.md`, `spec/screens.md`, both i18n folders, tests. Depends
  on I5.37a. SEL.31 (review period) is I5.38a's. Q49: the switch takes any course the learner
  could choose (not only the enrolled one; a promotion-only course they have not reached is
  refused), and choosing a complete course with a next course does not promote while test-prep
  mode is on for it (GRAPH.37, SEL.29 test lines).

### Log

- 2026-12-02 I5.19 (I, 8c3005b): old models removed (belief, calibration, credit, engine, ladder, learner incl. mixWith, mastery, memory, planner; 22 files, -24404 lines incl. golden); graph's old credit reach and 0.05 cutoff gone too (FIRE.7: no cutoff); `CourseDef` moved to course.h; rng and valid graph cases moved from engine_tests.cpp (deleted) to method_rng/graph/golden tests; Q42 replay test (CONT.38, G-CONT.26) added; goldens: only snapshots of removed code dropped, every kept value identical

## Archived 2026-12-02 12:06

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.37c** Non-interference (A1 audit, R1.6; SEL.24, G-SEL.10): close lessons (same module
  or `interferesWith`, against lessons on the menu or passed within 3 days) go last when places
  are filled. Selection and its tests only. Depends on I5.13.

### Log

- 2026-12-02 I5.18a (I, 63b754e): desktop: 26 missing nb.json strings added and `everyStringIsTranslated` test (tr/qsTr vs nb.json, plurals); `draft.md` asks for format 2 items only (no selfrated, CONT.21/CONT.38), fake-claude's first draft is refused and retried; `Study::now()` with a test-only clock skew (QML quiz timer uses it), new `tests/fixtures/steps` (5 topics, one stepped item); tests `steppedQuestionAndReference` (CONT.27, REV.10) and `quizTimesOut` (QUIZ.6, QUIZ.22, QUIZ.23); flaky `placementLessonSummary` fixed. Not done: open menu does not refresh by itself as time passes.

## Archived 2026-12-02 12:37

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.38a** Course exams and review period (A1 audit, R1.6; QUIZ.39-46, QUIZ.51, SEL.1,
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

### Log

- 2026-12-02 I5.30 (I, d44d0d9): daily goal and leagues: record events `goal`, `leagues`, `league-settled` (optional; old records load as goal 40, taking part, tier 1); `set({goal}|{leagues})` and `settle(others)` inputs; `status` gives `xp.goalMet` and `league {takingPart, tier, weekXp, leaderboard}`; other league members are passed in by the front end as `[{name, weekXp}]` (contract choice in record-format.md; none yet, so a league of one never moves, XP.32); CLI `goal`/`leagues`, desktop and web goal field and league block, nb strings; tests name XP.24, XP.29-33. Rebased over I5.18a (nb.json conflict merged); bin/ci, web tests, check green.

## Archived 2026-12-02 12:44

### Log

- 2026-12-02 I5.31 (I, 0dc52cd, 19ecd44): select questions with inline drop-down blanks `[[n]]` (also as stepped parts), wrong-answer notes in both formats (by option or by value; feedback, quiz summary, `answered.misconception`), fixed option order per item/blank from its identity, form matching ignoring spacing and operator-sign typing, format-2 `text` case-sensitive, format-1 tolerances kept and refused in format 2; new fixture `tests/fixtures/select`, desktop `selectWithNotes`, web test; no golden change. Q44-Q46 filed. Left: no select item in `tests/fixtures/course` (would move goldens), no CLI end-to-end select test; desktop `placementLessonSummary` flaked once (`triedD`), passed on rerun.

## Archived 2026-12-02 13:03

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.38b** Practice tests (A1 audit, R1.6; QUIZ.47-51, XP.10, XP.23, G-QUIZ.18):
  course-pack mark with full question count, time limit and score table
  (`spec/course-format.md`, QUIZ.47); the record holds practice-test XP since the last one and the
  latest estimated score; due every 500 XP of other tasks while the course is enrolled, never
  forced; topics from the course and lower courses, time scaled when fewer topics; no pass or
  retake; misses become remedial reviews; estimated score (scaled, round half up) shown in place
  of the progress share, "no estimate yet" before the first; 1.5 XP per question, one assessment
  open at a time (as I5.38a). Screens, `spec/record-format.md`, both i18n folders, tests. Depends
  on I5.38a.

### Log

- 2026-12-02 R20261202-08.1 (I, 66e4e01): on an expression question with `forms`, a wrong-answer note matches only an answer of its value written as the note (`written` rule; CONT.26, CONT.41); new content test, two old CONT.41 test answers rewritten to the note's writing; bin/ci passes (agent saw the desktop Qt test fail 2 of 5 runs, not reproduced, case unknown).

## Archived 2026-12-02 13:07

### Review findings

- [x] **R20261202-13.1** (S) GRAPH.37 / XP.27 / SEL.31 tie the end of the instruction phase to progress reaching the whole course, and XP.27 says progress rises only on lessons (and required multisteps), so it stays at 100% through the review period. The same passage cited for the instruction-phase split (jm:math-academy-podcast-6-part-3, 04:23-04:39) says otherwise. With final exams, finishing every lesson leaves progress short of the whole course (about 97%), and the review period's reviews carry it up (toward about 99% before the final). That is sourced behavior dropped. Change: with the final exam on, give progress a review-period share that the period's reviews advance (G-SEL.14 / G-QUIZ.16 can set the split and the rule as a gap), and keep instruction-phase-done defined by topics learned and multisteps passed rather than by progress reaching 100%. Fix the XP.27 "rises only on lessons" wording to match.

### Log

- 2026-12-02 Q44-Q46 (S, 28d388b): `[[n]]` kept (counted from 1, may sit inside TeX math), blank options now Markdown with math (CONT.42); all notes of wrong blanks shown in blank order (G-CONT.5); format-1 note on a right answer loads with a warning, never shown, format 2 refuses (CONT.40, G-CONT.16); every format-2 kind allowed in format 1. New I5.48 for the code. check green.

## Archived 2026-12-02 13:11

### Log

- 2026-12-02 I5.32 (I, 4edf8b5, a8217c1): multistep tasks: pure `multistep.h/.cpp`; pack `multisteps` (CONT.30/31, load errors), reducer events MultistepStarted/Answered, due rule on the positive-XP clock (XP.23), menu `multistep` added task knocking out nothing (CONT.46, SEL.26, SEL.19), run with context screen, solution after each, open the lesson, resume; end applied as a quiz (QUIZ.31-33), speed at the end, pass at 80 percent, XP 1.5 per question; required multisteps (CONT.49-52, XP.26/27, GRAPH.37) in completion, progress, estimate, immediate offer when no lesson or review is selected, fresh rerun until passed; record v2 additive `multistep` fields, screens and course-format contracts; CLI; desktop screens and nb strings; fixture `tests/fixtures/multistep`; no golden change, bin/ci and check green. Branch rebased over Q44-Q46 (STATE.md conflict merged). Q47, Q48 filed; web and run tests left as I5.32b.

## Archived 2026-12-02 13:28

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.39a** Diagnostic kinds and re-assessment (A1 audit, R1.6; PLACE.4, PLACE.5,
  PLACE.10-12, PLACE.24, PLACE.29, PLACE.33-35, PLACE.39, G-PLACE.1, G-PLACE.2, G-PLACE.18;
  GRAPH.12, REP.5, REM.21, XP.27 aligned). Diagnostic kinds first / refresher / supplemental.
  First diagnostic automatic on enrolling in a course with no course topic learned and after a
  clean slate, never on promotion (Q54: the PLACE.5 and GRAPH.37
  promotion test lines, shared topics learned in the new course); a paused diagnostic survives a course switch and resumes on
  return. Re-assessment (PLACE.35): a wrong answer (not "I don't know") on A while a right answer
  on a descendant of A stands is re-asked once, before anything else, with an unasked question;
  the new answer replaces the old and balances are recomputed from standing answers; the stop rule
  waits for it. Placement shown as progress (PLACE.39); no accuracy score. Only conditional-marked
  topics are removed by PLACE.28-29. Record (`spec/record-format.md`, old records load): diagnostic
  kind, replaced answers. Tests. Depends on I5.10, I5.34.

### Log

- 2026-12-02 Q47-Q48 (S): Q47 confirmed, added tasks (waiting quiz, remedial lesson, owed diagnostic) do not hold back a required multistep when selection's own menu is empty (CONT.51, G-CONT.23); Q48 confirmed, a multistep's answers count for speed at its end, in order, before its events, and never as unanswered (CONT.45, G-CONT.18). Code: no; I5.32b widened with the two tests. check green.

## Archived 2026-12-02 13:30

### Log

- 2026-12-02 I5.32b (I, 829f13f): web multistep screens (menu label/size, `multistep-context`, situation above questions with Open the lesson, step counter, required-not-passed summary note, nb strings); web and desktop tests drive optional failed, required failed (returns at question 1) and required passed runs on `tests/fixtures/multistep`; core tests for the widened CONT.51 (required multistep at once beside a waiting quiz) and CONT.45 (unfinished run moves no speed; finished, answers counted before events) lines. No golden change; bin/ci, web tests and check green.

## Archived 2026-12-02 13:47

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.39b** Refresher diagnostic (A1 audit, R1.6; PLACE.36, PLACE.37, G-PLACE.19): learner
  input; scope includes learned topics (floor excluded); at its end each scope topic gets v = (reps
  before, 0 if unlearned, + final balance) / 2; v > 0 sets reps v, memory 1, last = end, placed at
  v >= 1 else conditional (replacing schedule and mark); v <= 0 removes credit; no flow. Screen to
  ask for a refresher (`spec/screens.md`), both i18n folders, record kind, tests. Depends on
  I5.39a.

### Log

- 2026-12-02 I5.33 (I, ce77d31): core marks checked over the whole graph, floor and foundations included (GRAPH.35, GRAPH.30; format 2 error, format 1 warning); new `coreBalanceWarning` gives a format-2 check and load warning naming a course of two or more topics all of one kind (GRAPH.41); `spec/course-format.md` core row, validation list and warnings; five clean-course tests now mark a leaf supplemental; fixture `steps` (all core) now loads with the GRAPH.41 warning, left as specified. Rebased over I5.32b (course-format warnings line merged). No golden change; bin/ci, web tests and check green.

## Archived 2026-12-02 17:15

### Log

- 2026-12-02 I5.34 (I, 5ec517b, b481eb4): course sequences: format-2 `courses:` (next, promotionOnly, holistic; one-course packs unchanged), next-link validation (no cycle, known course), promotion as a replayed reducer rule (held seam for test-prep, I5.37b), `set {course}` refusing promotion-only and mid-task changes, pausing a placement (PLACE.33), owed first diagnostic per course (PLACE.5); `lowerCourses`/`holisticTopics`, holistic mode per course widening foundations, PLACE.31 supplemental computed only; GRAPH.41 per course; multisteps tied to the first course; CLI/desktop/web course chooser, holistic switch, promotion line, nb; fixture `tests/fixtures/sequence`. Rebased once onto main (worktree started from an old base). Q49-Q53 filed. bin/ci green (one transient desktop failure, green on 3 reruns), web tests and check green.

## Archived 2026-12-02 17:34

### Phase 5: Implementation (I; filled in by I4.1)

- [x] **I5.39c** Clean slate (A1 audit, R1.6; PLACE.38, G-PLACE.20): learner input; wipes every
  topic state of the course's graph plus per-topic remediation state, unfinished tasks there and
  stored diagnostic answers; XP, question history and flags kept; then a first diagnostic. Record:
  clean-slate time per graph. Screen to ask for a clean slate, with a confirmation; both i18n
  folders, tests. Depends on I5.39a.

### Log

- 2026-12-02 Q49-Q53 answered (graph, placement, selection, content): complete course promotes at once unless test-prep mode is on for it, now switchable for any choosable course (GRAPH.37, SEL.29; I5.37b widened); an owed supplemental diagnostic blocks lessons like a first one (PLACE.32, SEL.5, G-PLACE.17; I5.39d widened); holistic mode offered only with holistic topics (GRAPH.40); owed first diagnostic re-checked on entering a course, current build right (PLACE.5); each course holds its own multisteps (CONT.35); new I5.49; Q54 filed (promotion and placement, podcast 4-1).

## Archived 2026-12-02 17:39

### Log

- 2026-12-02 job 89: Q54 answered (promotion starts no diagnostic; credit is the shared topics,

## Archived 2026-12-02 17:44

### Log

- 2026-12-02 job 90: I5.35 (I, 664ccab, 59e6005): reference mode for learned topics from menu,

## Archived 2026-12-02 19:50

### R1 Review (recurring job, 2026-12-02)

- [x] **R1.flaky** Desktop test `steppedQuestionAndReference` fails about one run in three or four
  ("no stepped question was asked", 60 s; seen in jobs 104 and 108): find the nondeterminism
  (clock skew or selection order) and make it deterministic, so `bin/ci` is a reliable gate.

### Log

- 2026-12-02 job 91: Q55-Q57 answered (lessons). Q55: a paused diagnostic allows reference mode

## Archived 2026-12-02 20:05

### Log

- 2026-12-02 job 92: I5.36 (I, 3a6856a): reviews across graphs: `otherGraphs` input, due topics of

## Archived 2026-12-02 20:19

### Log

- 2026-12-02 job 93: Q58-Q66 answered (reviews across graphs). Q58: XP, goal, pace and league are

## Archived 2026-12-03 03:23

### Log

- 2026-12-02 job 94: I5.20 (I, simulation): seeded learners through the runtime (`tests/sim`,

## Archived 2026-12-03 03:36

### R2 Review (recurring job, 2026-12-03)

- [x] **R2.1** (S, contracts) `spec/lesson-style.md` and `spec/course-format.md` agree with CONT:
  course-format.md:126 "lessons use the first ones" vs CONT.12 (every task draws at random);
  lesson-style 2.6 bank-under-3 format error vs CONT.13 (warning) and format 2; 5.1 only
  choice/text and `selfrated` "in a mathematics course" vs CONT.22 (four formats) and format 2
  refusing `selfrated`; 5.2 and checklist 6 strict choice/text alternation vs CONT.23 (author picks
  per question); 6.2 `shuffle` default vs format 2 refusing it and CONT.25 (one order per question);
  7.3 bans `misconceptions`, the sourced CONT.41 wrong-answer notes. Drop the
  `spec/method/README.md:114` "resolved" block once true. Gain: authors stop following rules that
  contradict the method (a sourced feature banned).

### Log

- 2026-12-02 job 95: Q67-Q69 answered (spec): yardsticks are averages over real learners using the method (<1 lesson fail in 10, REM.28), FIRE.27 counted first lesson to last topic learned (LES.25, FIRE.27); speed drift and plain FIRE.18 switch as built, no smoothing beyond SPEED.8 (SPEED.9, FIRE.18); no cap on penalty reach, the pile is cleared by REP.16/REP.19/SEL.16/FIRE.25/SEL.18-20 (FIRE.9). No gap or code change; new test lines queued as I5.52.

## Archived 2026-12-03 05:00

### Log

- 2026-12-02 job 96: I5.37a (I, 050fc8e): gravity marks in record format 2 (`gravity` event, at most 5 per

## Archived 2026-12-03 05:03

### Review findings

- [x] **R20261203-05.1** (S) CONT.23 drops a sourced reason for multiple choice: the source keeps multiple choice for long computations (an integral) because free response "can be less forgiving to small errors" and an answer matching no option tells the learner in the moment to check their work (jm:math-academy-podcast-7-part-1, the 13:33 passage, lines ~132-138). CONT.23 keeps only "typing the answer would be a burden", so a long computation with a short typed answer reads as free response; spec/lesson-style.md 5.2 (rewritten in e7a79cf) inherits the narrowing. Add the forgiveness reason to CONT.23 (multiple choice also where a long working makes small slips likely and an off-list result signals a slip), then align lesson-style 5.2.

### Log

- 2026-12-02 job 97: I5.37b (I, a96943f): per-course test-prep mode in record format 2 (`test-prep`

## Archived 2026-12-03 05:08

### R2 Review (recurring job, 2026-12-03)

- [x] **R2.12** (I, tools; job 116) `tools/course/model-check` defects seen on a real course: (a) the
  solve parser takes the text after the first colon of the first line, so a reply that reasons
  first ("X (a → b): ... ANSWER: E ...") is reported "no answer" although its pick is the key;
  find `ANSWER:`/`AMBIGUOUS:` anywhere in the reply. (b) Findings are cut at 160/200 characters,
  so the reviewer (and a fixer) cannot see every flagged claim of a source check; print them
  whole. (c) The source check needs more than the $0.10 per-call default on long passages (half
  the calls failed); default `--max-budget-usd` to what a source call needs. Tests on the stub.

### Log

- 2026-12-02 job 98: I5.37c (I, 3cf2d98): non-interference was already built by I5.13 (`buildMenu` closeness,

## Archived 2026-12-03 05:52

### Log

- 2026-12-02 job 99: I5.38a (I, 8c4fe6e): course exams in the core (`exam.h`): per-course final switch (off),

## Archived 2026-12-03 07:36

### Log

- 2026-12-02 Q70-Q76 (spec): answered the I5.38a exam questions. As built: Q70 (period ends with a lost topic, restarts fresh; new: a running final still counts), Q71 (window per course until changed), Q72 (exam with no eligible topic stays due, hidden), Q73 (enrolled course only), Q74 (markers), Q75 (no rebuild). Q76 changed: `complete` waits for a passed final (instruction phase vs complete, GRAPH.37, SEL.31, QUIZ.46); passed final kept for good (G-GRAPH.14, G-QUIZ.16). I5.53 added to build it.

## Archived 2026-12-03 10:46

### Log

- 2026-12-02 job 101: I5.38b (I, a2dea42): practice tests: pack mark `practiceTest {questions, minutes, scores}` (QUIZ.47, format 2), due after 500 XP of other tasks, reset on test end or course change, never forced (QUIZ.48, XP.23); one question per topic from the course and lower courses with the module draw, time scaled when fewer topics (QUIZ.49); no pass or retake, misses to remedial reviews, estimate scaled and rounded half up shown in place of progress, "no estimate yet" before (QUIZ.50); shared assessment slot, 1.5 XP per question (QUIZ.51, XP.10); `practice.h`, `PracticeStarted`, menu task `practice`; contracts, CLI, desktop, web, nb i18n; 10 core tests plus desktop and web. Estimate recomputed on replay, not stored (Q79). Goldens unchanged; bin/ci, web tests and check green. Q77-Q79 filed.
