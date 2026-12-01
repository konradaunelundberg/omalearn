# K2. What exactly a knowledge point is

**Area:** Knowledge  
**Status:** open  
**Depends on:** [K1](K1-representation.md)

## Question

What is the operational test for whether two items belong to the same knowledge point, and where one KP ends and the next begins?

## Why it matters

Mastery is judged per KP, reviews sample per KP, and lesson length is counted in KPs. A fuzzy KP makes all three fuzzy.

## What we do now

A KP is whatever an author lists; `spec/lesson-style.md` 2.3 says each KP adds exactly one complication.

## What is known

Knowledge components are defined as the unit over which practice transfers: performance on items of one component follows one learning curve (Koedinger et al. 2012; learning-curve analysis in DataShop). A step that "adds one complication" is the same idea stated for authors.

## What the book says

*The Math Academy Way* (Skycak, working draft, 2024): **direction only**. Page numbers are the book's; a copy is in `reference/`.

- A KP is one worked example plus questions "similar to the worked example" (pp. 74, 475).
- The first KP is "the most basic idea or skill"; later KPs add harder cases (p. 74).
- Each KP has its own key prerequisites (p. 75).
- Granularity should match the learner's "bite size" (p. 133).
- No operational test for whether two items belong to the same KP.

## Candidate answers

1. **Same solution trace** (K1): two items are in one KP when their solutions have the same sequence of step tags, differing only in numbers.
2. **Same learning curve**: items whose error rates fall together with practice (data-driven, needs E3).
3. Combine: define by trace, then confirm by learning curve and split a KP whose curve is not smooth.

## How we will know

A KP definition passes if, on real or simulated data, items within a KP are interchangeable for prediction (a learner's success on one predicts the others as well as a second attempt at the same item).

## Proposal (2026-12-01)

Proposed together with K1: a knowledge point is a procedure, defined by the step lists its own
items' solution traces produce. See [K1](K1-representation.md#proposal-2026-12-01).

## Decision

None yet.
