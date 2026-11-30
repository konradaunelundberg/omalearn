# K5. The encompassing graph and its weights

**Area:** Knowledge  
**Status:** open  
**Depends on:** [K1](K1-representation.md), [K4](K4-prerequisites.md)

## Question

What is the exact weight of every encompassing link, and how is credit combined along chains and across parallel paths?

## Why it matters

Implicit repetition (FIRe) is the biggest efficiency gain in the design: advanced work refreshes basic topics so they need fewer explicit reviews. Wrong weights either waste reviews (too low) or let topics be forgotten unseen (too high).

## What we do now

Weights are authored on prerequisite links; an unweighted prerequisite gets 0.3. Reach is the maximum over paths of the product of weights, and a direct link overrides paths (`docs/models/graph.md`).

## What is known

FIRe: credit flows unhindered along full encompassings and fades along partial ones; only nontrivial links between nearby topics need weights; the path rule is not published (Skycak 2023).

## Candidate answers

1. Weights from solution traces (K1): w(A in B) = fraction of B's steps that execute A in full; partial execution gives a fraction.
2. Path rule: maximum of products (current), noisy-OR across paths `1 − Π(1 − product)`, or the exact trace expansion (expand B's steps recursively and count A's steps: no path rule needed at all).
3. Default for unweighted links: 0, 0.3 (current), or derived.

## How we will know

Implicit credit is right when topics that received only implicit credit are retained at the rate the memory model predicts (E3), and no simulator shows more forgotten topics than with explicit reviews only.

## Decision

None yet.
