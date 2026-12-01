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

## What the book says

*The Math Academy Way* (Skycak, working draft, 2024): **direction only**. Page numbers are the book's; a copy is in `reference/`.

- Credit on an advanced topic counts toward implicitly practised simpler topics, "discounted appropriately" because it often comes too early (p. 257). Failures on a simpler topic count against topics that use it (p. 374).
- Flows can go "many layers deep" (p. 366).
- Small implicit credit pushes a review out but may not "knock out" a due one (p. 414).
- **When a topic's learning speed is below 1, all incoming implicit credit is shut off and explicit reviews are forced** (pp. 263–264).
- No amounts for the discount or for failures.

## Candidate answers

1. Current rule.
2. Credit only on full encompassings, none on partial.
3. Credit scaled by observed accuracy on the steps that exercised the topic (needs trace-level answers).

## How we will know

Topics kept only by implicit credit are retained as predicted on real data; simulators show no excess forgetting.

## Proposal (2026-12-01)

From [K5](K5-encompassing.md#proposal-2026-12-01): the weight w(A, B) is computed from solution
traces; this problem keeps only the discount amounts (early credit, the shut-off below learning
speed 1), to be fitted from pass/fail on later explicit reviews.

## Decision

None yet.
