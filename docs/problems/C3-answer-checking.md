# C3. Checking answers fairly

**Area:** Content  
**Status:** open  
**Depends on:** nothing

## Question

Which answer forms are accepted, and how strict is format checking?

## Why it matters

Rejecting 2/4 for 1/2 when the question asked for simplest form is correct teaching; rejecting `1/2 ` for a space is not. Students lose trust over unfair marking.

## What we do now

`text` items accept exact strings with whitespace/punctuation normalisation; `number` items have tolerances.

## What is known

Unfair marking hurts persistence (no strong direct evidence; widely reported).

## What the book says

*The Math Academy Way* (Skycak, working draft, 2024): **little or nothing**. Page numbers are the book's; a copy is in `reference/`.

- Silly mistakes are counted as wrong and must be cleaned up; they compound in advanced skills (p. 153).
- Nothing on accepted answer forms or format checking.

## Candidate answers

1. Exact strings plus normalisation (current).
2. A small math-expression checker (equivalent value, plus a form test such as "simplest form").

## How we will know

No learner-reported false negatives on a reviewed course; the form required is always named in the stem.

## Decision

None yet.
