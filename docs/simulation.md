# Seeded simulation (I5.20)

Simulated learners study a course through the real runtime (JSON in and out, time and seed as
arguments), so every teaching decision in these numbers is the engine's own. The harness only
answers questions and counts.

- `tests/sim/simulation.h`: the harness. `tests/sim/main.cpp`: the report tool, built as
  `build/tests/omalearn_sim [course-folder] [learners] [days]` (defaults: `tests/fixtures/sim`,
  200 learners, 90 days; about two minutes).
- `tests/core/simulation_tests.cpp`: the short version in `bin/ci` (40 learners, 30 days, a few
  seconds), asserting the yardsticks the spec states as numbers (LES.25, FIRE.27).
- `tests/fixtures/sim`: a made-up course of five topics in a chain (`ones` to `fives`), with
  encompassing weights from 0.3 to 0.6, two knowledge points of ten items each per topic.

## The learner

Each question is answered right with probability p, independently (seeded splitmix64, so the
same on every platform). The learner studies every evening, always takes the menu's first task
(lesson, review or quiz), and stops for the day at 40 XP. Answers take 20 seconds each. Every run
starts with the first diagnostic (PLACE.5): answered "I don't know" throughout, or, in the
"diagnostic" rows, answered at p like everything else (a learner who already knows the course).
The "no weights" rows run the same course with every encompassing weight removed (FIRE.27).

## What is counted

- Lesson attempts per topic: first-try pass, pass within two attempts, and second attempts passed
  after a first failure (LES.25).
- Reviews per lesson passed, over the whole run and up to the moment the last lesson passed
  ("while learning"; FIRE.27). In a five-topic course nothing is learned after the first week,
  so over 90 days every later review is explicit and the whole-run figure grows with the run.
- Each review's cause, the last thing that pulled its topic towards due: plain forgetting; still
  the diagnostic's schedule (PLACE.22); an implicit penalty from a failure on another topic
  (FIRE.9); a quiz miss (QUIZ.33, REP.14); the remedial review a quiz miss adds (REV.27); its own
  failed review (REP.22). Also: topics an implicit penalty took from not due to due, the most one
  task did so, and topics due at the start of each day.
- FIRE.18: at every implicit credit a scheduled receiver is offered, its speed and whether it is
  blocked (below 1); a flip is a topic blocked at one offer and not at its previous one, or the
  reverse. The runtime does not show speeds, so the harness reads them with the core's speed
  module, fed the same answers in the same order as the runtime (SPEED.7-12, SPEED.18, FIRE.24).

## Results (200 learners per row, 90 days)

| run | lesson attempts | 1st-try pass | pass within 2 | 2nd pass after fail | reviews/lesson while learning | reviews/lesson | peak reviews/day | mean due at day start | peak due | reviews failed |
|---|---|---|---|---|---|---|---|---|---|---|
| p 0.60 | 1206 | 0.837 | 0.974 | 0.840 (137/163) | 2.29 | 15.84 | 8 | 1.07 | 5 | 45.7% |
| p 0.70 | 1066 | 0.938 | 0.997 | 0.952 (59/62) | 1.62 | 6.16 | 7 | 0.38 | 5 | 28.4% |
| p 0.80 | 1010 | 0.990 | 1.000 | 1.000 (10/10) | 1.04 | 3.36 | 6 | 0.19 | 4 | 13.9% |
| p 0.90 | 1002 | 0.998 | 1.000 | 1.000 (2/2) | 0.63 | 2.16 | 5 | 0.12 | 4 | 3.7% |
| p 0.95 | 1000 | 1.000 | 1.000 | none failed | 0.44 | 1.77 | 4 | 0.10 | 4 | 1.1% |
| p 0.80 diagnostic | 390 | 0.992 | 1.000 | 1.000 (3/3) | 1.03 | 8.60 | 6 | 0.19 | 4 | 12.9% |
| p 0.90 diagnostic | 168 | 1.000 | 1.000 | none failed | 0.61 | 14.95 | 5 | 0.14 | 4 | 4.7% |
| p 0.80 no weights | 1011 | 0.989 | 1.000 | 1.000 (11/11) | 1.20 | 4.64 | 7 | 0.27 | 4 | 13.7% |
| p 0.90 no weights | 1002 | 0.998 | 1.000 | 1.000 (2/2) | 0.74 | 2.81 | 4 | 0.16 | 3 | 3.8% |

Reviews by cause:

| run | topics placed | reviews | natural | placed | penalty | quiz-miss | remedial | own-fail | made due by penalty | most made due by one task | quiz misses | most remedial from one quiz |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| p 0.60 | 0 | 15986 | 6265 | 0 | 1947 | 2 | 1350 | 6422 | 1052 | 4 | 1332/3275 | 5 |
| p 0.70 | 0 | 6163 | 3521 | 0 | 575 | 2 | 483 | 1582 | 313 | 4 | 482/1585 | 5 |
| p 0.80 | 0 | 3362 | 2493 | 0 | 201 | 2 | 260 | 406 | 148 | 4 | 260/1270 | 4 |
| p 0.90 | 0 | 2163 | 1929 | 0 | 57 | 1 | 103 | 73 | 37 | 4 | 103/1045 | 3 |
| p 0.95 | 0 | 1769 | 1696 | 0 | 8 | 0 | 49 | 16 | 5 | 1 | 49/1000 | 2 |
| p 0.80 diagnostic | 613 | 3330 | 1857 | 609 | 333 | 1 | 139 | 391 | 163 | 4 | 139/625 | 3 |
| p 0.90 diagnostic | 832 | 2512 | 1400 | 831 | 150 | 0 | 15 | 116 | 53 | 3 | 15/175 | 2 |
| p 0.80 no weights | 0 | 4640 | 3792 | 0 | 0 | 0 | 263 | 585 | 0 | 0 | 263/1280 | 4 |
| p 0.90 no weights | 0 | 2813 | 2598 | 0 | 0 | 0 | 114 | 101 | 0 | 0 | 114/1090 | 3 |

