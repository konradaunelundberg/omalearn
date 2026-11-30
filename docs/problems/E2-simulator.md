# E2. A learner simulator we trust

**Area:** Evaluation  
**Status:** open  
**Depends on:** [E1](E1-objective.md)

## Question

How do we test policies (planner, mastery rule, memory model) before real learners use them, without the test simply repeating our own assumptions back to us?

## Why it matters

Real data will be slow and small (no accounts, local records). A simulator lets us compare policies in minutes, but if it is built from the engine's own models, the engine always wins.

## What we do now

`tests/golden` simulated learners use the engine's own belief and memory models: good for catching change, useless for judging quality.

## What is known

Known memory laws from large datasets: power-law or exponential forgetting, the spacing effect, the testing effect, expanding retrieval (Wozniak; Settles & Meeder 2016; Ye et al. 2022 FSRS fits on Anki data).

## Candidate answers

1. A simulator whose memory follows a different published model (e.g. DSR / FSRS fitted on public review logs) than the one the engine uses, so a policy must work under model mismatch.
2. Several simulators with different laws; a policy is accepted only if it wins under all of them (robustness).
3. Public datasets as replay sources (open review logs, ASSISTments, EdNet) for item-level behaviour.

## How we will know

A policy change is adopted only if it improves E1 under at least two independent simulators and harms none by more than a set margin.

## Decision

None yet.
