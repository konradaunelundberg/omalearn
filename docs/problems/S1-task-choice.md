# S1. When to give a lesson, a review or a quiz

**Area:** Selection  
**Status:** open  
**Depends on:** [E1](E1-objective.md), [M1](M1-memory-model.md), [M2](M2-implicit-credit.md)

## Question

At each moment, which task should be offered, and what are the exact boundaries between new learning and review?

## Why it matters

This is the decision the learner sees every session. All other models feed it.

## What we do now

Greedy cover over review debt plus lesson progress, with mixed reviews and re-tests (`docs/models/selection.md`).

## What is known

No published optimal policy for this exact problem; related work on spaced-repetition scheduling as optimal control (Tabibian et al. 2019; Reddy et al. 2016).

## Candidate answers

1. Current greedy rule with tuned weights.
2. Explicit optimisation of E1 over a short horizon (plan a session, not one task).
3. Fixed ratio (e.g. one review per lesson) as a baseline to beat.

## How we will know

E1 under E2 against the baselines; the chosen policy must beat the fixed-ratio baseline in every simulator.

## Decision

None yet.
