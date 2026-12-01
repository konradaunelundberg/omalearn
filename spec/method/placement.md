# Placement

**Status:** complete

The diagnostic: a short adaptive exam that estimates which topics of a course and its foundations
a learner already knows, so that lessons start on the knowledge frontier. This area decides when a
diagnostic runs, which topics it can ask about, which question comes next, when it stops, how the
answers become per-topic evidence, what state a placed topic starts with, and how credit given only
conditionally is taken back later. The graph terms (ancestor, descendant, distance, module, leaf
topic, foundations, mastery floor) are `graph.md`; the schedule a placed topic gets is
`repetition.md`; effective encompassing weights are `fire.md` (FIRE.6); which task is offered when
is `selection.md`.

Terms used here:

- **diagnostic**: one run of the exam for one learner on one course.
- **scope**: the topics a diagnostic can give evidence about (PLACE.4).
- **pool**: the topics of a course a diagnostic may ask about directly (PLACE.6).
- **balance**: a real number per scope topic during a diagnostic; its sign says known (positive)
  or not known (zero or below), its size how sure the evidence is (PLACE.13).
- **answer weight**: how much one answer moves balances (PLACE.14).
- **span** of a pool topic: the scope topics whose balance an answer on it can move (PLACE.9).
- **placed** / **conditionally placed**: a topic credited by a diagnostic with a balance of at
  least 1 / above 0 but below 1 (PLACE.21).

The planned "I already know this" button on lessons (book p. 447;
jm:the-future-of-proof-based-courses-on-math-academy) is described as future work and is not part
of the method.

## Statements

### What the diagnostic is for

**PLACE.1** A diagnostic is an adaptive exam that uses the graph to estimate a learner's knowledge
frontier with as few questions as it can; after it, new lessons start on that frontier. [book p. 79; book p. 214; book p. 471; book p. 476; jm:how-to-compress-learning]

**PLACE.2** A diagnostic measures what the learner can do now, comfortably and without help. It
does not teach: it shows no worked examples, hints, lessons or reference material, and it does not
tell the learner whether an answer was right or show a solution. [book p. 443–444; jm:the-math-academy-way-faq; jm:math-academy-podcast-1; gap: G-PLACE.3]

**PLACE.3** The only things a diagnostic uses about an answer are whether it was right and how
long it took. Nothing else about the learner (grades, earlier courses taken elsewhere, their own
claim to know a topic) earns credit. [book p. 95–96; book p. 378; book p. 446; jm:the-math-academy-way-faq]

### When it runs, and what it covers

**PLACE.4** The scope of a diagnostic is every topic of the course and of its foundations
(GRAPH.34) that the learner has not yet learned (GRAPH.12). Mastery floor topics (GRAPH.33) are
never in scope: they are never asked about and never receive evidence. [book p. 79–80; book p. 303; book p. 369; book p. 411; book p. 446; jm:the-math-academy-way-faq; gap: G-PLACE.2]

**PLACE.5** A learner who starts a course in which they have learned no topic of the course itself
gets the diagnostic as their first task in it, and no lesson of that course is offered until the
diagnostic is finished. A learner may also ask for a new diagnostic on their current course at any
time. Nothing else starts a diagnostic, except a supplemental one (PLACE.31). A diagnostic is put
on the menu as an added task (SEL.26). [book p. 79; book p. 214; book p. 441; book p. 446; jm:the-math-academy-way-faq; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; gap: G-PLACE.1]

### The pool

**PLACE.6** Each course has one pool, worked out from the graph alone, before and independently of
any learner, and shared by every diagnostic on that course. Its candidates are the course's topics
and foundations, minus the mastery floor. [jm:a-recent-lightbulb-moment-in-my-math-academy-work; book p. 375–376]

**PLACE.7** A candidate topic T is covered by a set S when T is in S, or when S holds both an
ancestor of T and a descendant of T that are each at distance 3 or less from T (GRAPH.13), both
being candidates themselves. A candidate with no candidate ancestor, or no candidate descendant,
within distance 3 is covered only by being in S. [book p. 376; jm:a-recent-lightbulb-moment-in-my-math-academy-work; gap: G-PLACE.4]

**PLACE.8** The pool is built by starting from all candidates and going through them once in the
course's topic order, dropping each topic whose removal still leaves every candidate covered. The
result covers every candidate, and no topic can be removed from it without breaking that.
[book p. 375–376; jm:a-recent-lightbulb-moment-in-my-math-academy-work; gap: G-PLACE.4]

