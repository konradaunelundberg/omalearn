# Record format, version 2

A learner's **record** is everything they did in one course, as JSON Lines: one JSON object per
line, UTF-8, appended in order and never rewritten. The learner's state is rebuilt by replaying
it (`Runtime::replay`), so the record is the only thing a front end must keep. The open task
lives beside it in `active.json` (see `spec/screens.md`), which may be lost at no cost but the
task in progress.

The runtime produces the lines (`Runtime::takeEvents`); front ends append them as given.

Version 2 is the record of the teaching method in `spec/method/`; it is read into the learner
reducer (`omalearn/profile.h`) by `omalearn/record.h`, which also reads version 1 (below). The
runtime writes version 2 and replays both versions this way.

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

A package with several courses over one graph (spec/course-format.md, "Courses of a package") has
one pack, one record and one open task, under the package's id, its first course's: the learner
has one profile across its courses (GRAPH.2), and the record says which course they are in.

Separate packages are separate graphs: each keeps its own record and shares nothing with the
others (REP.7). The course being studied is still offered the due reviews of the learner's other
graphs: front ends hand the runtime every other `study/<course-id>/record.jsonl` they keep, with
that course's pack from `courses/` or null when it is gone (`otherGraphs`, `spec/screens.md`).
Such a review is written to its own course's record (`takeOtherEvents`), never to the record of
the course it was begun from, and the open task of the course it was begun from holds it.

