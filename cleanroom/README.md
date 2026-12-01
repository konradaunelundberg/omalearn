# The clean-room rewrite

OmaLearn's teaching engine is being rebuilt as a clean-room implementation of the method
described in *The Math Academy Way* (Justin Skycak) and in Skycak's public writing on
justinmath.com. OmaLearn is not affiliated with Math Academy; the sources are cited, never
copied.

Clean room means two kinds of work that never touch:

| | Reads | Writes |
|---|---|---|
| **Spec** work | the sources (`reference/`, justinmath.com), `cleanroom/notes/`, `spec/method/` | `cleanroom/notes/`, `cleanroom/sources.md`, `spec/method/` |
| **Implementation** work | `spec/method/`, `spec/` contracts, the code | `core/`, `apps/`, `tests/`, `docs/` |

Implementation never opens the sources or the notes, and never learns the method any other way
(no web search on it). If the spec is unclear, implementation files a question in
`cleanroom/STATE.md` and the spec answers it. Implementation runs in a git worktree, where
`reference/` and `cleanroom/notes/` (both git-ignored) do not exist.

## The pipeline

1. **Sources.** Every source gets an id in `cleanroom/sources.md`: `book p. N` for the book,
   `jm:<slug>` for a justinmath.com post. Copies live only in `reference/` (git-ignored):
   `reference/math-academy-way/book.txt`, `reference/justinmath/<slug>.md`
   (`tools/cleanroom/justinmath.py` lists and fetches them).
2. **Notes** (`cleanroom/notes/<area>.md`, git-ignored). Per area, every relevant passage with
   its source id: short quotes allowed here, since notes never leave this machine.
3. **Method spec** (`spec/method/<area>.md`, public). Numbered, testable statements in our own
   words, each citing its sources. Where the sources are silent, a **gap** with a chosen default
   and the reason. Format in `spec/method/README.md`.
4. **Conformance tests**, written from the spec alone, each naming the statement it checks.
5. **Code** that makes them pass. Code comments cite statement ids (`M3.4`), never sources.

## Rules

- **Our words.** Spec, code and docs paraphrase. `tools/cleanroom/check` fails on any run of 10
  or more words shared with a source.
- **Cite or mark a gap.** Every spec statement cites a source or says it fills a gap.
- **Stay in the method.** No mechanisms the sources do not describe. A gap is filled with the
  simplest choice consistent with the sources and the learning-science evidence, and the
  departure is listed in `spec/method/decisions.md` for the owner to read.
- **Learner data is right or wrong per question,** plus timing the app records anyway. Never make
  the learner show their working.
- **Sources disagree?** The later source wins, and the spec says so.
- `docs/problems/` is frozen as of 2026-12-01. It is history; `spec/method/` replaces it.

## How a session runs

Say "keep working on the clean room implementation". The `cleanroom` skill reads
`cleanroom/STATE.md`, takes the next task, gives it to the right agent (`cleanroom-spec` or
`cleanroom-impl`), checks the result, commits, updates the state and goes on.

## The factory

`bin/factory` runs sessions like that unattended, forever: one fresh headless session per job,
waiting out usage limits and the token guard, retrying after failures. Its mission, limits,
settings and recurring jobs are in `cleanroom/factory.md`, which only the owner changes.
`bin/factory status` shows what it is doing; `bin/factory install` starts it as a systemd user
service.
