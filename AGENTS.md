# Working on OmaLearn as a coding agent

A human reviews everything that lands. Keep changes small, tested and easy to read.

## Layout

- `core/`: the C++20 core. Every teaching decision lives here.
- `apps/cli/`, `apps/desktop/` (Qt 6 Quick), `apps/web/` (WebAssembly and plain JS): the front ends.
- `spec/`: the contracts. `course-format.md`, `screens.md` (the runtime's JSON),
  `record-format.md` (the record, and where the files live) and `lesson-style.md` (how lessons
  are written).
- `docs/ARCHITECTURE.md`, `docs/models/`: how it fits together, one page per model.
  `docs/problems/`: the open hard problems, one file each; decisions are made there first.
- `studio/`: how courses are made (process, genres, course queue); `tools/course/`: the release gate.
- `manual/`: for learners and authors. `tests/`: core, CLI and desktop tests, and `fixtures/course`
  (plus `fixtures/contrast` for confusable and encompassing topics).

## Commands

```
bin/setup              # checks the tools
bin/dev                # the desktop app on the test course, with a throwaway data folder
bin/ci                 # builds and tests core, CLI and desktop (Qt offscreen); must pass
apps/web/build         # the core as WebAssembly (sources ~/.local/share/emsdk if emcc is missing)
apps/web/test/run      # the web tests, after apps/web/build
tools/course/gate DIR  # the release gate a course must pass (model checks: tools/course/model-check)
bin/golden             # rewrites tests/golden/engine.json from the current engine
```

The golden snapshots catch any change in what the engine computes. Run `bin/golden` only after
an intended change to a model, and check that every changed value follows from it.

## The clean-room rewrite

The teaching engine is being rebuilt from a clean-room spec of the published method
(`cleanroom/README.md`; queue in `cleanroom/STATE.md`). Code is written only from
`spec/method/` and the contracts in `spec/`. Never read `reference/` or `cleanroom/notes/` while
writing code, and cite spec statement ids (`REP.4`), never sources. `docs/problems/` is frozen
history. `tools/cleanroom/check` must pass alongside `bin/ci`.

## Rules

- The core is pure: standard library only, no clock, files, threads or network. Time and the
  seed are arguments; JSON in, JSON out.
- Front ends only show screens and keep files. No learning logic in QML or JavaScript.
- One good default per job and no settings. No abstraction for a future that has not arrived.
- A contract change updates `spec/`, and old course packs and records keep loading.
- Tests drive whole sessions through the core (or the real app) rather than mocks.
- Interface text is translated: `apps/desktop/i18n/` and `apps/web/public/i18n/`.

## Keep context small

Read files by section (`grep -n`, `sed -n 'a,bp'`), not whole. Pipe build and test output
through `tail` or `grep`. Read only the spec section a task touches.
