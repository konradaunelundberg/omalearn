# Knowledge belief and the diagnostic

Code: `core/src/model/belief.cpp`, `core/include/omalearn/belief.h`, with the learner-state side in
`core/src/model/learner.cpp`, `core/include/omalearn/learner.h`. Tests: `tests/core/engine_tests.cpp`.

## Purpose

For every topic, hold the probability p that the learner has acquired it at all. This is what a
placement diagnostic estimates, and it keeps being updated by every later answer. It is separate
from memory: memory asks "can they retrieve it now?", belief asks "did they ever learn it?".
Together they give the system's one prediction:

    P(correct) = guess + (1 − slip − guess) × p × R

## Model

### An answer as evidence

An answer on topic q is one of correct, incorrect or declined ("I don't know", or out of time;
only offered in a diagnostic). Its likelihood if q is known (L1) and if it is not (L0):

| | declined | correct | incorrect |
|---|---|---|---|
| known | d1 | (1 − d1) × right | (1 − d1) × (1 − right) |
| not known | d0 | (1 − d0) × guess | (1 − d0) × (1 − guess) |

with `right = guess + (1 − slip − guess) × R`, where R is the topic's retrievability (1 in a
diagnostic). d1 = 0.02 and d0 = 0.6 are the chances of declining. Because someone who does not
know a topic usually declines, declining is stronger evidence of not knowing than a wrong answer.

Because `right` includes R, a failure on a topic that has gone long unreviewed has L1 close to
L0 and barely moves the belief: it is put down to forgetting.

### What an answer says about other topics

With Z = p_q L1 + (1 − p_q) L0:

- The asked topic: p_q' = p_q L1 / Z.
- If the answer is evidence for q (L1 > L0): each prerequisite a of q, direct or indirect, moves
  towards (p_q L1 + (p_a − p_q) L0) / Z.
- If it is evidence against q: each topic d that builds on q moves towards p_d L1 / Z.

These are the two certain inferences: showing a topic is known shows its prerequisites are known,
and showing it is not known rules out what builds on it. Where knowing one topic strictly implies
knowing the other, the joint distribution of the pair follows from the two beliefs alone, so each
of these updates is exact (checked against a full enumeration of knowledge states).

"Moves towards" is on the log-odds scale, by the **strength** of the implication: along a chain of
prerequisite links, the product of max(encompassing weight, floor), with the floor 0.75 by
default and chains weaker than 0.1 ignored. A prerequisite that a topic barely exercises is
implied less firmly than one it uses in every problem.

Beliefs can come to contradict the graph after conflicting answers (a topic believed more than
its prerequisite). The updates never use that to move a belief the wrong way: evidence for a
topic never lowers a prerequisite, evidence against never raises a dependent.

### Starting belief

p = sigmoid(level the learner states − level of the topic), kept within [0.1, 0.9], and never
higher than the belief in any prerequisite. Topics the course assumes start at 0.98. The bounds
matter: people misjudge their level, and one clear answer has to be able to outweigh the start.

### The diagnostic

The next question is the topic whose answer is expected to remove the most uncertainty: for each
candidate and each of the three responses, apply the update and sum the drop in entropy over the
course's topics, weighted by the chance of that response. A topic may be asked twice, when one
answer left it in doubt.

It asks at least 12 questions and at most 60, and in between stops once the best remaining
question would remove less than 0.05 bits.

The question put for a topic should be the simplest one that would convince a tutor the topic is
mastered and that uses all its prerequisites (the book's rule, a matter for content).

### After the diagnostic

- **Placement.** Topics with p at least 0.8 count as known and get a memory whose stability runs
  from 7 days at p = 0.8 to 365 days at p = 0.999, evenly on the log-odds scale. Barely credited
  topics therefore come up for review within a week. A topic placed as known lifts what it
  rests on (its prerequisites, transitively) to at least its own belief, so the placement never
  credits a topic while leaving its foundations untaught.
- **Every later answer updates the same belief**: a passed lesson (which also sets the topic's
  own belief to at least 0.97), each review verdict, each quiz answer. Each observation uses
  the questions' own guess chance (a quiz answer its item's; a lesson or review the mean over
  its questions), at least 0.03.
- **Peel-back.** A topic whose belief falls below 0.5 loses its memory and so returns to the
  lessons the learner can be given. What builds on it is lowered by the same answer and may follow.
  Topics the course assumes are never peeled back.