### Choosing the next question

**PLACE.9** The span of a pool topic P in a running diagnostic is the set of scope topics that a
right or a wrong answer on P would change under PLACE.15 to PLACE.18: P itself, its ancestors and
descendants in scope however far away, the other leaf topics of its module when P is a leaf topic, and the scope
topics joined to P by an effective encompassing weight above 0 in either direction. [book p. 375–376; book p. 379; jm:the-math-academy-way-faq; gap: G-PLACE.5]

**PLACE.10** A pool topic may be asked when it is in scope, has not been asked yet in this
diagnostic, and its span contains at least one topic whose balance is still exactly 0. Each pool
topic is asked at most once per diagnostic. [book p. 446; jm:the-math-academy-way-faq; gap: G-PLACE.5]

**PLACE.11** Of the topics that may be asked, the next question goes to the one the diagnostic is
least sure about: the smallest absolute balance. Ties go to the topic with the largest worst case:
count the topics at balance 0 that a right answer would move and those a wrong answer would move,
and take the topic whose smaller count is largest. Remaining ties go to the topic first in the
course's topic order. Because it asks
where it is least sure, a learner should expect to get about half of the questions right, unless
they know nearly all or nearly none of the course. [jm:the-math-academy-way-faq; book p. 375; gap: G-PLACE.5]

**PLACE.12** A diagnostic ends when no pool topic may be asked (PLACE.10). There is no fixed
number of questions. As a yardstick, the sources report 20 to 40 questions for lower-grade courses
and 40 to 60 for higher-grade ones, each answer informing about 10 topics on average. [book p. 375; book p. 444–446; jm:the-math-academy-way-faq; gap: G-PLACE.6]

### The question asked

**PLACE.13** A diagnostic question on a topic comes from the topic's last knowledge point (its
hardest kind of problem), so that a right answer shows the whole topic and exercises its
prerequisites. The question is picked from that knowledge point's bank by CONT.12; the bank holds
plain questions, not tricky ones (CONT.29), which limits slips. One question is asked per topic. [book p. 379; book p. 380–381; gap: G-PLACE.7]

**PLACE.14** The learner may answer "I don't know" to any diagnostic question, and is asked to do
so rather than guess or labour over it. This answer exists only on the diagnostic and counts as a
wrong answer. [book p. 443; book p. 447; book p. 464–465; jm:a-huge-component-of-learning-system-design; jm:the-math-academy-way-faq; gap: G-PLACE.8]

### Evidence: the balances

**PLACE.15** At the start of a diagnostic every scope topic has balance 0. Each answer adds to or
takes from balances as below, and the balances only ever change by adding these amounts up; there
is no other combination rule. [book p. 378; gap: G-PLACE.9]

**PLACE.16** Every answer has a weight. A wrong answer (including "I don't know") weighs 1 whatever
its time. A right answer given within 180 seconds weighs 1; a slower right answer weighs 180 / t,
where t is its time in seconds, so it still counts in favour but less the slower it was. [book p. 378; book p. 443; jm:the-math-academy-way-faq; gap: G-PLACE.10]

**PLACE.17** A right answer of weight w on topic P adds w to the balance of P and of every ancestor
of P that is in scope, at full size however far back. A wrong answer of weight w on P takes w from
the balance of P and of every descendant of P in scope, at full size however far ahead. [book p. 379; book p. 375–376; gap: G-PLACE.9]

**PLACE.18** A right answer of weight w on a leaf topic of a module (GRAPH.32) also adds w / 2 to
each other leaf topic of the same module that is in scope, course topic or foundation alike; a
topic that is a module on its own spreads nothing this way. This spread reaches only those leaf
topics, not their ancestors, and wrong answers spread nothing this way. [book p. 375–376; book p. 447; jm:the-math-academy-way-faq; gap: G-PLACE.11]

**PLACE.19** Encompassing weights carry evidence too. A right answer of weight w on P adds
w · W(P, B) to each scope topic B with effective weight W(P, B) > 0 (FIRE.6) that is not an
ancestor of P; a wrong answer of weight w on P takes w · W(A, P) from each scope topic A with
W(A, P) > 0 that is not a descendant of P. [book p. 375; book p. 364; gap: G-PLACE.12]

