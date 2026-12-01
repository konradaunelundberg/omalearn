# K5. The encompassing graph and its weights

**Area:** Knowledge  
**Status:** proposal written (2026-12-01)  
**Depends on:** [K1](K1-representation.md), [K4](K4-prerequisites.md)

## Question

What is the exact weight of every encompassing link, and how is credit combined along chains and across parallel paths?

## Why it matters

Implicit repetition (FIRe) is the biggest efficiency gain in the design: advanced work refreshes basic topics so they need fewer explicit reviews. Wrong weights either waste reviews (too low) or let topics be forgotten unseen (too high).

## What we do now

Weights are authored on prerequisite links; an unweighted prerequisite gets 0.3. Reach is the maximum over paths of the product of weights, and a direct link overrides paths (`docs/models/graph.md`).

## What is known

FIRe: credit flows unhindered along full encompassings and fades along partial ones; only nontrivial links between nearby topics need weights; the path rule is not published (Skycak 2023).

## What the book says

*The Math Academy Way* (Skycak, working draft, 2024): **direction only**. Page numbers are the book's; a copy is in `reference/`.

- The encompassing graph is separate from the prerequisite graph; encompassed topics are usually prerequisites, but prerequisites are often not fully encompassed (pp. 78, 261).
- A weight is loosely the probability "that a random problem from the advanced topic encompasses a random problem from the simpler topic" (p. 367).
- Credit should "travel unhindered" along a trunk of full encompassings and "fade off" along partial ones (p. 368).
- Experts set weights only where they are non-trivial and not inferable; these are mostly direct and key-prerequisite edges, so their number grows linearly with topics (pp. 368–369). Zero weights on prerequisite edges are normal.
- Not given: how weights combine along chains or across parallel paths.

## Candidate answers

1. Weights from solution traces (K1): w(A in B) = fraction of B's steps that execute A in full; partial execution gives a fraction.
2. Path rule: maximum of products (current), noisy-OR across paths `1 − Π(1 − product)`, or the exact trace expansion (expand B's steps recursively and count A's steps: no path rule needed at all).
3. Default for unweighted links: 0, 0.3 (current), or derived.

## How we will know

Implicit credit is right when topics that received only implicit credit are retained at the rate the memory model predicts (E3), and no simulator shows more forgotten topics than with explicit reviews only.

## Discussion (2026-11-30)

Not decided yet. The proposal below writes it up and corrects two points made here: links are now
found, not written as calls, and "no free parameters" holds only given the content, which is
authored.

- **Goal stated by the owner:** encompassing weights that are set mathematically, as close to
  "perfect" as possible, instead of by expert judgement.
- **Proposed split.** "A is encompassed by B" mixes two questions:
  1. *Does B's solution contain A?* This can be exact. Each KP is a procedure, and each item's
     solution is a trace of the procedures it runs. The weight is the book's own definition made
     computable: w(A, B) = the probability that a random item of B runs the full procedure of a
     random item of A. There are no free parameters, and two authors get the same number.
     Chains and parallel paths need no combination rule (the open part of K5, and today's
     heuristic "max over paths of the product"): expand C's trace fully and read off A.
  2. *How much does running A inside B refresh memory of A?* This is empirical, not
     definitional. The book discounts early credit and shuts it off for slow learners. These go
     to [M2](M2-implicit-credit.md) as a few course-wide constants fitted from data
     ([E3](E3-data.md)).

  So: credit = exact structural weight × fitted memory constants.
- **Definitions to choose, not facts:**
  - What a "random item of A" is: uniform over A's KPs is proposed.
  - What "contains" means: B contains an item of A only if its trace holds A's whole step
    sequence. A partial run counts toward the smaller KP it does complete, if any.
  - Tags name KPs, not topics (proposed).
- **Limit:** procedural knowledge fits cleanly. Conceptual knowledge (why a method works, which
  method applies) fits only if it is modelled as a step, for example "choose the method".
- **Next step if agreed:**
  1. Write the trace format and the weight definition here as the proposal.
  2. Proof of concept: have `tools/lessons/dividing_fractions.py` emit step tags, then compute
     the weights automatically.

## Proposal (2026-12-01)

Not yet decided. Revised the same day to stay within the book's system and to stop hand-placing
links. The trace format it rests on is in [K1](K1-representation.md#proposal-2026-12-01).

**Why weights matter for the goal.** The task chooser serves "the smallest possible set of
learning tasks that encompasses all the due review" (p. 77; [S2](S2-review-compression.md)).
Compression is only as good as the weights: a weight too low makes a task that covers a due
review look as if it does not, costing an extra review; too high counts a review as done that was
not, and the topic decays unseen. Small credit pushes a review back but may not knock it out
(p. 414).

**Weight.** For knowledge points a and b,

    P(a | b) = the share of b's items whose trace runs a (K1)

and for topics A and B,

    w(A, B) = the mean of P(a | b) over every pair (a in A, b in B)

that is, the probability that a random item of B runs a random item of A, a random item being a
uniformly chosen knowledge point and then a uniformly chosen item of it. This is the book's
definition (p. 367) made computable.

**What is exact and what is not.** Given the content, w is computed, not chosen: no number is
typed in, and two people with the same content get the same weights. The content itself (the step
vocabulary, the knowledge points, the items and their numbers) is authored and decides the
weights. That is where review effort goes.

**No path rule.** A run is found wherever it occurs in the full trace, so chains and parallel
paths need no combination rule. The "max over paths of the product" rule and the 0.3 default
remain only for content without traces.

**Credit.** Credit to A from a passed task on B = w(A, B), then discounted as the book says:
less when early (p. 257), none when the learning speed is below 1 (pp. 263–264). The discount
amounts go to [M2](M2-implicit-credit.md), to be fitted from pass/fail on later explicit reviews
([E3](E3-data.md)). No other data is taken from the learner.

**Proof of concept.** `python3 tools/encompass/weights.py` runs the dividing-fractions generator
with steps recorded, plus fixture knowledge points made by the same step functions
(`tools/encompass/fixtures.py`; test fixtures, not content). The links it finds match the ones
hand-placed in the first version exactly:

| A in dividing fractions | w |
|---|---|
| reciprocals | 1.000 |
| multiplying fractions | 1.000 |
| simplifying fractions | 0.500 |
| mixed numbers | 0.333 |
| whole numbers as fractions | 0.333 |

Simplifying fractions in multiplying fractions is also 0.500.

**Finding: lopsided items.** Every dividing item ends by simplifying with the greatest common
factor; none ends by checking that a fraction is already in simplest form. With memory per topic,
w = 0.5 is the right average, but that knowledge point is never practised by dividing. Under the
book's system this is a content fix, not a model change: generators choose numbers so that a
topic's items run the topics below in their natural mix. The tool reports such gaps (section 3
of its output).

**Still to decide.**

- Whether credit uses the average w, or the trace of the item the learner actually solved (exact
  for that item, but credit then depends on which items were drawn). The book describes weights
  per topic pair, so the average is the default.
- How finely to cut steps, and a check that step names come from a shared course vocabulary.
- An unbroken run is required; a procedure whose steps are interleaved with other work is not
  found. No case in the fixtures needs more.

## Decision

None yet.
