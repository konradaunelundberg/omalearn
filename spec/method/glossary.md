# Glossary

One short definition per term, with the statements that define or use it. This is the only place
terms are defined: the areas use them in these senses and do not repeat them. Where a definition
and a statement seem to differ, the statement rules.

## Graph and content

- **topic**: the unit of the graph; it has exactly one lesson (GRAPH.1, GRAPH.4).
- **knowledge point (KP)**: one ordered stage of a lesson, a worked example plus a bank (GRAPH.4,
  GRAPH.7, LES.1).
- **bank**: the practice questions of one KP, 10 or more (LES.4, CONT.13).
- **worked example**: a fully solved instance shown before a KP's questions (CONT.6, CONT.7).
- **introduction**: the short explanation that opens a lesson (LES.2, CONT.2).
- **asked question**: a question shown to the learner in any task; one history for all areas
  (LES.26).
- **multiple choice / free response / select question / stepped question**: the four answer
  formats (CONT.22 to CONT.28, CONT.42); a select question shows all its drop-down blanks at once
  (the sources' "static select"), a stepped question shows each part only after the previous one
  was answered right (the sources' "dynamic select").
- **wrong-answer note**: an authored note for one foreseen wrong answer, shown with the solution
  after that answer is graded (CONT.41).
- **multistep task**: a context worked through in ordered questions, each linked to a different
  learned topic; offered every 100 XP when one can be taken (CONT.30, CONT.35 to CONT.47). A
  required one counts toward completion and must be passed (CONT.49 to CONT.52).
- **direct prerequisite**: a topic that must be learned before another is ready (GRAPH.8).
- **post-requisite**: a topic that has the given topic as a direct prerequisite (GRAPH.11,
  GRAPH.13).
- **ancestor / descendant**: reachable backwards / forwards through direct prerequisites, in one or
  more links; paths through key prerequisite links add no topic, since every key prerequisite is
  itself an ancestor (GRAPH.9, GRAPH.17).
- **distance**: the fewest direct prerequisite links on a downward chain from a topic to one of its
  descendants; topics neither of which is the other's ancestor have none (GRAPH.13).
- **key prerequisite**: a topic listed on one KP as the earlier knowledge that KP uses; the target of
  remediation (GRAPH.15 to GRAPH.20).
- **explicit weight** w(A, B): an encompassing weight set in the graph, from 0 to 1: how much of
  the simpler topic B a problem of the advanced topic A exercises (GRAPH.22, GRAPH.23).
- **effective weight** W(A, B): the weight flow and placement actually use, explicit or derived
  (FIRE.6).
- **encompass**: A encompasses B when W(A, B) > 0 (GRAPH.22, FIRE.6).
- **ready**: every direct prerequisite is learned (GRAPH.10).
- **learned**: the lesson was passed, or a diagnostic placed or conditionally placed the topic, or it
  is on the mastery floor; stops only on lost credit (GRAPH.12, PLACE.29, REM.16) or a refresher or clean
  slate (PLACE.37, PLACE.38).
- **knowledge frontier**: topics not learned but ready (GRAPH.11).
- **knowledge profile**: the learner's state for every topic of one graph; a learner has one per
  graph used, and graphs share no topics or credit, though reviews go on in all of them
  (GRAPH.3, REP.7).
- **baseline / full mastery**: a passed lesson versus a topic far into its repetitions; the
  profile view shades the progress between them from `reps` (REP.25, REP.27).
- **course**: a set of topics drawn from the graph (GRAPH.2). **Enrolled course**: the one course
  the learner is taking now (SEL.5).
- **hole**: a topic missing from a course on a prerequisite path between two of its topics
  (GRAPH.31).
- **module / leaf topic**: a part of the graph's topics (each course topic named in one, any other
  topic in one or on its own; one name means one module across the graph), and a topic of a module that nothing else in the module builds on
  (GRAPH.32).
- **mastery floor**: topics outside a course treated as mastered for it; never reviewed or quizzed
  there (GRAPH.33, SEL.6, QUIZ.10).
- **foundations**: ancestors of a course's topics outside the course and its floor (GRAPH.34).
- **core / supplemental**: the two kinds of topic, marked per graph topic and closed under
  ancestors (GRAPH.35), with some of each in a course (GRAPH.41); the first ranking tier of lessons
  (SEL.17).
- **next course / promotion**: the course a course leads on to, and the move to it when the
  enrolled course is complete (instruction phase done and, with the final exam on, a final passed) (GRAPH.37); a promotion-only course is entered
  no other way (GRAPH.38).
- **lower courses**: the courses that lead to a course through next-course links (GRAPH.39).
- **holistic mode / holistic topics**: a course mode the learner switches on, adding lower-course
  topics the course does not need, treated as foundations (GRAPH.40).

## Lessons and remediation

- **lesson**: the task that first teaches a topic (LES.1).
- **attempt**: one run through a lesson until it passes or fails (LES.16, LES.18).
- **unfinished**: a task left mid-way; it gives no outcome and is kept to resume (LES.22, REV.22,
  PLACE.33).
- **reach**: the position of the KP at which a failed attempt failed (LES.19). Not the placement
  "span".
- **re-attempt**: a new attempt after a failure, restarting at KP 1 (LES.23, REM.8).
- **reference mode**: a lesson shown for reading only, introduction and worked examples, no
  questions; changes nothing (LES.27).
- **flag**: a learner's note to the authors on content that could be explained better; never
  evidence about the learner (LES.28).
- **failed KP**: the KP a failed attempt failed at; its position is the attempt's reach (LES.19).
- **pause**: the 24 hours a failed lesson is not offered (REM.4, REM.5).
- **waiting lesson**: a lesson with at least one finished attempt, the latest of which failed
  (REM.7, REM.15, REM.17).
- **plateau**: a failed attempt whose previous finished attempt also failed, at a reach no higher
  than that attempt's (REM.9).
- **returned lesson**: a waiting lesson put back on the menu (REM.7, REM.15).
- **remedial lesson**: the lesson of a key prerequisite that lost credit, served before the waiting
  lesson returns (REM.16, REM.17).
- **task history**: the learner's finished tasks, newest first, where learners and helpers read the
  signs of misuse; no decision reads it (REM.28, REM.29).
- **content report**: pass counts per topic, KP and question over many learners' records, for
  authors (REM.30, CONT.32).

## Repetition and flow

- **schedule**: one topic's `reps`, `memory` and `last` for one learner (REP.4, REP.5).
- **reps**: successful, well-timed repetitions built up; real-valued (REP.4, REP.18).
- **memory**: estimated recall now, from 0 to 1; halves every interval (REP.9, REP.20).
- **last**: the time of the latest repetition event (REP.4, REP.21).
- **interval**: the ideal wait in days, a function of `reps` (REP.8).
- **day**: 24 hours of real time; the days between two times are real-valued, and times are
  arguments (REP.8, REP.9). Wherever a rule says a day, it means 24 hours, except where it says local day.
- **local day / week**: a calendar day in the learner's own time zone; a week is Monday to Sunday
  in local days. Day XP, the daily goal, pace and week XP for leagues are counted in them (XP.22,
  XP.24, XP.25, XP.31).
- **due**: current memory at or below 0.5 (REP.10).
- **repetition event**: one update of a schedule, with a time, pass or fail, and quality (REP.12,
  REP.13).
- **quality** q: the event's 0-to-1 score (REP.12).
- **raw credit**: the event's signed size before speed and lateness (REP.14).
- **early discount**: the share of its raw credit an event, pass or fail, loses for coming before
  due (REP.15, REP.16, FIRE.23).
- **decay**: the overdue factor applied to fails (REP.17).
- **source event**: an explicit repetition event (REP.13) from a graded task, which sends flow
  (FIRE.10); a failed lesson attempt gives none (FIRE.11), and diagnostic and skip-check credit and
  fact-drill events are never source events (PLACE.22, FACT.10).
- **implicit event**: an event FIRe sends to another topic (FIRE.14, FIRE.21).
- **receiver**: a topic getting an implicit event; needs a schedule and, for credit, speed at least 1
  (FIRE.15, FIRE.18).
- **flow**: implicit credit to encompassed topics on a pass and penalty to encompassing ones on a
  fail (FIRE.2, FIRE.3, FIRE.9).
- **knock out**: implicit credit through a full encompassing (W = 1) lifts a due topic's memory above
  0.5 (FIRE.25, FIRE.28); for selection, a
  task whose predicted pass would do so (SEL.11).

## Selection, reviews, quizzes

- **task**: one unit of work the learner can start: lesson, review, quiz, retake, course exam,
  practice test, multistep, skip check, fact drill or diagnostic (SEL.1, XP.4).
- **graded task**: a lesson attempt, a review, an assessment or a multistep: the tasks whose award
  is set by quality bands and penalties (XP.10, XP.14); diagnostics, skip checks and fact drills
  are not (XP.8, XP.34, FACT.22).
- **finished**: a task that has ended with an outcome under its area's rules (LES.16, LES.18,
  REV.16, REV.17, QUIZ.22, QUIZ.23, PLACE.12); an unfinished task is not finished.
