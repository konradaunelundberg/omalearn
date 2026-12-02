# Fire

**Status:** complete

Fractional implicit repetition: how one explicit repetition event on a topic also updates the
schedules of related topics through the encompassing weights of the graph. Success on an advanced
topic credits the simpler topics it exercises; failure on a simpler topic penalises the advanced
topics built on it. This area decides who receives an implicit event and how large its raw credit
is; what a schedule does with the event is `repetition.md` (REP.12 to REP.22); the weights
themselves are `graph.md` (GRAPH.22 to GRAPH.29); the learner's speed on a topic is the `speed`
area; whether a review is still offered after its topic was knocked out is `selection`.

Every term is defined once, in `glossary.md`.

## Statements

### The idea

**FIRE.1** Practising an advanced topic also practises the simpler topics it is built from, so
work on the advanced topic counts, in part or in full, as repetitions of those simpler topics.
This lets advanced work replace many explicit reviews of the simpler topics. [book p. 77–79, 363; book p. 472–473; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; jm:max-efficiency-learning-in-a-nutshell]

**FIRE.2** Credit flows only towards simpler topics and only from success: a passed source event
on A sends positive credit to the topics A encompasses. A pass on a simpler topic sends nothing to
the advanced topics above it. [book p. 364, 373; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures]

**FIRE.3** Penalties flow only towards advanced topics and only from failure: a failed source
event on B sends negative credit to the topics that encompass B. A fail on an advanced topic sends
nothing to its simpler topics, since it does not show which component was missing. [book p. 364, 373; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures]

**FIRE.4** Flow follows encompassing weights only. Prerequisite links carry no flow of their own
(GRAPH.26); a prerequisite pair passes credit only through an explicit or derived weight.
[book p. 78; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures]

### Effective weights

**FIRE.5** Flow reaches many layers: credit passes from A down to the topics A encompasses, on to
the topics those encompass, and so on; penalties climb the same way upwards. [book p. 365, 367; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures]

**FIRE.6** The effective weight W(A, B) of an ordered pair of distinct topics is defined from the
explicit weights. If w(A, B) is set, W(A, B) = w(A, B), whatever paths exist (this is the
precedence of GRAPH.23; an explicit 0 blocks a derived value). Otherwise W(A, B) is the largest
value of w(A, C) · W(C, B) over every topic C with w(A, C) set, and 0 when there is no such C or
every product is 0. [book p. 366–368; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; gap: G-FIRE.1]

**FIRE.7** As a consequence of FIRE.6, credit keeps its full size along a chain of weight-1
encompassings and shrinks by the factor of each partial weight it crosses. Where several chains
lead from A to B, the strongest one counts; chains never add up, so W stays within [0, 1].
[book p. 367; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; gap: G-FIRE.1]

**FIRE.8** Effective weights depend only on the graph, not on the learner. Because explicit
weights have no cycle (GRAPH.29), the definition in FIRE.6 always ends. [gap: G-FIRE.1]

**FIRE.9** Penalties use the same effective weights as credit: a fail on B penalises A in
proportion to W(A, B), the weight of A encompassing B. The penalty reaches A as an implicit event
(FIRE.21, FIRE.22), so when A is not yet due it is discounted by A's own early discount like any
early fail (REP.16). Penalties climb through as many layers as W reaches, and nothing caps how
many topics one fail may make due: the method lets a weak foundation pull down everything built
fully on it, and clears such a pile through compression (SEL.16), where one passed review high in
a full chain knocks out the topics below it (FIRE.25). [book p. 364–365, 373; gap: G-FIRE.2]

### What sends flow

**FIRE.10** Every explicit repetition event of REP.13 sends flow: a passed lesson (its first event,
REP.6), a review (remedial ones included), each quiz or retake answer and each answer in another assessment (QUIZ.31, QUIZ.51),
and each multistep
answer (CONT.45). So every graded task is a source of flow, a failed lesson attempt aside
(FIRE.11). Lessons send credit even though they are blocked practice of a new topic, and
learning a new topic can knock out due reviews of the topics it fully encompasses (FIRE.25).
[book p. 77, 278, 328, 384, 405, 421; jm:why-not-just-learn-from-a-textbook; jm:can-you-automate-a-math-teacher; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; gap: G-FIRE.5]

**FIRE.11** A failed lesson creates no repetition event (REP.5) and so sends no flow, neither
credit nor penalty. [gap: G-FIRE.5]

