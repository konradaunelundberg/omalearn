# Calibration of the prediction

Code: `core/include/omalearn/calibration.h`, `core/src/model/calibration.cpp`.

## Purpose

`predictCorrect` (`learner.h`) is the engine's one prediction: the chance that the learner gets
a question on a topic right, now, unaided. Every model exists to make that number right. This
page says how it is logged and scored, so that a change to any model can be judged by whether
it predicts real learners better, not by whether it looks plausible.

## Model

**Logging.** Every `answered` event in the record carries `predicted`: `predictCorrect` for the
question's topic, at the moment it was asked, with the item's own guess chance as the floor
(spec/record-format.md). It is computed from the learner state before the task's outcome is
applied, so within a task it does not yet know the task's earlier answers.

**Scoring.** Only answers in reviews and quizzes count: a lesson teaches as it asks, so its
answers say more about the lesson than about memory. Over n answers with prediction p_i and
outcome y_i (1 right, 0 wrong), p clamped to [10⁻⁶, 1 − 10⁻⁶]:

- **log loss** `−(1/n) Σ [y_i ln p_i + (1 − y_i) ln(1 − p_i)]`: the main score; it punishes a
  confident wrong prediction hardest. Always predicting 0.5 scores ln 2 ≈ 0.693.
- **Brier score** `(1/n) Σ (p_i − y_i)²`: bounded and easy to read. Always 0.5 scores 0.25.
- **Binned calibration**: 10 equal bins of p; per bin, the mean prediction beside the share
  answered right. A calibrated engine has the two close in every bin with enough answers.

The record is replayed from the start, so the report is always over all answers, and a changed
model can be scored on the same record by replaying it.

## Why this one

Log loss and Brier are proper scoring rules: in expectation they are best when the predicted
probability is the true one, so they cannot be gamed by hedging. Log loss is what the models
are fitted on (it is the likelihood); Brier and the bins are there because they are easier to
read. The first question of a review is the cleanest observation (no feedback has come before
it), but scoring every review and quiz answer keeps the report useful with a small record.

## Parameters

| Name | Meaning | Default |
|---|---|---|
| `Calibration::BINS` | Bins of predicted probability | 10 |

## Interface

`Calibration::add(predicted, correct)`, `Calibration::report()`. The runtime keeps one per
learner and gives the report as `prediction` in `status()` (spec/screens.md); the CLI prints it
with `omalearn calibration [--json]`.

## Tests

`calibrationReport` checks the scores and bins against hand-worked numbers; a runtime test checks
that every answered event carries a prediction in (0, 1) and that the status counts the review
answers.

## Known weaknesses and open questions

- Answers within one task are not independent (feedback after each), so the report overstates
  how much evidence a record holds.
- Records from before the prediction was logged have no `predicted` and are left out.