The book's special cases need no code of their own here. "Conditional completion" is a belief
just above 0.8: one failed review at high retrievability takes it below 0.5. Strongly evidenced
topics resist: a belief of 0.995 survives two such failures. That is also what makes the profile
hard to game by failing on purpose.

## Why this one

The book describes a plus-minus balance per topic: +1 to a topic and all its prerequisites for a
correct answer, −1 to it and everything built on it for a wrong one, with the next question being
the one the system is "most unsure" about. This model is that scheme made into probabilities,
which gives it a principled question choice and stopping rule, sizes each update by how much the
answer actually says, and lets the same numbers carry on after the diagnostic.

Alternatives considered:

- **A full Bayesian network** over the graph with belief propagation. More faithful in principle
  (it would also update unrelated topics that share prerequisites), but approximate anyway on
  graphs with many diamonds, and much harder to test. The enumeration test shows what is lost by
  ignoring unrelated topics: under 0.08 in belief per answer on a small graph.
- **Enumerating knowledge states** (knowledge space theory). The book reports this is intractable
  beyond a few hundred topics.
- **Drawing the merely probable inferences too** (a wrong answer makes prerequisites less likely,
  a right one makes dependents more likely). Tried and removed: placement got worse.
- **Sharing a correct answer among a module's end topics** (the book's rule). Tried and removed:
  no measurable effect.

## Parameters

| Name | Default | Note |
|---|---|---|
| `slip` | 0.1 | Judgement; to be fitted |
| `declineKnown`, `declineUnknown` | 0.02, 0.6 | Judgement; to be fitted from diagnostic logs |
| `prerequisiteFloor` | 0.75 | Better than 0.5 or 1 in simulation (before the lab was removed) |
| `strengthCutoff` | 0.1 | |
| `priorSlope`, `priorMargin` | 1, 0.1 | |
| `assumedBelief`, `learnedBelief` | 0.98, 0.97 | |
| `knownAbove`, `unknownBelow` | 0.8, 0.5 | The gap stops a topic flickering in and out |
| `minQuestions`, `maxQuestions`, `maxAsksPerTopic`, `minGain` | 12, 60, 2, 0.05 | Book: 20-60 questions. 100 questions cut misplacement by about 40% |
| `placedStabilityMin`, `placedStabilityMax` | 7, 365 | Judgement |

## Interface

`createBelief(graph, course, params)` returns `prior(level)`, `observe(belief, observation)`,
`nextQuestion(belief, asked)` and `placedStability(belief)`. `startLearner(ctx, now, belief)`
places a learner; `applyOutcome` keeps the belief up to date and peels back.

## Tests

- Exact agreement with an enumeration of all knowledge states on a small graph, for the asked
  topic and every topic the answer speaks for.
- A correct answer never lowers any belief; any other answer never raises one. Beliefs stay
  strictly between 0 and 1.
- Declining outweighs a wrong answer; failures at low
  retrievability barely count; weak links pass less and stop at the cutoff.
- The diagnostic finds a learner's level on a chain within its limits, re-asks when in doubt,
  respects its minimum, maximum and gain threshold, and only asks what the course can teach.
- Placement, peel-back of barely placed topics, resistance of well evidenced ones, and the
  protection of assumed topics.

## Simulated performance

In simulation (before the lab was removed), with 60 questions the diagnostic misplaces about 2.4% of topics on a
300-topic course and 3.7% on 1000 topics, against 8.4% and 6.1% for random questions. Choosing a
question takes about 12 ms on 1000 topics.

## Known weaknesses and open questions

- **Unrelated topics learn nothing from each other.** Two topics that share only a prerequisite
  are each asked about separately. A learner-level estimate that adapts during the diagnostic
  would address this; it is not built, since the simpler attempt at probable
  inferences made things worse and placement is already close to what 60 questions allow.
- **The simulated learners' knowledge is nearly tidy**: 5% of topics known out of order. Real
  learners have more holes, which favours a lower floor than the simulation suggests.
- **Slip, guess and decline rates are guesses** until diagnostic logs exist.
- **A maximally informative diagnostic feels hard**: about half the questions are beyond the
  learner. That needs honest framing in the interface.
- **Lesson failures do not lower belief in prerequisites.** Remediation handles them through
  reviews of key prerequisites, whose failures do count.