**FIRE.12** Flow is sent once per source event, at the same grain as the event itself, not once
per answer: the event's pass or fail and quality `q` decide the flow. [book p. 369; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; gap: G-FIRE.5]

**FIRE.13** Implicit events send no flow of their own. Depth comes from the effective weights of
FIRE.6, so each topic is reached at most once per source event. [gap: G-FIRE.1]

### Who receives

**FIRE.14** On a passed source event on A, every topic B with W(A, B) > 0 that has a schedule
(REP.4) is a receiver of credit. On a failed source event on B, every topic A with W(A, B) > 0
that has a schedule is a receiver of a penalty. The source topic never receives from its own
event (GRAPH.29 forbids a self weight). [book p. 364; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; gap: G-FIRE.6]

**FIRE.15** A topic without a schedule (not yet learned, REP.5) receives nothing, and flow never
creates a schedule. Such a topic still lets flow pass through it to topics beyond it, since
effective weights do not depend on the learner (FIRE.8). [jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; gap: G-FIRE.6]

**FIRE.16** A topic with W = 0 to the source gets no implicit event at all: its schedule, `last`
included, is untouched. Any weight above 0 is applied, however small; small credit still moves
the next due date later even when it cannot clear a due review. [book p. 413; jm:the-math-academy-way-faq; gap: G-FIRE.7]

**FIRE.17** Receivers span the learner's whole knowledge profile on the graph, including topics
of earlier courses of that graph and topics joined to the source only by a weight between equivalent topics of different
courses (GRAPH.27). Separate graphs never credit each other (REP.7). [book p. 368–369, 409; jm:the-math-academy-way-faq]

### Learning speed below 1

**FIRE.18** A receiver whose learning speed (SPEED.16 to SPEED.18, read as in REP.18) is strictly
less than 1 gets no implicit credit: the credit it would have received is
dropped and its schedule is untouched, so its reviews must be done explicitly. A speed of exactly
1 receives credit as normal. The test is made afresh for each implicit event with the speed of
that moment; the method gives no smoothing around 1 beyond the recency weighting of accuracy
(SPEED.8), so a topic whose speed hovers near 1 may be blocked for one event and not the next.
[book p. 263–264; book p. 370; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; jm:cognitive-science-of-learning-spaced-repetition]

**FIRE.19** The rule of FIRE.18 blocks credit only. A receiver with speed below 1 still receives
implicit penalties. [book p. 263–264; gap: G-FIRE.4]

**FIRE.20** A topic blocked by FIRE.18 does not stop credit reaching the topics beyond it: they
receive according to their own W and their own speed. [gap: G-FIRE.4]

### The implicit event

**FIRE.21** An implicit event carries the source event's time and its pass or fail. Its raw credit
is W times the source event's raw credit (REP.14): W · `q` on a pass, −W · (1 − `q`) on a fail,
with `q` the source event's quality. [book p. 366, 368; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; gap: G-FIRE.3]

**FIRE.22** The receiver then updates its schedule with that raw credit exactly as for any event
(REP.15 to REP.21), using the receiver's own state, timing and speed: its own early discount on a
pass or a fail (REP.15, REP.16), its own `decay` on a fail, its own speed in REP.18 (every speed of one flow read from the same state, SPEED.12), and `last` set to the event time. The
source topic's timing and speed play no part at the receiver. [book p. 363, 373; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; gap: G-FIRE.3]

**FIRE.23** Implicit credit that arrives before the receiver is due is discounted by REP.15 like
any early pass; as implicit credit often arrives early, it often counts for less than its weight.
[book p. 363, 410; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; jm:the-math-academy-way-faq]

**FIRE.24** The source event is applied to its own topic first, then the implicit events. When one
task produces several source events, each one's flow is applied right after it, in the order the
events occur. [gap: G-FIRE.5]

### Knocking out

**FIRE.25** A due topic is knocked out when implicit credit makes it not due (its memory rises
above the due threshold of REP.10), with no further rule. Only credit through a full encompassing
(W = 1, a trunk of weight-1 encompassings) can do this; credit through a partial encompassing
leaves a due topic due (FIRE.28) but with more `reps`, so its following waits are longer. Credit
arriving before the topic is due is not a knock-out but fends off the coming review: it moves the
due date later (FIRE.23). [book p. 77–79, 366–367, 384, 405, 410, 413; jm:the-math-academy-way-faq; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures]

**FIRE.26** A due topic is never held back waiting for a knock-out (REP.11); it stays due until an
explicit review or implicit credit clears it. [jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures]

