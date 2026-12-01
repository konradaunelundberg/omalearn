# Speed

**Status:** complete

The learning speed of one learner on one topic: what it is, how it is computed from the
learner's answers, its bounds and its default, and what it changes. How speed scales a schedule
update is `repetition` (REP.18, REP.19); how speed below 1 blocks incoming implicit credit is
`fire` (FIRE.18 to FIRE.20); effective weights W are `fire` (FIRE.6); neighbourhood terms (direct
prerequisite, key prerequisite, module) are `graph`. Other ways the method adapts to performance
(extra questions inside a lesson, the same-day depth hold, quiz difficulty) belong to `lessons`,
`selection` and `quizzes`; the completion estimate is `xp`.

Terms used here:

- **speed**: the learner's learning speed on one topic, a positive real number; 1 is baseline.
- **accuracy record**: the per-learner, per-topic state that speed is computed from (SPEED.6).
- **assessment answer**: an answer given in a quiz or another assessment (QUIZ.51). **Practice answer**: an answer given in a
  lesson or a review (remedial reviews included).
- **alpha**: the step of the recency-weighted average, 0.1 (SPEED.8).

## Statements

### What speed is

**SPEED.1** Every learner has one learning speed per topic. It reflects both how able the learner
is on that topic and how hard the topic is: learners differ in how fast they learn and how long
they retain, and easier topics are learned faster and kept longer. [book p. 262, 105–113; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; jm:people-differ-in-learning-speed-not-learning-style; jm:learning-rate-differences-exist]

**SPEED.2** Speed is a ratio: the speedup due to the learner's ability on the topic divided by
the slowdown due to the topic's difficulty. Higher ability raises speed; higher difficulty lowers
it. [book p. 370; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures]

**SPEED.3** Speed 1 is the baseline. A moderately able learner on a moderately hard topic, a
strong learner on a hard topic and a weak learner on an easy topic all sit at baseline; above 1
the topic's spaced repetition moves faster, below 1 it moves slower. [book p. 263, 370]

**SPEED.4** Only observed results feed speed: whether each answer was right or wrong. Aptitude,
motivation, tiredness and the like matter only through their effect on those results. Answer
time and use of reference material play no part in speed. [book p. 264; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; jm:math-academy-podcast-1; gap: G-SPEED.9]

**SPEED.5** The learner's ability on a topic is measured by their accuracy on that topic, not by
how many tasks they pass. [book p. 370; jm:math-academy-podcast-6-part-3]

### The accuracy record

**SPEED.6** The accuracy record of a learner on a topic holds two accuracies, each a number in
[0, 1]: one from assessment answers and one from practice answers. The topic's accuracy is the
plain mean of the two, so that the few quiz answers are not swamped by the many practice
answers. [jm:math-academy-podcast-6-part-3; gap: G-SPEED.3]

**SPEED.7** Answers that count are every graded answer in a lesson, a review (remedial reviews
included), a multistep (practice answers, CONT.45) or a quiz (original or retake) or other assessment (a course
exam, its retake or a practice test, QUIZ.51); a question of any of these left unanswered counts as
a wrong assessment answer.
Placement (diagnostic) answers do not count, and worked examples are not answers.
[book p. 370; jm:math-academy-podcast-6-part-3; gap: G-SPEED.3]

**SPEED.8** Recent answers weigh more. An answer of value `x` (1 right, 0 wrong) moves the
matching accuracy `a` of the topic it lands on to `a` + `s` · (`x` − `a`), where `s` = alpha ·
`v` with alpha = 0.1 and `v` the answer's weight (1 for an answer given directly on the topic).
Older answers therefore fade by a factor 0.9 with each later full-weight answer of the same kind.
[book p. 370; gap: G-SPEED.2]

**SPEED.9** A correct answer on topic A also counts as a correct answer, of the same kind
(assessment or practice), on every topic B with effective weight W(A, B) > 0 (FIRE.6), with
weight `v` = W(A, B). Correct answers so travel down to the simpler topics A encompasses.
[book p. 370; gap: G-SPEED.4]

**SPEED.10** A wrong answer on topic B also counts as a wrong answer, of the same kind, on every
topic A with W(A, B) > 0, with weight `v` = W(A, B). Wrong answers so travel up to the advanced
topics that encompass B. [book p. 370; gap: G-SPEED.4]

