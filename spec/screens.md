# Screens, version 2

The runtime (`core/include/omalearn/runtime.h`) talks to front ends in JSON. Every call that
moves the learner on returns a **screen**: an object whose `kind` says what to show. Front ends
render the fields below and send back one of the **inputs** listed for that kind. Text fields are
Markdown, as in the course (`spec/course-format.md`). Times are days, as passed in.

Any screen may carry `issue` (text): the input could not be read (a choice not on the list, a
number in the wrong notation, an "I don't know" outside the diagnostic). Nothing was marked;
show the same screen again with the issue.

Screens inside a task carry `task`:

| field | type | |
|---|---|---|
| `kind` | `lesson` \| `review` \| `quiz` | |
| `topic`, `title` | text | lessons and reviews |
| `point`, `points` | integer | lessons: knowledge point index (from 0) and count |
| `prerequisites` | list of `{topic, title}` | lessons: the topic's direct prerequisites as it lists them, then the current knowledge point's key prerequisites not listed yet (GRAPH.15); each opens in reference mode, learned or not (LES.27) |
| `question`, `questions`, `deadline` | integer, integer, day | quizzes: this question (from 1), how many, when time is up |
| `exam` | `midterm` \| `final` | a course exam, run as a quiz (QUIZ.42, QUIZ.43) |
| `practice` | `true` | a practice test, run as a quiz (QUIZ.49) |
| `course`, `courseTitle` | text | a review of another graph (REP.7): that course's id and title |

Version 2 differs from version 1 in: menu tasks carry `xp`; remedial lessons are marked; the
item has no `multiple` and may be `stepped`; reviews open their lesson for reference; `{dontKnow}`
is refused outside the diagnostic; the summary has the XP band and a quiz's score as a share;
`status` takes the learner's UTC offset and gives the daily goal, pace, completion, progress
and the league, and no longer reports confidence or predictions; `set` and `settle` are added
(the goal and leagues; added within version 2), and so are the courses of a package (`courses` in
`status`, `set` `{course}` and `{holistic}`, `promoted`), gravity marks (`set` `{gravity}`, `topics` and `gravity` in `courses`), test-prep mode and early reviews (`set` `{testPrep}`, `testPrep` in `courses`, `early` on reviews), course exams (`exam` tasks, `exam` on a quiz's `task`, `set` `{exams}`, `exams` in `courses`), practice tests (`practice` tasks, `practice` on a quiz's `task` and summary, `estimate` on the summary and in `status`), refreshers (`set` `{refresher}`, `refresher` on the placement task and its screens), the clean slate (`set` `{cleanSlate}`), reviews of other graphs (`course` on reviews and their `task`, `otherGraphs`,
`takeOtherEvents`, `graphs` in `status`) and the topics' `progress`; reference mode, a lesson's prerequisites, look-back and flags
(below; added within version 2); there is no `secondOpinion` call and no `start`
task; menu lessons and reviews carry no `minutes`. The front ends speak version 2 since I5.18. A
few old inputs are still read, as noted below.

## Calls

| call | input | returns |
|---|---|---|
| `begin(task)` | a task from the menu, as given | the task's first screen |
| `answer(input)` | an input listed for the current screen | the next screen |
| `proceed()` | nothing | the next screen (for screens that ask nothing) |
| `screen()` | nothing | the current screen |