### Benchmarks

**FIRE.27** The method's yardsticks are that most courses need roughly one explicit review per
topic on average when the encompassings are well set, and that over a long knowledge profile the
learner does about a couple of reviews per lesson; with no encompassings at all, every review is
explicit. These are checks on content and simulations, not rules the engine enforces. The learner
they describe is the method's average real learner, the same one whose lesson pass rates are
LES.25's; a learner who aced every task would need fewer explicit reviews. The per-topic figure
counts the explicit reviews done while the course is being learned, from its first lesson until
its last topic is learned. The per-lesson figure counts reviews against lessons over a long
profile in which new lessons keep coming, which is what the method assumes. Neither figure counts
time after the learner stops taking lessons: no new work then sends credit (FIRE.10), so every
review is explicit, as with no encompassings. [book p. 384–385, 406; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; jm:the-math-academy-way-faq]

### Partial credit on a due topic

**FIRE.28** When the receiver of implicit credit is due at the event's time (current memory at or
below 0.5, REP.10) and W(source, receiver) is below 1, its new memory is the smaller of 0.5 and the
value REP.20 gives. Everything else of the update holds as written: `reps` rises by REP.18 and
`last` becomes the event's time, so the topic stays due and still needs its review, explicit or
through a full encompassing, while the waits after that review are longer. Several partial credits
never add up to a knock-out. Implicit credit to a topic not yet due, and every implicit penalty,
are not limited by this rule. [book p. 366, 413; jm:the-math-academy-way-faq; gap: G-FIRE.8]

## Gaps

The sources describe the flow's direction, depth and scaling in words; the weighted diagrams are
images missing from the text copies, so no worked numbers exist. Each default below is the
simplest reading of the published description.

**G-FIRE.1** How weight combines over several layers and several paths, and how an explicit weight
meets a derived one. Sources: credit passes unhindered along full encompassings and fades along
partial ones; weights that flow can infer need not be set; an explicit weight may correct an
inferred one. Default chosen: product of weights along a path, the strongest path when several
exist, an explicit weight on the pair always wins, implicit events do not re-send (FIRE.6 to
FIRE.8, FIRE.13). Why: the product is the plain reading of "unhindered" and "fades", and matches
the weight's reading as a fraction of problems; taking the strongest path never counts the same
practice twice and keeps W within [0, 1]. (listed in decisions.md)

**G-FIRE.2** Whether penalties going up use the encompassing weights. Sources say penalties climb
many layers but give no scaling. Default chosen: the same effective weight as credit, read from the
advanced topic to the failed one (FIRE.9). Why: one weight per pair; the share of the advanced topic
that rests on the failed one is the natural size of the evidence against it. (listed in
decisions.md)

**G-FIRE.3** The size of an implicit event and which state, timing and speed it uses. Sources: the
weight sets the size of the credit; the update formula is per topic; early implicit credit is
discounted. Default chosen: raw credit W times the source's raw credit, then the receiver's own
update (early discount, decay, speed, last) applies (FIRE.21, FIRE.22). Why: reuses the one update
rule of `repetition.md`; the discount and decay describe the receiver's memory, not the source's.
(listed in decisions.md)

**G-FIRE.4** What the speed-below-1 shut-off covers. The sources describe it as incoming credit
that would trickle down from the advanced topics encompassing the slow one, forcing explicit
reviews; they say nothing of penalties or of topics further down. Default chosen: penalties still
arrive, and credit still reaches topics beyond the blocked one (FIRE.19, FIRE.20). Why: the rule's
own description names only the downward credit into the slow topic; a fail on a component is
evidence against a hard topic too; the credit to deeper topics is evidence about the source work,
not about the blocked topic. (listed in decisions.md)

**G-FIRE.5** Which events send flow and at what grain. Sources: the book (2026) says a completed
learning task updates states through FIRe; an earlier reply (2024) pictures every answer as a
fractional repetition; lessons and reviews are named, quizzes and multisteps are not. Default
chosen: every explicit repetition event of REP.13 sends flow once (lesson pass, review, each answer
in an assessment of QUIZ.51 or a multistep, those areas giving one event per answer), so every
graded task is a source; a failed lesson sends
nothing; flow follows each event in order (FIRE.10 to FIRE.12, FIRE.24). Why: the later source
speaks of the completed task, and per-answer events where an area gives them keep every answer
flowing as the earlier reply says; one rule for all events at the grain the repetition model
already uses; a failed lesson has no event (REP.5, G-LES.6). (listed in decisions.md)

