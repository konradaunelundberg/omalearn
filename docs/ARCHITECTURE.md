# OmaLearn architecture

OmaLearn is an open, mastery-based learning engine. It is one repository, one core and a few
thin front ends: a majestic monolith. The portable C++ core holds every decision about what to
teach, when to review and whether an answer is right. The front ends (desktop, web, command line)
only show what the core hands them and pass back what the learner did, so a course behaves the
same everywhere.

It is omakase: one good default for each job, chosen by the maintainers from the evidence, instead
of settings for learners and authors to tune. Convention over configuration: a course is a folder
laid out the same way every time, and the app finds what it needs where it expects it.

```
            course package (YAML, authored)  --omalearn course build-->  course pack (JSON)
                                                                              |
  record (JSON lines, append-only) <--events--  core  <--------------------+
                                                 |  JSON in, JSON out
                  +------------------+-----------+-----------+
                  | desktop (Qt 6)   | web (WASM + plain JS) | cli
                  +------------------+-----------------------+
  optional, when `claude` is installed: drafting courses from material, a second opinion on free answers
```

## Repository layout

| Path | What it is | Depends on |
|---|---|---|
| `core/` | `libomalearn`: models, course format, runtime. C++20, standard library only | vendored `nlohmann/json` (MIT) in `core/third_party/` |
| `core/include/omalearn/` | Public headers. Anything outside this folder is private to the core | |
| `core/src/model/` | Pure models; the list and the clean-room status of each are under "Models" below | |
| `core/src/course/` | Course format: YAML subset reader, validation, package → pack build (with media), pack loading | |
| `core/src/runtime/` | `Runtime`: the session state machine (`state.h`; `runtime.cpp`, `placement.cpp`, `tasks.cpp`, `screens.cpp`), the record and its replay (`record.cpp`), answer checking (`check.cpp`) | |
| `apps/cli/` | `omalearn` command-line tool: `course check/build/graph/preview`, `status`, `study` (text mode) | core |
| `apps/desktop/` | Qt 6 Quick app; the Omarchy-style window. `qml/` the pages, `i18n/` the Norwegian interface | core, Qt 6 |
| `apps/desktop/claude/` | Drafting a course from your material and a second opinion on free answers, through the Claude Code CLI. Appears when `claude` is on the PATH; nothing to configure | Qt 6 |
| `apps/web/` | The core compiled to WebAssembly (`src/`) plus a web UI in plain HTML, CSS and JavaScript modules (`public/`, with its `i18n/`): no npm, no bundler, no TypeScript, no build step for the UI | core, Emscripten |
| `bin/` | `setup`, `dev`, `ci`, `build`, `install` | |
| `pkgbuild/` | The Arch package, its launcher entry and icon | |
| `spec/` | Normative formats: `course-format.md`, `screens.md` (the runtime's JSON), `record-format.md` (the record and where files live), `lesson-style.md` (how lessons are written) | |
| `tests/` | `core/` unit and property tests (doctest), `cli/` and `desktop/` whole-session tests, `golden/` engine snapshots (`bin/golden` rewrites them), `fixtures/course` the test course and `fixtures/contrast` (confusable and encompassing topics) | |
| `docs/` | `ARCHITECTURE.md` (this file); `models/`, one specification per model: maths, why, parameters, tests | |
| `manual/` | The learner's and author's manual: welcome, studying, writing a course, drafting with Claude | |
| `AGENTS.md` | Short brief for coding agents working on the repository | |
| `DOCTRINE.md`, `CONTRIBUTING.md` | What OmaLearn believes about learning; how to work on it | |

## Models

Interim list during the clean-room rewrite (`cleanroom/STATE.md`); I6.1 rewrites this section.
The new modules are written only from `spec/method/` and cite its statement ids.

- `schedule`: the per-topic repetition schedule, memory, when a topic is due and how one
  repetition event changes it (REP.4-27, PLACE.22).
- `flow`: fractional implicit repetition, one explicit event sent through the effective weights
  to related topics (FIRE.1-28).
- `speed`: learning speed per topic, its accuracy records and how answers move them through the
  graph (SPEED.1-22, SPEED.27).
- `xp`: XP per task, penalties, daily totals, goal, pace, completion estimate, progress and
  leagues (XP.3-33, FACT.22).
- `taskrun`: how a lesson attempt and a review run answer by answer, what they hand on, and
  which question comes next (LES, REV, QUIZ.15, PLACE.13, CONT.12, CONT.25).
- Kept: `graph`, `rng`, and the parts of `mastery`, `learner` and `engine` the new modules use.
- Removed in I5.19: `belief`, `calibration`, `ladder`, `credit`, `planner`, and the old parts of
  `mastery`, `learner` and `engine`. `docs/models/` `belief.md`, `calibration.md`, `memory.md` and `selection.md` describe these
  old models.

## Rules the code keeps

1. **The core is pure and portable.** It uses the C++20 standard library and vendored
   header-only libraries only: no Qt, no clock, no file system, no threads, no network. Time is
   an argument, randomness is a seeded `Rng` argument, files arrive as strings. It must build with
   GCC, Clang, MSVC and Emscripten.
2. **One default per job, easy to replace.** Each model sits behind a small interface and takes
   its parameters as data, so a better method can replace it in one pull request. There is no
   setting for learners or authors to pick a model: the maintainers pick, from evidence. An
   alternative stays in the tree only while it is being compared; the loser is deleted.
3. **The record is the truth.** A learner's state is rebuilt by replaying their append-only event
   record, so an improved model applies to the whole history. Front ends store the record
   (a file on desktop, IndexedDB on the web); the core never does.
4. **One boundary: JSON.** `Runtime` takes and returns JSON values with documented shapes (see
   `spec/`), so the WebAssembly binding is a few lines and any future binding will be too.
5. **No network in the core, AI is optional.** Answers are checked by exact rules or by the
   learner's self-rating. When Claude is available, the desktop app can ask it for a second
   opinion on a free answer and reports the verdict to the core as an event, and it can draft a
   course package from material. Neither is needed to study.
6. **No build step where we can avoid one.** The web UI is plain JavaScript modules loaded by the
   browser; only the core is compiled. Dependencies are few, vendored and MIT/BSD-style.
7. **Front ends own presentation only.** They render Markdown (with optional `$…$` TeX), lay out
   what `Runtime` returns and send back inputs. No learning logic lives in QML or JavaScript.
8. **A model is not done until `docs/models/<name>.md` states its maths, why it was chosen, its
   parameters, and how it is tested.**

## Core runtime API (shape)

```cpp
namespace omalearn {
class Runtime {
public:
  // pack: a built course pack; learner: the few things only the learner knows (seed, placement level)
  Runtime(const json &pack, const json &learner = {});
  json replay(std::span<const std::string> recordLines, Day now);  // rebuild state; returns status
  json status(Day now) const;                // progress, due reviews, XP, mastery per topic
  json menu(Day now) const;                  // ranked next tasks
  json begin(const json &task, Day now);     // start a lesson/review/quiz/placement; returns a screen
  json answer(const json &inputs, Day now);  // check, update, return the next screen
  json proceed(Day now);                     // continue past an explanation
  json secondOpinion(const json &opinion, Day now);  // Claude's verdict on a self-rated answer
  json screen(Day now) const;                // the current screen again
  json active() const;                       // the open task, to save (active.json)
  json resume(const json &active, Day now);  // reopen a saved task
  json graph() const;                        // topics, prerequisites, states, for drawing
  std::vector<std::string> takeEvents();     // new record lines for the front end to append
};
}
```

A *screen* is a JSON object (`kind`: `lesson-intro`, `example`, `question`, `feedback`,
`quiz-question`, `summary`, …) that every front end renders the same way. Its shapes are in
`spec/screens.md`.

## Where this came from

OmaLearn merges two earlier single-user apps:

- **OmaLearn 0.x** (Qt): the knowledge-graph engine after *The Math Academy Way*: mastery
  learning, hierarchical spaced repetition with implicit credit, an adaptive placement test,
  ranked task selection, quizzes, XP. Its engine became the C++20 core.
- **minne** (Qt + SQLite + Claude): concepts with banks of varied free-recall questions,
  self-rating and confidence ratings, exam-date-aware retention, and drafting courses from
  lecture material with Claude. Self-rated items and confidence join the item types; drafting
  and grading become the desktop app's optional Claude feature.

Dropped on purpose: the math-specific JavaScript question kit and generators (parametric
questions may return later as a core feature with a portable expression language), SQLite,
and the bundled curricula. The repository carries only test fixtures; courses are authored and
published separately.
