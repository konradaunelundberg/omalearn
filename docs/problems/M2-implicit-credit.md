# M2. Implicit repetition credit

**Area:** Memory  
**Status:** open  
**Depends on:** [K5](K5-encompassing.md), [M1](M1-memory-model.md)

## Question

Exactly how much memory credit does a topic receive when a lesson or review on another topic exercises it, and how do failures flow?

## Why it matters

This is FIRe's core. Credit given too freely lets topics be forgotten; credit given too rarely makes learners review what they just used.

## What we do now

Credit = reach × min(1, t/interval) × step rungs. Passes flow down to encompassed topics; failures weaken encompassing topics (`docs/models/memory.md`).

## What is known

FIRe: credit discounted when the topic is not yet due; passes flow down, failures flow up; topics with low speed reject implicit credit entirely (Skycak 2023).

## Candidate answers

1. Current rule.
2. Credit only on full encompassings, none on partial.
3. Credit scaled by observed accuracy on the steps that exercised the topic (needs trace-level answers).

## How we will know

Topics kept only by implicit credit are retained as predicted on real data; simulators show no excess forgetting.

## Decision

None yet.
