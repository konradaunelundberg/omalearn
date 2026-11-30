# Memory and credit routing

Code: `core/src/model/ladder.cpp` (the default model), `core/src/model/fsrs.cpp` (FSRS-6, for
comparison), `core/src/model/memory.cpp` (the `MemoryModel` interface and `MemoryState`),
`core/src/model/credit.cpp`; headers in `core/include/omalearn/`. The Qt versions in `src/` are
the old app's and stay until it moves onto the core.
Tests: `tests/core/engine_tests.cpp` (golden values in `tests/golden/engine.json`),
`tests/core/fsrs_tests.cpp`. Run `bin/ci`.

## Purpose

For every topic a learner has learned, estimate the probability that they can retrieve it now,
and update that estimate after each piece of work. Reviews are scheduled from it. Most practice
a topic gets is indirect (through more advanced topics), so a model must handle a review that
exercises only a fraction of a topic.

## One interface, two models

Anything that implements `MemoryModel` (`core/include/omalearn/memory.h`) can be the engine's memory: `initial`,
`established`, `review` (with a weight), `lapse`, `weaken`, `retrievability`, `dueAt`,
`implicitShare`. The interval ladder, described below, is the engine's model. FSRS-6 is the
second implementation, kept for comparison: `EngineConfig::memory.model = MemoryKind::Fsrs`
selects it, and nothing course- or learner-facing does. `MemoryState` is a
`std::variant<LadderState, FsrsState>`; ladder JSON keeps the reference's untagged
`{rung, last, lapses?}`, FSRS JSON is `{model: "fsrs", stability, difficulty, last, lapses?}`. What a model
must do is fixed by the contract tests: a review of weight 0 changes nothing and one of
weight w refreshes exactly the share w of what was forgotten; a passed review never makes a topic
due sooner and more weight never does worse; an early review counts for less than a late one; a
lapse restarts the clock with a shorter life; weakening brings the due date forward without any
refresh.

## The interval ladder

State per learner and topic: a **rung** (a real number) and **last**, the time at which
retrievability was last 1.

- The review interval at rung r is `firstInterval × ratio^r`: 2 days, then 6, 18, 54 ... by default.
- Retrievability falls exponentially and is 0.9 one interval after a review:
  `R(t) = 0.9^(t / interval)`.
- **First learning** starts at rung 0 for a lesson graded good, −0.5 for hard, 1 for easy.
- **A passed review of weight w**, a time t after the last one, climbs
  `w × min(1, t / interval) × step` rungs, where step is 1 for good, 0.6 for hard, 1.3 for easy.
  So a full review on time climbs one rung, and an early or partial one climbs in proportion.
  Retrievability is refreshed by the share w of what was forgotten, as in every model.
- **A lapse** goes one rung down (not below −1) and restarts the clock.
- **Weakening by v** goes v rungs down without touching the clock.
- A topic placed as known for `days` starts at the rung whose interval is `days`.
- Each recent lapse (up to two) removes `lapseCut` = 0.5 of a topic's implicit share
  (1, then 0.5, then 0); a clean explicit pass (weight 1) removes one lapse from the count. A topic
  that keeps failing thus stops being "cleared" by advanced work and gets explicit reviews (testing
  effect: Roediger & Karpicke 2006). In simulation (before the lab was removed): no measurable cost.

This is close to the repetition count the book describes: its count is the rung, its discount
for early reviews is the `min(1, t / interval)` factor, and its fractional implicit repetition
is the weight.

### Credit routing

Passed work on topic T, grade g, covering a share q of T (1 for a lesson or review):

- T: `review(q)` with grade g, or first learning if T has no memory yet.
- Every topic A that T encompasses, with reach weight r (see `graph.md`):
  `review` with grade "good" and weight `min(1, q k_down r) * implicitShare(A)`.

Failed work on T covering share q: T lapses if q = 1, and is weakened by q otherwise. Nothing
else changes. The book also passes a penalty up to the topics built on T; simulation found no
benefit in that at any strength, so it was removed. That a failure on a prerequisite casts doubt
on what is built on it is handled by the knowledge belief instead (`belief.md`).

## Why the ladder was chosen over DSR

The plan started from the difficulty-stability-retrievability (DSR) model with the FSRS-6
equations: a probability model with fitted weights and published defaults, in which three things
the book adds by hand fall out of the equations (the discount for early reviews, the heavier cost
of failing when overdue, and a per-topic learning speed in the form of difficulty). In simulation
(before the lab was removed) that did not bear out for this use. With the published weights the
ladder did slightly better under the same planner in all three simulated worlds. After fitting
both to logged answers, the ladder still scheduled at least as well in all three worlds and
predicted held-out answers better in two. The published weights were fitted to single-fact
flashcards; questions here need several sub-skills at once, and the fits wanted interval growth
of about 2.3-2.4 times per review where the DSR defaults start near 5. The ladder is also much
simpler: two parameters, and behaviour that can be read off directly.

