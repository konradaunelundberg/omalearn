# E3. Real data without accounts

**Area:** Evaluation  
**Status:** open  
**Depends on:** [E1](E1-objective.md)

## Question

How do we get enough real learner data to fit parameters and check decisions, while staying offline, account-free and private?

## Why it matters

Every parameter in the engine (slip, guess, ratio, lapse keep, default weights) is currently a guess or borrowed. Only real records can confirm them.

## What we do now

Records are local `record.jsonl` files (`spec/record-format.md`). Nothing leaves the device. `omalearn calibration` reports how well predictions match outcomes on one learner.

## What is known

Calibration of predicted success (log-loss, Brier) is the standard check that a learner model is right. Pooled fitting needs many learners.

## What the book says

*The Math Academy Way* (Skycak, working draft, 2024): **little or nothing**. Page numbers are the book's; a copy is in `reference/`.

- Content is "continually analyzed" with analytics at the level of topic, KP and single question (pp. 304, 419).
- Targets: lessons passed first try 95% of the time, 99% within two tries (p. 305).
- All of this assumes central pooled data. Nothing on offline or private collection.

## Candidate answers

1. Opt-in export: the learner chooses to send an anonymised record (topic ids, times, outcomes; no free text).
2. Volunteer cohorts (a class, a study group) running the same course.
3. Fit only per-learner parameters locally; keep course-wide parameters fixed and published.

## How we will know

Decision is about consent and privacy, not statistics: settled when the doctrine owner accepts a data path in writing.

## Decision

None yet.