**SPEED.11** Propagated answers reach every topic with W > 0 whether or not that topic is
learned, and whatever its speed: the shut-off of FIRE.18 blocks repetition credit, not the
measuring of accuracy. A propagated answer does not propagate again. [book p. 370; gap: G-SPEED.4]

**SPEED.12** A topic's accuracy record is created the first time an answer lands on it, directly
or by propagation, or the first time its speed is needed, whichever comes first. At creation
both accuracies are set to the topic's starting prediction (SPEED.13); afterwards they move only
by SPEED.8. [book p. 302, 371; gap: G-SPEED.5]

**SPEED.13** The starting prediction is the mean accuracy (SPEED.6) over the topic's
neighbourhood that already has accuracy records: its direct prerequisites, its key prerequisites,
the topics joined to it by an explicit encompassing weight greater than 0 in either direction,
and the other topics of its module (GRAPH.32; none for a module on its own), each counted once.
When none of them has a record, it is the mean accuracy over all of the learner's records; when
the learner has none, it is 0.8.
[book p. 302, 371; jm:math-academy-podcast-6-part-3; gap: G-SPEED.5]

### From accuracy to speed

**SPEED.14** The speedup due to ability is the topic's accuracy divided by 0.8, the accuracy of
a learner of average ability. [book p. 370; jm:math-academy-podcast-6-part-3; gap: G-SPEED.1]

**SPEED.15** Topic difficulty is defined by the method as the accuracy that serious learners
reach on the topic's questions in assessments, pooled over many learners. With one learner there
is no such pool, so every topic's slowdown is 1 (neutral), and speed comes from ability alone,
which the method says would suffice if ability were measured well. [book p. 371–372; gap: G-SPEED.6]

**SPEED.16** Speed = max(0.5, accuracy / 0.8). It therefore lies between 0.5 and 1.25: 1 at an
accuracy of 0.8, 1.25 at 1, and 0.5 at any accuracy of 0.4 or below. [book p. 263, 370; gap: G-SPEED.1; gap: G-SPEED.7]

**SPEED.17** A learner who has given no counted answer anywhere has accuracy 0.8 and so speed 1
on every topic. This is the value REP.18 and FIRE.18 use when nothing else is known.
[book p. 370; gap: G-SPEED.8]

**SPEED.18** Speed is read when a repetition event is applied to the topic (REP.18, FIRE.22),
after every answer of the task that caused the event, direct and propagated, has been counted.
It is not stored; it follows from the accuracy record at that moment. A failed task's own wrong
answers therefore lower the speed its penalty is scaled by, which softens that penalty (REP.19);
this follows from the sourced rule and is intended, not an ordering accident. [book p. 373; gap: G-SPEED.10]

### What speed changes

**SPEED.19** Speed changes exactly two things: the size of every repetition event on the topic,
gains and losses alike (REP.18, REP.19), and whether the topic may receive implicit credit
(FIRE.18 to FIRE.20). It does not change the memory update (REP.20), lesson length, question
choice or scaffolding. [book p. 263–264, 373, 420; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; jm:the-math-academy-way-faq; gap: G-SPEED.11]

**SPEED.20** As a consequence, a learner doing well on a topic has its reviews spread further
apart, and a learner struggling on it gets more frequent reviews, all of them explicit. No rule
beyond SPEED.19 produces this. [book p. 263–264, 409; jm:the-math-academy-way-faq]

**SPEED.21** A new topic whose neighbourhood the learner found hard starts with a low prediction
(SPEED.13), so it gets slower spacing and explicit reviews from its first lesson: earlier
struggles prepare the remedy for later topics without any separate rule. [book p. 302]

**SPEED.22** Quiz answers carry half of each topic's accuracy (SPEED.6), so quizzes are the main
check on whether the pace suits the learner; a fall in quiz accuracy slows the topics concerned.
[book p. 403; jm:the-math-academy-way-faq; jm:math-academy-podcast-6-part-3]

### Learning efficiency

**SPEED.23** Learning efficiency is the progress a learner makes in a course per unit of time
spent working. The work needed for a course is the work at full efficiency divided by the
efficiency: at 0.8 it is 1.25 times, at 0.5 twice, at 0.25 four times. [book p. 159, 279, 387, 475]

**SPEED.24** Efficiency is highest when encompassings let most reviews be done implicitly; the
method reports that most courses need about one explicit review per topic on average. It depends
most on the quality of the learner's work: good results raise speed and implicit credit, poor
results lower both. [book p. 308, 383–387]