The DSR model was therefore removed from the default path. FSRS-6 is back in the portable core
as a second `MemoryModel`, so that the question below can be asked of real logs.
The simulated worlds were constructions, and on real flashcard data DSR is known to predict
better than simple schedules, so whether it would do better on real logs is an open question.

## FSRS-6

Ported from minne (`~/Work/minne/src/fsrs.cpp`, MIT) and checked against py-fsrs 6.3.4, the
reference implementation, with its 21 default weights `w0..w20` (`FsrsParams::w`). Days are
fractional. With decay `c = -w20` and `f = 0.9^(1/c) - 1`:

- Retrievability `R(t) = (1 + f t / S)^c`; due at `R = target` after `S/f (target^(1/c) - 1)` days.
- First review rated `r`: `S0 = max(w[r-1], 0.001)`, `D0(r) = w4 - e^(w5 (r-1)) + 1`, clamped to [1, 10].
- Difficulty: `D' = D - w6 (r-3) (10-D)/9`, then `w7 D0(4) + (1-w7) D'` with D0(4) unclamped, clamped to [1, 10].
- Recall (r >= 2): `S (1 + e^w8 (11-D) S^-w9 (e^(w10 (1-R)) - 1) hard easy)`, hard = w15 if r = 2, easy = w16 if r = 4.
- Forgetting (r = 1): `min(w11 D^-w12 ((S+1)^w13 - 1) e^(w14 (1-R)), S / e^(w17 w18))`.
- Same day (less than a day since the last review): `S e^(w17 (r-3+w18)) S^-w19`, at least `S` when r >= 2.
- S is clamped to [0.001, 36500].

Grades map to ratings one to one: a passed `hard`, `good` or `easy` is rated 2, 3, 4; a lapse
(a failed review) is rated 1 (`again`). The engine's other operations, which FSRS has no rating
for:

- **Weight w < 1** (implicit credit): S moves geometrically and D linearly the share w of the way
  to the full review's values, and R right after is `R + w (1 - R)`; `last` is set back so the
  stored S gives exactly that R.
- **weaken**: S moves geometrically the share w towards what a lapse would leave; `last` and D stay.
- **established**: S = the trusted days, D = D0(good).
- **implicitShare**: as the ladder's, `max(1 - lapseCut * lapses, 0)`.

Differences from the reference, all deliberate: minne clamped D0(easy) inside mean reversion and
the reference does not (fixed here); py-fsrs counts whole elapsed days, the engine fractional ones
(identical on whole-day gaps, which the tests use); py-fsrs has no upper bound on S, fsrs-rs uses 36500.

## Parameters

| Name | Meaning | Default | Source and fitting |
|---|---|---|---|
| `lapseCut`  | Implicit share lost per recent lapse | 0.5 | Judgement; 0 and 1 cost the same in simulation |
| `firstInterval`  | Review interval at rung 0, in days | 2 | Judgement; fits to simulated logs gave 2.6-3.0 |
| `ratio`  | How many times longer each rung's interval is | 3 | Judgement; fits to simulated logs gave 2.3-2.4 |
| `downGain` (k_down) | Multiplies every reach weight on the way down | 1 | Fitted; 0 gives independent flashcards |

The target retrievability at which a topic counts as due belongs to task selection.

## Tests

- The contract above, over random histories, for both models.
- FSRS-6 against py-fsrs: S and D after four review sequences (including a lapse, a first
  `again`, hard and easy), retrievability at 1, 7 and 30 days, same-day reviews; to 1e-12.
- FSRS invariants: R falls with time; a pass a day or more later raises S, a lapse does not;
  D stays in [1, 10]; weight 0 changes nothing, a half weight lies between none and a full review;
  the grade mapping; JSON round trips; selection through `EngineConfig`.
- Routing: shares follow the reach weights; unlearned topics are never given memory; a down gain of 0 switches implicit credit off; a failure
  touches only the failed topic; inputs are not mutated.

## Known weaknesses and open questions

- **Every parameter is a judgement or a fit to simulated learners.** Real logs replace them.
- **The ladder has no notion of a topic being hard for a learner.** A learner who keeps failing a
  topic slides down its rungs and so reviews it more often; recent lapses now also cut its
  implicit share (`lapseCut`), but "hard for this learner" is still only lapse history.
- **The ladder's lapse is mild**: one rung, a third of the interval. A model that drops
  further after a failure might schedule better; this is open.
- **A partial weight repeats the same part** of the simpler topic, but repeated implicit reviews
  are treated as covering independent parts. See `graph.md`.
- **Weakening the topics built on a failed one** made no measurable difference at gains of 0,
  0.3 or 1 in simulation (before the lab was removed), so it was removed.
- **State is per topic**, not per knowledge point, so it cannot tell which part of a topic faded.
- **Implicit credit** (in simulation, before the lab was removed) saves 6-10% of study time at equal retention when the authored
  weights are right, and costs retention when they are badly wrong, with a down gain of 1 giving
  more credit than the simulated worlds justify.
