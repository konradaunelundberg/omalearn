# Model specifications

One file per model. A specification is the reference for what the code is supposed to do; the
method it implements is specified in `spec/method/`, and the conformance tests in
`tests/core/method_*_tests.cpp` check it.

| Spec | Covers |
|---|---|
| `graph.md` | Topics, prerequisite and encompassing links, the effective weights |

## What each specification contains

1. **Purpose.** What the model decides or predicts, in one paragraph.
2. **Model.** The maths, with every symbol defined.
3. **Why this one.** The alternatives considered and the reason for the choice. Where the book
   prescribes something different, say so and why we differ.
4. **Parameters.** Name, meaning, default, where the default comes from, and how it is fitted.
5. **Interface.** The functions the rest of the engine may call.
6. **Tests.** The invariants that must hold and any reference implementation it is checked against.
7. **Known weaknesses and open questions.**