- **menu**: the tasks offered now (the method's "dashboard"); not a queue (SEL.2, SEL.4).
- **added task**: a task from another area that sits outside the places (SEL.26).
- **due set**: topics due now (REP.10).
- **predicted outcome**: the state if a task were passed (SEL.10).
- **gain**: the total rise a task's predicted outcome gives (SEL.12).
- **covering lesson**: a menu lesson that knocks out a due topic (SEL.14).
- **backlog**: due topics no menu lesson knocks out (SEL.15).
- **review stretch**: a backlog spell with fewer than 3 reviews since the last lesson (SEL.19).
- **gravity mark / pulled lesson**: a learner's mark on a course topic, at most 5 per course, and a
  lesson candidate on the way to an unlearned marked topic, offered first (SEL.27, SEL.28).
- **close lesson**: a candidate sharing a module or a confusion mark with a lesson on the menu or
  passed in the last 3 days; taken last (SEL.24).
- **test-prep mode**: a per-course mode the learner switches on: no promotion, early reviews
  (SEL.29, GRAPH.37).
- **early review**: a review offered on a topic not yet due, in test-prep mode or a review period
  (SEL.30).
- **instruction phase**: a course's lessons-and-reviews phase, done once every course topic is
  learned and every required multistep passed (GRAPH.37, SEL.31).
- **review period**: the reviews-only phase from the end of a course's instruction phase to its
  passed final exam, for a learner with the final exam on (SEL.31, QUIZ.39, QUIZ.46).
- **review**: a task testing one learned topic with no teaching (REV.1).
- **scheduled review**: a review served to clear a due topic, on it or on a topic that knocks it
  out (REV.2, SEL.16). Reviews are scheduled, remedial or early (REV.3).
- **remedial review**: a review served after a plateau (REM.11) or a missed question of a quiz or
  other assessment (REV.27); put on the menu at once, never held by REV.23's wait (REM.13); dropped
  unrun if its topic loses its schedule first (REM.31).
- **answer sequence**: a review's answers in order; the outcome depends on it (REV.15 to REV.17).
- **quiz / original quiz**: a timed task of several questions, each on a different learned topic,
  with no teaching, hints or reference material; an original one is served when due (QUIZ.6,
  QUIZ.13).
- **retake**: a second quiz on the same topics with new questions (QUIZ.27).
- **eligible topic**: a topic that may be on a quiz (QUIZ.10).
- **score**: share of a quiz's questions right (QUIZ.21).
- **time per question**: the learner's quiz time allowance per question (QUIZ.17, QUIZ.25).
- **quiz XP clock**: the 100 XP since the last original quiz and the 30 XP waiting window (QUIZ.6,
  QUIZ.8, XP.23).
- **module spread**: drawing an assessment's topics so modules are used as evenly as possible
  (QUIZ.37).
- **course exam / midterm / final exam**: a whole-course timed test built like a quiz; a midterm
  comes at a progress marker, the final after the review period; pass at 0.9 (QUIZ.39 to QUIZ.46).
- **midterm marker**: a course progress value at which a midterm becomes due (QUIZ.39, QUIZ.40).
- **start window**: the times between which a due course exam may be started (QUIZ.43).
- **practice test / estimated score**: a timed imitation of an outside exam every 500 XP in a
  marked course, and the score on that exam read from the author's table (QUIZ.47 to QUIZ.50).
- **assessment**: a quiz, retake, course exam or its retake, or practice test (QUIZ.51).

## Placement

- **diagnostic**: one run of the placement exam on one course (PLACE.1, PLACE.5): a first one, a
  refresher (PLACE.36) or a supplemental one (PLACE.31).
- **refresher**: a diagnostic the learner asks for, averaged into the profile, learned topics in
  scope (PLACE.36, PLACE.37).
- **clean slate**: the learner's wipe of one graph's profile, followed by a first diagnostic
  (PLACE.38).
- **re-assessment**: one more question on a topic whose wrong answer conflicts with a right answer
  on a descendant (PLACE.35).
- **scope**: the topics a diagnostic can give evidence about (PLACE.4).
- **pool**: the topics it may ask about directly (PLACE.6 to PLACE.8).
- **balance**: per-topic evidence during a diagnostic (PLACE.15 to PLACE.20).
- **answer weight**: how far one answer moves balances (PLACE.16).
- **span**: the scope topics one pool topic's answer can move (PLACE.9). Not the lesson "reach".
- **placed / conditionally placed**: credited with balance at least 1 / between 0 and 1 (PLACE.21).
- **skip check**: the two questions from a topic's last KP taken instead of its lesson after "I
  already know this"; both right credits the topic as placed (PLACE.40 to PLACE.47).
- **firm**: a conditional topic that has stopped being conditional (PLACE.30).
- **lose credit**: a learned topic drops its schedule and is unlearned (PLACE.29, REM.16, PLACE.37,
  PLACE.38).
- **placement evidence vs flow**: balances spread evidence during a diagnostic (PLACE.15 to
  PLACE.20); flow moves schedules afterwards (FIRE); the diagnostic's credit sends no flow (PLACE.22).

## Speed

- **speed**: learning speed on a topic, between 0.5 and 2; 1 is baseline (SPEED.1, SPEED.16).
- **accuracy record**: a topic's practice and assessment accuracies (SPEED.6).
- **assessment answer / practice answer**: an answer in an assessment (QUIZ.51) / in a lesson or review
  (SPEED.7, QUIZ.34).
- **starting prediction**: the accuracy a new record starts from (SPEED.13).
- **topic difficulty**: a topic's pooled assessment accuracy over many learners, given with the
  course pack (SPEED.15).
- **overall accuracy**: the learner's accuracy over all topics together (SPEED.27).
- **alpha**: the step of the recency-weighted accuracy average, 0.1 (SPEED.8).
- **odds** of an accuracy `a`: `a` / (1 − `a`); odds(0.8) = 4 (SPEED.14, SPEED.16).
- **learning efficiency**: progress per unit of work; shown as a percentage (SPEED.23, SPEED.26).

## XP

- **XP**: the unit of work, about one minute (XP.1).
- **nominal XP** (also "base XP"): what a task is worth done well, fixed when offered (XP.4 to
  XP.8).
- **award**: the XP a finished task gives; negative for a penalty (XP.3, XP.11).
- **band**: the performance level that sets the award (XP.10, XP.11).
- **answer time**: for one question, the time from its being shown to the answer being given, as
  the app records it (XP.13).
- **rushed answer**: a wrong answer with an answer time under 15 seconds (XP.13).
- **blown-off task**: a failed task not seriously attempted (XP.14).
- **run**: consecutive blown-off tasks (XP.15).
- **ramp**: the softer penalties for a newcomer's first blown-off tasks (XP.16).
- **daily goal**: the XP the learner aims for each local day; a setting, 40 until set (XP.24).
- **tier**: a learner's level in the weekly leagues, 1 being the lowest (XP.30).
- **league**: for one week, the learners of one tier who take part; tiers move up and down on the
  week's XP (XP.29 to XP.32).
- **pace**: XP per weekday over 28 local days (XP.25).
- **completion date**: the estimate for finishing the enrolled course (XP.26).
- **progress**: share of the enrolled course's topics learned; with the final exam on, 97% of it
  plus up to 2% for the review period's reviews until a final is passed (XP.27).
- **session seed**: the argument that makes every random draw reproducible (CONT.12, CONT.25,
  QUIZ.10); time and seed are arguments, never read by the engine.

## Facts

- **fact**: a prompt with one short answer, to be recalled at once rather than worked out; on any
  topic, arithmetic or higher (FACT.2, FACT.4).
- **fact set**: an ordered group of at most 10 facts on one topic, with a time limit per asking,
  5 seconds unless the author sets one (FACT.4, FACT.6).
- **eligible fact**: a fact whose topic is learned (FACT.8). **New fact**: eligible, never drilled.
- **fact schedule**: a fact's `reps`, `memory` and `last`, kept by the repetition rules (FACT.10).
- **fact drill**: the timed rapid-fire task on facts; a **review drill** holds up to 10 due facts,
  shakiest first, an **introducing drill** the new facts of one set (FACT.11, FACT.12).
- **asking / miss**: one timed showing of a fact in a drill / an asking answered wrong or too late
  (FACT.15).
