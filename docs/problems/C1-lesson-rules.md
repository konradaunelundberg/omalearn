# C1. Lesson writing rules

**Area:** Content  
**Status:** open  
**Depends on:** [K2](K2-knowledge-point.md), [K3](K3-kp-count.md)

## Question

Are the rules in `spec/lesson-style.md` the best rules, and which ones are missing?

## Why it matters

The rules make lessons uniform, which is the goal, but each rule is copied from observation, not shown to work better than an alternative.

## What we do now

Version 1 of `spec/lesson-style.md`; the checker enforces the countable rules as style warnings.

## What is known

Worked examples before problems, fading, and immediate full-solution feedback have strong support (Sweller; Renkl; Atkinson). Most surface rules (exact stems, 5 options) are unstudied.

## What the book says

*The Math Academy Way* (Skycak, working draft, 2024): **direction only**. Page numbers are the book's; a copy is in `reference/`.

- Structure: introduction, worked example, then 2–5 practice questions per KP (p. 398).
- Subgoal labels group steps (p. 220); diagrams where possible (p. 221).
- Instruction is a "minimum effective dose" placed right before practice (pp. 130, 177).
- When a learner struggles, never lower the bar, for example by giving hints (p. 467).
- About 7 practice problems per worked example over lesson and reviews (p. 183).
- Every lesson covers all problem types a learner who knows the topic should solve (p. 244).
- No rules on wording; our spec/lesson-style.md fills that gap.

## Candidate answers

1. Keep as-is and treat as fixed until data.
2. Test single rules against variants where evidence is thin (e.g. 4 vs 5 options; MC-then-input order).

## How we will know

A rule changes only if a variant improves first-attempt accuracy on the next KP or E1, measured on real cohorts.

## Decision

None yet.
