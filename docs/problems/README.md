# Open problems

> **Frozen 2026-12-01.** Superseded by the clean-room method spec in `spec/method/`
> (process: `cleanroom/README.md`). Kept as history; not updated.

The hard questions behind OmaLearn, one file each. The goal for every one is the best answer we
can show, not a plausible one. A problem is closed only by its own test.

## Rules

1. One problem per file, named `<id>-<slug>.md`, on the template below. Ids never change.
2. A problem states **one** precise question. If it has two, split it.
3. **How we will know** is written before any answer is chosen. It names a measurement, and where
   possible it refers to the objective in [E1](E1-objective.md).
4. **What is known** cites sources. Opinion goes under **Candidate answers**, never under known.
5. Status moves `open → proposal → decided → implemented`. A decision records the evidence, the
   date, and what would make us reopen it. Code and `docs/models/` change only after a decision.
6. A problem that depends on another open problem may still get a provisional answer, marked as
   such, so the product keeps working.

Template sections: Question · Why it matters · What we do now · What is known · Candidate
answers · How we will know · Decision.

## Order of attack

Ranked on 2026-11-30, after reading *The Math Academy Way* for what it already answers (each file
has a "What the book says" section). Rank is importance: how much else depends on the answer, and
how much the book leaves to us.

**Adopt from the book** (implementation, not research): [S6](S6-failure.md) failure handling,
[S7](S7-placement.md) placement, and the fixed numbers in [S1](S1-task-choice.md).

**Talk out, in this order** (state on 2026-12-01: #1 has a written proposal and a proof of concept
awaiting the owner's decision; see the Proposal sections in K1 and K5):

1. [K2](K2-knowledge-point.md) with [K1](K1-representation.md): what a knowledge point is, and the
   representation behind it. Items, prerequisites per KP and encompassing weights all hang on it.
2. [E3](E3-data.md): what every record must hold so the parameters the book tuned on real data can
   be fitted later. Cheap now, impossible to recover afterwards.
3. [K5](K5-encompassing.md) with [M2](M2-implicit-credit.md): encompassing weights and how credit
   combines. This is where the efficiency comes from; the book gives meaning, not maths.
4. [M1](M1-memory-model.md) with [M3](M3-learning-speed.md): the memory law and learning speed.
5. [S5](S5-mastery-rule.md): the exact pass rule within 2–5 questions per KP.
6. [S2](S2-review-compression.md), [S3](S3-lessons-as-review.md), [S1](S1-task-choice.md): the
   scoring that ranks tasks once due reviews are covered.
7. [S4](S4-review-content.md): review size and pass rule.
8. [C3](C3-answer-checking.md): accepting every correct form, rejecting every wrong one.
9. [K4](K4-prerequisites.md): checking the prerequisite graph.
10. [S8](S8-quiz.md), [M4](M4-long-absence.md): quiz timing and long absences.
11. [K6](K6-interference.md), [K3](K3-kp-count.md), [C2](C2-item-equivalence.md),
    [C4](C4-distractors.md), [C1](C1-lesson-rules.md): content quality, mostly settled by the
    lesson-style rules until data exists.
12. [O1](O1-course-changes.md), [O2](O2-authoring-cost.md); [E2](E2-simulator.md) stays parked.

## Evaluation

| Id | Problem | Status | Depends on |
|---|---|---|---|
| [E1](E1-objective.md) | The objective every other decision is judged by | decided | — |
| [E2](E2-simulator.md) | A learner simulator we trust | parked | E1 |
| [E3](E3-data.md) | Real data without accounts | open | E1 |

## Knowledge

| Id | Problem | Status | Depends on |
|---|---|---|---|
| [K1](K1-representation.md) | One formal representation of knowledge | open | E1 |
| [K2](K2-knowledge-point.md) | What exactly a knowledge point is | open | K1 |
| [K3](K3-kp-count.md) | How many knowledge points a lesson has | open | K2, E1 |
| [K4](K4-prerequisites.md) | Getting the prerequisite graph right | open | K1 |
| [K5](K5-encompassing.md) | The encompassing graph and its weights | open | K1, K4 |
| [K6](K6-interference.md) | Confusable topics | open | K1 |

## Content

| Id | Problem | Status | Depends on |
|---|---|---|---|
| [C1](C1-lesson-rules.md) | Lesson writing rules | open | K2, K3 |
| [C2](C2-item-equivalence.md) | Items of equal difficulty | open | K2 |
| [C3](C3-answer-checking.md) | Checking answers fairly | open | — |
| [C4](C4-distractors.md) | Distractors that diagnose | open | C1 |

## Memory

| Id | Problem | Status | Depends on |
|---|---|---|---|
| [M1](M1-memory-model.md) | The memory model per topic | open | E1, E2 |
| [M2](M2-implicit-credit.md) | Implicit repetition credit | open | K5, M1 |
| [M3](M3-learning-speed.md) | Per-learner, per-topic speed | open | M1, E3 |
| [M4](M4-long-absence.md) | Long breaks | open | M1 |

## Selection

| Id | Problem | Status | Depends on |
|---|---|---|---|
| [S1](S1-task-choice.md) | When to give a lesson, a review or a quiz | open | E1, M1, M2 |
| [S2](S2-review-compression.md) | Choosing reviews that cover other reviews | open | K5, M2, S1 |
| [S3](S3-lessons-as-review.md) | Lessons that practise old topics | open | M2, S1 |
| [S4](S4-review-content.md) | What a review tests | open | K2, K5 |
| [S5](S5-mastery-rule.md) | When a lesson is mastered | open | E1 |
| [S6](S6-failure.md) | What to do after a failed lesson | open | K4, S5 |
| [S7](S7-placement.md) | Placement | open | K4 |
| [S8](S8-quiz.md) | Quizzes | open | S1 |

## Operations

| Id | Problem | Status | Depends on |
|---|---|---|---|
| [O1](O1-course-changes.md) | Changing a course under existing learners | open | K1 |
| [O2](O2-authoring-cost.md) | Authoring at scale | open | K1, C1 |
