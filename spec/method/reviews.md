# Reviews

**Status:** complete

Scope: the review task: which topic it is on, which questions it asks, how many, when it passes
or fails, and what a finished review hands on. When a review is chosen over a lesson or knocked
out implicitly is `selection` and `fire`; how a result moves the topic's schedule is `repetition`
(REP); what triggers remedial reviews is `remediation` (after lesson failures) and `quizzes`
(after missed quiz questions); credit for other topics is `fire`; learning speed is `speed`; XP
is `xp`.

Terms used here:

- **Review**: a task that tests one already-learned topic with a few questions and no teaching.
- **Scheduled review**: a review served because its topic is due (or nearly due) and could not be
  covered by other work.
- **Remedial review**: a review served as a response to a failure elsewhere (a plateau on a lesson,
  REM.9, or a missed quiz question), whether or not its topic is due.
- **Early review**: a review served on a topic that is not yet due to keep a course fully fresh,
  in test-prep mode or a course's review period (SEL.30).

Every term is defined once in `glossary.md`.
- **Answer sequence**: the review's answers in the order given, each right (✔) or wrong (✖).

## Statements

### What a review is

**REV.1** A review is a task on exactly one topic, and only on a topic the learner has already
learned (one with a schedule, REP.5). It teaches nothing new; it asks the learner to recall that
topic. [book p. 415; jm:the-math-academy-way-faq; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures]

**REV.2** An explicit review is the fallback for a due topic that other work could not cover;
deciding that is `selection` and `fire` (REP.11), and the review chosen may be on a newer topic
not yet due that knocks the due one out (SEL.16). Early reviews (SEL.30) are the one other way a
review is offered from the schedule. Once a review is served, this area runs it.
[book p. 405, 409, 410, 421; jm:the-math-academy-way-faq]

**REV.3** Reviews come in three kinds: scheduled, remedial and early. Remedial reviews are
triggered by the `remediation` area (on key prerequisites after a plateau, REM.11) and by a missed
quiz question (REV.27); early reviews by test-prep mode or a review period (SEL.30).
[book p. 300, 404–405, 409, 417, 451, 467; jm:the-math-academy-way-faq]

**REV.4** All three kinds run by the same rules for question choice, length, pass and fail
(REV.5–REV.18); they differ only in why they were served and in what a failure leads to
(REV.24–REV.25). [gap: G-REV.7]

### Questions

**REV.5** Review questions come only from the review topic's own lesson question banks (the banks
of its KPs, LES.4), so each one matches a worked example of that lesson. A review never asks a
question from another topic; the component skills its problems exercise earn credit through the
`fire` area, not through extra questions. [book p. 279, 464; jm:the-math-academy-way-faq]

**REV.6** A review never asks a question the learner was already asked (LES.26) in any attempt at
that topic's lesson, as long as the KP's bank has another question left (REV.7). The sources say
never without exception; the fallback only matters for a bank smaller than the method asks for
(CONT.13), since a bank of 10 or more outlasts a lesson's questions. [book p. 464;
jm:the-math-academy-way-faq; gap: G-REV.4]

**REV.7** Within one review no question is asked twice. Across reviews, a question the learner has
never been asked (LES.26) is preferred; only when a KP's bank has none left is the question
asked longest ago reused. [book p. 313; gap: G-REV.4]

**REV.8** A review mixes the topic's KPs: each question comes from a KP that has had the fewest
questions so far in this review, other than the previous question's KP when another such KP
exists; remaining ties are broken with the session seed. A topic with one KP draws every question
from it. [book p. 278, 413; jm:the-math-academy-way-faq; gap: G-REV.3]

**REV.9** A review shows no worked example before or between its questions, offers no hints and
no "I don't know" answer, and never lowers the bar for a struggling learner.
[book p. 222–223, 458, 464; jm:math-academy-podcast-2; jm:the-math-academy-way-faq]

**REV.10** During a review the learner may open the topic's lesson in reference mode (LES.27) at any time.
Doing so is not recorded as an input and changes nothing in the outcome (REP.12).
[book p. 288, 464; jm:the-math-academy-way-faq; jm:review-should-feel-challenging]

