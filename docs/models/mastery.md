# Mastery rules inside a task

Code: `core/src/model/mastery.cpp`, `core/include/omalearn/mastery.h`. Tests: `tests/core/engine_tests.cpp`.

## Purpose

Decide, one answer at a time, whether a learner has shown enough to pass a knowledge point, a
lesson or a review, or should stop and fail it; and grade passing work for the memory model.

## Model

An answer carries whether it was correct and `guess`, the chance of getting it right without
being able to do it (about 1/k for a choice among k options, near 0 for a typed answer).

**Knowledge point.** Pass on a run of at least 2 correct answers whose combined guess chance
(the product of their `guess` values) is at most 0.05. Fail when 5 questions are used up without
passing, or at the 3rd wrong answer.

- Typed answers: two in a row pass. Passing sequences (C correct, X wrong): CC, XCC, CXCC, XXCC,
  XCXCC, CXXCC.
- Four-option choice (guess 0.25): three in a row are needed (0.25² = 0.0625 is too guessable).
- True or false (guess 0.5): five in a row, so a single slip fails the point. Courses no longer
  allow two-option choices (spec/course-format.md), but saved records may hold them.

**Lesson.** The knowledge points in order. Passing one moves to the next; failing one fails the
lesson and records which point the learner got stuck at. Passing the last passes the lesson.

**Review.** Mixed questions on one topic. Pass at 3 correct once the chance that all the correct
answers were guessed (the product of their `guess` values) is at most 0.05; fail at 2 wrong. Three
right answers always pass with typed answers or choices of three or more options (1/27 ≤ 0.05),
so a review takes at most 4 questions; only two-option answers (from older records) need five.

In a contrast review (docs/models/selection.md) only the topic's own questions count towards its
verdict; the partner's questions are judged apart, by the same miss limit, and credit or lapse
the partner.
The first question is the only one answered before any feedback, so it is the observation the
memory model is scored and fitted on.

**Grade** of passing work, for the memory model:

- hard: not clean;
- good: clean.

Answer speed is not used (review 2026-11-22, item 8): the expected times are author guesses and
the measured time includes typing on the keypad, so pace would drive first intervals more than
knowledge does. Response times are still logged, so speed can be considered again once an item
template has a median time from about 50 real learners.

A review is clean with no wrong answers and no right answer given while the learner said they
were `unsure` or `guessing`; a lesson is clean with at most one wrong answer. A right answer
the learner doubted shows retrieval that worked but was effortful and fragile, which is what
"hard" means to the memory model; crediting it as "good" would stretch the interval on luck.
The same holds for a quiz question: an unsure right answer is credited as hard.

A wrong answer given while `sure` (a confident error) does not change the verdict, but the
outcome lists its topic in `sureMisses` and the planner owes it a short re-test
(selection.md, "Follow-ups"): confident errors, once corrected, are corrected unusually well
if retrieved again soon (hypercorrection: Butterfield & Metcalfe 2001).

**Mixed review.** Each of its topics runs this review rule on its own questions, interleaved;
the task ends when every topic has a verdict, with one outcome per topic.

## Why this one

The book says only that a learner must answer "sufficiently many questions correctly (with
sufficiently few mistakes)", that the order of right and wrong answers matters, and that a
knowledge point takes 2-5 questions. A run-based rule gives exactly that with nothing to fit:
recent answers decide, so wrong-right-wrong-right-right passes and right-wrong-right-wrong-right
fails on the same score.

The alternative is a statistical model of the learner inside the task (Bayesian knowledge
tracing: pass when the probability of mastery crosses a threshold). It needs learning, slip and
guess rates that would have to be invented now, and with typed answers it reduces to "pass after
the minimum number of questions". Published comparisons of mastery criteria (Pelánek and Řihák,
2017) found simple criteria to do as well as model-based ones, with the choice of threshold
mattering more than the choice of model. Whether a statistical model would do better on real logs is an open question.

The guess bound is what makes the rule safe for choice questions without a separate rule per
question type.

## Parameters

| Name | Meaning | Default | Source |
|---|---|---|---|
| `pointStreak` | Correct answers in a row to pass a knowledge point | 2 | Book: 2-5 questions per point |
| `pointGuessBound` | Largest acceptable chance that the passing run was guessed | 0.05 | Judgement; set so 4-option questions need three in a row |
| `pointMaxQuestions` | Questions after which a point is failed | 5 | Book |
| `pointMaxMisses` | Wrong answers at which a point is failed | 3 | Judgement |
| `reviewPassCorrect` | Correct answers to pass a review | 3 | Book: about 4 questions per review |
| `reviewGuessBound` | Largest acceptable chance that a review's correct answers were all guessed | 0.05 | Same bound as for knowledge points |
| `reviewFailMisses` | Wrong answers to fail a review | 2 | Judgement |
| `lessonCleanMisses` | Wrong answers a lesson may have and still be clean | 1 | Judgement |

The book's pass-rate figures (95% of lessons at the first attempt, 99% within two) are treated as
targets for content quality. If lessons fail more often, the lesson is to be fixed, not the rule.

## Interface

`pointAnswer`, `lessonStart` and `lessonAnswer`, `reviewAnswer`: each takes the progress so far
and one answer, and returns the new progress or a verdict.

## Tests

- The full decision table for typed answers, over every sequence of up to five answers.
- Order sensitivity; longer runs for guessable questions.
- Lessons advance, fail at the right point, and grade by mistakes.
- Reviews pass at three correct and fail at two wrong within four questions; guessable answers
  need more (five right two-option answers).

## Known weaknesses and open questions

- A correct answer straight after a shown solution is partly imitation. The rule does not
  discount it; reviews and quizzes are where that shows.
- Rushing and guessing are not yet detected (planned with XP in phase 6): implausibly fast wrong
  answers should mark a task as not engaged and earn no credit.
- Speed is ignored: it needs an expected time per question, which is an author's estimate until logs exist.
- **Open question:** how this rule compares with a statistical mastery model on real logs.

### False-fail rate of reviews (checked 2026-11-22)

A review fails at two wrong answers before three right. With slip 0.1 and typed answers, a
learner who knows the topic fails it with probability 1 − p³(1 + 3q), p = 0.9 R, q = 1 − p: 16.5%
at R = 0.9 (Monte Carlo agrees), 5.3% at R = 1, 31% at R = 0.8. Requiring three misses (a fifth
question at 2-2) cuts these to 5.2%, 0.8% and 14%. In simulation (before the lab was removed) it removed 0.13-0.18 reviews per
topic but did not save time and lost 0.1-0.2 points of retention, so it was **not adopted**
(in simulation, before the lab was removed); `reviewFailMisses` stays 2. The simulated learners are not
placed, so the cost of a needless peel-back of a placed topic (belief 0.8 falls to about 0.43
after one failed review) is not measured. Open question: how often does this happen to placed learners?
