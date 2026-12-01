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

## What the book says

*The Math Academy Way* (Skycak, working draft, 2024): **mostly answered**. Page numbers are the book's; a copy is in `reference/`.

- New lessons only from the knowledge frontier (pp. 79, 212).
- Hard rule: lessons at least ~25% of the time on average (p. 314); a lesson is forced about every 3 reviews even with a backlog (p. 407). Long run: "a couple reviews per lesson" (p. 407).
- When a lesson can knock out a due review, only the lesson is offered (p. 422).
- Once offered, a task stays on the dashboard (p. 423).
- A failed topic waits while unrelated topics continue (p. 212).
- Not given: the scoring that ranks the remaining options.

## Candidate answers

1. Current greedy rule with tuned weights.
2. Explicit optimisation of E1 over a short horizon (plan a session, not one task).
3. Fixed ratio (e.g. one review per lesson) as a baseline to beat.

## How we will know

E1 under E2 against the baselines; the chosen policy must beat the fixed-ratio baseline in every simulator.

## Decision

None yet.