**REV.11** After every answer the learner is told whether it was right and is shown the question's
full solution before the next question, as in lessons (LES.8). [book p. 130, 194; gap: G-REV.10]

**REV.12** A review has no time limit, and answer time plays no part in its outcome (as REP.12).
[book p. 404; jm:math-academy-podcast-7-part-1; jm:math-academy-podcast-6-part-3]

### Length, pass and fail

**REV.13** A review asks its questions one at a time and ends after at least 3 and at most 5 of
them; within that range its length depends on the learner's answers (REV.16–REV.17).
[book p. 182; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; jm:critique-of-paper-an-astonishing-regularity-in-student-learning-rate]

**REV.14** One correct answer never passes a review: a pass needs repeated success, which also
guards against lucky guesses. [book p. 413; jm:the-math-academy-way-faq]

**REV.15** The outcome depends on the order of the answers, not only on how many were right: a
review that ends on a run of correct answers reads as learning, one that ends on errors reads as
struggle, even at the same count. [book p. 414; jm:the-math-academy-way-faq]

**REV.16** A review passes, and ends, as soon as it has at least 3 correct answers and its two most
recent answers are both correct. [book p. 413–414; jm:the-math-academy-way-faq; gap: G-REV.1]

**REV.17** A review fails, and ends, as soon as no way of answering its remaining questions (up to
the 5th) could still meet REV.16. Equivalently, it fails when the correct answers so far plus the
questions left are fewer than 3, or when the last answer is wrong and fewer than 2 questions are
left. [gap: G-REV.2]

**REV.18** The rule of REV.16 and REV.17 is the same for every topic, learner and kind of review.
[gap: G-REV.1; gap: G-REV.7]

### What a finished review hands on

**REV.19** A finished review produces exactly one repetition event on its topic (REP.12): passed or
failed by REV.16–REV.17, with quality `q` = correct answers / questions asked, at the time of the
last answer. [book p. 252, 372–373; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; gap: G-REV.11]

**REV.20** That event updates the topic's schedule only through the repetition rules (REP.14–REP.22);
the review applies no extra reward or penalty of its own. Its flow to other topics is `fire`, and
its effect on learning speed is `speed`. [book p. 263, 364–365, 370–371; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; jm:math-academy-podcast-6-part-3]

**REV.21** A review on a topic that is not yet due, including any remedial or early review, is an
ordinary event: its credit, pass or fail, is discounted as early by REP.15 and REP.16.
[book p. 410, 413; jm:the-math-academy-way-faq; gap: G-REV.7]

**REV.22** A review the learner leaves unfinished produces no event. It is kept, and resumes where
it stopped with the answers already given. [gap: G-REV.9]

### After a failed review

**REV.23** After a failed review, the same topic gets no new scheduled or early review until 24
hours have passed since its last answer; meanwhile the learner goes on with other tasks. A remedial
review is not held by this wait: it is served at once (REM.13). The next review asks
fresh questions by REV.7. The topic is usually still due during the wait (REP.22).
[book p. 313, 417; jm:the-math-academy-way-faq; gap: G-REV.5]

**REV.24** A failed scheduled or early review never brings back the topic's lesson by itself;
repeated failures only lower `reps` and shorten the wait (REP.18, REP.22, REP.24). The same holds
for a failed remedial review served after a quiz. The one exception is a conditionally placed
topic, which loses its credit at its first failure (REV.26); once firm (PLACE.30) it follows this
rule. [book p. 417; jm:the-math-academy-way-faq; gap: G-REV.6]

**REV.25** A failed remedial review on a key prerequisite, served after a plateau (REM.11), sends
that prerequisite topic back to its lesson; `remediation` removes its credit and serves the lesson
(REM.16, REM.17). [book p. 417;
jm:the-math-academy-way-faq]

**REV.26** A failed review on a topic credited only conditionally by placement can remove that
credit; the rule is PLACE.28 to PLACE.30. [book p. 448; jm:the-math-academy-way-faq]