**PLACE.20** One answer changes each topic's balance at most once: a topic reached by PLACE.17
gets only that amount, and a topic reached by both PLACE.18 and PLACE.19 gets the larger of the two.
[book p. 379; gap: G-PLACE.9]

### Credit at the end

**PLACE.21** When the diagnostic ends, every scope topic with a balance b above 0 is credited:
with b at least 1 it is placed; with b above 0 and below 1 it is conditionally placed. A topic with
balance 0 or less gets nothing and stays unlearned. [book p. 377–379; book p. 470; jm:the-math-academy-way-faq; gap: G-PLACE.13]

**PLACE.22** A credited topic gets a schedule (REP.4) with `reps` = b exactly (no rounding),
`memory` = 1 and `last` = the time the diagnostic ended. The learner's speed does not scale it, and
the credit sends no flow to other topics (FIRe), since the evidence has already been spread. Its
first due time then follows REP.10. A diagnostic that credits many topics at small `b` makes many of
them due about a day later; that backlog is expected and the menu thins it by knock-outs (SEL.11
to SEL.16). [book p. 379; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; gap: G-PLACE.14]

**PLACE.23** Placed and conditionally placed topics both count as learned (GRAPH.12): they are
ready-makers for their post-requisites, they are never offered as lessons while the credit stands,
and they are reviewed, receive implicit credit and penalties, and appear on quizzes like any other
learned topic. [book p. 377; book p. 470; jm:the-math-academy-way-faq]

**PLACE.24** A diagnostic never changes a topic outside its scope: topics already learned before
it (by lesson or by an earlier diagnostic) keep their state, and floor topics keep having no
schedule (GRAPH.33, PLACE.4). A second diagnostic can therefore only add credit. [book p. 446; jm:the-math-academy-way-faq; gap: G-PLACE.2]

**PLACE.25** Placement errs low on purpose. Since a wrong answer on a topic cancels a right answer
on anything built on it (PLACE.17), a learner with a hole is placed at the bottom of their lowest
hole, and gets lessons on foundation topics only where they missed that topic or something it
rests on. [book p. 445–447; jm:the-math-academy-way-faq]

**PLACE.26** A diagnostic measures a stricter edge than lessons do: a learner who passed a course's
lessons may still place lower on that course's diagnostic. This is expected and not corrected for.
[book p. 379–380]

**PLACE.27** If a placed learner meets a lesson whose prerequisite they do not in fact know, they
can open that prerequisite's lesson for reference; viewing it changes no state. [book p. 447–448; jm:the-math-academy-way-faq]

### Conditional credit after the diagnostic

**PLACE.28** Conditional credit is taken back fast. After the diagnostic, each of these is a
failure on a topic Z: a failed review on Z (scheduled or remedial); a quiz question on Z answered
wrong, whatever the quiz's overall result; a multistep question on Z answered wrong, in the same
way (CONT.45); and a lesson attempt that fails at a knowledge point,
which counts as a failure on each key prerequisite (GRAPH.15) of that knowledge point. On a failure
on Z, every conditionally placed topic that is Z or a descendant of Z loses its credit (PLACE.29).
How this meets remediation after a failed lesson is REM.21.
[book p. 377; book p. 440–441; book p. 448; jm:the-math-academy-way-faq; gap: G-PLACE.15]

**PLACE.29** A topic that loses conditional credit loses its schedule and its conditional mark: it
is unlearned again and becomes a lesson candidate once ready (GRAPH.11). The failed event itself is
first handled as usual (repetition and FIRe), then the credit is removed. Fully placed topics and
topics learned through a lesson are never removed this way. [book p. 377; book p. 448; jm:the-math-academy-way-faq; gap: G-PLACE.15]

**PLACE.30** A topic stops being conditional, and is from then on treated like any learned topic,
the first time it passes an explicit repetition event of its own: a passed review on it, or a quiz
or multistep question on it answered right (CONT.45). Implicit credit does not confirm it. After that, failures only move
its schedule back slowly, as for every learned topic (REV.24). [book p. 417; book p. 448; jm:the-math-academy-way-faq; gap: G-PLACE.16]

### Supplemental diagnostics

