# K3. How many knowledge points a lesson has

**Area:** Knowledge  
**Status:** open  
**Depends on:** [K2](K2-knowledge-point.md), [E1](E1-objective.md)

## Question

Given a topic, how many KPs should its lesson have, and when should a topic be split into two?

## Why it matters

Too few KPs makes each step too big (errors, failed lessons). Too many makes lessons long and fatiguing, and hides the topic's structure from review.

## What we do now

`spec/lesson-style.md` 2.1: 2–4, by rule, copied from observed lessons (about 3.5 XP per KP).

## What is known

Cognitive-load theory: element interactivity limits how much is new at once (Sweller). Worked-example research favours one new element per step. Lesson length beyond ~10–15 minutes lowers completion in self-paced settings (observational, weak).

## Candidate answers

1. Derived from K1: the number of distinct step templates the topic introduces, split when over four.
2. Time-based: a lesson targets a fixed expected duration; KPs are added until reached.
3. Keep the 2–4 rule until data says otherwise.

## How we will know

Compare lesson pass rate and E1 on simulated or real cohorts for split vs unsplit versions of a few topics.

## Decision

None yet.
