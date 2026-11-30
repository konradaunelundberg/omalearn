# Task selection

Code: `core/src/model/planner.cpp`, `core/include/omalearn/planner.h`. Tests: `tests/core/engine_tests.cpp` (snapshots in `tests/golden/engine.json`).

## Purpose

Decide which tasks to offer next: lessons on new topics, reviews of learned ones, and quizzes.
The aim is to keep the learner advancing while what they know is kept alive with as little
explicit review as possible. The book calls this spaced repetition compression.

## Model

### Review debt

For every learned topic, with retrievability R and review target r (default 0.9):

    debt = min((1 - R) / (1 - r), 2)²

Debt is 0 just after a review, 1 exactly when the topic is due, and at most 4 when badly overdue.
It is one continuous number, so "due now" and "due soon" need no separate handling: tasks that
clear upcoming debt are worth a little, tasks that clear overdue debt are worth a lot.

### What a task clears

A review of T clears T's debt. Any task on T, lesson or review, also clears part of the debt of
every topic A that T encompasses: a share c = min(1, k_down × reach(T, A)) × implicitShare(A).
Clearing a share c refreshes that share of what has been forgotten, so retrievability goes from R
to R' = 1 − (1 − c)(1 − R). The debt cleared is `debt(R) − debt(R')`, recomputed from R at each
step of the greedy cover. (An earlier version scaled the debt by (1 − c)². That holds only below
the cap of 4, which applies once R < 0.8 at target 0.9: a half-reaching lesson was credited with
clearing three quarters of a capped topic's debt, which it does not clear. The error shows after
a long break. Review 2026-11-22, item 1; a property test checks the identity.)

### Interval jitter

Each topic's review target is moved to `1 − (1 − target)(1 + j(2u − 1))` for u in [0, 1) drawn by a
hash of (learner seed, topic, the memory's current due time), with j = `jitter` = 0.2. The draw is
stable until the topic is reviewed again and is pure. It spreads the retrievability at which
reviews happen by about plus or minus 20% of the interval, so that forgetting curves can be fitted
from learners' logs (a scheduler that reviews at R ≈ 0.9 produces data in which R barely varies).
Cost in simulation (before the lab was removed): 0.0-0.9 hours, no change in retention.
The learner's seed is `LearnerState.seed` (set by `startLearner`).

### Contrast reviews and quizzes

Once both topics of an authored `interferesWith` pair are learned, a review of either is, with
probability `contrastShare` (0.5, a hash of seed, topic and task count), a *contrast review*: the
task carries `mixWith`, the partner topic, and its questions alternate between the two so the
learner must first decide which procedure applies. This is interleaving of similar categories
(Rohrer & Taylor 2007; Rohrer, Dedrick & Stershic 2015; Brunmair & Richter 2019). Each answer
counts for the topic it belongs to: the review's verdict rests on its own topic's questions only,
and the partner's questions are judged apart by the review's miss limit (outcome `mixedPassed`).
Passing them credits the partner as a review of weight `credit.contrastWeight` (0.5), and the
planner counts that share of the partner's debt as cleared; missing them lapses the partner by
the same weight. Records from before `mixedPassed` replay as before: the partner shares a passed
review's credit and is left alone by a failed one. A quiz, with the same probability, draws one confusable learned pair and
puts its two topics next to each other. The simulated worlds contain no confusion between similar
topics, so the simulation can show only that this costs nothing (it does not: within about one
hour); the benefit rests on the cited trials. The lesson player must draw a contrast review's
questions from both topics (`mixWith`) and report `mixedWith` in the outcome.

### Value of a lesson

    progress = lessonValue × (1 if core, else supplementalFactor)
                           × (1 + ln(1 + topics it unlocks))
                           × exp(−evenness × (level − lowest ready level))
               − interference penalty

- "Topics it unlocks" counts everything in the course that depends on it, directly or not, so
  foundations that block a lot come first without a special rule.
- The evenness term prefers the lowest open level: the learner climbs the graph evenly, which
  keeps many lessons open and interleaves strands.
- The interference penalty is, for each recently learned topic, its similarity to this one
  (1 for a pair an author marked as easily confused, 0.3 for unrelated topics of the same module)
  times exp(−days since learned / 2). A penalised lesson is postponed, never dropped.

### Score

    lesson:  progress / lesson minutes + debt cleared / review minutes
    review:  (debt cleared + remedial value) / review minutes

A lesson has to be done sooner or later anyway, so the reviews it clears on the way cost no extra
time. They are therefore valued at the rate of an explicit review and added to the lesson's own
rate of progress. A lesson that clears a due review always outranks that review.

### Building the menu

Greedy cover: take the highest-scoring task, write off the debt it clears, score the rest again,
repeat until the menu (4 tasks) is full. A task sharing a module with one already picked loses 30%
per repeat, for variety. A review is only a candidate once it would clear at least 0.5 of debt. The
plan is made afresh after every task, so nothing is ever committed beyond the next choice.

Rules on top:

- **Lesson guarantee.** After 3 reviews in a row, the first task offered is a lesson if one is ready.
- **Rest after failure.** A failed lesson is not offered again until 2 other tasks are done and
  half an hour has passed.
- **Remediation.** When a lesson has failed twice in a row at the same knowledge point, it is
  withheld until that point's key prerequisites have each been reviewed successfully; those
  reviews get an extra value of 3.
- **Follow-ups.** A topic is owed a short re-test when its quiz question was missed, its review
  failed (a lapse), or a question on it was answered wrongly while the learner said they were
  sure. Its review gets the same extra value once 2 other tasks are done or an hour has passed,
  whichever comes first, and the debt is settled by any passed review or lesson of it. Successive
  relearning (Rawson & Dunlosky 2011) restudies a failed item later in the same session until it
  is right again, then across sessions; a re-test straight away would test short-term memory.
  A confident error is worth re-testing because once corrected it is remembered unusually well
  if retrieved again (hypercorrection: Butterfield & Metcalfe 2001).
- **Retained prerequisites.** A lesson is on the frontier only while each prerequisite's
  retrievability is at least `retained` (0.8). A new topic built on a half-forgotten one
  overloads working memory (cognitive load: Sweller 1988), so its review comes first. At 0.8 the
  review debt is capped, so the review is always worth offering and the lesson opens again after
  it: there is no deadlock.
- **Always something to do.** If the menu would be empty while a re-test is waiting, the re-test
  is offered at once.
- **Mixed review.** After the greedy cover, the plain reviews on the menu (2 to 4 of them,
  contrast reviews excepted) are folded into one task in the place of the first. Its questions
  come from the topics in shuffled order, each topic is judged by its own review rule and gets
  its own outcome, so credit goes where each answer belongs. Interleaving practice of different
  kinds of problem improves later performance, mostly by making the learner pick the method
  (Rohrer & Taylor 2007; meta-analysis Brunmair & Richter 2019, strongest for similar
  categories). Its minutes, debt cleared and remedial value are the sums, its score the best.
- **Quizzes.** After 150 minutes of benchmark work (a lesson counts its authored minutes, a review
  3.5), with at least 10 course topics learned, a quiz is offered first. Past 225 minutes it is the
  only thing offered. Its 10 topics are drawn evenly at random from the course topics learned, by
  a draw that depends only on the learner's state (its seed and task count, so learners at the
  same point get different quizzes). It counts as 15/8 minutes per question
  (`QUIZ_QUESTION_MINUTES`): its time limit, its cost to the planner and its XP agree.

Every task on the menu carries its score and its parts (minutes, debt cleared, progress, remedial
value), so the interface can always say why a task is offered.

## Why this one

The book describes the goal (cover all due reviews with the fewest tasks, prefer lessons that
knock reviews out, climb evenly, keep at least a lesson per three reviews) but not the method.

- **Greedy cover.** The value of a set of tasks, measured as debt cleared, has diminishing
  returns: a second task covering the same topic adds less. For such objectives, picking the best
  task each time is within a known factor of the best possible set, and since outcomes are
  uncertain and the plan is remade after every task, an exact optimisation would buy nothing.
- **One debt function** replaces the book's two modes (cover what is due; otherwise fend off what
  is coming).
- **Scoring lessons' implicit reviews as free** is what makes compression work. An earlier version
  divided all value by the task's minutes; a 3-minute review then outranked a 10-minute lesson
  that would have cleared the same review, and the planner was barely better than the traditional
  policy (in simulation, before the lab was removed).

## Parameters

All in `PLANNER_DEFAULTS`. Sources: "book" where the book gives a number, otherwise judgement.
The sensitivities quoted are from a simulation sweep (before the lab was removed) around the defaults (200 topics, 30 learners per world,
no quizzes). No setting was a free gain: each moves along the same trade of time against retention.

| Name | Default | Note |
|---|---|---|
| `target` | 0.9 | The time-against-retention choice. 0.85 is about 5% faster for about half a point less retained |
| `menuSize` | 4 | |
| `REVIEW_MINUTES` (`learner.h`) | 3.5 | A fixed estimate of a review's length, shared with the learner model |
| `lessonValue` | 1.5 | Another time-against-retention dial: 4 is 2-5 hours faster for 0.6-0.9 points less; 0.5 the reverse, more weakly |
| `supplementalFactor` | 0.5 | |
| `evenness` | 0.3 | 0 is 4-6 hours faster for about a point less retained; 1 changes little |
| `reviewsPerLesson` | 3 | Book: a lesson about every three reviews. 6 costs 7-11 hours for 0.5-0.8 points more during the course and 2-3 more after 30 days |
| `retryAfterTasks`, `retryAfterDays` | 2, 0.02 | Book: come back to a failed lesson later, after other work |
| `interference`, `siblingSimilarity`, `interferenceDays` | 1, 0.3, 2 | Untested: the simulated worlds have no interference  |
| `remedialValue` | 3 | |
| `diversity` | 0.3 | |
| `minReviewValue` | 0.5 | 0.25 changes nothing measurable; 1 is 2 hours faster for 0.2-0.4 points less |
| `jitter` | 0.2 | See "Interval jitter"; 0 switches it off |
| `contrastShare` | 0.5 | See "Contrast reviews and quizzes"; 0 switches it off |
| `quizEvery`, `quizOverdue`, `quizMinTopics`, `quizQuestions` | 150, 1.5, 10, 10 | Set in simulation (before the lab was removed) |
| `retestAfterTasks`, `retestAfterDays` | 2, 1/24 | A re-test after a little other work: Rawson & Dunlosky 2011, see "Follow-ups" |
| `retained` | 0.8 | Prerequisites must be at least this retrievable for a lesson; the review-debt cap, so never a deadlock |
| `mixedReviewMax` | 4 | Topics in one mixed review: enough to interleave, few enough for each to get its questions |

## Interface

`createPlanner(ctx, course, params)` returns a `RankingPlanner`: `(state, now)` to a list of
`RankedTask`, best first.
`reviewDebt(retrievability, target)`.

## Tests

- Only valid tasks are ever offered (lessons on the frontier, reviews of learned topics, quizzes
  on learned topics), without repeats, within the menu size, over random histories.
- A lesson that clears a due review outranks it and removes it from the menu; a lesson that only
  partly covers it does not.
- Lower levels, core topics and topics that unlock more are preferred; confusable topics are
  postponed and return.
- The lesson guarantee, rest after failure, remediation and quiz rules each behave as described.
- Follow-ups wait for an hour or two tasks, are offered at once when nothing else is, and are
  settled by a pass; a lesson waits for its prerequisites to be retained; due reviews fold into
  one mixed review of at most 4 (`plannerFollowUps`, `plannerRetainedFrontier`, `plannerMixedReview`).
- The same state gives the same menu.

## Known weaknesses and open questions

- **Learners choose from the menu.** A learner who always picks the easiest item can starve the
  others. Planned: age unpicked items upward, then insist.
- **A long break** leaves a large backlog. The lesson guarantee keeps progress going, but there is
  no cap on reviews per session yet.
- **Look-ahead planning** was never tried. Greedy selection beat every baseline in simulation, and
  a look-ahead planner is a large piece of work with no evidence yet that it is needed. Open
  question: would it help?
- **The 3-week-break case** is covered by a property test only (debt cleared is computed from
  retrievability); it was never simulated, since the simulator had no breaks.
- **Contrast reviews are untested for benefit.** Open question: do they improve discrimination
  between real confusable topics? Nothing in the app measures it.
- **Non-interference** was never tested: the simulated worlds contained no interference, so a
  simulation would have measured nothing. The penalty is cheap and follows the book; it stays.
  Open question: does it help real learners?
- **The quiz's difficulty is not tuned** to the 80-85% success the book aims for; topics are drawn
  evenly.
