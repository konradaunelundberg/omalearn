# Model specifications

One file per model. A specification is the reference for what the code is supposed to do, so
that a better method can be proposed against it and checked against `tests/core/engine_tests.cpp`.

| Spec | Covers | Written in phase |
|---|---|---|
| `graph.md` | Topics, prerequisite and encompassing links, the credit-reach matrix | 1 |
| `memory.md` | The interval ladder, retrievability, the fractional review; credit routing | 2 |
| `mastery.md` | Pass and fail rules inside a lesson, review and quiz | 3 |
| `selection.md` | Review debt, task scoring, the menu | 4 |
| `belief.md` | Knowledge belief, diagnostic question choice, stopping, peel-back | 5 |
| `calibration.md` | Logging the prediction and scoring it (log loss, Brier, bins) | 6 |

## What each specification contains

1. **Purpose.** What the model decides or predicts, in one paragraph.
2. **Model.** The maths, with every symbol defined.
3. **Why this one.** The alternatives considered and the reason for the choice. Where the book
   prescribes something different, say so and why we differ.
4. **Parameters.** Name, meaning, default, where the default comes from, and how it is fitted.
5. **Interface.** The functions the rest of the engine may call.
6. **Tests.** The invariants that must hold and any reference implementation it is checked against.
7. **Known weaknesses and open questions.**
