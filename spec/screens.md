# Screens, version 1

The runtime (`core/include/omalearn/runtime.h`) talks to front ends in JSON. Every call that
moves the learner on returns a **screen**: an object whose `kind` says what to show. Front ends
render the fields below and send back one of the **inputs** listed for that kind. Text fields are
Markdown, as in the course (`spec/course-format.md`). Times are days, as passed in.

Any screen may carry `issue` (text): the input could not be read (a choice not on the list, a
number in the wrong notation, a missing confidence). Nothing was marked; show the same screen
again with the issue.

Screens inside a task carry `task`:

| field | type | |
|---|---|---|
| `kind` | `lesson` \| `review` \| `quiz` | |
| `topic`, `title` | text | lessons and reviews (a mixed review: `title` only) |
| `topics` | list of ids | mixed reviews: the topics reviewed; which one a question tests is not shown |
| `point`, `points` | integer | lessons: knowledge point index (from 0) and count |
| `question`, `questions`, `deadline` | integer, integer, day | quizzes: this question (from 1), how many, when time is up |

## Calls

| call | input | returns |
|---|---|---|
| `begin(task)` | a task from the menu, as given | the task's first screen |
| `answer(input)` | an input listed for the current screen | the next screen |
| `proceed()` | nothing | the next screen (for screens that ask nothing) |
| `secondOpinion(o)` | `{item, rating, reason?}` | the current screen |
| `screen()` | nothing | the current screen |

A call that does not fit the screen (answering a screen that asks nothing, beginning a task
while one is open, a task not on the menu) throws `std::invalid_argument`.

## Item

Questions show an `item`:

| field | type | |
|---|---|---|
| `id` | text | the item's id in the course |
| `kind` | `choice` \| `text` \| `number` \| `selfrated` | |
| `prompt` | text | |
| `options` | list of text | choice: in the order shown (shuffled unless the course says not) |
| `multiple` | boolean | choice: more than one option is correct |
| `decimalMark` | `.` \| `,` | number: the course language's notation |
| `unit` | text | number, if the item has one |

An **answer** is, by kind: choice, an integer index into `options` as shown, or a list of them
when `multiple`; text, a string; number, a string in the course's notation (or a JSON number).

## Kinds

### `menu`

`tasks`: list, best first. Each task has `kind` and `title`, and by kind:

- `placement` (before enrolling, or while a placement is unfinished): may carry `level`
  (number), the learner's own idea of their level.
- `start` (before enrolling): begin at the start, without placement.
- `lesson`, `review`: `topic` (id), `topicTitle`, `minutes`; a contrast review has `mixWith`
  (id) and `mixWithTitle`.
- A **mixed review** is a `review` that also has `topics` (2 to 4 ids) and `topicTitles`; `topic`
  is the first of them. Its questions come from all of them in shuffled order and each topic is
  judged by its own review rule (docs/models/selection.md). Begin it with the task as given: a
  plain review of the same `topic` is a different task.
- `quiz`: `minutes`, `questions` (count), and `topics` (ids) when planned, or `practice: true`
  when offered because no quiz is due.

