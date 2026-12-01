# K4. Getting the prerequisite graph right

**Area:** Knowledge  
**Status:** open  
**Depends on:** [K1](K1-representation.md)

## Question

How do we know that the prerequisite graph is correct: no missing edge (a learner meets something never taught) and no extra edge (a learner is blocked by something not needed)?

## Why it matters

A missing edge makes lessons fail for reasons the learner cannot fix. An extra edge slows everyone. Both are invisible without checks.

## What we do now

Authored per topic, with `keyPrerequisites` per KP. The checker finds cycles and unknown ids only. Docs admit the implied-prerequisite check does not exist yet.

## What is known

Knowledge-space theory (Doignon & Falmagne) gives a formal surmise relation testable on response data. Transitive reduction keeps only direct edges.

## What the book says

*The Math Academy Way* (Skycak, working draft, 2024): **little or nothing**. Page numbers are the book's; a copy is in `reference/`.

- A topic on the learner's frontier is about 3–4× more likely to be mastered than one beyond it (p. 213): the cost of a missing prerequisite.
- Graph errors are caught by pass rates and review/quiz performance; an automatic check of encompassing weights is "on our to-do list" (pp. 412, 459).
- No formal validation method.

## Candidate answers

1. **From solution traces** (K1): every step tag must refer to a topic reachable through prerequisites; the checker reports a tag with no path (missing edge) and a prerequisite no step uses (extra edge).
2. **From data**: a learner who passes B but lacks A, often, means A is not a prerequisite of B; lessons on B failing mostly for learners weak in A means a missing edge.
3. Expert review with a checklist.

## How we will know

Checker-level: zero untagged dependencies in every shipped course. Data-level: the predicted lesson pass rate given prerequisite state matches observed.

## Decision

None yet.
