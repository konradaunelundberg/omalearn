# E1. The objective every other decision is judged by

**Area:** Evaluation  
**Status:** decided (2026-11-30); the parameters are provisional  
**Depends on:** nothing

## Question

What single number does OmaLearn maximise, so that "the perfect solution" to any other problem has a meaning?

## Why it matters

Every other problem here is a trade-off: more reviews or more lessons, more KPs or fewer, stricter or looser mastery. Without one objective, "best" is taste, and two good answers cannot be compared.

## What we do now

Implicit. The planner maximises a hand-weighted sum of lesson progress and cleared review debt (`docs/models/selection.md`). That sum is a means, not an end: nothing says why its weights are right.

## What is known

- **The reference system's objective is learning efficiency with retention as a condition.**
  *The Math Academy Way* (Skycak, working draft, 2024) defines learning efficiency as "the rate
  at which your learning effort gets transformed into educational progress" (p. 280).
  - **Effort** is counted in XP, "calibrated so that 1 XP represents 1 minute of fully-focused,
    fully-productive work for an average serious (but imperfect) student" (p. 309).
  - **Progress** is material learned: "if a student's learning becomes 4x more efficient, and they
    continue putting forth the same amount of time into learning, then they will learn 4x as much
    material" (ch. 6). Courses are benchmarked by the XP needed to complete them (ch. 31).
  - **Retention is not traded against progress; it is a condition.** Reviews are chosen as a set
    of tasks that "covers all of the due repetitions" and, within that, "will lead to the greatest
    overall gain in spaced repetitions across your entire knowledge profile" (ch. 31, p. 385–386).
    The spaced-repetition post states the review side the same way: it "minimizes the amount of
    review (subject to the condition that you're getting sufficient review)" (Skycak 2023).
  - **Efficiency depends mostly on the quality of the student's work, and a little on pace.**
    Doubling the daily pace raises efficiency by about 2^0.1 ≈ 7% (ch. 31, p. 387–388). The
    reported practical result is "roughly only one explicit review per topic on average" (p. 384).
- **Learning is not performance.** How well someone does during study predicts long-term
  learning poorly (Soderstrom & Bjork 2015). This is why progress must count only topics that are
  mastered and kept, not tasks completed.
- **Scheduling research uses the same shape.** Optimal-scheduling work maximises what is learned
  and recalled under a budget of study time (Reddy et al. 2016; Tabibian et al. 2019).

A copy of the book and of a podcast transcript on the same subject is kept in `reference/`, which
git ignores, for the other problems.

## What the book says

*The Math Academy Way* (Skycak, working draft, 2024): **answered**. Page numbers are the book's; a copy is in `reference/`.

See *What is known* above: the objective in the Decision comes from the book (pp. 280, 309, 384–388).

## Candidate answers

1. **Learning efficiency under a retention condition**: topics mastered per minute of effort,
   with every learned topic kept above a recall floor. *Chosen.*
2. Expected durable knowledge H days after an uncertain stopping point. This trades retention
   against progress at a fixed rate. It was the first proposal here. It was rejected because the
   reference system does not make that trade, and because an exchange rate between "a new topic"
   and "a bit more recall on an old one" has no evidence behind it. In a hierarchy, a topic that
   leaks also undermines every lesson built on it.
3. Time to reach a target state on a date (the exam framing). This is the same objective as 1
   with a fixed amount of material. It can be added later as a mode.

## Decision

**OmaLearn maximises learning efficiency: course topics mastered per minute of effort, on the
condition that every mastered topic stays remembered.**

### Definition

- **Effort E(t):** all minutes of study up to time t, counting every kind of task (lessons,
  reviews, quizzes, placement, failed attempts and re-tests). Idle time is capped. In the product,
  XP may stand in for minutes once it is calibrated to the same scale.
- **Progress P(t):** the number of course topics the learner has mastered by time t. In a
  simulator, topics the learner already knew at the start are not counted. On real records,
  topics placed out of count at the time the placement test took.
- **Retention condition:** a mastered topic i must keep a true recall probability rᵢ(t) ≥ **ρ**
  at all times. The provisional value is ρ = 0.8. Because memory is continuous, the condition is
  checked as a budget: the share of mastered-topic-days spent below ρ must be at most **β**. The
  provisional value is β = 2%.
- **Score:** efficiency η = P / E, measured at effort budgets of 5, 20, 50 and 100 hours. For a
  whole course, the equivalent measure is the minutes needed to master every topic.

### How policies are compared

1. A policy that breaks the retention condition (more than β below ρ) is rejected, whatever its
   efficiency.
2. Among policies that meet it, higher η wins. The winner must not lose at any budget by more
   than 2%, and it must win under every simulator in [E2](E2-simulator.md).
3. Results are reported for several schedules, because efficiency depends on pace:
   - 30 minutes daily,
   - 45 minutes three times a week,
   - irregular study with a 14-day break.

### Guardrails (reported, not maximised)

These are reported with every comparison. A large change needs a written reason:

- **G1:** share of questions answered right per session; the expected band is 70–90%.
- **G2:** share of sessions of 15 minutes or more that had no new lesson while one was available.
- **G3:** lesson failure rate.
- **G4:** explicit reviews per mastered topic. The reference system reports about one.

### How it is measured

- **In simulators ([E2](E2-simulator.md)):** progress and effort come from the simulated session.
  rᵢ is the simulator's ground truth, so the retention condition is checked exactly. The engine's
  own memory model is never used to score the engine.
- **On real records ([E3](E3-data.md)):** progress and effort are observed directly. The
  retention condition is a property of true memory, so it is checked with **probes**: one question
  in each quiz goes to a mastered topic drawn uniformly at random, by a draw the planner does not
  influence. This was decided by the project owner on 2026-11-30. Scheduled reviews cannot check
  the condition, because they are asked exactly when the model thinks a topic is at the edge. The
  share of probes answered right (corrected for guessing) estimates the share of mastered topics
  above ρ.

### Why this objective

- It is the reference system's stated objective. Its results are the best evidence we have that
  the whole approach works.
- Progress and effort are both observable on real records. Only the retention condition needs a
  model or a probe.
- It makes the other problems concrete:
  - S1 and S2: choose tasks that keep the condition at least cost in minutes.
  - K5 and M2: implicit credit is right exactly when it saves minutes without breaking the
    condition.
  - S5: a mastery rule is too loose if it breaks the condition, and too strict if it wastes
    minutes.

### What would reopen this

- Evidence that learners who meet the condition still fail later topics because they forgot
  prerequisites (ρ too low).
- Evidence that time spent on reviews above some recall level buys nothing (ρ too high).
- A guardrail moving badly under the winning policies, for example sessions becoming mostly
  review (G2) or dropout rising.

## How we will know

The objective is a value choice backed by the reference system, so these are checks that would
show it is wrong, not proofs:

1. **It ranks known practices correctly.** Under every simulator in E2:
   - spaced review must beat massed review,
   - retrieval practice must beat re-reading the worked example,
   - mastery-gated progression must beat moving on regardless.

   Each comparison counts either as higher η or as the worse practice failing the retention
   condition.
2. **It is computable.** A function that computes η and the retention-condition budget from a
   session trace exists for the simulators (ground truth) and for real records (probes), and both
   are tested.
3. **ρ is checked.** Comparisons are re-run at ρ = 0.7 and ρ = 0.9. Where the ranking of policies
   flips, the flip is reported and ρ is set explicitly for that case (see M1).
