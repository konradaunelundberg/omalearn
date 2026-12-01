# E2. A learner simulator we trust

**Area:** Evaluation  
**Status:** parked (2026-11-30)  
**Depends on:** [E1](E1-objective.md)

## Question

How do we test policies (planner, mastery rule, memory model, implicit credit) before real learners use them, without the test simply repeating our own assumptions back to us?

## Why it matters

E1 judges every decision by learning efficiency under a retention condition, measured against a learner's *true* memory. True memory is never observable in real learners. It is observable only in a simulated learner. The simulator is therefore the measuring instrument for almost every other problem until real data exists (E3), and a biased instrument makes every decision biased the same way.

## What we do now

The `tests/golden` learners answer using the engine's own belief and memory models. That is right for catching unintended changes and useless for judging quality: the engine is optimal by construction against itself.

## What is known

- **The reference system tunes on real students, not simulation.** It simulates only "an average
  student who is serious but imperfect" to benchmark course length in XP (*The Math Academy
  Way*, ch. 31). Its memory speeds come from real performance: "for each student, each topic has
  a learning speed that depends on the student's ability and the topic's difficulty" (ch. 15). We
  have no such data yet, so the simulator has to stand in for it.
- **Memory laws fitted on large real datasets exist and disagree in form:**
  - exponential forgetting with a half-life (Settles & Meeder 2016, Duolingo);
  - difficulty–stability–retrievability with a gain that depends on R at review (the FSRS
    family, fitted on public Anki review logs from about 10,000 users, open-spaced-repetition
    benchmark);
  - ACT-R activation with spacing-dependent decay (Pavlik & Anderson 2005).

  Using several makes a policy prove itself under model mismatch.
- **Learning within practice is modelled two standard ways:** as a jump from unknown to known with
  a learning probability (Bayesian knowledge tracing, Corbett & Anderson 1994), or as a smooth
  logistic learning curve over practice opportunities (Additive Factors Model, Cen, Koedinger &
  Junker 2006).
- **The effects a simulator must reproduce are well documented:**
  - **Spacing effect:** the optimal gap grows with the retention interval (Cepeda et al. 2006,
    2008).
  - **Testing effect:** retrieval beats restudy at a delay, around g = 0.5, but not on an
    immediate test (Roediger & Karpicke 2006; Rowland 2014).
  - **Expanding vs. equal spacing:** little or no reliable difference (Karpicke & Roediger 2007).
  - **Overlearning:** diminishing and short-lived returns (Rohrer et al. 2005).
  - **Interleaving:** helps for confusable categories, not for dissimilar ones (Brunmair &
    Richter 2019).
  - **Individual differences:** faster learners also forget more slowly (Zerr et al. 2018;
    McDermott & Zerr 2019).
- **Public datasets with mathematics content exist:**
  - ASSISTments (skill-tagged maths responses with times);
  - Junyi Academy (maths exercises with prerequisite links between exercises);
  - Eedi (NeurIPS 2020; maths diagnostic questions whose distractors encode misconceptions).

  They can calibrate response and time models. Their licences allow research use;
  redistribution varies, so fitted parameters are kept, not the data.

## What the book says

*The Math Academy Way* (Skycak, working draft, 2024): **little or nothing**. Page numbers are the book's; a copy is in `reference/`.

- The only simulation is for course length: "we simulate an average student who is serious but imperfect" at 40 XP per weekday (p. 389).
- Everything else is tuned on pooled real-student data. How the simulated student is built or validated is not given.

## Candidate answers

1. **A family of independent simulators, judged by reproducing known effects** (proposed below).
2. One high-fidelity simulator fitted to a public dataset. Rejected: one model's errors become
   the engine's errors, and no public dataset has OmaLearn's structure (hierarchy plus spaced
   review plus mastery lessons).
3. No simulator; wait for real data. Rejected: every decision would stall, and real cohorts are
   too small to compare many policies.

## Proposal

### Principle: robustness over fidelity

No simulator is trusted to be right. A policy is adopted only if it wins under **all** of them
(E1), and every simulator must pass the effect tests below. The simulators may disagree with each
other and with the engine. The engine never shares code or parameters with them; it sees only the
screens a real learner sees.

### What a simulated learner is

The simulated learner has a hidden **true state**, which the engine never reads:

- **Per knowledge point:** whether it has been learned yet, and a memory under one of the memory
  laws.
