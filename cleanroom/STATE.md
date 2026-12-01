# Clean-room state

The queue for the clean-room rewrite (process: `cleanroom/README.md`). Each session takes the
first open task whose inputs exist. Mark `[x]` when done and add a line to the log.
Roles: **S** = spec agent (sees the sources), **I** = implementation agent (never sees them).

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

- [ ] **I4.1** Compare `core/` with `spec/method/` area by area. For each area: keep, change or
  rewrite, with the statement ids involved. Add the resulting Phase 5 tasks below, smallest
  safe order first. Also list what in `spec/` contracts (course format, record format, screens)
  must change.

## Phase 5: Implementation (I; filled in by I4.1)

Each task: conformance tests first (from the spec), then code, `bin/ci` green, `bin/golden` only
for intended changes.

## Phase 6: Sweep (I)

- [ ] **I6.1** Rewrite `docs/ARCHITECTURE.md` and `docs/models/` from the new code; remove what no
  longer applies; point `docs/problems/` readers to `spec/method/`.
- [ ] **I6.2** Update `manual/` and `README.md`.

## Questions from implementation to spec

None yet. Format: `- [ ] Q<n> (from I<task>) <statement id>: <question>`; the spec agent answers
by changing the spec and ticking the question.

## Owner

Not blocking; defaults chosen, skim and overrule if wanted (from S3.cross):
- Daily goal fixed at 40 XP with no setting (XP.24, G-XP.11); the sources let learner/parent/teacher change it.
- Multistep tasks dropped (CONT.35, G-CONT.12).
- Implicit penalties lower memory (REP.20, sourced) and may cause review storms; one wrong quiz answer = raw credit -1 plus a remedial review (QUIZ.33, REV.27), may be harsh. A simulation in Phase 5 should check both.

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