**REV.27** When a quiz (original or retake) or any other assessment (a course exam, its retake or a
practice test; QUIZ.51) ends, each topic whose question was missed, or left unanswered, gets one
remedial review; an assessment asks one question per topic (QUIZ.13), so this is one review per
missed question. A topic that has lost its credit by then (PLACE.28) gets none, since a
review needs a schedule (REV.1). The review is put on the menu as REM.13 says for remedial reviews.
[book p. 300, 400, 405; jm:the-math-academy-way-faq; jm:math-academy-podcast-6-part-3]

## Gaps

**G-REV.1** The pass rule. The sources say a review has 3 to 5 questions, that one correct answer
is never enough, that guessing must not pass, and that order matters: of two 3-of-5 sequences, the
one ending ✔✔ shows learning and the one ending ✖ shows struggle; a learner with 3 of 5 right
failed. No threshold is given. Default chosen: pass at 3 correct answers with the last two
correct (REV.16), the same for every topic and learner. Why: the simplest rule that passes the
FAQ's good sequence (✖✔✖✔✔), fails its bad one (✔✔✖✔✖), demands a majority of 5 and ends on
repeated success.

**G-REV.2** When a review stops early or runs on within 3 to 5. Sources: length adapts to
performance, about 4. Default chosen: stop at the moment the outcome is settled, pass (REV.16) or
impossible to pass (REV.17). Why: same as asking more questions that cannot change the result; a
perfect learner answers 3, a struggling one up to 5, averaging near 4.

**G-REV.3** How questions spread over the topic's KPs. Sources: mixed across several KPs, no
weighting given. Default chosen: least-used KP first, never the same KP twice in a row when there
is a choice, seed breaks ties (REV.8). Why: the simplest even, interleaved spread; with 3 to 4 KPs
and 3 to 5 questions every KP is usually covered; it is the founder's breadth-first advice for a
question bank (one problem per category before any repeats) applied inside one review.

**G-REV.4** Repeats of questions across reviews, and what happens when a bank runs out. Sources:
never a question answered in the lesson; tasks re-attempted use changed questions. Default chosen:
prefer never-asked questions, then the one asked longest ago (REV.6–REV.7). Why: matches G-LES.5;
reuse only when a bank is exhausted, which a 10+ bank rarely is.

**G-REV.5** The wait before a failed review's topic is reviewed again. Sources: a failed task is
re-attempted after a delay with new questions; no length is given for reviews. Default chosen: 24
hours. Why: equals the shortest interval (REP.8) and the delay the sources use for lessons; it keeps
the learner from retrying from short-term memory without leaving a due topic waiting long.
(A1 remediation audit: the wait does not hold remedial reviews, which the sources serve
"immediately"; REM.13, G-REM.8.)

**G-REV.6** Whether failing scheduled, early or quiz-remedial reviews ever brings back the lesson.
Only a failed remedial review on a key prerequisite (after lesson failures) is said to. Default
chosen: no (REV.24). Why: no source describes such a trigger, and the sources say the profile is
peeled back slowly on purpose, so that failing tasks on purpose cannot buy easy work; it matches
G-REP.9.

**G-REV.7** Whether remedial and early reviews differ from scheduled ones. Sources call all of them
reviews and mention no difference. Default chosen: same length, questions and pass rule; a remedial
or early review on a topic that is not due is an early event (REV.4, REV.21). Why: no difference is
described; the early-review discount already covers reviews served before the due date.

**G-REV.8** (retired: a quiz asks one question per topic, QUIZ.13, so the question of one review
per missed question or per topic does not arise; see REV.27.)

**G-REV.9** A review left unfinished. Sources are silent. Default chosen: kept and resumed
(REV.22). Why: matches G-LES.7; neither fails the learner nor discards answers.

**G-REV.10** Whether a review shows the full solution after each answer. Sources: learners receive
feedback while solving review problems; the solution display is stated for lessons. Default
chosen: same as LES.8. Why: one feedback behaviour for all practice; feedback after retrieval
helps learning.

**G-REV.11** The time and quality of the review's repetition event. Default chosen: time of the
last answer, `q` = fraction of questions right (REV.19). Why: REP.12 defines `q` this way; the
last answer is when the outcome is known.

