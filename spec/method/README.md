# The method spec

What the teaching engine does, in numbered, testable statements: the clean-room boundary
(`cleanroom/README.md`). Implementation reads only this folder and the contracts in `spec/`.

One file per area (`graph.md`, `repetition.md`, ...), plus `glossary.md` (terms) and
`decisions.md` (every gap and the choice made).

## File format

```markdown
# Repetition

**Status:** draft | complete   (complete = every source in the area's notes is covered)

## Statements

**REP.1** A topic's repetition state holds ... [book p. 373; jm:some-post]

**REP.2** ... [gap: G-REP.1]

## Gaps

**G-REP.1** What the sources leave open. Default chosen: ... Why: ... (listed in decisions.md)

## Tests

- REP.1: given ..., when ..., then ...
```

Rules: our own words only (`tools/cleanroom/check` enforces it); one behaviour per statement;
numbers exact when the sources give them; statement ids never reused once published.
Prefixes: GRAPH, LES, REP, FIRE, SEL, REV, QUIZ, PLACE, SPEED, REM, XP, CONT, FACT.

Statements are ordered by subject, under `###` headings, not by id. A statement added later takes
the next free id and sits with its subject, so ids may appear out of numeric order (in
`content.md`, CONT.42 sits among the answer formats, before CONT.29). Terms are
defined once, in `glossary.md`; an area file does not repeat them.

A statement retired after publication keeps its id and reads "(retired: see X)". Cross-references
between areas cite statement ids rather than restating a rule.

## Contract needs

What the method needs from the record (`spec/record-format.md`) and the course pack
(`spec/course-format.md`); for the integration tasks, not a contract in itself.

Record, per learner:

- Per topic: the schedule (`reps`, `memory`, `last`; REP.4); a placed or conditional mark and
  whether it is firm (PLACE.21, PLACE.30); how the topic became learned (lesson, diagnostic or
  skip check, PLACE.47).
- Lesson attempts: outcome, reach (LES.19), time of the last answer (REM.5); the time the lesson
  was last passed (SEL.7). Unfinished lesson attempts, reviews, diagnostics and skip checks, with
  their answers so far (LES.22, REV.22, PLACE.33, PLACE.46).
- One question history across every task: which questions were asked, when (LES.26).
- Content flags: the item flagged, the learner's words, when (LES.28).
- Reviews: time of the last failed review per topic (REV.23); outstanding remedial reviews and
  what created them (REM.11, REV.27); waiting and remedial lessons (REM.4, REM.17).
- Task history: per finished task its kind, topics, outcome, XP award, start and finish times
  (REM.29). The content report reads these, with lesson attempts' reach and per-question results,
  from many learners' records (REM.30).
- Menu: the previous menu (SEL.22), the count of reviews since the last lesson (SEL.19), and the
  added tasks in the order added (SEL.26).
- Quizzes: an open quiz with its start time, topics, questions and answers (QUIZ.18, QUIZ.23); the
  learner's time per question (QUIZ.25); the XP since the last original quiz and since a due quiz
  was added (QUIZ.6, QUIZ.8); a pending retake (QUIZ.27, QUIZ.28).
- Course exams and practice tests, per course: the final exam switch and the midterm markers, with
  which markers are spent (QUIZ.39, QUIZ.40); when the review period began and which course topics
  have had a passed event since (QUIZ.41); a due exam with its start window (QUIZ.43); pending
  midterm and final retakes (QUIZ.45); whether the final is passed (QUIZ.46); the XP since the last
  practice test counted while the course was enrolled, whether one is due, and the latest
  practice test's number right and number of questions, from which the estimated score is read
  (QUIZ.48, QUIZ.50). Open assessments of every kind
  are kept like an open quiz (QUIZ.51).
- Diagnostics: kind (first, refresher, supplemental), every answer with its time and "I don't know"
  (PLACE.16), which answers a re-assessment replaced (PLACE.35), asked topics, paused state (PLACE.33,
  kept across course switches), and whether a course has had one (PLACE.5). For the supplemental
  replay, every assessment answer with its topic, time and result (PLACE.31), and the time of the
  last clean slate per graph (PLACE.38); which topics lost credit and when (PLACE.32).
- Speed: two accuracies per topic (SPEED.6) and two overall accuracies (SPEED.27); the learning
  efficiency percentage is worked out from task results already kept (SPEED.26).
- XP: per finished task its nominal XP, band, award and finish time (XP.4, XP.10, XP.22); answer
  times (XP.13); the count of blown-off tasks and the current run (XP.15, XP.16).
- The enrolled course (SEL.5), changed by promotion (GRAPH.37); holistic mode on or off per
  course (GRAPH.40); gravity marks per course (SEL.27); test-prep mode on or off per course
  (SEL.29); the time each lesson was last passed, for closeness (SEL.24). The daily goal, once set
  (XP.24).
- Across graphs: the menu reads the schedules of every graph the learner has learned in, and needs
  that graph's course pack to ask its reviews (REP.7, SEL.8).
- Multisteps: the XP since the last multistep was added (CONT.35), the waiting or open multistep
  with its answers so far (CONT.43, CONT.44), and the multisteps finished (CONT.46).
- Facts: a fact schedule (`reps`, `memory`, `last`) per practised fact (FACT.10); the drill on the
  menu and an unfinished drill with its facts, order and askings so far (FACT.14, FACT.19); each
  asking's answer time, to decide a miss (FACT.15).
- Leagues: whether the learner has opted out, and their tier (XP.29, XP.30). Showing and settling
  a league also needs the week XP of its other members (XP.31, XP.32), which one learner's record
  does not hold.

Course pack: several courses over one graph, each with an optional next course, a promotion-only
mark and a not-holistic mark (GRAPH.37, GRAPH.38, GRAPH.40); the core or supplemental mark on any
topic of the graph (GRAPH.35), the mastery floor (GRAPH.33), modules
(GRAPH.32), marks that two topics are easily confused (SEL.24), key prerequisites per KP (GRAPH.15), explicit weights (GRAPH.22), the four answer
formats with select questions' drop-down blanks (CONT.22, CONT.42), typed answers with no value
(CONT.26), optional wrong-answer notes per foreseen wrong answer (CONT.41); no separate diagnostic
question (CONT.29); multistep tasks in course order, each a context and ordered questions linked to
one topic each, with their own answers and solutions (CONT.30, CONT.35); per course, an optional
practice-test mark with the full number of questions, the time limit and the score table
(QUIZ.47); an optional topic difficulty figure per topic, a pooled accuracy strictly between 0 and 1
(SPEED.15); optional fact sets per topic, ordered, each with up to 10 facts (prompt, answer,
format) and an optional time limit per asking (FACT.4 to FACT.7). Format 1 only: a
not-to-be-reordered mark on options (CONT.25) and a number tolerance (CONT.48).

Contradictions with `spec/lesson-style.md`, resolved in I5.1 (kept as a record):

- Its section 2.1 caps a lesson at 4 KPs; GRAPH.6 allows 5 at the extreme.
- Its section 2.6 asks for at least 6 questions per bank; LES.4 and CONT.13 ask for 10 or more.
- Its section 3.5 bars images from introductions; CONT.9 lets introductions carry diagrams.
- Its section 5.2 says a lesson shows a KP's first two items and keeps the rest for remediation; a
  KP asks until 2 right or failure (LES.11 to LES.13) and draws at random from the bank (CONT.12),
  and reviews and quizzes draw from the same bank (REV.5, QUIZ.15).