**SPEED.25** The engine computes no learning-efficiency percentage and no pace-to-efficiency
factor. The method's published figures for these (a percentage from pass rate and accuracy, and
an empirical gain of about 7% per doubling of daily XP) are outcomes it reports, not rules that
make any teaching decision. [book p. 386–389; jm:paper-idea-a-theory-of-optimal-learning-efficiency-in-hierarchical-knowledge-structures; gap: G-SPEED.12]

## Gaps

The book gives the structure (ratio of ability speedup to difficulty slowdown, recency-weighted
accuracy, propagation along encompassings, a neighbourhood prior, a population difficulty) but no
formula or number for any part. The later podcast (2026-01) adds the separate quiz and non-quiz
accuracies; the book (2026-08) adds nothing that contradicts it.

**G-SPEED.1** How accuracy becomes a speedup, and which accuracy is baseline. Sources: a ratio,
an order of cells in a table, and 80% accuracy described as solid and typical of average
aptitude; quizzes aim for 80-85%. Default chosen: speedup = accuracy / 0.8 (SPEED.14, SPEED.16).
Why: a plain ratio matches the book's ratio language and puts baseline at the one accuracy the
sources call average. Since a typical learner sits near 80%, speed sits near 1 and the FIRE.18
switch on implicit credit flips often for such learners; a simulation should check this before the
default is relied on. (listed in decisions.md)

**G-SPEED.2** How recent answers are weighted. Sources: more weight on recent answers, no scheme.
Default chosen: a running average with step 0.1 per full-weight answer (SPEED.8). Why: the
simplest recency weighting; its memory of about ten answers is roughly one lesson.
(listed in decisions.md)

**G-SPEED.3** Which answers count and how quiz and non-quiz accuracy combine. Sources: separate
assessment and non-assessment accuracies, averaged, said of the learner's overall measure; per-topic
accuracy also kept. Default chosen: two accuracies per topic, plain mean; lessons, reviews and
quizzes count; placement answers do not (SPEED.6, SPEED.7). Why: applies the one published
combination at the topic grain; placement answers are about topics not yet taught and have their
own mechanism (placement area). (listed in decisions.md)

**G-SPEED.4** How answers propagate through the graph. Sources: correct answers down to
encompassed topics, wrong answers up to encompassing ones; no weights or depth. Default chosen:
the effective weights W of FIRE.6 as answer weights, one step, to every topic with W > 0
(SPEED.9 to SPEED.11). Why: reuses the graph's one notion of how much one topic exercises another,
the same direction as repetition flow. (listed in decisions.md)

**G-SPEED.5** The starting prediction of a topic's accuracy. Sources: predicted from direct and
key prerequisites, encompassings and same-module topics; an aggregate accuracy exists; no
combination. Default chosen: plain mean of those with records, else the learner's mean over all
records, else 0.8, fixed at creation (SPEED.12, SPEED.13). Why: unweighted mean is the simplest
combination; the fallbacks fall back to what is known. (listed in decisions.md)

**G-SPEED.6** Topic difficulty needs assessment answers from many learners; a single-learner
engine has none, and no source has authors set it. Default chosen: slowdown 1 for every topic
(SPEED.15). Why: the book says ability alone would do if measured well. (listed in decisions.md)

**G-SPEED.7** Bounds on speed. Sources give only the examples 2 and 0.5. Default chosen: floor
0.5; the formula's own maximum is 1.25 (SPEED.16). Why: a speed of 0 would freeze a schedule for
good; 0.5 is the book's slow example. (listed in decisions.md)

**G-SPEED.8** The speed of a learner or topic with no data (carried over from REP.18). Default
chosen: 1, which SPEED.13 and SPEED.16 give on their own (SPEED.17). Why: baseline is the neutral
assumption before any evidence. (listed in decisions.md)

**G-SPEED.9** Whether answer time enters speed. No source makes it an input. Default chosen: no
(SPEED.4). Why: the sources' speed measure is accuracy only. (listed in decisions.md)

**G-SPEED.10** When speed is evaluated. Default chosen: at each repetition event, after the
answers of its task are counted (SPEED.18). Why: the update is the only place speed is used, and
the latest evidence is the best. (listed in decisions.md)

**G-SPEED.11** Whether speed changes lessons or other tasks. Sources tie extra lesson questions
to struggle inside the task and say scaffolding stays the same for all. Default chosen: speed acts
only through REP.18 and FIRE.18 (SPEED.19). Why: those are the only uses the sources give.
(listed in decisions.md)

