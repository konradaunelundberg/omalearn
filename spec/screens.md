# Screens, version 1

The runtime (`core/include/omalearn/runtime.h`) talks to front ends in JSON. Every call that
moves the learner on returns a **screen**: an object whose `kind` says what to show. Front ends
render the fields below and send back one of the **inputs** listed for that kind. Text fields are
Markdown, as in the course (`spec/course-format.md`). Times are days, as passed in.

Any screen may carry `issue` (text): the input could not be read (a choice not on the list, a
number in the wrong notation, a self-rating that is not one of the four, an "I don't know"
outside the diagnostic). Nothing was marked; show the same screen
again with the issue.

Screens inside a task carry `task`:

| field | type | |
|---|---|---|
| `kind` | `lesson` \| `review` \| `quiz` | |
| `topic`, `title` | text | lessons and reviews |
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

- `placement`: the first diagnostic (PLACE.5). Before enrolling it is the only task; beginning
  it enrols the learner. After that it is offered first while the diagnostic is owed or paused
  (PLACE.33), beside the other tasks. Beginning `{kind: "start"}`, the version-1 way in without
  placement, begins the diagnostic too: the method has no way into a course's lessons that skips
  it (PLACE.5), so `start` is only an old spelling of `placement`, never offered. It is accepted
  while version-1 front ends may send it; screens version 2 refuses it as a task not on the menu.
- `lesson`, `review`: `topic` (id), `topicTitle`, `minutes`; a remedial review has
  `remedial: true` (REM.13). A review is on one topic (REV.1): there are no contrast or mixed
  reviews.
- `quiz`: `minutes` (its time limit), `questions` (count); a retake has `retake: true`
  (QUIZ.27). Its topics are drawn when it begins (QUIZ.14); there is no practice quiz.

`title` is a ready-made label in English (or the topic's title, in the course language). Front
ends build their own label, in the learner's language, from `kind` and the parameters, and fall
back to `title` for a kind they do not know. The `task` on screens works the same way: `kind`
plus `title` (the topic's), `point`/`points` or `question`/`questions`.

Input: `begin(task)`. An empty list means nothing is to be done now.

### `placement-question`

`number` (from 1), `item`; for a selfrated item also `answer` (the model answer) and `rubric`
(list of text), as on `selfrate`. Inputs: `{answer}`, `{rating}` for a selfrated item (after showing
its model answer), `{dontKnow: true}` (PLACE.14), `{stop: true}` (pause: back to the menu, which
offers the test again; PLACE.33). No feedback.

### `placed`

`learned` (topics taken as known), `topics` (topics the course teaches), `ready`: list of
`{topic, title}` that can be learned next. `proceed()` goes to the menu.

### `lesson-intro`

`intro`, `points` (knowledge point titles). `proceed()`.

### `example`

`title`, `explanation`, `example` (optional): `{problem, steps: [{goal?, text}], answer}`.
`proceed()` goes to the question. Shown before each knowledge point's questions (LES.2), and
on request.

### `question`

A lesson or review question: `item`; lessons also `canShowExample`. Inputs:

- `{answer}`; a `confidence` sent with it, as version-1 front ends do, is accepted and ignored
  (LES.7: only right or wrong counts);
- `{dontKnow: true}` is not an answer here: it gets `issue` and the same screen, nothing marked
  (LES.9, REV.9: only the diagnostic has "I don't know", PLACE.14). Version-1 front ends that still
  offer the button keep loading and working; the learner then answers;
- `{showExample: true}` (lessons, when `canShowExample`): the knowledge point's `example`.

A selfrated item's answer is free text; the next screen is `selfrate`. Otherwise `feedback`.

### `selfrate`

`item`, `response` (the learner's text), `answer` (the model answer), `rubric` (list of text).
Input: `{rating}`, one of `again`, `hard`, `good`, `easy` (or 1-4). `again` counts as wrong.
In a quiz the next screen is the next question; otherwise `feedback`.

### `quiz-question`

`item`, and `task.deadline`. Input: `{answer}` as for `question`. There is no `showExample`, and
`{dontKnow: true}` is refused as on `question` (QUIZ.19): `issue`, the same question, nothing marked,
the clock still running (QUIZ.18). No feedback: the next screen is the next question or the
`summary`. An answer after the deadline ends the quiz;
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
solution, correct}`. `proceed()` goes to the menu.

## Other calls

- `status(now)`: `course {id, title, version, contentVersion}`, `enrolled`, `placing`,
  `xp {total, today}`, `tasks` (done), `learned`, `taught`, `due` (reviews due), `topics`: list
  of `{id, title, state, retrievability?, dueAt?}` (REP.9, REP.10), `state` as in [Topic
  states](#topic-states); `xp` sums every award (XP.22). `calibration`: `sure`, `unsure`,
  `guessing` each `{answers, wrong}`, and `sureWrongRate` (null before any `sure` answer);
  `prediction`: `{answers, logLoss, brier, bins: [{from, to, answers, predicted, correct}]}`,
  scores null before any answer. Both are read from the confidences and predictions of
  version-1 records only; the method neither asks for nor reports a confidence or a prediction
  (LES.7), so both go with screens version 2. Dropping them changes no loading: the reducer never
  reads a version-1 `confidence` or `predicted`.
- `graph()`: `topics` [{id, title, strand, module, level, state}], `links` [{from, to, weight}].
  `state` as in [Topic states](#topic-states).
- `active()`: the open task as an opaque object with `contentVersion`, or null. Front ends keep
  it in `active.json` and hand it to `resume(active, now)` after `replay`. The record alone
  rebuilds an unfinished lesson, review or quiz (LES.22, REV.22, QUIZ.18) at its last question;
  the saved task only adds where on screen it was, and one that does not fit the record (other
  course content, an older save, another task) is dropped. A paused diagnostic is not put back
  on the question it showed: that question counts as asked, and resuming a save on it shows the
  next question picked afresh (PLACE.33); without a save the menu offers the diagnostic again.

## Topic states

`status()` and `graph()` give every topic one `state`, the first that holds:

| state | when |
|---|---|
| `mastered` | the course assumes the topic (`masteryFloor`, GRAPH.33), or the learner knows it and its next review interval (REP.8) is at least 30 days |
| `learned` | the learner knows it: its lesson was passed, or placement took it as known |
| `in-progress` | its lesson is open now, or was failed and not yet passed |
| `not-started` | anything else |

A record from before these states (which were `assumed`, `learned`, `ready`, `locked`) needs
nothing: states are worked out on replay, never stored.