## Tests

- REV.1: given a topic with no schedule, then no review on it is ever served; a served review asks
  only questions of its one topic.
- REV.2: given a due topic that selection hands to this area, then a review on it runs by
  REV.5–REV.18.
- REV.3: given a plateau (remediation trigger) or a quiz miss (quiz trigger), then the
  review served is marked remedial; a review served for a due topic is marked scheduled; a review
  served by test-prep mode on a topic not due is marked early.
- REV.4: given a scheduled, a remedial and an early review with the same answer sequence, then all
  three ask the same number of questions and get the same outcome.
- REV.5: every question in a review belongs to a bank of one of the topic's KPs.
- REV.6: given a learner who answered questions Q1–Q4 in the lesson of a KP whose bank has 10
  questions, then a review never asks Q1–Q4 from that KP.
- REV.7: within one review no question id repeats; given a second review on the same topic, then
  it asks no question from the first review while unasked ones remain; given a KP whose every
  question has been asked, then the one asked longest ago is chosen.
- REV.8: given a topic with 3 KPs and a 5-question review, then the KPs get 2, 2, 1 questions and
  no two consecutive questions share a KP; the same seed gives the same order; a 1-KP topic asks
  all questions from that KP.
- REV.9: no review screen shows a worked example, a hint or an "I don't know" answer.
- REV.10: given two learners with the same answer sequence, one of whom opened the lesson for
  reference, then both get the same outcome and event.
- REV.11: after any review answer, the next screen shows the result and the full solution before
  a new question.
- REV.12: given two learners with the same answer sequence and very different answer times, then
  both get the same outcome; no review screen has a time limit.
- REV.13: over every possible answer sequence, a review ends after 3, 4 or 5 questions, never
  fewer or more.
- REV.14: no answer sequence with exactly one correct answer passes.
- REV.15: ✖✔✖✔✔ passes and ✔✔✖✔✖ fails, though both have 3 correct of 5.
- REV.16: ✔✔✔ passes after 3 questions; ✖✔✔✔ passes after 4; ✔✔✖✔✔ passes after 5; ✖✖✔✔✔ passes
  after 5.
- REV.17: ✖✖✖ fails after 3; ✔✔✖✖ and ✖✔✔✖ fail after 4; ✔✔✖✔✖ fails after 5; ✖✔✔ goes on to
  a 4th question.
- REV.18: given two topics of different courses and two learners of different speed, then the
  same answer sequence gives the same length and outcome.
- REV.19: given ✖✔✖✔✔ finished at time T, then one event on the topic with pass, `q` = 0.6, time
  T; given ✔✔✖✖, then one event with fail, `q` = 0.5.
- REV.20: given a passed review, then the topic's new `reps`, `memory` and `last` equal those of
  REP.14–REP.21 applied to the REV.19 event, with nothing added.
- REV.21: given a remedial review passed with `q` = 1 at memory 0.75, then the credit is 0.5
  (REP.15); failed with `q` 0 at memory 0.75, then the raw credit −1 is discounted to −0.5 (REP.16).
- REV.22: given a review stopped after 2 answers, then no event exists; when the learner returns,
  the review shows its 3rd question and the first 2 answers still count.
- REV.23: given a review failed at time T, then no scheduled or early review on that topic is
  served before T + 24 hours, other tasks are, and the next review asks questions not asked in the
  failed one; a quiz missing that topic at T + 2 hours puts a remedial review on it on the menu at
  once.
- REV.24: given a topic whose scheduled reviews fail three times in a row, then its lesson is never
  served again by this area and `reps` falls each time (floor 0); the same for a failed early
  review in test-prep mode.
- REV.25: given a remedial review on key prerequisite P after a plateau, when it fails,
  then P's lesson is due to be served by remediation.
- REV.26: given a conditionally placed topic whose review fails, then the placement rules are
  applied to its credit.
- REV.27: given a quiz missing its questions on A and B and answering C right, then exactly one
  remedial review on A and one on B follow, none on C; given A conditionally placed, then A loses
  its credit and only B gets a review.