**G-FIRE.6** Which topics can receive. A source remark limits implicit knock-outs to the review
phase. Default chosen: only topics with a schedule receive; flow never creates one, and unlearned
topics still pass flow through (FIRE.14, FIRE.15). Why: a topic with no schedule has nothing to
update, and new topics are learned through lessons. (listed in decisions.md)

**G-FIRE.7** A minimum credit worth applying. Sources say tiny weights are not worth setting, yet
show small credit being applied. Default chosen: no minimum; any W above 0 is applied, W = 0 sends
nothing (FIRE.16). Why: the one example applies a small credit, and a threshold would be a new
parameter. (listed in decisions.md)

**G-FIRE.8** How much implicit credit knocks out a due review. Sources: a review on a topic that
fully encompasses others gives them repetitions and knocks out their due reviews; a topic that
needs only part of another (or only its idea) does not give full practice of it and so does not
knock out its due review, while the bit of credit it gives still pushes the later reviews out;
partial encompassings give only a fraction of a repetition. Default chosen: only W = 1 knocks out;
partial credit on a due topic raises `reps` and sets `last` but cannot lift memory above 0.5
(FIRE.25, FIRE.28). Why: the threshold is the one the sources name (full practice), so no new
number; capping memory at the due threshold is the least change to the one update rule that keeps
the topic due while its later waits grow. (listed in decisions.md)

## Tests

Unless stated: every topic has speed 1; schedules given as (`reps`, `memory`, `last`); times in
days; "a perfect pass" has `q` 1.

- FIRE.1: given w(A, B) = 1 and B scheduled (2, 1, 0), when A is reviewed with a perfect pass at
  day 7, then B's schedule changes although B was not practised.
- FIRE.2: given w(A, B) = 1, A and B scheduled, when B is reviewed with a perfect pass, then A's
  schedule is unchanged.
- FIRE.3: given w(A, B) = 1, A and B scheduled, when A fails a review, then B's schedule is
  unchanged; when B fails a review, then A's `reps` falls.
- FIRE.4: given A a direct prerequisite of B with no weight on any pair, when B is passed, then A
  is unchanged.
- FIRE.5: given w(A, B) = 1 and w(B, C) = 1, C scheduled and due, when A passes perfectly, then C
  receives a full credit; when C fails, then A receives a penalty.
- FIRE.6: given w(A, C) = 1, w(C, B) = 0.5, w(A, D) = 0.4, w(D, B) = 1 and no w(A, B), then
  W(A, B) = 0.5; adding w(A, B) = 0.2 makes W(A, B) = 0.2; adding w(A, B) = 0 instead makes it 0;
  a pair with no path has W = 0.
- FIRE.7: given w(A, B) = 1, w(B, C) = 1, w(C, D) = 0.5, w(D, E) = 0.5, then W(A, C) = 1,
  W(A, D) = 0.5, W(A, E) = 0.25; two paths of 0.3 each give W = 0.3, not 0.6.
- FIRE.8: two learners on the same graph get the same W for every pair.
- FIRE.9: given w(A, B) = 0.5, A scheduled (3, 1, 0), when B fails a review with `q` 0 at day 7,
  then A gets raw credit −0.5; A's memory before the event is ≈ 0.707, so A is not yet due and the
  discount is ≈ 0.586 (REP.16): A's credit ≈ −0.293, `reps` ≈ 2.707, `memory` ≈ 0.707 − 0.293
  ≈ 0.414, and A is due at day 7. The same fail at day 14 (A's memory 0.5) costs the full −0.5:
  `reps` 2.5 and `memory` 0.
  Given a chain D ⊃ C ⊃ B ⊃ A of weight-1 encompassings, B, C and D scheduled (3, 1, 0) and A due
  at day 7, when A fails a review with `q` 0 at day 7, then B, C and D each get raw credit −1,
  discounted to ≈ −0.586 (at speed 1), and all three are due. When D's review is then passed
  perfectly with the speeds of A, B and C still at least 1, A, B and C are knocked out (FIRE.25).
- FIRE.10: given w(A, B) = 1, B scheduled (2, 1, 0), when A's lesson is passed perfectly at day 7,
  then B gets `reps` 3; the same holds when the source is a review, an answer in any assessment
  (quiz, retake, course exam or its retake, practice test) or a multistep answer on A.
- FIRE.11: given w(A, B) = 1, B scheduled, when A's lesson attempt fails, then B is unchanged.
- FIRE.12: a review on A with answers R, W, R, R passed (`q` 0.75) sends one implicit event to each
  receiver, with raw credit W · 0.75, not one event per answer.
- FIRE.13: given w(A, B) = 1, w(B, C) = 1, C scheduled, when A passes, then C gets exactly one
  implicit event, not a second one relayed through B.
- FIRE.14: given w(A, B) = 0.5, w(A, C) = 0.3, B and C scheduled, when A passes, then both B and C
  receive credit and A gets only its own explicit update.
- FIRE.15: given w(A, B) = 1, w(B, C) = 1, B unlearned and C scheduled, when A passes, then B
  still has no schedule and C receives full credit.
- FIRE.16: given W(A, B) = 0 and B scheduled (2, 1, 0), when A passes perfectly at day 7, then B's
  `last` stays 0; given W(A, B) = 0.05, then B's `reps` rises by 0.05 and B stays due (FIRE.28).
- FIRE.17: given S scheduled in an earlier course, S' in the current course with w(S', S) = 1 and
  no prerequisite path between them, when S' is passed, then S receives credit.
