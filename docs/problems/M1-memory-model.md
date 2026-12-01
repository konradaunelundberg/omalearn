# M1. The memory model per topic

**Area:** Memory  
**Status:** open  
**Depends on:** [E1](E1-objective.md), [E2](E2-simulator.md)

## Question

What state does a topic's memory have, and how does it change on success, failure and time?

## Why it matters

Every review decision depends on it. A model that forgets too fast wastes reviews; too slow, and topics are lost.

## What we do now

The interval ladder: interval 2·3^rung days, R(t) = 0.9^(t/interval), lapse keeps 0.3 of rungs above the floor (`docs/models/memory.md`).

## What is known

Exponential and power forgetting both fit; FSRS-style difficulty/stability/retrievability fits large review logs best (Ye et al. 2022). FIRe uses repetition number, memory, and a decay term for long absences.

## What the book says

*The Math Academy Way* (Skycak, working draft, 2024): **direction only**. Page numbers are the book's; a copy is in `reference/`.

- A repetition is "a successful review at the appropriate time" (p. 252). Late reviews move a learner back; early ones count for less (p. 253). Spacing expands with good performance and shrinks with poor (p. 266).
- The state variables are named: repNum, memory, interval, speed, failed, rawDelta, decay. Memory decays and a repetition is due when memory is "sufficiently low"; rawDelta is discounted when early; decay grows as a review becomes overdue (pp. 373–374).
- No formulas, interval table or due threshold.

## Candidate answers

1. Ladder (current).
2. Stability-difficulty model per topic.
3. Ladder with a per-learner, per-topic speed (M3).

## How we will know

Prediction quality (log-loss) of R on real review outcomes (E3), and E1 under E2.

## Decision

None yet.
