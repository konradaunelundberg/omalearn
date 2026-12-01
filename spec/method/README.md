# The method spec

What the teaching engine does, in numbered, testable statements: the clean-room boundary
(`cleanroom/README.md`). Implementation reads only this folder and the contracts in `spec/`.

One file per area (`graph.md`, `repetition.md`, ...), plus `glossary.md` (terms) and
`decisions.md` (every gap and the choice made).

## File format

```markdown
# Repetition

**Status:** draft | complete   (complete = every source in the area's notes is covered)

## Statements

**REP.1** A topic's repetition state holds ... [book p. 373; jm:some-post]

**REP.2** ... [gap: G-REP.1]

## Gaps

**G-REP.1** What the sources leave open. Default chosen: ... Why: ... (listed in decisions.md)

## Tests

- REP.1: given ..., when ..., then ...
```

Rules: our own words only (`tools/cleanroom/check` enforces it); one behaviour per statement;
numbers exact when the sources give them; statement ids never reused once published.
Prefixes: GRAPH, LES, REP, FIRE, SEL, REV, QUIZ, PLACE, SPEED, REM, XP, CONT.
