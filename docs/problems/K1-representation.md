# K1. One formal representation of knowledge

**Area:** Knowledge  
**Status:** open  
**Depends on:** [E1](E1-objective.md)

## Question

What is the single underlying representation from which knowledge points, prerequisites and encompassing weights are all derived, rather than separately hand-authored?

## Why it matters

Today a course author states three things separately: which KPs exist, which topics are prerequisites, and how much one topic encompasses another. These can disagree, and none of them can be checked. A shared representation makes them consistent and checkable.

## What we do now

Prerequisites and weights are authored per topic (`spec/course-format.md`), KPs are authored lists of items. Nothing ties a weight to the content.

## What is known

FIRe defines a weight as the probability that a random problem of the advanced topic contains a random problem of the simpler one (Skycak 2023), and leaves the weights to domain experts. Cognitive task analysis and knowledge-component models (Koedinger et al. 2012, KLI framework) treat a skill as the unit a step of a solution exercises.

## Candidate answers

1. **Solution traces.** Every item's solution is a list of steps, and every step is tagged with the KP it applies (from this topic or an earlier one). A KP is a step template; a topic's prerequisites are the tags its steps use; the weight of A in B is the fraction of B's item steps that are full executions of A. Authors tag steps (local, easy) instead of drawing a graph (global, hard), and generators like `tools/lessons/` produce the tags for free.
2. Expert-authored graph with data correction later (the FIRe route).
3. Learned from data only (knowledge-component discovery, e.g. Learning Factors Analysis).

## How we will know

Pick the representation for which (a) a checker can verify consistency, (b) two authors given the same topic produce weights within 0.1, and (c) predicted implicit credit best matches observed retention (E3).

## Decision

None yet.
