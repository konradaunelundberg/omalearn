# S2. Choosing reviews that cover other reviews

**Area:** Selection  
**Status:** open  
**Depends on:** [K5](K5-encompassing.md), [M2](M2-implicit-credit.md), [S1](S1-task-choice.md)

## Question

Which reviews (or lessons) clear the most due work through implicit credit?

## Why it matters

With a deep graph, one well-chosen review can stand in for several. This is where FIRe saves most time.

## What we do now

Greedy cover: each step picks the task that clears the most remaining debt.

## What is known

Set cover is NP-hard but greedy is within a log factor and usually near-optimal in practice.

## What the book says

*The Math Academy Way* (Skycak, working draft, 2024): **mostly answered**. Page numbers are the book's; a copy is in `reference/`.

- Serve "the smallest possible set of learning tasks that encompasses all the due review" (p. 77).
- The set "covers all of the due repetitions" and then gives "the greatest overall gain" across the profile (pp. 386–387).
- Once due reviews are covered, choose tasks that fend off upcoming reviews and climb the graph evenly (pp. 262, 370).
- Serve a newer, not-yet-due topic when it knocks out an older due one (p. 411).
- Result: about one explicit review per topic (p. 385).
- The algorithm is not given.

## Candidate answers

1. Greedy (current).
2. Exact cover for small menus.
3. Session-level planning that also fends off future debt.

## How we will know

Total explicit reviews needed to keep all topics retained, under E2, for greedy vs exact.

## Decision

None yet.
