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

## Candidate answers

1. **Same solution trace** (K1): two items are in one KP when their solutions have the same sequence of step tags, differing only in numbers.
2. **Same learning curve**: items whose error rates fall together with practice (data-driven, needs E3).
3. Combine: define by trace, then confirm by learning curve and split a KP whose curve is not smooth.

## How we will know

A KP definition passes if, on real or simulated data, items within a KP are interchangeable for prediction (a learner's success on one predicts the others as well as a second attempt at the same item).

## Decision

None yet.
