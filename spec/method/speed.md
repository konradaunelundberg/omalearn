# Speed

**Status:** complete

The learning speed of one learner on one topic: what it is, how it is computed from the
learner's answers, its bounds and its default, and what it changes. How speed scales a schedule
update is `repetition` (REP.18, REP.19); how speed below 1 blocks incoming implicit credit is
`fire` (FIRE.18 to FIRE.20); effective weights W are `fire` (FIRE.6); neighbourhood terms (direct
prerequisite, key prerequisite, module) are `graph`. Other ways the method adapts to performance
(extra questions inside a lesson, the same-day depth hold, quiz difficulty) belong to `lessons`,
`selection` and `quizzes`; pace and the completion estimate are `xp`.

Terms used here:

- **speed**: the learner's learning speed on one topic, a positive real number; 1 is baseline.
- **accuracy record**: the per-learner, per-topic state that speed is computed from (SPEED.6).
- **assessment answer**: an answer given in a quiz or another assessment (QUIZ.51). **Practice answer**: an answer given in a
  lesson or a review (remedial reviews included).
- **alpha**: the step of the recency-weighted average, 0.1 (SPEED.8).
- **odds** of an accuracy `a`: `a` / (1 − `a`); odds(0.8) = 4.
- **topic difficulty**: the pooled assessment accuracy of a topic over many learners (SPEED.15).
- **overall accuracy**: the learner's accuracy over all topics together (SPEED.27).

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
the topic's spaced repetition moves faster, below 1 it moves slower. Speeds as far apart as 2 and
0.5 occur: a pass at speed 2 counts as two repetitions, at 0.5 as half of one (REP.19), so an easy
topic aced at its lesson can start with a wait as long as a hard, barely passed topic reaches only
after several reviews. [book p. 263, 370, 410–411; jm:the-math-academy-way-faq]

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
Placement (diagnostic) answers, skip-check answers (PLACE.47) and fact-drill answers (FACT.21) do not count, and worked examples
are not answers.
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
by SPEED.8. When one answer lands on several topics that have no record yet (the answered topic
and topics it propagates to), every one of their predictions is taken from the state just before
that answer: neighbour records and the overall accuracy as they stood, and none of the records
created for the same answer. Only then does the answer move them all, so the order of creation
does not matter and the answer counts once on each topic. The same holds for records created
because a speed is needed: every speed read for the repetition events of one task, direct and
implicit (SPEED.18, FIRE.22), is read from one state, the accuracies as they stand once that
task's answers are counted. A record created by one of those reads predicts from that state, never
from a record created by another read for the same task, so the order in which a flow asks for
speeds does not change any result. [book p. 302, 371; gap: G-SPEED.5]

**SPEED.13** The starting prediction is the mean accuracy (SPEED.6) over the topic's
neighbourhood that already has accuracy records: its direct prerequisites, its key prerequisites,
the topics joined to it by an explicit encompassing weight greater than 0 in either direction,
and the other topics of its module (GRAPH.32; none for a module on its own), each counted once.
When none of them has a record, it is the learner's overall accuracy (SPEED.27), which is 0.8
for a learner with no counted answer yet.
[book p. 302, 371; jm:math-academy-podcast-6-part-3; gap: G-SPEED.5]

### From accuracy to speed

**SPEED.14** The speedup due to ability compares the topic's accuracy `a` with 0.8, the accuracy
of a learner of average ability, on the odds scale: speedup = odds(`a`) / odds(0.8) =
odds(`a`) / 4. It is 1 at 0.8, 0.75 at 0.75, 0.5 at 2/3, 1.75 at 0.875 and 2 at 8/9; it grows
without limit as `a` nears 1. [book p. 370; jm:math-academy-podcast-6-part-3; jm:learning-rate-differences-exist; jm:critique-of-paper-an-astonishing-regularity-in-student-learning-rate; gap: G-SPEED.1]

**SPEED.15** Topic difficulty is the accuracy `d` on the topic's questions over every assessment
answer given by serious learners, pooled over many learners. One learner's record cannot hold it,
so it reaches the engine as a figure per topic given with the course pack; the engine never
computes it. A high difficulty (low `d`) slows the topic, a low one speeds it: slowdown =
odds(0.8) / odds(`d`) = 4 / odds(`d`), so a topic at `d` = 0.8 is neutral, at 0.75 slows by 4/3 and
at 0.875 speeds by 7/4. A topic with no figure has slowdown 1, and its speed comes from ability
alone, which the method says would do if ability were measured perfectly. Because the slowdown
applies from the topic's first event, it also corrects the starting prediction of SPEED.13 with
what other learners found. [book p. 371–372, 410–411; jm:the-math-academy-way-faq; gap: G-SPEED.6]

