# O1. Changing a course under existing learners

**Area:** Operations  
**Status:** open  
**Depends on:** [K1](K1-representation.md)

## Question

When a course is revised (topic split, merged, renamed, items replaced), how do existing records keep their meaning?

## Why it matters

Courses must improve, and the record is a promise (`DOCTRINE.md`). Without a rule, every revision forgets learners' progress or corrupts it.

## What we do now

Topic ids are stable; nothing handles splits or merges.

## What is known

Standard schema-migration practice; no learning-specific literature.

## What the book says

*The Math Academy Way* (Skycak, working draft, 2024): **direction only**. Page numbers are the book's; a copy is in `reference/`.

- After the graph changes, earlier evidence is "conditional on the previous structure"; a supplemental diagnostic collects new evidence (pp. 381, 450).
- Nothing on migrating records when topics are split, merged, renamed, or items replaced.

## Candidate answers

1. A course `migrations` list mapping old ids to new ones with weights.
2. Forbid splits; only add topics.

## How we will know

Replaying an old record on the new course gives sensible memory for every new topic, checked by test.

## Decision

None yet.