- FIRE.18: given w(A, B) = 1 and B scheduled with speed 0.8, when A passes perfectly, then B's
  schedule is unchanged and B stays due when it was due; with B's speed exactly 1, B receives the
  credit. Given B's speed just under 1 at one pass of A and just over 1 at the next, then the
  first credit is dropped and the second received.
- FIRE.19: given w(A, B) = 1, A scheduled (3, 1, 0) with speed 0.5, when B fails with `q` 0 at
  day 14, then A's `reps` becomes 3 − 0.5 = 2.5.
- FIRE.20: given w(A, B) = 1, w(B, C) = 1, B with speed 0.5 and C with speed 1, both scheduled,
  when A passes, then B is unchanged and C receives full credit.
- FIRE.21: given W(A, B) = 0.4, when A passes with `q` 0.75, then B's raw credit is 0.3; when A
  fails with `q` 0.25, then the raw credit to every topic encompassing A with W 0.4 is −0.3.
- FIRE.22: given W(A, B) = 0.5 and B scheduled (2, 1, 0), when A passes perfectly at day 3, then B's
  memory before the event is ≈ 0.743, the discount ≈ 0.514, B's credit ≈ 0.257, B's `reps`
  ≈ 2.257 and B's `last` 3; given W(A, B) = 0.5, A scheduled (2, 1, 0), when B fails with `q` 0 at day 21, then A's `decay` is 3
  and A's `reps` is 2 − 1.5 = 0.5.
- FIRE.23: given W(A, B) = 1 and B scheduled (2, 1, 0), a perfect pass on A at day 3 raises B's
  `reps` by ≈ 0.514, and at day 7 by exactly 1.
- FIRE.24: given w(A, B) = 1, a review on A and then a review on B in one session, then B's
  explicit update starts from the state left by A's implicit event.
- FIRE.25: given W(A, B) = 1 and B scheduled (2, 1, 0) and due at day 7, when A passes perfectly at
  day 7, then B has `reps` 3, `memory` 1, is knocked out and next due at day 21; with W(A, B) = 0.4
  instead, B has `reps` 2.4 and `memory` 0.5 and is still due; given B not yet due, (2, 1, 0) at
  day 3, and W(A, B) = 0.4, B has `memory` ≈ 0.949, `reps` ≈ 2.206 and is next due ≈ day 10.46
  instead of day 7.
- FIRE.26: given B due and no source event sends it credit, then B stays due at every later time.
- FIRE.27: a simulation of a course with its authored weights and a learner model calibrated to
  the method (first-try lesson pass rate near LES.25's 95%) reports explicit reviews per topic near
  1, counted from the first lesson until the last topic is learned; the same course with all
  weights removed needs every review explicit and reports many more. Reviews after the last lesson
  are reported apart and not compared with either figure.
- FIRE.28: given W(A, B) = 0.5 and B scheduled (2, 1, 0), when A passes perfectly at day 14 (B's
  memory 0.25), then B has `reps` 2.5, `memory` 0.5, `last` 14 and is due; when a second such pass
  comes at day 14, B is still due with `reps` 3; given W(A, B) = 1 instead, the first pass leaves B
  with `memory` 1, not due. Given w(A, B) = 0.5 and A scheduled (3, 1, 0), when B fails with `q` 0
  at day 14 (A due, memory 0.5), then A has `memory` 0 and `reps` 2.5: penalties are not capped.
