# C4. Distractors that diagnose

**Area:** Content  
**Status:** open  
**Depends on:** [C1](C1-lesson-rules.md)

## Question

How do we pick multiple-choice distractors so that a wrong choice tells us which mistake was made?

## Why it matters

A random wrong option only lowers the guess rate; a named mistake can trigger the right remediation.

## What we do now

Each distractor is generated from a named mistake and recorded in a comment (`spec/lesson-style.md` 6.3). Nothing uses the information yet.

## What is known

Diagnostic distractors and misconception catalogues (Sadler 1998; two-tier tests).

## Candidate answers

1. Store the mistake name in the item (not a comment) and use it in feedback or remediation.
2. Leave as authoring discipline only.

## How we will know

Worth doing only if mistake-specific remediation measurably beats the generic solution on the next attempt.

## Decision

None yet.
