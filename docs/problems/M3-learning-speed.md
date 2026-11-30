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

## Candidate answers

1. A learner ability and a topic difficulty, multiplied, fitted by shrinkage.
2. Per-learner ratio only.
3. None (current).

## How we will know

Better calibration (E3) per learner without worse E1 for new learners.

## Decision

None yet.