**PLACE.31** When a new version of the graph is loaded (GRAPH.36) for a learner who has taken a
diagnostic on their current course, all diagnostic answers the learner has given on that course
are replayed under PLACE.15 to PLACE.20 on the new graph and the new pool. If some pool topic may
then be asked by PLACE.10, counting only scope topics with replayed balance 0 that no earlier
diagnostic asked directly, the learner gets a supplemental diagnostic. Switching holistic mode on
(GRAPH.40) widens the scope and is handled the same way. [book p. 380; book p. 479; book p. 448–449; jm:the-math-academy-way-faq; gap: G-PLACE.17]

**PLACE.32** A supplemental diagnostic runs by the same rules as any diagnostic, starting from the
replayed balances instead of 0 and asking only about topics not asked before; it usually needs no
more than a few questions. It has nothing to do with how well the learner is doing. [book p. 380; book p. 448–449; jm:the-math-academy-way-faq; gap: G-PLACE.17]

### Running a diagnostic

**PLACE.33** A diagnostic can be paused and resumed; balances, answers and the questions already
asked are kept. The learner is advised to finish it within one or two days, but no limit is
enforced. [book p. 443; jm:the-math-academy-way-faq; gap: G-PLACE.1]

**PLACE.34** An answer, once given, is final: the diagnostic does not ask a topic again to check a
result it suspects was wrong. [book p. 376; gap: G-PLACE.18]

## Gaps

**G-PLACE.1** When a diagnostic runs. Sources: every new student takes one; one may be retaken at
any time; after a break one is recommended; students should finish within a day or two. Default
chosen: automatic only on a course where no course topic is learned yet, blocking that course's
lessons until done; otherwise on the learner's request; pausing allowed with no time limit. Why:
matches "on joining" and the retake advice without adding a trigger the sources do not describe.
(listed in decisions.md)

**G-PLACE.2** How a later diagnostic combines with an existing profile. Sources name two options
(averaging into the profile, by an unstated rule, or wiping it) and say a retake can place further.
Default chosen: a diagnostic only covers topics not yet learned and never changes learned ones, so
a retake only adds credit; no averaging and no wipe. Why: the averaging rule is not given, a wipe
is a destructive second mode, and loss after a break is already handled by reviews (REP.24).
(listed in decisions.md)

**G-PLACE.3** Whether the learner sees right/wrong during the diagnostic. Sources: helpers must not
comment on correctness; the aim is a placement, not a score. Default chosen: no feedback and no
solutions during it. Why: feedback would teach mid-exam and could change later answers.
(listed in decisions.md)

**G-PLACE.4** The pool. Sources: the smallest set covering course and foundations, "covered"
meaning an ancestor and a descendant in the set each within 3 edges, with further unstated
conditions. Default chosen: the two-sided 3-edge rule, a topic lacking either side must be in the
pool, and a minimal (not minimum) cover found by one pass of removals in course order. Why: the
true minimum is costly to find and the sources give no algorithm; a fixed order makes it
repeatable. (listed in decisions.md)

**G-PLACE.5** Which question next. Later source (2026 FAQ): ask where most unsure, to maximise
information gain; the book gives no criterion. Default chosen: smallest absolute balance among
pool topics whose answer could still inform a topic at 0; ties to the topic whose worse outcome
(right or wrong) still moves the most topics at 0, then course order; each topic once. Why: the balance is the stated confidence measure, and the
tie rule halves the unknown region like a search. (listed in decisions.md)

**G-PLACE.6** When to stop. Sources: it keeps going until every topic has evidence; typical lengths
only. Default chosen: stop when no remaining question could give evidence to a topic still at 0;
no cap. Why: the plain reading of the stated rule; a cap would be a new number. (listed in decisions.md)

**G-PLACE.7** Which question within a topic. Sources: the most advanced kind of problem, yet not
the hardest instance. Default chosen: a question from the topic's last knowledge point; the choice
within it follows the content area's question rules. Why: knowledge points rise in difficulty, so
the last is the most advanced kind. (listed in decisions.md)

**G-PLACE.8** How "I don't know" scores. Sources: missed questions are taken as not known; no
weight given. Default chosen: a wrong answer of weight 1. Why: it is the learner saying they cannot
do it. (listed in decisions.md)

**G-PLACE.9** How propagated evidence is sized and combined. Sources: right answers raise the
topic and all its prerequisites recursively, wrong ones lower it and all its post-requisites; a
"balance" per topic. Default chosen: full weight at every distance, summed, one change per topic
per answer. Why: the plain reading; any decay would be an invented curve. (listed in decisions.md)

