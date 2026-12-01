# K1. One formal representation of knowledge

**Area:** Knowledge  
**Status:** proposal written (2026-12-01)  
**Depends on:** [E1](E1-objective.md)

## Question

What is the single underlying representation from which knowledge points, prerequisites and encompassing weights are all derived, rather than separately hand-authored?

## Why it matters

Today a course author states three things separately: which KPs exist, which topics are prerequisites, and how much one topic encompasses another. These can disagree, and none of them can be checked. A shared representation makes them consistent and checkable.

## What we do now

Prerequisites and weights are authored per topic (`spec/course-format.md`), KPs are authored lists of items. Nothing ties a weight to the content.

## What is known

FIRe defines a weight as the probability that a random problem of the advanced topic contains a random problem of the simpler one (Skycak 2023), and leaves the weights to domain experts. Cognitive task analysis and knowledge-component models (Koedinger et al. 2012, KLI framework) treat a skill as the unit a step of a solution exercises.

## What the book says

*The Math Academy Way* (Skycak, working draft, 2024): **little or nothing**. Page numbers are the book's; a copy is in `reference/`.

- One knowledge graph is "the ultimate source of truth"; course graphs only summarise it (pp. 73, 472).
- Prerequisite and encompassing links are separate, hand-authored relations (pp. 69, 77, 367).
- Each KP is linked to "key prerequisite topics" most directly used in it (p. 75).
- No derivation of either graph from a deeper representation such as solution traces.

## Candidate answers

1. **Solution traces.** Every item's solution is a list of steps, and every step is tagged with the KP it applies (from this topic or an earlier one). A KP is a step template; a topic's prerequisites are the tags its steps use; the weight of A in B is the fraction of B's item steps that are full executions of A. Authors tag steps (local, easy) instead of drawing a graph (global, hard), and generators like `tools/lessons/` produce the tags for free.
2. Expert-authored graph with data correction later (the FIRe route).
3. Learned from data only (knowledge-component discovery, e.g. Learning Factors Analysis).

## How we will know

Pick the representation for which (a) a checker can verify consistency, (b) two authors given the same topic produce weights within 0.1, and (c) predicted implicit credit best matches observed retention (E3).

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

Not yet decided. Revised the same day: the first version had authors mark by hand which other
knowledge points a solution runs, which is judgement under another name. Now authors write only
steps, and the links are found. The weights built on this are in
[K5](K5-encompassing.md#proposal-2026-12-01).

**Stays within the book.** Memory and repetition stay per topic, credit flows down and failure
flows up, and the learner gives nothing but right or wrong per question (pp. 257, 373–374, 77).
This proposal only fills what the book leaves open: how to compute a weight it defines (p. 367).

**A knowledge point is a procedure.** Its procedure is the set of step lists its own items'
worked solutions produce. Nothing else defines it, so there is no description that could drift
from the items.

**A solution trace** is the list of steps an item's worked solution takes, in order, each a name
from the course's step vocabulary. Item f1 of dividing fractions, 5/12 ÷ 5/8:

    ["swap-numerator-denominator", "division-to-multiplication",
     "multiply-across", "find-gcf", "divide-by-gcf"]

**Runs.** An item runs knowledge point a when one of a's step lists appears in the item's trace as
an unbroken run. f1 runs reciprocals/of-fraction (`swap-numerator-denominator`),
multiplying-fractions/fraction-by-fraction (`multiply-across, find-gcf, divide-by-gcf`) and
simplifying-fractions/by-gcf (`find-gcf, divide-by-gcf`). Nobody writes these links. A partial
run of a is not a run of a; it may still be a full run of a smaller knowledge point.

**Traces come from generators.** Step functions record each step as they write the solution
text, so the trace and the text cannot disagree (`tools/lessons/solution_trace.py`). Hand-written
items would list their steps by hand.

**What is still authored.** The step vocabulary (what the steps are and how finely they are cut),
the knowledge points, and the items. These decide the weights, so they are reviewed like any
content. Conceptual knowledge fits only as a step, for example `"choose-method"`.

**Where traces live.** In the proof of concept the generator prints them
(`dividing_fractions.py --traces`). If adopted, items get an optional `steps` field in the course
format (spec/course-format.md), and the pack builder computes the weights.

## Decision

None yet.
