# C2. Items of equal difficulty

**Area:** Content  
**Status:** open  
**Depends on:** [K2](K2-knowledge-point.md)

## Question

How do we make every item of a KP equally hard, so that passing two in a row means the same thing for every learner?

## Why it matters

Mastery and reviews assume interchangeable items. An easy draw passes a learner who has not learned; a hard draw fails one who has.

## What we do now

Generators choose numbers by stated rules (`tools/lessons/`). No difficulty measure exists.

## What is known

Item response theory measures item difficulty from data; parametric generators control surface features.

## Candidate answers

1. Rule-based number ranges plus same solution trace (K2).
2. Measure per-item success rate (E3) and drop outliers.
3. Model item difficulty explicitly in the belief model.

## How we will know

Within a KP, item success rates on real data stay within a set band (e.g. ±10 points).

## Decision

None yet.