- **Per learner:**
  - **ability**, which scales learning and forgetting together (correlated, as Zerr et al. found);
  - **time per step**;
  - **metacognitive accuracy**, which sets how well "sure" tracks being right.
- **Per item:** a **solution trace**, the knowledge points its steps use with the fraction of each
  that is exercised ([K1](K1-representation.md)), plus a difficulty.

The engine assumes the authored graph. The simulator uses a *true* graph, made by perturbing the
authored one:
- weights are scaled by noise;
- some links are missing in the authored graph;
- some authored links are false.

This tests how the engine copes with author error, which every real course will have.

### How it behaves

- **Answering an item** is conjunctive. The learner is right when the item's own KP is known
  *and* every component in the trace is recalled, each in proportion to how much of it the item
  uses. Otherwise the answer is a guess, or a slip. The prerequisite effect and "failures flow up"
  come out of this rule; they are not assumed separately.
- **Every component the trace uses gets a real memory event** of graded strength under the memory
  law. Implicit repetition is therefore *true* in the simulator, at the true weights. It is
  discounted when early only to the extent that the memory law itself discounts early reviews
  (FSRS-type laws do). The engine's FIRe rules are never copied.
- **Learning in a lesson:** each practice opportunity on a KP can teach it. In the BKT variant
  this is a jump with a learning probability; in the AFM variant it is a rising logistic curve.
  Either way, the rate is scaled by ability and difficulty and falls when key prerequisites are
  not recalled.
- **Confusable topics:** with some probability, a confusable topic's procedure is applied
  instead, and that produces its typical wrong answer.
- **Confidence:** the learner reports "sure" with a probability that rises with true recall,
  blurred by their metacognitive accuracy.
- **Time:** each item takes a log-normal number of seconds, scaled by the number of steps in its
  trace and by the learner's speed, and longer when the answer is wrong. Reading the introduction
  and the example takes time in proportion to their length. This gives the minutes that E1
  counts.
- **Schedules** (when sessions happen and how long they last) are inputs, taken from E1's three
  patterns.

### Variants (the family)

Three independent axes are crossed:

| Axis | Options |
|---|---|
| Memory law | exponential half-life; FSRS-type stability/difficulty; ACT-R activation |
| Learning in lessons | BKT jump; AFM logistic curve |
| Graph truth | authored exactly; mild noise; heavy noise with missing and false links |

The full cross is 18 simulators. A policy comparison runs on all of them; it may start on a
smaller covering subset of about 6 for speed.

### Courses to run on

The repository has one real lesson, so policies are run on **synthetic courses**: random
curriculum-like graphs. Their parameters are
- the number of topics (100–1000),
- the depth,
- the branching,
- the **encompassing density**.

The reference system names encompassing density as what sets the maximum learning efficiency
(ch. 31). Real courses are added as they are written.

### Acceptance: the effect tests

A simulator is admitted to the family only if, in controlled mini-experiments run inside it,
every documented effect appears with the right sign and roughly the right size:

1. Forgetting decelerates with time.
2. Spaced practice beats massed practice at a delayed test. The best gap grows with the
   retention interval.
3. Retrieval beats restudy at a delay, but not at an immediate test.
4. Expanding spacing is not much better than equal spacing.
5. Overlearning gives diminishing returns.
6. A lesson fails more often when its prerequisite has been forgotten.
7. Interleaving helps confusable pairs and does nothing for dissimilar pairs.
8. Learners who learn faster also forget more slowly.

The size targets come from the cited meta-analyses and are written next to each test.

### Where it lives

`sim/` is a separate C++ program that links the core and drives the real runtime through its
JSON screens. That is the same path as the front ends, so the policy under test is exactly the
shipped engine. The core stays pure. The simulator is deterministic from a seed.

## How we will know

- **Before use:** every simulator in the family passes all eight effect tests.
- **Usefulness:**
  - The family must separate the known-good from the known-bad policies of E1's checks under
    every variant.
  - Policies that differ only in a way the evidence says does not matter (for example, expanding
    vs. equal spacing) must not be separated by more than the noise.
- **Once real data exists (E3):** the simulators' predictions are checked on held-out real
  records. Simulators that predict worst are revised or dropped, and the family's decisions are
  re-run.

## Decision

Parked on 2026-11-30: the project owner is not yet convinced that simulated students are the right
instrument. The proposal stays as a record; see the book survey before reopening.
