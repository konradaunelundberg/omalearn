# S7. Placement

**Area:** Selection  
**Status:** open  
**Depends on:** [K4](K4-prerequisites.md)

## Question

How do we find what a new learner already knows with as few questions as possible?

## Why it matters

A long placement test is a bad first experience; a short wrong one makes the course too easy or too hard.

## What we do now

A placement test with prerequisite lift (`docs/models/belief.md`).

## What is known

Adaptive testing over a knowledge structure (ALEKS, knowledge-space theory) finds the knowledge state in roughly 25–30 questions for a large course.

## What the book says

*The Math Academy Way* (Skycak, working draft, 2024): **answered**. Page numbers are the book's; a copy is in `reference/`.

- An adaptive diagnostic estimates the knowledge frontier, including lower-grade foundations; gaps join the plan (pp. 79, 95, 303).
- 20–40 questions for lower-grade courses, 40–60 for higher ones (p. 376).
- Inference: a plus–minus balance per topic. Positive credit flows to prerequisites, negative to post-requisites, and positive to sibling leaf topics in a module (pp. 376–377).
- The graph is compressed: a topic is covered if it has a tested ancestor and descendant within 3 prerequisite edges (p. 377).
- A correct but excessively slow answer gets less weight (p. 379). Topics with a positive balance get that many repetitions (p. 380).
- Each question is the simplest that would convince an expert and exercises all the topic's prerequisites (p. 382).
- Answers are capped at 3 minutes, with an "I don't know" button (p. 444).
- After a graph change, a supplemental diagnostic covers topics with zero balance (p. 381).
- Not given: the time threshold, and how the next question is chosen.

## Candidate answers

1. Current.
2. Knowledge-space adaptive test using the prerequisite graph.
3. Short placement, then fast-track lessons that end early when the first questions are right.

## How we will know

Questions asked versus later lesson pass rate (no too-easy, no too-hard), under E2.

## Decision

None yet.