A call that does not fit the screen (answering a screen that asks nothing, beginning a task
while one is open, a task not on the menu, an input a screen does not list) throws
`std::invalid_argument`. The inputs of [Looking aside](#looking-aside) are listed on more screens
than their kinds below say, the menu's included.

## Looking aside

Besides answering, the learner can look at teaching material beside the screen they are on. An
**aside** (`reference`, `look-back`, or a lesson's `example` asked for) carries the `task` of the
screen under it, if any; `proceed()` closes it and returns that screen as it was, a question
still open with its clock running. Opening, changing or closing an aside records nothing and
changes nothing (LES.9, LES.27, REV.10, CONT.44); it is not saved in `active()`, so a restart
shows the screen under it. On an aside, `answer` takes only the inputs below; `begin` throws.

- `{reference: "<topic id>"}`: the topic in reference mode (LES.27, G-LES.10), the
  [`reference`](#reference) screen. Listed on the menu and on every screen of a lesson, review or
  multistep (and their asides); not on the diagnostic's or a quiz's, where it throws (a
  diagnostic paused on the menu, PLACE.33, does not close it). It opens a topic that is
  learned (state `learned` or `mastered`, [Topic states](#topic-states)), and inside a lesson also
  any topic in `task.prerequisites`. Any other topic, or an id the course does not have, gets
  `issue` and the same screen.
- `{openLesson: true}` (reviews, and multisteps on the question's linked topic): the same as
  `{reference}` on the task's topic (REV.10, CONT.44), whatever its state.
- `{showExample: true}` (lessons, when `canShowExample`): the current knowledge point's
  `example` as an aside (LES.9).
- `{lookBack: true}` (every lesson screen but its summary): the [`look-back`](#look-back) screen
  (LES.9).
- `{flag: {item, text}}` (every lesson screen but its summary, and asides over one): a flag on
  content (LES.28, G-LES.11), recorded as a `flag` event (spec/record-format.md) and nothing
  else. `item` is the `id` of one entry of the screen's `flags`; `text`, the learner's words, is
  not empty. Returns the same screen; an `item` not on the screen or an empty `text` gets
  `issue` and records nothing.

Every lesson screen but the summary, and every aside over one, carries `flags`: the content on
it a flag can name, each `{id, about, title?}`. `about` is `intro`, `example`, `question` or
`solution`; `title` is a worked example's knowledge point title. Ids: `<topic>:intro`,
`<topic>:example:<point id>`, `<topic>:question:<item id>`, `<topic>:solution:<item id>`.
`lesson-intro` has the introduction, `example` its worked example, `question` the question,
`feedback` the question and its solution, and `reference` and `look-back` everything they show.

## Item

Questions show an `item`:

| field | type | |
|---|---|---|
| `id` | text | the item's id in the course |
| `kind` | `choice` \| `select` \| `text` \| `number` \| `expression` \| `stepped` | never `selfrated`: such items are not served (CONT.38) |
| `prompt` | text | a select one marks its blanks `[[1]]` to `[[n]]`, where each drop-down goes, in text or inside TeX math (an equation, a system, a matrix entry) |
| `options` | list of text | choice: in the order shown, one fixed order per item (CONT.25) |
| `blanks` | list of `{options}` | select: each blank's options (text, so words or mathematics, CONT.42), in the order shown (CONT.25) |
| `decimalMark` | `.` \| `,` | number: the course language's notation |
| `unit` | text | number, if the item has one |

A choice has one right option (CONT.24): there is no `multiple`. An expression is shown like
text.

A **stepped** item (CONT.27) is shown part by part. Besides `id`, `kind` and `prompt` (the
question as a whole) it has `part` (the index, from 0, of the part to answer now) and `parts`:
the parts shown so far, in order, each with `kind`, `prompt` and the fields above for its kind.
The parts before `part` also have `response` (the answer given, as text). The next part is shown
only after a right answer to the one before; a wrong answer to any part, or a right answer to the
last, ends the question, and only then does each answered part also carry `correct`, on
`feedback`; on `quiz-question` and `placement-question` no part ever carries `correct` (QUIZ.20,
PLACE.2, CONT.27), and a quiz's `summary` gives the whole question's. Until it
ends the question is open: the screen is the same kind again, with the next part, nothing is
recorded, and the whole question counts once, as right only if every part was (CONT.27).

An **answer** is, by the kind of the item, or of the current part of a stepped one: choice, an
integer index into `options` as shown; select, a list with one index per blank, into that
blank's `options` as shown; text and expression, a string; number, a string in the
course's notation (or a JSON number). A version-1 list of indices is read as before.

## Kinds

### `menu`

`tasks`: list, best first. Each task has `kind` and `title`, and by kind:

- `placement`: the first diagnostic (PLACE.5). Before enrolling it is the only task; beginning
  it enrols the learner. After that it is offered first while the diagnostic is owed or paused
  (PLACE.33), beside the other tasks. A refresher the learner asked for (`set` `{refresher}`,
  PLACE.36) is offered the same way, with `refresher: true` and the title `Refresher`, until it
  ends; it holds back no lesson (SEL.5). Beginning `{kind: "start"}`, the version-1 way in without
  placement, throws like any task not on the menu: the method has no way into a course's lessons
  that skips the diagnostic (PLACE.5).
- `lesson`, `review`: `topic` (id), `topicTitle`, `xp` (the nominal XP: XP.4 to XP.6). A
  remedial review (REM.13) or remedial lesson (REM.17) has `remedial: true`; an early review, on a
  topic not yet due, offered while test-prep mode is on (SEL.30, REV.3), has `early: true`. Both
  run as any review (REV.4) and are worth the same XP (XP.6). A review is on one
  topic (REV.1): there are no contrast or mixed reviews. There is no `minutes` estimate: the
  effort shown is the XP. A review of a topic of another of the learner's graphs (REP.7, SEL.8;
  see `otherGraphs` below) also has `course` (that course's id) and `courseTitle`; `topic` and
  `topicTitle` are of that course. It runs in its own graph: its screens are that course's, their
  `task` carries the same `course` and `courseTitle`, and what it records goes to that course's
  record (`takeOtherEvents`). Its pass or failure credits and clears only that graph; its
  `started` and `finished` take it off this menu (SEL.22) and the finished one counts as a review
  in this course's review stretch (SEL.19). When its summary is left, the screen is this course's
  menu again.
- `quiz`: `minutes` (its time limit), `questions` (count), `xp` (nominal, XP.7); a retake has
  `retake: true` (QUIZ.27). Its topics are drawn when it begins (QUIZ.14); there is no practice
  quiz.
- `exam`: a course exam of the course the learner is in (QUIZ.40, QUIZ.41): `exam` (`midterm` or
  `final`), `minutes` (its time limit, QUIZ.42), `questions` (count: one per module of the course
  holding a topic eligible now, never fewer than a quiz would have), `xp` (nominal, XP.7),
  `startable` (boolean: now is inside its start window, or it has none, QUIZ.43) and `window`
  (`{from, until}`, days, or null). A retake has `retake: true` (QUIZ.45). It never shows its
  topics; they are drawn when it begins. It waits on the menu until begun and the menu is never
  reduced to it (QUIZ.43). Beginning it outside its window throws; begun, it runs as a quiz: its
  screens are `quiz-question` and a quiz `summary`, its `task` has `kind: "quiz"` and `exam`.
  Begin with `{kind: "exam", exam?, retake?}`; without `exam` or `retake`, the first exam on the
  menu.
- `practice`: the practice test of the course the learner is in, when the course has one
  (QUIZ.47) and it is due (QUIZ.48): `title` ("Practice test"), `questions` (count: the course's
  full number, or one per topic it may ask now when fewer, QUIZ.49), `minutes` (its time limit,
  scaled by the same share, QUIZ.49) and `xp` (nominal, XP.7). It never shows its topics; they
  are drawn when it begins. It waits on the menu until begun, the menu is never reduced to it,
  and it is not shown while it has no topic to ask. Begun with `{kind: "practice"}`, it runs as a
  quiz: its screens are `quiz-question` and a quiz `summary`, its `task` has `kind: "quiz"` and
  `practice: true`. Only one assessment is in progress at a time (QUIZ.51).
- `multistep`: `id`, `questions` (count), `xp` (nominal, as a quiz's: CONT.47, XP.7),
  `required` (boolean, CONT.49), and `answered` (count) once it is under way (CONT.44). At most
  one is on the menu, and it stays until it is finished (CONT.43); it is an added task that
  takes the place of no lesson or review (SEL.26). Beginning it shows `multistep-context`, or,
  when it is under way, where it stopped. `title` is the multistep's, in the course language.

`title` is a ready-made label in English (or the topic's title, in the course language). Front
ends build their own label, in the learner's language, from `kind` and the parameters, and fall
back to `title` for a kind they do not know. The `task` on screens works the same way: `kind`
plus `title` (the topic's), `point`/`points` or `question`/`questions`. A multistep's `task` has
`id`, `title` (the multistep's), `required`, `question` (from 1) and `questions`.

Input: `begin(task)`, or `{reference}` ([Looking aside](#looking-aside)) for a learned topic.
An empty list means nothing is to be done now.

### `multistep-context`

A multistep begun (CONT.44): `title`, `context` (Markdown, the shared situation). `proceed()`
goes to its first question.

### `placement-question`

`number` (from 1), `item`. Inputs: `{answer}`, `{dontKnow: true}` (PLACE.14), `{stop: true}`
(pause: back to the menu, which offers the test again; PLACE.33). No feedback. A stepped item's
next part is the same question: `number` stays. `refresher: true` in a refresher (PLACE.36).

### `placed`

`learned` (topics taken as known), `topics` (topics the course teaches), `progress` (the placement
as course progress, 0 to 1, as in `status`: PLACE.39, XP.27; the share of answers right is not
given), `ready`: list of `{topic, title}` that can be learned next, and `promoted` as on
`summary`. `refresher: true` after a refresher, whose end may also have taken credit back
(PLACE.37). `proceed()` goes to the menu.

### `lesson-intro`

`intro`, `points` (knowledge point titles). `proceed()`.

### `example`

`title`, `explanation`, `example` (optional): `{problem, steps: [{goal?, text}], answer}`.
`proceed()` goes to the question. Shown before each knowledge point's questions (LES.2), and
on request as an aside, when `proceed()` goes back to the same question.

### `question`

A lesson, review or multistep question: `item`; lessons also `canShowExample`; multisteps also
`context` (shown beside every question, CONT.44). Inputs:

- `{answer}`; a `confidence` sent with it, as version-1 front ends did, is ignored (LES.7: only
  right or wrong counts);
- `{showExample: true}` (lessons, when `canShowExample`): the knowledge point's `example` as an
  aside, a look back at it (LES.9);
- `{openLesson: true}`, `{reference}`, `{lookBack}`, `{flag}`: see
  [Looking aside](#looking-aside);
- `{dontKnow: true}` is not an answer here: it gets `issue` and the same screen, nothing marked
  (LES.9, REV.9: only the diagnostic has "I don't know", PLACE.14).

The next screen is `feedback`, or the same question with a stepped item's next part.

### `reference`

A topic's lesson for reading only (LES.27): `topic` (id), `title` (the topic's), `intro`,
`points`: list of `{title, explanation, example?}`, `example` as on `example`. No question of the
topic is shown. An aside: `proceed()` goes back to the screen under it.

### `look-back`

Inside a lesson, everything earlier in the attempt (LES.9): `intro`, `points` as on `reference`
for the knowledge points from the first to the one on screen, and `answered`: the questions of
this attempt answered so far, in order, each `{prompt, response, correct, expected, solution,
misconception?}` as a quiz summary's. An aside: `proceed()` goes back to the screen under it.

### `selfrate`

No longer sent: no self-rated item is served in any task (CONT.38), so nothing asks for a
rating, and no screen shows a model answer before a quiz ends.

### `quiz-question`

`item`, and `task.deadline`. Input: `{answer}` as for `question`. There is no `showExample` or
`openLesson`, and `{dontKnow: true}` is refused as on `question` (QUIZ.19): `issue`, the same
question, nothing marked, the clock still running (QUIZ.18). No feedback: the next screen is the
next question (or part) or the `summary`. An answer after the deadline ends the quiz, whatever it
is; the questions not answered count as wrong. So a front end whose clock reaches
`task.deadline` sends `{answer: ""}` to end it.

### `feedback`

Shown after every lesson, review and multistep answer:

| field | type | |
|---|---|---|
| `item` | item | a stepped one with the parts answered, each with `correct` |
| `correct` | boolean | as it will count |
| `response` | text | the learner's answer as text; a stepped one's parts joined with `; ` |
| `expected` | text | the correct answer, in the course's notation; a stepped one's parts joined with `; ` |
| `solution` | text | the full solution (CONT.18); empty for a format-1 item without one (CONT.37) |
| `misconception` | text | only for a wrong answer that matches a note: the note, shown beside the solution (CONT.41); a select one's notes, one per wrong blank that has one, in blank order, joined by a blank line |

A response is `; `-joined for a select question too (one option per blank). The answer counted
when it was given. The screen stays, however long, until the learner goes on with `proceed()`:
nothing moves on by itself (LES.8, REV.11). There is no `{keep}` input, and no `selfRating`,
`rating`, `secondOpinion` or `canKeep` (CONT.38).

### `summary`

`passed` (boolean), `xp` (integer, the award), `band` (`bonus`, `full`, `most`, `little`, `zero`
or `penalty`, XP.10) and `blownOff` (boolean: the task was blown off,
XP.14, XP.17). Quizzes also: `right` (count of right answers), `score` (the share right, 0 to
1, QUIZ.21), `timeUp` (boolean), `questions`: list of `{topic, prompt, response, expected,
solution, correct, misconception?}` (`misconception` as on `feedback`: the notes come with the
solutions at the end, CONT.41, QUIZ.20); a quiz is `passed` when its score is at least 80% (QUIZ.24),
a course exam at 90% (QUIZ.44). A practice test has no pass or fail (QUIZ.50): its summary has
`practice: true`, `passed: true`, and `estimate`, the course's latest estimated score (the score
table's value for the number right scaled to the course's full number, QUIZ.50), or null when the
course has lost its practice test; its `band` is read as passed at 80% (XP.10).
Multisteps have `right`, `score` and `questions` as a quiz has, and `required`; one is `passed`
at 80% too (CONT.46). An optional multistep is done either way; a required one not passed comes
back later as a fresh run (CONT.52). `promoted` `{id, title}`, only when the task finished the
course and the learner was promoted into the next one (GRAPH.37): the course they are in now.
`proceed()` goes to the menu.

## Other calls

- `status(now, utcOffset, others)`: `utcOffset` is the learner's local time minus UTC, in days
  (0 if not given); it says where their local days begin (XP.22). `others` (optional) lists the
  other members of the learner's league as `{name, weekXp}` (see `spec/record-format.md`, "The
  other members of a league"); without it the learner is alone in their league.
  `replay(lines, now, utcOffset)` returns the same, without others. Fields: `course {id, title,
  version, contentVersion}` (the package's), `courses` (below), `enrolled`, `placing` (a diagnostic on the course is owed or unfinished, a refresher included), `xp {total, today, goal, goalMet}` (`total`
  sums every award; `today` is the local day's; `goal` the daily goal, 40 until the learner sets
  one; `goalMet` whether `today` reaches it: XP.22, XP.24), `league` (below), `pace` (XP per
  weekday, XP.25); the XP, goal, pace and league are the learner's, read from this record and
  every record given to `otherGraphs` (XP.35, `spec/record-format.md`),
  `completion` (the local day number, counted from 1970-01-01, the course should be done on at
  that pace, or null without an estimate, the required multisteps not passed counted in: XP.26),
  `progress` (the share of the course's topics learned and required multisteps passed, 0 to 1:
  XP.27), `estimate` (only when the course has a practice test, QUIZ.47: the latest practice
  test's estimated score, or null before the first; a front end shows it in place of `progress`,
  and "no estimate yet" for null, QUIZ.50), `complete` (every course topic learned and every required multistep passed: GRAPH.37,
  CONT.49), `multisteps`: list of `{id, title, required, state, runs}` in course order, `state`
  one of `waiting`, `offered` (on the menu), `done` (an optional one finished) and `passed` (a
  required one), `runs` the runs finished; `tasks` (done), `learned`, `taught`, `due` (reviews due), `topics`:
  list of `{id, title, state, retrievability?, dueAt?, progress?}` (REP.9, REP.10), `state` as in [Topic
  states](#topic-states), `progress` the knowledge profile's shading of a learned topic, 0 to 1
  (REP.27: from its repetitions; a topic of the mastery floor 1; none for a topic not learned).
  `graphs` lists the learner's other graphs (`otherGraphs`) by id, each `{id, title, due,
  missing}`: `due` its topics due now, `missing` that it is skipped, its pack gone or no longer
  fitting its record (G-REP.11; its `title` is then the id); front ends show the learner which
  graphs are skipped. Version 1 also gave `calibration` and `prediction`, read from the
  confidences and predictions of version-1 records; the method neither asks for nor reports
  either (LES.7), so version 2 drops them. A version-1 record still loads: its `confidence` and
  `predicted` are never read.

  `league` is `{takingPart, tier}` (XP.29, XP.30), and while the learner takes part also
  `weekXp` (theirs this local week, XP.31) and `leaderboard`: every member of their league,
  highest week XP first, each `{weekXp, rank}` with `you: true` on the learner's line and `name`
  on another member's when given (rank: 1 plus the members with more week XP). An opted-out
  learner has no leaderboard and keeps their tier (XP.29).

  `courses` lists the package's courses, the first first (spec/course-format.md, "Courses of a
  package"); a one-course package lists one. Each is `{id, title, enrolled, promotionOnly,
  holisticAllowed, holistic, testPrep, complete, topics, gravity, exams, next?}`: `enrolled` marks the course the
  learner is in (none before enrolling), `promotionOnly` that it cannot be chosen (GRAPH.38),
  `holisticAllowed` and `holistic` its holistic mode (GRAPH.40), `testPrep` its test-prep mode
  (SEL.29), `complete` that every topic of it
  is learned (GRAPH.37), `topics` the ids of its own topics as listed (the ones a gravity mark may
  go on), `gravity` the ids of its marked topics in the order marked, kept while the learner is in
  another course (SEL.27), `exams` its course exams: `{final, midterms, window, reviewPeriod,
  finalPassed}`, the final exam switch, the midterm markers (course progress values, ascending),
  the start window (`{from, until}` or null; QUIZ.39, QUIZ.43), whether its review period runs
  (SEL.31: no lessons, reviews only, the learner kept in the course) and whether its final was
  passed (QUIZ.46). `next` the id of its next course. `placing`, `learned`, `taught`, `due`,
  `progress` and `completion` are of the course the learner is in; `topics` lists every topic
  of the graph.
- `set(input, now, utcOffset)`: a setting. `{goal: n}` sets the daily goal (XP.24); `{leagues:
  false}` opts out of leagues and `{leagues: true}` back in (XP.29). `{course: id}` puts the
  learner in that course of the package (GRAPH.38), enrolling first if they have not; an open
  diagnostic is paused and offered again when they come back (PLACE.33), and a course with no
  topic of it learned owes its first diagnostic (PLACE.5). A complete course with a next course
  promotes at once (GRAPH.37). `{holistic: true|false}` switches holistic mode of the course the
  learner is in (GRAPH.40). `{gravity: {topic, on}}` puts a gravity mark on a topic of the course
  the learner is in (`on` true) or takes it off (false), also while a task is open (SEL.27); the
  menu shown next pulls by it (SEL.28). `{testPrep: {course, on}}` switches test-prep mode of a
  course (its id) on or off (SEL.29): any course the learner could choose with `{course}`, or the
  one they are in. While it is on for the course they are in, they are not promoted from it and
  free review places take early reviews (SEL.30); switching it off there promotes at once when the
  course is complete and names a next course (GRAPH.37). `{exams: {course, final?, midterms?,
  window?}}` changes a course's exam settings (QUIZ.39, QUIZ.43), for the learner or a parent or
  teacher directing their work, any course of the package: `final` true or false; `midterms` a
  list of markers above 0 and below 1, or a whole number N from 0 to 99 for N evenly spaced ones;
  `window` `{from, until}` (days, both included) or null for none. What is left out stays. A
  marker the course's progress has reached already gives no midterm (QUIZ.40); switching the
  final on for a complete course starts its review period, and off ends it, promoting when the
  course names a next course (QUIZ.46, GRAPH.37). `{refresher: true}` asks for a refresher on
  the course the learner is in (PLACE.36), for instance after a long break: a diagnostic over the
  course and its foundations, learned topics included, whose end averages each topic's
  repetitions with its new evidence and can lower or remove credit as well as add it (PLACE.37).
  It is put on the menu at once (paused, `placing` true) and begun from there. `{cleanSlate:
  true}` wipes the graph of the course the learner is in (PLACE.38, G-PLACE.20): every topic
  becomes unlearned with no schedule (the mastery floor stays, GRAPH.33), and its remediation,
  any task under way (the open lesson, review, quiz or multistep is dropped, as is the open task
  in `active.json`), any diagnostic under way and the stored diagnostic answers go with them;
  XP, the question history, flags and the settings stay, and so do the learner's other graphs.
  A first diagnostic is then owed (PLACE.5): `placing` is true and it is on the menu. The
  confirmation is the front end's to ask before it calls. Returns `status`.
  Refused with `issue` and nothing recorded: a goal
  that is not a whole number of XP, 1 or more; a promotion-only course; a course while a lesson,
  review or quiz is open; holistic mode on in a course marked not to have it; a gravity mark on a
  topic that is not one of the course's own, or a sixth on the course (SEL.27); test-prep mode for
  a promotion-only course the learner is not in (GRAPH.38); a midterm marker not above 0 and below
  1, or a window that ends before it begins; a refresher while a lesson, review or quiz is open,
  or while a diagnostic is owed or open on the course; a clean slate while a review of another
  graph is open. Setting what
  already holds records nothing. Throws before enrolling (except `{course}`), for a course id
  the package does not have, a topic id the course does not have, and for any other input
  (`{cleanSlate}` other than `true` included).
- `settle(others, now, utcOffset)`: settles the league of the learner's last local week (the one
  before the week of `now`; XP.32) with `others`, the other members it held as their weeks ended
  (`[{name, weekXp}]`). Returns `status`, with `issue` when the learner is opted out (XP.30) or
  that week is settled already. With no others the league of one settles with no move and
  nothing is recorded. Front ends call it only when they have the members (none does yet).
- `graph()`: `topics` [{id, title, strand, module, level, state, progress?}], `links` [{from, to,
  weight}]. `state` as in [Topic states](#topic-states); `progress` as in `status`.
- `otherGraphs(graphs)`: the learner's other graphs (REP.7): the other courses they have a record
  in, as `[{course, pack, record}]`: `course` the id, `pack` the built pack (`buildPack`) or null
  when the front end no longer has it, `record` that course's record lines. Called before
  `replay`, and again whenever those records or packs change outside this runtime (it throws
  while a review of another graph is open). The due reviews of those graphs are offered on this
  menu (SEL.8); a graph whose pack is null, of another course, or does not load its record is
  skipped until it is back (G-REP.11). This course's own id, and a second entry with the same
  id, are ignored. Throws for anything but a list of objects with a text `course`. While a
  review of another graph is open, the inputs of Looking aside (`openLesson`, `reference`) are
  that graph's: they read its topics, and their screens carry the review's `task` with its
  `course` (REV.10, LES.27). A review takes no `flag` (LES.28), so nothing aside reaches either
  record.
- `takeOtherEvents()`: the lines for the other graphs' records since the last call, as
  `{course id: [line, ...]}`. Front ends append them to those records, as they append
  `takeEvents()` to this one. Only reviews begun from this menu write there.
- `active()`: the open task as an opaque object with `contentVersion`, or null. Front ends keep
  it in `active.json` and hand it to `resume(active, now)` after `replay`. The record alone
  rebuilds an unfinished lesson, review, quiz or multistep (LES.22, REV.22, QUIZ.18, CONT.44) at
  its last question;
  the saved task only adds where on screen it was, and one that does not fit the record (other
  course content, an older save, another task, an item no longer served) is dropped. A stepped
  question part-way through is kept by the save; without one it starts again from its first
  part, nothing of it having been recorded. A paused diagnostic is not put back on the question
  it showed: that question counts as asked, and resuming a save on it shows the next question
  picked afresh (PLACE.33); without a save the menu offers the diagnostic again. When the
  record's open question is one no longer served (CONT.38), its knowledge point asks a served one
  instead, and an answer to one is followed by the next question rather than its feedback.
  While a review of another graph begun here is open (or its summary shown), `active()` is
  `{contentVersion, format, course, task}`, `task` being that graph's own `active()`; resuming it
  needs that graph in `otherGraphs` with what was written to its record. Without the save, that
  graph's record (its `started` with `from`) puts the review back here.

## Topic states

`status()` and `graph()` give every topic one `state`, the first that holds:

| state | when |
|---|---|
| `mastered` | the course assumes the topic (`masteryFloor`, GRAPH.33), or the learner knows it and its `progress` is 1 (`reps` 5 or more: full mastery, REP.27) |
| `learned` | the learner knows it: its lesson was passed, or placement took it as known |
| `in-progress` | its lesson is open now, or was failed and not yet passed |
| `not-started` | anything else |

A record from before these states (which were `assumed`, `learned`, `ready`, `locked`) needs
nothing: states are worked out on replay, never stored.