**G-SPEED.12** Learning efficiency percentage and pace factor: inputs named, no formula, and no
decision depends on them. Default chosen: not computed (SPEED.25). Why: adding one would invent
a formula for a figure the method only reports. (listed in decisions.md)

## Tests

- SPEED.1: given one learner with different answers on topics X and Y, then the speeds on X and Y
  differ; two learners with different answers on X have different speeds on X.
- SPEED.2: given accuracy 0.9 and slowdown 1, then speed = 0.9 / 0.8 = 1.125; raising accuracy
  raises speed.
- SPEED.3: given a learner with accuracy exactly 0.8 on a topic, then speed is exactly 1 and
  FIRE.18 does not block that topic.
- SPEED.4: given two learners with identical right/wrong sequences but different answer times
  (and one using reference material), then their accuracies and speeds are equal.
- SPEED.5: given two learners who pass the same lessons but with different numbers of wrong
  answers, then the one with more wrong answers has lower accuracy and speed.
- SPEED.6: given a topic with assessment accuracy 0.6 and practice accuracy 1.0, then its accuracy
  is 0.8 and speed 1.
- SPEED.7: given a placement answer wrong on topic X, then X's accuracy record is unchanged; given
  an unanswered quiz question on X, then X's assessment accuracy moves as for a wrong answer.
  Given a wrong retake answer on X, then X's assessment accuracy moves as for a quiz answer.
- SPEED.8: given practice accuracy 0.8 and a wrong practice answer on the topic, then it becomes
  0.72; a right one from 0.8 gives 0.82.
- SPEED.9: given W(A, B) = 0.5 and a right practice answer on A with B's practice accuracy 0.8,
  then B's becomes 0.8 + 0.05 · 0.2 = 0.81; a topic C with W(A, C) = 0 is unchanged.
- SPEED.10: given W(A, B) = 1 and a wrong quiz answer on B with A's assessment accuracy 0.8, then
  A's becomes 0.72; A's practice accuracy is unchanged.
- SPEED.11: given A encompasses B (W = 1) and B encompasses C (W = 1), with W(A, C) = 1 by FIRE.6,
  a right answer on A moves B and C once each; given B has speed below 1, B's accuracy still moves.
- SPEED.12: given a topic with no record receiving its first answer, then both accuracies start
  at the prediction before the answer is applied; later changes to neighbours do not reset it.
- SPEED.13: given neighbours with accuracies 0.6 and 1.0 and a same-module topic without a record,
  then the prediction is 0.8; with no neighbour records and learner records of mean 0.7, it is
  0.7; with no records at all, 0.8.
- SPEED.13: given topic T in no module, with no prerequisite, key prerequisite or encompassing
  record and other topics of accuracy 0.5 that also lie in no module, then T's neighbourhood is
  empty and its prediction is the learner's mean over all records, 0.5.
- SPEED.14: given accuracy 0.4, then speedup is 0.5; given 1.0, 1.25.
- SPEED.15: given any topic, then the slowdown is 1 regardless of the course pack.
- SPEED.16: given accuracy 0.2, then speed is 0.5; given 0.6, 0.75; given 1.0, 1.25.
- SPEED.17: given a new learner with no answers, then every topic's speed is 1.
- SPEED.18: given a topic with both accuracies at 0.8 and a review whose one wrong answer takes
  practice accuracy to 0.72 (accuracy 0.76), then the review's event uses speed 0.95, not 1.
- SPEED.19: given two learners with identical schedules on a topic but speeds 1.25 and 0.75, then
  the same pass moves `reps` by different amounts, their `memory` after the event is equal, and
  only the 0.75 learner's topic refuses implicit credit; their lessons have the same questions.
- SPEED.20: given a learner whose accuracy on a topic is high, then its next interval after a pass
  is longer than for a learner at baseline with the same history.
- SPEED.21: given a new topic whose neighbours with records all have accuracy 0.6, then its
  starting prediction is 0.6, and before any answer of its own its speed is 0.75, so it receives
  no implicit credit.
- SPEED.22: given a topic with practice accuracy 1.0 and a run of wrong quiz answers taking
  assessment accuracy to 0.4, then accuracy is 0.7 and speed 0.875, below 1.
- SPEED.23: given efficiency 0.5, then the stated work multiplier is 2 (descriptive; no engine
  output).
- SPEED.24: descriptive; checked through FIRE tests on dense encompassings needing fewer explicit
  reviews.
- SPEED.25: given any session, then no engine output contains an efficiency percentage or pace
  factor.