FIRE.18 at implicit credit offers:

| run | credit offers | mean receiver speed | blocked (speed < 1) | offers at speed 0.9-1.1 | blocked among those | flips | flips per offer |
|---|---|---|---|---|---|---|---|
| p 0.60 | 29347 | 1.22 | 42.0% | 3339 | 54.2% | 1684 | 0.057 |
| p 0.70 | 15515 | 1.42 | 20.8% | 1775 | 48.6% | 1160 | 0.075 |
| p 0.80 | 10899 | 1.55 | 6.7% | 806 | 44.7% | 461 | 0.042 |
| p 0.90 | 8389 | 1.75 | 0.5% | 101 | 23.8% | 41 | 0.005 |
| p 0.95 | 7511 | 1.85 | 0.1% | 13 | 38.5% | 7 | 0.001 |
| p 0.80 diagnostic | 8923 | 1.37 | 10.8% | 1336 | 31.0% | 672 | 0.075 |
| p 0.90 diagnostic | 6358 | 1.39 | 4.3% | 913 | 14.7% | 223 | 0.035 |

Mean topics due at the start of days 0 to 13:

| run | day 0, 1, ... 13 |
|---|---|
| p 0.60 | 0.00 0.66 0.56 0.92 0.89 1.15 1.18 1.51 1.62 1.75 1.98 2.08 2.17 2.10 |
| p 0.80 | 0.00 0.62 0.55 0.64 0.55 0.72 0.62 0.71 0.62 0.65 0.56 0.52 0.45 0.39 |
| p 0.80 diagnostic | 0.00 0.23 2.65 0.55 0.59 0.42 0.41 0.55 0.34 0.36 0.46 0.59 0.34 0.25 |
| p 0.90 diagnostic | 0.00 0.06 3.45 0.26 0.24 0.09 0.14 0.24 0.10 0.09 0.26 0.97 0.17 0.15 |
| p 0.80 no weights | 0.00 0.62 0.55 0.69 0.55 1.01 0.78 0.93 0.88 0.91 0.95 0.97 0.69 0.64 |

## Yardsticks

| yardstick | p 0.8 (the average learner, SPEED.14) | other accuracies |
|---|---|---|
| LES.25: about 95% of lesson attempts pass first time | holds (99.0%) | holds at 0.9 and 0.95; fails at 0.7 (93.8%) and 0.6 (83.7%) |
| LES.25: about 99% pass within two attempts | holds (100%) | fails only at 0.6 (97.4%) |
| LES.25: about 80% of first failures pass the second time | holds (10 of 10) | holds at 0.6 (84%) and 0.7 (95%) |
| FIRE.27: roughly one explicit review per topic | holds while learning (1.04) | over 90 days 3.36: no lessons come after the first week |
| FIRE.27: no encompassings means more reviews | holds (4640 against 3362, 38% more) | holds at 0.9 (2813 against 2163) |

With learners who answer every question at the same rate, the lesson rates follow from LES.12 and
LES.13 alone (a knowledge point passes unless at most one of five is right) and a second attempt
is as likely to pass as a first, so LES.25 checks those rules more than the content.

## Storms

- Implicit penalties (FIRE.9, REP.20): one failed review on a low topic made up to 4 topics due
  at once, every other topic of the course. At p 0.8 penalties made 148 topics due (0.74 a
  learner in 90 days) and caused 6% of reviews; at p 0.6, 1052 (5.3 a learner) and 12%, while
  failed reviews themselves caused 40%. At p 0.6 the backlog climbs from 0.66 to about 2.1 topics
  over two weeks, 46% of reviews fail and a topic takes 16 reviews in 90 days.
- Quiz misses (QUIZ.33, REV.27, REP.14): each miss adds one remedial review, 7.7% of reviews at
  p 0.8; one quiz added at most 4 at p 0.8 and 5 at p 0.6. A quiz in a five-topic course asks
  about every topic (QUIZ.14), so penalties from a quiz miss only reach topics the quiz also
  asked about, and none could be counted apart.
- The post-diagnostic backlog (PLACE.22): the knowing learner at p 0.9 had 4.2 of 5 topics
  placed, and on the second evening 3.45 were due together; 831 of 832 placed topics needed an
  explicit review of their own, since few lessons were left to knock them out (SEL.11 to SEL.16).
- FIRE.18 near speed 1: at p 0.8, 7.4% of credit offers come at a speed between 0.9 and 1.1, and
  45% of those are blocked; a learner sees 2.3 flips between blocked and not in 90 days (0.042 per
  offer). The mean speed of receivers is 1.55, not 1, because right answers travel down to the
  topics a lesson encompasses and wrong ones travel up (SPEED.9, SPEED.10), and receivers of
  credit are always the encompassed ones; even at p 0.6, where the topic's own answers alone give
  speed 0.5, receivers average 1.22 and only 42% of offers are blocked.

## Not simulated

- The odds-scale speed curve (SPEED.14, SPEED.16) is built and is what these runs use; the
  difficulty figure per topic (SPEED.15, task I5.40) is not built, so every topic has slowdown 1.
- The "I already know this" skip check (PLACE.40 to PLACE.47, task I5.43) is not built, so lucky
  guesses on skip checks could not be measured.
