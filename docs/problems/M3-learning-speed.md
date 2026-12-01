# M3. Per-learner, per-topic speed

**Area:** Memory  
**Status:** open  
**Depends on:** [M1](M1-memory-model.md), [E3](E3-data.md)

## Question

How do we estimate how fast one learner learns and forgets one topic, from very few observations?

## Why it matters

A strong learner wastes time on reviews they do not need; a struggling one is moved on too soon. Individualisation is the main promise of the system.

## What we do now

Not modelled. Every learner shares the same parameters, apart from the outcome history.

## What is known

FIRe uses speed = learner ability ÷ topic difficulty, estimated from performance. Hierarchical (shrinkage) estimation is the standard way to learn from few data points.

## What the book says

*The Math Academy Way* (Skycak, working draft, 2024): **mostly answered**. Page numbers are the book's; a copy is in `reference/`.

- Use: a review at learning speed 2× counts as 2 repetitions; at 0.5× as 0.5 (p. 263). Speed < 1 turns off implicit credit (see M2).
- Estimate: speedup from learner ability divided by slowdown from topic difficulty (p. 371). Accuracy is tracked with more weight on recent answers, propagating correct answers down and incorrect ones up (pp. 371–372).
- Starting value predicted from the topic's neighbourhood: direct and key prerequisites, encompassings, same-module topics (pp. 302, 372).
- Topic difficulty comes from serious students' accuracy on assessments (p. 372).
- No functional forms, recency weights or prior strength.

## Candidate answers

1. A learner ability and a topic difficulty, multiplied, fitted by shrinkage.
2. Per-learner ratio only.
3. None (current).

## How we will know

Better calibration (E3) per learner without worse E1 for new learners.

## Decision

None yet.
