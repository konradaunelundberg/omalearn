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

## Candidate answers

1. Greedy (current).
2. Exact cover for small menus.
3. Session-level planning that also fends off future debt.

## How we will know

Total explicit reviews needed to keep all topics retained, under E2, for greedy vs exact.

## Decision

None yet.
