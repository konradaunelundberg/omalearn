# Record format, version 1

A learner's **record** is everything they did in one course, as JSON Lines: one JSON object per
line, UTF-8, appended in order and never rewritten. The learner's state is rebuilt by replaying
it (`Runtime::replay`), so the record is the only thing a front end must keep. The open task
lives beside it in `active.json` (see `spec/screens.md`), which may be lost at no cost but the
task in progress.

The runtime produces the lines (`Runtime::takeEvents`); front ends append them as given.

## Where the files live

The desktop app and the command line share one data folder: `--data DIR`, else
`$XDG_DATA_HOME/omalearn`, else `~/.local/share/omalearn`.

| Path | Holds |
|---|---|
| `courses/<course-id>.json` | each course added, as a built pack |
| `study/<course-id>/record.jsonl` | the record for that course |
| `study/<course-id>/active.json` | the open task in that course |
| `courses/<course-id>/media/` | the desktop's copy of a course's images too big to embed |
| `drafts/` | the desktop's courses being drafted with Claude |

With no course named, a front end opens the course whose record changed last, else the only
course. Earlier versions of the command line kept one course as `course.json`, `record.jsonl`
and `active.json` at the top of the folder; whichever front end starts first moves them into
this layout (the course id comes from the record's `enrolled` event), and never overwrites.
The web version keeps the same things, per course id, in the browser's IndexedDB.

## Header

Line 1 is `{"record":"omalearn","version":1}`. A reader refuses a record without it, or with
a `version` higher than its own. Within a version, fields and event types are only added, never
changed; readers ignore fields and event types they do not know. A change that old readers
would get wrong is a new version.

## Events

Every event has `type` and `at` (the time, in days, as given to the runtime). Topics and items
are named by their ids in the course.

### `enrolled`

The first event. `course` (course id), `contentVersion` (of the pack at the time), `seed`
(number: all of the learner's randomness follows from it), `placement` (boolean: a placement
test follows), `level` (number, with `placement`: the starting guess of the learner's level).
Replaying into a course with another id fails.

### `placement-answered`

`topic`, `item`, `response` (`correct`, `incorrect` or `declined`), `guess` (the chance of a
right answer by luck), `pace` (always 1 and not read: answer speed is not used; kept so
records keep one shape).

### `placed`

The placement test ended; the learner starts from what it found.

### `answered`

A question in a lesson, review or quiz. `task` (`lesson`, `review`, `quiz`), `topic`, `item`,
`correct` (as it counted), `seconds` (from showing the question), `response` (text), and when
present: `confidence` (`sure`, `unsure`, `guessing`), `misconception` (the feedback given; older records only, no longer written, CONT.40),
`selfRating` and `rating` (selfrated: the learner's and the one that counted), `secondOpinion`
and `kept` (a second opinion was given; whether the learner kept their own rating), and
`predicted` (number in (0, 1)): the engine's chance that the answer would be right, worked out
when the answer counted (docs/models/calibration.md). Records from before it was logged lack it.

Replay uses it for calibration only (the learner's confidence, and the engine's prediction on
review and quiz answers): what the models learn comes from `finished`.

### `finished`

A task ended. `xp` (integer) and `outcome`:

- lesson: `{kind: "lesson", topic, passed, grade}` when passed, `{…, passed: false, stuckAt}`
  (knowledge point index) when not;
- review: `{kind: "review", topic, passed, grade?, mixedWith?, mixedPassed?, mixedGuess?}`:
  in a contrast review, `passed` judges the topic's own questions and `mixedPassed` the
  partner's (by the review's miss limit), with `mixedGuess` their mean guess chance;
- quiz: `{kind: "quiz", answers: [{topic, correct, guess?, unsure?}]}`; `unsure: true` when
  the learner said `unsure` or `guessing` (a right answer then counts as hard).

A mixed review (spec/screens.md) ends with one `finished` event per topic, each an ordinary
review outcome with a review's `xp`, in the task's topic order.

Lessons and reviews carry `sureMisses` (topic ids) when a question was answered wrongly while
the learner was `sure`: each is owed a short re-test (docs/models/selection.md, "Follow-ups").
Absent: none.

Lessons and reviews also carry `guess` when above 0: the mean chance of a lucky right answer
over the topic's questions (spec/course-format.md, "Item"). Absent fields read as 0 (guess) or
as before they were kept (`mixedPassed`: see docs/models/selection.md).

## Replay

Blank lines are skipped anywhere, also before the header. Events apply in order. Before
`enrolled` only the header may appear; `placement-answered` is
valid only between `enrolled` with a placement and `placed`; `finished` only after the learner
is placed. A topic id the course does not have fails the replay: the course changed in a way
the record cannot follow.