XP, the daily goal and the league are the learner's, not a graph's (XP.35). So besides its own
record the runtime reads every record in `otherGraphs`, a skipped one too (G-REP.11; this needs
no pack), for the `xp` of each `finished` (the total, the local day's XP, pace and week XP) and for
the `goal`, `leagues` and `league-settled` events. Those three are taken from all the records
together in order of `at` (this record's first at equal times): the latest `goal` and the latest
`leagues` hold, and each week is settled by the first `league-settled` for it in any record.
New events are written, as before, to the record of the course being studied. The quiz clocks
(XP.23) still count only this record's awards. With no other records, as for every record made
before, nothing changes.

## Header

Line 1 is `{"record":"omalearn","version":2}` (version 1 records keep `"version":1`). A reader
refuses a record without it, or with a `version` higher than its own. A version-1 record that the
runtime goes on with gets a second header, `{"record":"omalearn","version":2}`, before its first
new event; the lines after a header are of the version it names. A later header never names a
lower version than the one before it. Within a version, fields
and event types are only added, never changed; readers ignore fields and event types they do
not know, and give a field missing from an event its default. A change that old readers would
get wrong is a new version. Version 2 stays open for such added optional fields until the
method's later parts are all in (no version 3 per addition).

## Events (version 2)

Every event has `type` and `at` (the time, in days, as given to the runtime). Topics and items
are named by their ids in the course. A question's identity in the question history (LES.26) is
`<topic id>/<item id>`.

The record holds what the learner did and what they were offered; everything the method works
out from it is derived on replay and not stored: schedules and when each topic's current
schedule began (REP.5; the 24 hours of QUIZ.10 read it), diagnostic balances, placed and
conditional marks (PLACE.21), accuracies, waiting lessons and remedial reviews, quiz counters,
the time per question, penalty runs, and each task's pass or fail, reach and q (REP.12). So is
the multistep clock and which multistep is on the menu (CONT.35, CONT.43, CONT.51): replay adds
it at the same events.

### `enrolled`

The first event. `course` (course id), `contentVersion` (of the pack at the time), `seed`
(number: all of the learner's randomness follows from it). A learner who has learned nothing in
the course owes a first diagnostic (PLACE.5). Replaying into a course with another id fails. The
learner starts in the package's first course.

### `menu`

`tasks`: the menu as offered, written when the menu worked out as the learner asks for it differs
from the last menu replay already lays out (SEL.22, SEL.26). Replay works the menu out again at
`at`, so a replayed menu does not depend on when front ends asked for it. Replay also lays the
menu out again at every event that ends a task (such as `finished`), so a change made by that event
is not written again; a `menu` event marks a change made otherwise, as by time alone (a review come
due, a wait of SEL.7 over). Writing one where none was needed changes nothing on replay. `tasks` is
for reading. A review of another graph (REP.7) is listed with its `course`, as on the menu screen.

### `started`

A task begins. `task` (`lesson`, `review`, `quiz` or `multistep`); `topic` for a lesson or review;
`multistep` (its id) for a multistep, written once, when the multistep on the menu is begun
(CONT.44); one resumed after a restart is not started again;
`remedial` (boolean, reviews; for reading); `early` (true on an early review, SEL.30, REV.3;
for reading, absent otherwise); `from` (a course id) on a review begun from another
graph's menu (REP.7): replaying that course's record with this one puts the open review back
there, and its `started` and `finished` take it off that course's menu (SEL.22, SEL.19); this
record's own replay ignores it; for a quiz `retake` (boolean) and `seed` (number: it
draws the quiz's topics, QUIZ.14, QUIZ.27). A course exam is a `quiz` with `exam` (`midterm` or
`final`) of the course the learner is in: `retake` is its retake (QUIZ.45) and `seed` draws its
topics (QUIZ.42); its `asked` and `answered` events are a quiz's (QUIZ.51). A practice test is a
`quiz` with `practice: true` of the course the learner is in: `seed` draws its topics (QUIZ.49),
and its time limit and estimated score come from the course's `practiceTest` in the pack
(QUIZ.47, QUIZ.50), which is why no estimate is recorded; readers from before it read one as a
quiz. One refused (none
due, outside its start window, another assessment open, a course without a practice test) changes nothing. With the `asked` and `answered` events after it, a
task that has no `finished` yet is rebuilt on replay, ready to resume (LES.22, REV.22, QUIZ.18,
QUIZ.23); a later `started` replaces an unfinished lesson or review.

### `asked`

A question is shown. `task` (`lesson`, `review`, `quiz`, `diagnostic`, `multistep`), `topic`,
`item`. These are the question history (LES.26), except a multistep's: its questions are its own
(CONT.30), and its `asked` events carry `multistep` (its id), `topic` (the question's linked topic)
and `item` (the question's id within the multistep), and are not in the history. A diagnostic question shown and paused unanswered stays in the
history and is not reopened: the resumed diagnostic picks again (PLACE.33). Records written before
diagnostic questions had `asked` events still count each answered one through `placement-answered`.
An `asked` event earns no XP: a diagnostic's award counts its `placement-answered` events (XP.8).

### `answered`

A question in a lesson, review, quiz or multistep is answered. `task`, `topic`, `item`, `correct`,
`seconds` (from showing the question; XP.13), `response` (text), and for a wrong answer that
matched a note, `misconception` (the note shown, CONT.41; for reading, and for showing it again
after a restart; one in a version-1 record is not read). A lesson's or review's answers
go to its open task; a quiz's to the open quiz (QUIZ.19); a multistep's (with `multistep`, its
id) to the multistep under way, and its last answer ends it: replay applies its answers then
(CONT.45-47, CONT.52).

### `finished`

A task ended. `xp` (the award), `nominal` (XP.4), `band` (`bonus`, `full`, `most`, `little`,
`zero`, `penalty`; XP.10) and `blownOff` (boolean; XP.17), and `outcome`:

- lesson: `{kind: "lesson", topic, passed, reach}` (reach: LES.19, 0 when passed);
- review: `{kind: "review", topic, passed, remedial?, early?}` (`early`: an early review, REV.3);
- quiz: `{kind: "quiz", answers: [{topic, correct}], retake?, exam?, practice?, timeUp}` (`exam`: a course
  exam, `midterm` or `final`; `practice: true`: a practice test);
- multistep: `{kind: "multistep", multistep, passed, right, questions, required, answers: [{topic, item, correct}]}`.

All of these are for reading: replay decides the lesson or review from its `answered` events
(LES.11-19, REV.13-19) and its award by XP.3, and ends a quiz itself, at its last answer or at
its time limit (QUIZ.22, QUIZ.23), and a multistep at its last answer.

### `diagnostic-started`

A diagnostic begins (PLACE.4, PLACE.5). `kind`: `first`, `refresher` (PLACE.36) or
`supplemental` (PLACE.31); missing, it is `first`, or `supplemental` when an earlier record wrote
`supplemental: true`. The owed first diagnostic starts when the learner begins it; a refresher
when the learner asks for one (written then, so it waits paused on the menu until begun), and
only while no diagnostic is owed or open on the course; it ends by PLACE.37, from the `reps` the
topics hold at its end. A supplemental start is not run yet and changes nothing. `reassess` (boolean): the diagnostic re-assesses suspect answers (PLACE.35); missing, as
in records written before re-assessment, it runs without, as it did then. A paused diagnostic
(PLACE.33) is rebuilt from it and the answers after it.

### `clean-slate`

The learner wiped the graph (PLACE.38, G-PLACE.20); its `at` is the graph's clean-slate time,
kept by this record since a record is a graph's. On replay every topic of the graph becomes
unlearned with no schedule (the mastery floor stays, GRAPH.33), and its remediation, the task
under way, any diagnostic under way and the stored diagnostic answers are dropped; XP, the
question history, flags and the settings stay. A first diagnostic is owed again (PLACE.5) and
starts with its own `diagnostic-started`. Answers after it belong to the next task only.
Records written before it have none and load as before.

### `placement-answered`

A diagnostic question is answered. `topic`, `item`, `response` (`correct` or `incorrect`),
`seconds` (PLACE.16) and `dontKnow` (boolean: "I don't know", PLACE.14, with `response`
`incorrect`). The question is also in the question history (LES.26). `replaces` (boolean, for
reading) marks the re-assessment's answer, which replaces the topic's earlier answer (PLACE.35);
replay works it out by the same rule: an answer on the topic of a pending re-assessment replaces
the earlier one, and the balances come from the answers that stand.

### `placed`

The diagnostic ended (PLACE.12). For reading: replay ends it by the same rule.

### `goal`

The learner (or a parent or teacher at their screen) set the daily goal: `goal`, a whole number
of XP, 1 or more (XP.24). It holds from then on; one that is not is ignored. A record without
any has the goal 40.

### `leagues`

The learner opted out of leagues or back in: `takingPart` (boolean; XP.29). A record without
any takes part. The tier is kept either way.

### `league-settled`

The league of a finished week settled (XP.32): `week` (the local day number, from 1970-01-01,
of its Monday), `weekXp` (the learner's, as settled: it fixes the local week as the learner's
time zone had it then), `others` (list of the other members' week XP) and `tier` (the
learner's new tier, for reading). Replay moves the tier by XP.32 from the tier before it, `weekXp`
and `others`, once per week and in order; an event for a week not after the last one settled,
or while the learner is opted out (XP.30), changes nothing. A record without any is in tier 1.

These three events change no award and no teaching decision (XP.24, XP.33).

### `course`

The learner chose a course of the package to be in: `course` (its id; GRAPH.38). A promotion-only
course is refused: the event changes nothing, as it does while a lesson, review or quiz is open.
The course left keeps its first diagnostic, owed or paused, for when the learner comes back
(PLACE.33). A course entered for the first time owes its first diagnostic when the learner has
learned no topic of it (PLACE.5). If the course chosen is complete and names a next course, the
learner is promoted at once (GRAPH.37).

Promotion is not recorded: replay derives it after each event, from what the learner has learned
(GRAPH.37). A record without any `course` event is in the first course, as before.

### `holistic`

The learner switched holistic mode of a course on or off: `course` (its id), `on` (boolean;
GRAPH.40). Each course has its own; a record without any has it off everywhere. Switching it on in
a course marked not to have it changes nothing. Switching it on in the course the learner is in,
after that course's first diagnostic, runs the check of PLACE.31.

### `gravity`

The learner put a gravity mark on a topic of a course, or took it off (SEL.27): `course` (its id),
`topic` (the topic's id) and `on` (boolean). Each course keeps its own marks, in the order they
were put on, across moves to other courses; only the enrolled course's marks pull lessons
(SEL.28). A mark on a topic that is not one of the course's own, or a sixth mark on a course, is
refused: the event changes nothing, as does one that marks what is marked already or takes off
what is not. A record without any has no marks. Version-1 records have none, and readers from
before it skip it as an event type they do not know.

### `test-prep`

The learner switched test-prep mode of a course on or off (SEL.29): `course` (its id) and `on`
(boolean). Each course has its own, off until switched on; a record without any has it off
everywhere. It may be switched for any course the learner could choose (GRAPH.38) or the one
they are in; for a promotion-only course they are not in, the event changes nothing. While it is
on for the enrolled course, no promotion happens (GRAPH.37) and the menu offers early reviews
(SEL.30); switching it off there promotes at once when the course is complete and names a next
course. Version-1 records have none, and readers from before it skip it as an event type they do
not know.

### `exams`

A course's exam settings changed (QUIZ.39, QUIZ.43): `course` (its id), `final` (boolean, the
final exam switch), `midterms` (the midterm markers, course progress values above 0 and below 1,
ascending) and `window` (`{from, until}` in days, or null): the whole settings as they are from
then on. Each course has its own; a record without any has every final off and no markers. A
marker the course's progress has reached already when it is set gives no midterm (QUIZ.40).
Switching the final on for a complete course starts its review period, off ends it (QUIZ.46,
SEL.31). One with a marker out of range changes nothing. Version-1 records have none, and readers
from before it skip it as an event type they do not know (but then also read a course exam's
`started` as a quiz's).

### `flag`

The learner flagged content in a lesson as something that could be explained better (LES.28,
G-LES.11): `item` (the content's id, as in `spec/screens.md`, "Looking aside":
`<topic>:intro`, `<topic>:example:<point id>`, `<topic>:question:<item id>` or
`<topic>:solution:<item id>`) and `text` (the learner's words). It is kept for the course's
authors and is never evidence about the learner: replay reads it to no change at all (CONT.20),
wherever it falls, also inside an open task. Version-1 records have none, and readers from
before it skip it as an event type they do not know.

Looking back, a worked example asked for again and reference mode are not recorded (LES.9,
LES.27, REV.10).

## The other members of a league

One record holds one learner, so it cannot say who else is in their league. The core does not
look for them: the front end hands the other members of the learner's league, each as
`{name, weekXp}`, to `status` (for the leaderboard of the week running) and to `settle` (to
settle the week just ended), as `spec/screens.md` says. Who they are and where their week XP
comes from is the front end's (or a service's behind it) to know, as is that their week has
ended too. A league is settled only when such a list is given, and `league-settled` keeps the
week XP it was given so that replay does not need it again. Until a front end has a source of
other members (none has yet), the learner is alone in their league: the leaderboard lists them
alone and every week settles with no move (XP.32), so the tier stays 1. The daily goal and
the league standing are written to the record of the course being studied and read across all the
learner's records, like the XP they are about (see "Where the files live").

## Version 1

Version 1 was written by the old engine. Its events, as read now:

- `enrolled`: as above, plus `placement` (boolean: a placement test follows) and `level`.
- `placement-answered`: `topic`, `item`, `response` (`correct`, `incorrect` or `declined`),
  `guess`, `pace`.
- `placed`: the placement test ended.
- `answered`: `task`, `topic`, `item`, `correct` (as it counted), `seconds`, `response`, and in
  some records `confidence`, `misconception`, `selfRating`, `rating`, `secondOpinion`, `kept`,
  `predicted`, none of which is read (LES.7; screens version 2 dropped the old `status()`
  report of calibration and prediction).
- `finished`: `xp` and `outcome`: lesson `{kind: "lesson", topic, passed, grade?, stuckAt?}`
  (`stuckAt`: the index, from 0, of the knowledge point a failed lesson stopped at); review
  `{kind: "review", topic, passed, ...}`, one per topic of a mixed review; quiz
  `{kind: "quiz", answers: [{topic, correct, ...}]}`. Their other fields (`grade`, `guess`,
  `sureMisses`, `mixedWith`, `mixedPassed`, `mixedGuess`, a quiz answer's `guess` and `unsure`)
  only the old engine reads. The old engine also refuses `placement-answered` outside its
  placement test and `finished` before `placed`.

Replaying a version-1 record:

- `enrolled` with `placement` starts the first diagnostic. Without it the first diagnostic is
  owed (PLACE.5) until replay leaves a topic of the course itself learned (GRAPH.12), which in
  version 1 means a passed lesson. From then on it is not owed, and stays so even if that topic
  loses its credit later: PLACE.5 owes none to a learner who has learned a course topic, and they go
  on from the frontier their own work reached (G-PLACE.1). A refresher stays theirs to ask for
  (PLACE.36). A learner whose version-1 record learned no course topic still owes it.
- `placement-answered` is a diagnostic answer of weight 1 (as if answered at once, PLACE.16);
  `declined` is "I don't know" (PLACE.14). Its question goes into the question history.
- `placed` ends the diagnostic there, crediting from the answers so far (PLACE.21, PLACE.22).
- `answered` puts its question into the question history (LES.26) and gives its task an answer,
  right or wrong as it counted, with its seconds; the answers count for speed when the task's
  `finished` is applied. Answers left over when the next task starts (a contrast review's
  partner questions) are dropped. This holds for an answer on a question the current pack no
  longer serves (a self-graded or several-right question, CONT.38): it counts as recorded.
- A lesson's or review's `finished` keeps its recorded pass or fail, with q from that task's
  answers on that topic (REP.12); a failed lesson's `stuckAt` gives its reach (LES.19:
  `stuckAt` + 1). A review on a topic that has no schedule under the rebuilt schedules counts
  only its answers (question history, and speed) and its XP: it gives the topic no schedule, since
  a review teaches nothing new and only a lesson pass or a diagnostic credit creates one (REV.1,
  REP.5), and it is not dropped, since its answers and award happened (LES.26, XP.22; G-REP.1).
- A quiz's `finished` is an original quiz (QUIZ.9) on the topics it asked, in order, answered as
  recorded at the times of its `answered` events (at the `finished` time when they do not match),
  graded and applied by the quiz rules (QUIZ.21-34). It takes the place of a waiting quiz and
  drops a pending retake (QUIZ.29). It is never a retake. One that did not pass earns a retake
  like any original quiz (QUIZ.27), offered by QUIZ.28 and dropped by QUIZ.29 (G-QUIZ.10).
- Every `xp` stays in the total as recorded (XP.22) and counts on the quiz clocks (QUIZ.6,
  QUIZ.8); no penalty run follows from a version-1 task.
- There is no menu history and no unfinished task: a version-1 `active.json` is dropped.
  Schedules are rebuilt under the new rules, which is intended.

## Replay

Blank lines are skipped anywhere, also before the header. Events apply in order. Before
`enrolled` only the header may appear. A topic or course id the package does not have fails the replay:
the course changed in a way the record cannot follow. An event that does not apply to the
learner as rebuilt (a quiz answer with no quiz open, a diagnostic answer with none open) changes
nothing.