**SPEED.16** Speed = speedup / slowdown, kept between 0.5 and 2: speed =
min(2, max(0.5, odds(`a`) · odds(`d`) / 16)), and with no difficulty figure min(2, max(0.5,
odds(`a`) / 4)). With no difficulty figure that is 1 at an accuracy of 0.8, 2 at any accuracy of
8/9 or above and 0.5 at any of 2/3 or below. Odds are always finite: SPEED.8 only ever closes part
of the gap to 0 or 1, and a difficulty figure lies strictly between 0 and 1. [book p. 263, 370; gap: G-SPEED.1; gap: G-SPEED.7]

**SPEED.17** A learner who has given no counted answer anywhere has accuracy 0.8 on every topic
(SPEED.13), so speedup 1: speed 1 on every topic with no difficulty figure, and 1 / slowdown
(within SPEED.16's bounds) on a topic with one. This is the value REP.18 and FIRE.18 use when
nothing else is known. [book p. 370, 372; gap: G-SPEED.8]

**SPEED.18** Speed is read when a repetition event is applied to the topic (REP.18, FIRE.22),
after every answer of the task that caused the event, direct and propagated, has been counted.
It is not stored; it follows from the accuracy record (and the topic's difficulty figure) at that
moment. A failed task's own wrong answers therefore lower the speed its penalty is scaled by,
which softens that penalty: the method scales losses by speed as well as gains (REP.19), and only
the moment of reading is a gap. [book p. 373; gap: G-SPEED.10]

### What speed changes

**SPEED.19** Speed changes exactly two things: the size of every repetition event on the topic,
gains and losses alike (REP.18, REP.19), and whether the topic may receive implicit credit
(FIRE.18 to FIRE.20). It does not change the memory update (REP.20), lesson length, question
choice or scaffolding. Nor does it change the same-day depth hold (SEL.7, G-SEL.2): the method
describes its current hold as fixed and quick to cut in, and loosening it for learners with high
accuracy only as an intention with no rule. The other uses of accuracy the method names are quiz
calibration (QUIZ.25) and the lesson's own extra questions (`lessons`).
[book p. 263–264, 373, 420; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; jm:the-math-academy-way-faq; jm:math-academy-podcast-6-part-3; jm:math-academy-podcast-7-part-2; gap: G-SPEED.11]

**SPEED.20** As a consequence, a learner doing well on a topic has its reviews spread further
apart, and a learner struggling on it gets more frequent reviews, all of them explicit. No rule
beyond SPEED.19 produces this. [book p. 263–264, 409; jm:the-math-academy-way-faq]

**SPEED.21** A new topic whose neighbourhood the learner found hard starts with a low prediction
(SPEED.13), so it gets slower spacing and explicit reviews from its first lesson: earlier
struggles prepare the remedy for later topics without any separate rule. A topic that many
learners find hard (SPEED.15) starts slower in the same way. [book p. 302, 372]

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

**SPEED.25** The engine computes no pace-to-efficiency factor. The method's empirical gain of
about 7% in efficiency per doubling of daily XP, (pace / 40)^0.1, describes outcomes measured over
many learners and is used only to tabulate time to completion; the learner's own completion
estimate is XP.26. [book p. 387–389; jm:paper-idea-a-theory-of-optimal-learning-efficiency-in-hierarchical-knowledge-structures; gap: G-SPEED.12]

**SPEED.26** The learner is shown a learning efficiency percentage, an estimate of how near the
maximum efficiency for the course they are working, computed from their pass rate and accuracy
over every kind of task. Over the pace span of XP.25: the pass rate is the share that passed among
the tasks finished in the span that pass or fail (lessons, reviews of all kinds, multisteps,
quizzes, course exams and their retakes; practice tests have a score instead); the accuracy is
the plain mean of the share right among the assessment answers and the share right among the
practice answers given in the span, either share alone when the other kind has none. Efficiency =
pass rate × accuracy, shown as a whole percentage; with no finished task in the span there is
none. It is shown only and makes no teaching decision. [book p. 386–387, 475; jm:math-academy-podcast-6-part-3; gap: G-SPEED.12]

### The learner's overall accuracy

**SPEED.27** Besides the accuracy record of each topic, the learner has one overall accuracy over
all topics, kept the same way: an assessment and a practice accuracy, each starting at 0.8 and
moved by SPEED.8 with weight 1 by every answer counted under SPEED.7, direct answers only (a
propagated answer does not move it), and the overall accuracy is their plain mean. It serves as
the starting prediction when a topic's neighbourhood has no record (SPEED.13).
[jm:math-academy-podcast-6-part-3; book p. 370; gap: G-SPEED.13]

## Gaps

The book gives the structure (ratio of ability speedup to difficulty slowdown, recency-weighted
accuracy, propagation along encompassings, a neighbourhood prior, a population difficulty) and the
example speeds 2 and 0.5, but no formula for any part. The later podcast (2026-01) adds the
separate quiz and non-quiz accuracies and an overall accuracy beside the per-topic ones; the book
(2026-08) adds nothing that contradicts it. A1 audit (2026-12-02): the speed range, topic
difficulty, the overall accuracy and the efficiency percentage were restored (G-SPEED.1, 5, 6, 7,
12, 13); the other gaps were kept with the reasons below.

**G-SPEED.1** How accuracy becomes a speedup, and which accuracy is baseline. Sources: a ratio,
an order of cells in a table, the example speeds 2 and 0.5, 80% accuracy described as solid and
typical of average aptitude; quizzes aim for 80-85%; Skycak calls log-odds the fitter scale for
comparing accuracies, since gains are harder near the top. Default chosen: speedup = odds(a) /
odds(0.8) (SPEED.14, SPEED.16). Why: a ratio, as the book says, on the scale the sources prefer,
with baseline at the one accuracy the sources call average; unlike the earlier accuracy / 0.8
(A1 audit: changed), it can reach the book's 2x example. Since a typical learner sits near 80%,
speed sits near 1 and the FIRE.18 switch flips often for such learners; the I5.20 simulation
checks this. (listed in decisions.md)

**G-SPEED.2** How recent answers are weighted. Sources: more weight on recent answers, no scheme.
Default chosen: a running average with step 0.1 per full-weight answer (SPEED.8). Why: the
simplest recency weighting; its memory of about ten answers is roughly one lesson (a lesson asks
about ten questions, per the critique post's historic scale). A1 audit: kept. (listed in decisions.md)

**G-SPEED.3** Which answers count and how quiz and non-quiz accuracy combine. Sources: separate
assessment and non-assessment accuracies, averaged, said of the learner's measure; per-topic
accuracy also kept; quizzes, midterms and finals calibrate. Default chosen: two accuracies per
topic, plain mean; lessons, reviews, multisteps and every assessment count, retakes included;
placement answers do not (SPEED.6, SPEED.7). Why: applies the one published combination at the
topic grain; the podcast's assessment examples are quizzes and exams, and diagnostic answers are
about topics not yet taught and have their own mechanism (`placement`). A1 audit: kept.
(listed in decisions.md)

**G-SPEED.4** How answers propagate through the graph. Sources: correct answers down to
encompassed topics, wrong answers up to encompassing ones; no weights or depth. Default chosen:
the effective weights W of FIRE.6 as answer weights, one step, to every topic with W > 0
(SPEED.9 to SPEED.11). Why: reuses the graph's one notion of how much one topic exercises another,
the same direction as repetition flow. A1 audit: kept. (listed in decisions.md)

**G-SPEED.5** The starting prediction of a topic's accuracy. Sources: predicted from direct and
key prerequisites, encompassings and same-module topics; an overall accuracy exists; no
combination. Default chosen: plain mean of those with records, else the learner's overall
accuracy (SPEED.27), fixed at creation (SPEED.12, SPEED.13). Why: unweighted mean is the simplest
combination; the fallback uses the overall measure the podcast names (A1 audit: changed from a
mean over the learner's topic records). The sources do not say what a prediction sees when one
answer creates several records (Q12). Default chosen: every prediction reads the state before that
answer (SPEED.12). Why: the book calls the starting value a prediction of how the topic will go,
made from what is already known; reading neighbours or the overall accuracy after the answer has
moved them would count that answer twice on the new topic (once in the prior, once directly), and
the result would depend on an order the sources never give. The same applies when records are
created because speeds are needed while one task's events, direct and implicit, are applied (Q19):
default chosen: every speed of that task is read from the accuracies as they stand once its answers
are counted (SPEED.18), and a record created by one read never feeds the prediction of another.
Why: the same rule as for answers; a flow's credit should not depend on the order of its reads,
which the sources never give. (listed in decisions.md)

**G-SPEED.6** Topic difficulty (A1 audit: reversed; it had been set neutral for every topic).
Sources: the accuracy of serious learners' assessment answers on the topic, pooled over many
learners; it improves the first prediction and corrects for too little or too much review; the
FAQ says each schedule is calibrated by it. One learner's record cannot hold it. Default chosen:
the figure is given per topic with the course pack, pooled outside the engine; slowdown =
odds(0.8) / odds(d), and 1 for a topic without a figure (SPEED.15). Why: keeps the sourced factor
wherever pooled data exists, like the league data other members supply (XP.31); the odds form and
the 0.8 neutral point mirror G-SPEED.1. (listed in decisions.md)

**G-SPEED.7** Bounds on speed. Sources give only the examples 2 and 0.5. Default chosen: speed
kept between 0.5 and 2 (SPEED.16). Why: both bounds are the book's own examples; a speed of 0
would freeze a schedule and the odds form is unbounded near accuracy 1. A1 audit: changed (the
top had been 1.25, which made the book's 2x example impossible). (listed in decisions.md)

**G-SPEED.8** The speed of a learner or topic with no data (carried over from REP.18). Default
chosen: accuracy 0.8, so speed 1 unless the topic has a difficulty figure (SPEED.17). Why:
baseline is the neutral assumption before any evidence about the learner; the difficulty figure is
the book's evidence about the topic. A1 audit: kept, widened for difficulty. (listed in decisions.md)

**G-SPEED.9** Whether answer time enters speed. No source makes it an input; the founders say the
algorithms run on right or wrong. Default chosen: no (SPEED.4). Why: the sources' speed measure is
accuracy only. A1 audit: kept. (listed in decisions.md)

**G-SPEED.10** When speed is evaluated. Sources: speed reflects how the learner is performing and
scales losses as well as gains; no moment is given. Default chosen: at each repetition event,
after the answers of its task are counted (SPEED.18). Why: the update is the only place speed is
used, and the latest evidence is the best; the softer penalty after a failed task is the sourced
scaling of losses by speed. A1 audit: kept. (listed in decisions.md)

**G-SPEED.11** Whether speed changes lessons or other tasks. Sources tie extra lesson questions to
struggle inside the task, say scaffolding stays the same for all, tie quiz difficulty to quiz
scores, and describe the same-day depth hold as fixed, with loosening by accuracy only intended.
Default chosen: speed acts only through REP.18 and FIRE.18 (SPEED.19). Why: those are the only uses
the sources give. A1 audit: kept. (listed in decisions.md)

**G-SPEED.12** Learning efficiency (A1 audit: changed; the percentage had been dropped). Sources:
the method computes for the learner a percentage of the course's maximum efficiency from pass rate
and accuracy across task types, with work = 1 / efficiency; no formula; separately, an empirical
pace multiplier used to tabulate completion times. Default chosen: efficiency = pass rate ×
accuracy over the pace span, accuracy as the podcast's mean of assessment and practice shares,
shown only (SPEED.26); the pace multiplier is not computed (SPEED.25). Why: uses exactly the named
inputs, is 1 only for perfect work and falls with failed tasks and wrong answers alike; the span
is the one pace already uses. The multiplier is a population finding, not a rule. (listed in
decisions.md)

**G-SPEED.13** How the overall accuracy is kept (A1 audit: added). Sources: an overall accuracy
across all topics exists beside the per-topic ones; no scheme. Default chosen: the per-topic rule
(two accuracies, step 0.1, plain mean) over every counted direct answer, starting at 0.8
(SPEED.27). Why: one rule for both measures; a propagated answer would count one answer several
times. (listed in decisions.md)

## Tests

- SPEED.1: given one learner with different answers on topics X and Y, then the speeds on X and Y
  differ; two learners with different answers on X have different speeds on X.
- SPEED.2: given accuracy 0.875 and no difficulty figure, then speed = 7 / 4 = 1.75; given the
  same accuracy and a difficulty figure of 0.75, then speed = 7 · 3 / 16 = 1.3125; raising accuracy
  raises speed, lowering the difficulty figure lowers it.
- SPEED.3: given a learner with accuracy exactly 0.8 on a topic and no difficulty figure, then
  speed is exactly 1 and FIRE.18 does not block that topic; given accuracy 0.95, then speed is 2
  and a full-credit pass adds 2 to `reps`.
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
- SPEED.12: given a learner with overall accuracy 0.8 and no records, W(A, B) = 1, A and B in the
  same module, and a wrong practice answer on B, then B and A are both created at 0.8 (neither sees
  the other's record nor the overall accuracy after the answer), and both practice accuracies then
  become 0.72; creating them in either order gives the same result.
- SPEED.12: given topics B and C with no record, in the same module and with no other neighbours
  except P, a direct prerequisite of B with accuracy 0.6, and overall accuracy 0.8 once a task's
  answers are counted, when that task's events (direct or implicit) need the speeds of both B and
  C, then B is created at 0.6 and C at 0.8, whichever is read first (not C at 0.6 after B, nor B
  at 0.7 after C).
- SPEED.13: given neighbours with accuracies 0.6 and 1.0 and a same-module topic without a record,
  then the prediction is 0.8; with no neighbour records and an overall accuracy of 0.7 (SPEED.27),
  it is 0.7; with no counted answer at all, 0.8.
- SPEED.13: given topic T in no module, with no prerequisite, key prerequisite or encompassing
  record and other topics of accuracy 0.5 that also lie in no module, then T's neighbourhood is
  empty and its prediction is the learner's overall accuracy, not a mean over topic records.
- SPEED.14: given accuracy 0.75, then speedup is 0.75; given 2/3, 0.5; given 0.875, 1.75.
- SPEED.15: given a course pack with difficulty figure 0.75 on topic X and none on Y, then X's
  slowdown is 4/3 and Y's is 1; given figure 0.875, the slowdown is 4/7; the engine never changes
  the figure from the learner's answers.
- SPEED.16: given accuracy 0.2, then speed is 0.5; given 0.75, 0.75; given 0.95 or 0.99, 2; given
  accuracy 0.5 and difficulty figure 0.9 (odds 1 · 9 / 16), 0.5625.
- SPEED.17: given a new learner with no answers, then every topic without a difficulty figure has
  speed 1, and a topic with figure 0.75 has speed 0.75.
- SPEED.18: given a topic with both accuracies at 0.8 and a review whose one wrong answer takes
  practice accuracy to 0.72 (accuracy 0.76), then the review's event uses speed 0.76 / 0.24 / 4
  = 19/24, not 1.
- SPEED.19: given two learners with identical schedules on a topic but speeds 1.25 and 0.75, then
  the same pass moves `reps` by different amounts, their `memory` after the event is equal, and
  only the 0.75 learner's topic refuses implicit credit; their lessons have the same questions and
  the same 24-hour depth hold (SEL.7).
- SPEED.20: given a learner whose accuracy on a topic is high, then its next interval after a pass
  is longer than for a learner at baseline with the same history.
- SPEED.21: given a new topic whose neighbours with records all have accuracy 0.75, then its
  starting prediction is 0.75, and before any answer of its own its speed is 0.75, so it receives
  no implicit credit; given neighbours at 0.8 and a difficulty figure of 0.75, its speed is 0.75.
- SPEED.22: given a topic with practice accuracy 1.0 and a run of wrong quiz answers taking
  assessment accuracy to 0.4, then accuracy is 0.7 and speed 7/12, below 1.
- SPEED.23: given efficiency 0.5, then the stated work multiplier is 2 (descriptive; no engine
  output).
- SPEED.24: descriptive; checked through FIRE tests on dense encompassings needing fewer explicit
  reviews.
- SPEED.25: given any session, then no engine output contains a pace-to-efficiency factor.
- SPEED.26: given in the pace span 10 finished tasks of which 9 passed, 20 practice answers with 18
  right and 10 assessment answers with 7 right, then accuracy is (0.9 + 0.7) / 2 = 0.8 and the
  efficiency shown is 72%; given only practice answers, accuracy is their share alone; given no
  finished task in the span, no percentage is shown; the menu is the same whatever it shows.
- SPEED.27: given a new learner, then the overall accuracy is 0.8; after one wrong practice answer
  on any topic it is (0.72 + 0.8) / 2 = 0.76; a propagated answer leaves it unchanged; a diagnostic
  answer leaves it unchanged.