`title` is a ready-made label in English (or the topic's title, in the course language). Front
ends build their own label, in the learner's language, from `kind` and the parameters, and fall
back to `title` for a kind they do not know. The `task` on screens works the same way: `kind`
plus `title` (the topic's), `point`/`points` or `question`/`questions`.

Input: `begin(task)`. An empty list means nothing is to be done now.

### `placement-question`

`number` (from 1), `item`; for a selfrated item also `answer` (the model answer) and `rubric`
(list of text), as on `selfrate`. Inputs: `{answer}`, `{rating}` for a selfrated item (after showing
its model answer), `{dontKnow: true}`, `{stop: true}` (end the test now). No feedback.

### `placed`

`learned` (topics taken as known), `topics` (topics the course teaches), `ready`: list of
`{topic, title}` that can be learned next. `proceed()` goes to the menu.

### `lesson-intro`

`intro`, `points` (knowledge point titles). `proceed()`.

### `example`

`title`, `explanation`, `example` (optional): `{problem, steps: [{goal?, text}], answer}`.
`proceed()` goes to the question. Shown before each knowledge point's questions, unless the
learner is likely to know the topic already (then they try first, and see the example after a
miss), or on request.

### `question`

A lesson or review question: `item`; lessons also `canShowExample`. Inputs:

- `{answer, confidence}`, `confidence` one of `sure`, `unsure`, `guessing` (asked before the
  answer is revealed);
- `{dontKnow: true}` (counts as wrong, records no confidence);
- `{showExample: true}` (lessons, when `canShowExample`): the knowledge point's `example`.

A selfrated item's answer is free text; the next screen is `selfrate`. Otherwise `feedback`.

### `selfrate`

`item`, `response` (the learner's text), `answer` (the model answer), `rubric` (list of text).
Input: `{rating}`, one of `again`, `hard`, `good`, `easy` (or 1-4). `again` counts as wrong.
In a quiz the next screen is the next question; otherwise `feedback`.

### `quiz-question`

`item`, and `task.deadline`. Input as for `question`, without `showExample`. No feedback: the
next screen is the next question or the `summary`. An answer after the deadline ends the quiz;
the questions not answered count as wrong.

### `feedback`

Shown after every lesson and review answer:

| field | type | |
|---|---|---|
| `item` | item | |
| `correct` | boolean | as it will count |
| `response` | text | the learner's answer as text |
| `expected` | text | the correct answer, in the course's notation |
| `solution` | text | the full solution |
| `misconception` | text | no longer sent: the solution is the feedback for every answer (CONT.40) |
| `selfRating`, `rating` | rating | selfrated: the learner's rating, and the one that counts |
| `secondOpinion` | `{rating, reason, used}` | selfrated, after `secondOpinion()` |
| `canKeep` | boolean | the second opinion replaced the learner's rating |

A second opinion two or more steps from the learner's rating replaces it. While `canKeep`,
input `{keep: true}` restores the learner's rating. `proceed()` makes the answer count and
moves on. Checked answers count when given; self-rated ones on `proceed()`.

### `summary`

`passed` (boolean; a quiz always passes), `xp` (integer). Quizzes also: `score` (right
answers), `timeUp` (boolean), `questions`: list of `{topic, prompt, response, expected,
solution, correct}`. A mixed review: `passed` when every topic passed, and `results`: list of
`{topic, title, passed}`. `proceed()` goes to the menu.

## Other calls

- `status(now)`: `course {id, title, version, contentVersion}`, `enrolled`, `placing`,
  `xp {total, today}`, `tasks` (done), `learned`, `taught`, `due` (reviews due), `topics`: list
  of `{id, title, state, belief?, retrievability?, dueAt?}`, `state` as in [Topic
  states](#topic-states); `calibration`: `sure`, `unsure`, `guessing` each `{answers,
  wrong}`, and `sureWrongRate` (null before any `sure` answer); `prediction`: how well the
  engine predicted review and quiz answers, `{answers, logLoss, brier, bins: [{from, to,
  answers, predicted, correct}]}`, scores null before any answer (docs/models/calibration.md).
- `graph()`: `topics` [{id, title, strand, module, level, state}], `links` [{from, to, weight}].
  `state` as in [Topic states](#topic-states).
- `active()`: the open task as an opaque object with `contentVersion`, or null. Front ends keep
  it in `active.json` and hand it to `resume(active, now)` after `replay`; a task saved under
  other course content is dropped.

## Topic states

`status()` and `graph()` give every topic one `state`, the first that holds:

| state | when |
|---|---|
| `mastered` | the course assumes the topic (`masteryFloor`), or the learner knows it and its memory is trusted to hold at least 30 days between reviews (`dueAt` at the planner's target retrievability, minus the time of the last review) |
| `learned` | the learner knows it: its lesson was passed, or placement took it as known |
| `in-progress` | its lesson is open now, or was failed and not yet passed |
| `not-started` | anything else |

A record from before these states (which were `assumed`, `learned`, `ready`, `locked`) needs
nothing: states are worked out on replay, never stored.