**G-PLACE.10** The slow-answer discount. Sources: a slow right answer counts less, beyond an
expected time for someone who knows the topic; learners are told to give up after 3 minutes.
Default chosen: weight 1 up to 180 s, then 180 / t; wrong answers are never discounted. Why: 3
minutes is the only time given, and the discount must stay positive and fall with time.
(listed in decisions.md)

**G-PLACE.11** How much the leaf-topic spread gives. Sources: "some credit" to the other leaf
topics of the module. Default chosen: half the answer's weight, to those topics only. Why: "some"
means less than a direct answer; half of 1 lands below 1, so such topics are only conditionally
placed and are undone quickly if wrong. (listed in decisions.md)

**G-PLACE.12** How encompassings enter the diagnostic. Sources: the diagnostic uses the
encompassings as its strict causal links, without detail. Default chosen: evidence along effective
weights, scaled by the weight, in the same directions as FIRe, for topics not already reached by
prerequisite links. Why: reuses the FIRe weights rather than a new measure. (listed in decisions.md)

**G-PLACE.13** The "just barely" line for conditional completion. Sources: no number. Default
chosen: a final balance above 0 and below 1. Why: one right answer of full weight gives 1, the
normal confident case; anything less came from a slow answer, a partial spread or conflicting
evidence. (listed in decisions.md)

**G-PLACE.14** The schedule a credited topic starts with. Sources: credited with repetitions equal
to the balance; nothing about memory or timing. Default chosen: `reps` = balance, `memory` = 1,
`last` = end of the diagnostic, not scaled by speed, no FIRe flow. Why: the learner just showed the
topic, so memory is full; the balance already includes all spreading. (listed in decisions.md)

**G-PLACE.15** What removes conditional credit and how far. Sources: failing a task that assumes the
topic, missing questions on the topic or its prerequisites, per question in quizzes; credit is
removed from the topic and the more advanced topics on it. Default chosen: a failed review or a
wrong quiz answer on a topic, or a failed lesson knowledge point (counted against each of its key
prerequisites), removes the credit of every conditionally placed topic that is that topic or a
descendant of it; removal deletes the schedule. Why: these are the tasks the sources name; fully placed and lesson-learned
topics follow the slow rules. (listed in decisions.md)

**G-PLACE.16** When conditional credit becomes firm. Sources: credit is kept as long as tasks that
assume the topic are passed; no end point. Default chosen: at the topic's first passed explicit
review or right quiz answer. Why: that is the first direct evidence after the diagnostic.
(listed in decisions.md)

**G-PLACE.17** Supplemental diagnostics. Sources: given after graph changes, on topics never asked
directly whose balance over all assessment answers since the diagnostic is 0; at most a handful of
questions. Default chosen: replay only diagnostic answers on the new graph; ask only by the normal
rules about topics never asked. Why: the sources do not say how later task answers feed balances.
(listed in decisions.md)

**G-PLACE.18** Re-checking suspect answers. Sources: suspect answers are detected and re-assessed,
with no trigger or form given. Default chosen: not done; answers are final. Why: no rule to build
it from; PLACE.28 already undoes weak credit quickly. (listed in decisions.md)

## Tests

- PLACE.1: given a fresh learner on a course, when the diagnostic finishes, then every lesson
  offered afterwards is on a topic whose prerequisites are all learned.
- PLACE.2: given a running diagnostic, when an answer is submitted, then the next screen says
  nothing about correctness and shows no solution, example or hint.
- PLACE.3: given two learners with identical answers and times but different stated grades, then
  their placements are identical.
- PLACE.4: given course {C}, foundation F→C and floor topic E→F, when the diagnostic runs, then E is
  never asked and gets no schedule; given F already learned, then F is not asked and keeps its state.
- PLACE.5: given a learner enrolling in a course with no course topic learned, then the first task is
  the diagnostic and no lesson of that course is offered until it ends; given one course topic
  learned by lesson, then no diagnostic is started automatically.
- PLACE.6: given two learners on the same course, then their pools are identical.
- PLACE.7: given a chain A→B→C→D→E, then C is covered by {A, E}; given the chain A→B→…→H, then D is
  not covered by {A, H} (H is 4 links away) but is covered by {A, G}; A, having no ancestor, is
  covered only by being in the set.
- PLACE.8: given chain A→B→C in course order A, B, C, then the pool is {A, C}; removing either breaks
  coverage.
