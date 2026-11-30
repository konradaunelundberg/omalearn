# E1. The objective every other decision is judged by

**Area:** Evaluation  
**Status:** open  
**Depends on:** nothing

## Question

What single number does OmaLearn maximise, so that "the perfect solution" to any other problem has a meaning?

## Why it matters

Every other problem here is a trade-off (more reviews or more lessons, more KPs or fewer, stricter or looser mastery). Without one objective, "best" is taste, and two good answers cannot be compared.

## What we do now

Implicit. The planner maximises a hand-weighted sum of lesson progress and cleared review debt (`docs/models/selection.md`).

## What is known

Learning science measures outcomes as delayed retention on a test of the whole course, not performance during study (Soderstrom & Bjork 2015: learning vs performance). Desirable difficulties raise the first and lower the second.

## Candidate answers

1. Expected number of topics the learner would pass on a surprise test at a horizon H (say 30 days after the last session), per hour of study.
2. Area under the retained-topics curve over the course (rewards learning early and keeping it).
3. Time to reach a target (all topics retained at R ≥ 0.9 on a given date): the exam-preparation framing.

## How we will know

Written as a function of a learner record plus a final test, computable on simulated learners (E2) and on real exported records (E3). Every other problem's decision test cites it.

## Decision

None yet.