- PLACE.9: given A→P→D, P a leaf of module {P, L} with L a leaf, and W(P, X) = 0.5, then the span of P
  is {A, P, D, L, X}.
- PLACE.10: given P already asked, then P is never asked again in that diagnostic; given every topic
  in P's span already nonzero, then P is not asked.
- PLACE.11: given a pool chain T1→…→T7 all at 0, then the first question is on T4 (a right answer
  moves 4 topics, a wrong one 4); given candidates at balances 0.5 and −2, then the 0.5 one is asked
  first.
- PLACE.12: given a chain A→B→C with pool {A, B, C}, when B is answered right and then C wrong, then the
  diagnostic ends after these two questions.
- PLACE.13: given a topic with 3 knowledge points, then its diagnostic question comes from the third.
- PLACE.14: given "I don't know" on P, then the balances change exactly as for a wrong answer on P.
- PLACE.15: given A→B, when B is answered right and A wrong, then A's balance is 0 and B's is 0.
- PLACE.16: right in 120 s: weight 1; right in 360 s: weight 0.5; wrong in 600 s: weight 1.
- PLACE.17: given A→B→C→D, when C is answered right in 60 s, then A, B, C are at +1 and D at 0; when B
  is then answered wrong, then B is 0, C is 0, D is −1, A stays +1.
- PLACE.18: given module {P, L1, L2} with all three leaf topics and L1's prerequisite K, when P is
  answered right with weight 1, then L1 and L2 are at +0.5 and K is unchanged; when P is answered
  wrong, then L1 and L2 are unchanged.
- PLACE.18: given course {C} with foundations F and G in module {F, G}, both leaf topics, and
  foundation E in no module, when F is answered right with weight 1, then G is at +0.5; when E is
  answered right, then no other topic gains through a module.
- PLACE.19: given W(P, B) = 0.4 with B not an ancestor of P, when P is answered right with weight 1,
  then B gains 0.4; given W(A, P) = 0.5 with A not a descendant, when P is answered wrong, then A
  loses 0.5.
- PLACE.20: given B both a leaf sibling of P and W(P, B) = 0.8, when P is answered right with weight
  1, then B gains 0.8, not 1.3.
- PLACE.21: balances 2, 1, 0.6, 0, −1 give placed, placed, conditionally placed, unlearned,
  unlearned.
- PLACE.22: given balance 2.5 at a diagnostic ending at day 0 and speed 2, then the schedule is
  reps 2.5, memory 1, last 0; no other schedule changes at that moment.
- PLACE.23: given A→B with A conditionally placed, then B is on the frontier and A's lesson is not
  offered.
- PLACE.24: given topic T learned by lesson with reps 3, when the learner takes a new diagnostic and
  misses everything, then T's schedule is unchanged.
- PLACE.25: given A→B with B answered right and A answered wrong, then neither is credited and A's
  lesson is offered.
- PLACE.26: given every course topic learned by lesson, when the learner asks for a diagnostic, then
  no course topic is in its scope and none of their states changes.
- PLACE.27: given a placed learner opening a prerequisite's lesson for reference, then no state
  changes.
- PLACE.28: given A→X with A placed and X conditionally placed, when a review on A is failed, then X
  loses its credit; when instead a quiz with a wrong answer on X is passed overall, then X loses its
  credit; when instead a lesson on Y fails at a KP whose key prerequisites include X, then X loses
  its credit; when instead a review on X is passed, then nothing is removed.
- PLACE.29: given X→Y→Z with X and Z conditionally placed and Y placed, when a review on X fails,
  then X's failed event is applied, then X and Z have no schedule and are unlearned, and Y keeps its
  schedule.
- PLACE.30: given X conditionally placed, when a review on X is passed and a later review on X is
  failed, then X keeps a schedule (only `reps` falls).
- PLACE.31: given a learner with a finished diagnostic and a new graph adding topic N between two
  topics that were never asked, with replayed balance 0 at N, then a supplemental diagnostic is
  given; given the new graph changes nothing the replay depends on, then none is given.
- PLACE.32: given a supplemental diagnostic, then it never asks a topic asked on an earlier
  diagnostic, and it starts from the replayed balances.
- PLACE.33: given a diagnostic paused after 5 answers and resumed two days later, then the next
  question is the one PLACE.11 picks from the 5 kept answers.
- PLACE.34: given a right answer on P, then P is never asked again in that diagnostic, whatever
  later answers show.
