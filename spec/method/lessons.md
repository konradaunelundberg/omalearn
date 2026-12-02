# Lessons

**Status:** complete

Scope: what a lesson is, how a learner passes or fails one attempt at it, and what an attempt
leaves behind. What follows a failed attempt outside the lesson (the pause, the delay before the
next attempt, remedial reviews on key prerequisites, escalation) is the `remediation` area (REM);
where a lesson's topic sits in the graph and when a lesson is chosen are `graph` and `selection`;
XP for a lesson is `xp`; how lessons and questions are written is `content`.

Every term is defined once, in `glossary.md`.

## Statements

### What a lesson is

**LES.1** Each topic has exactly one lesson, and the lesson is split into an ordered list of
knowledge points. [book p. 74; book p. 473; jm:the-math-academy-way-faq]

**LES.2** A lesson opens with a short introduction, then runs its knowledge points in order; each
KP shows its worked example first and then asks practice questions of the same kind as that
example. [jm:the-math-academy-way-faq; book p. 219; jm:math-academy-podcast-2]

**LES.3** The knowledge points of a lesson rise in difficulty: the first covers the plainest case,
each later one adds a twist or a harder case, and the last may combine the earlier ones. The KP
count comes from the course; it is typically 3 or 4, occasionally 2 or 5, and the engine runs
any count the same way. [book p. 74; book p. 217; jm:the-math-academy-way-faq; jm:math-academy-podcast-4-part-2]

**LES.4** Each KP owns a bank of questions (10 or more, each with a full solution); the practice
questions of that KP are drawn only from its own bank. [book p. 165; jm:the-math-academy-way-faq]

**LES.5** Practice inside a lesson is blocked, not interleaved: while a KP is running, every
question comes from that KP, and no question from another KP or another topic is mixed in.
Mixing happens only later, in reviews and quizzes, after the lesson is passed. [book p. 278;
book pp. 222–223; jm:the-math-academy-way-faq]

**LES.6** A lesson is offered only for a topic whose prerequisites the learner has shown enough
proficiency on (the topic is on the learner's knowledge frontier); which topics qualify is defined
in `graph` and `selection`. [book p. 211; book pp. 213–214; book p. 473]

### Answering inside a KP

**LES.7** The only evidence a lesson uses about an answer is whether it was right or wrong. Answer
time, reopening the worked example, or any account of the learner's working play no part in
passing or failing. A lesson has no clock: the learner gets as many questions as the KP rule
allows, at their own pace; timed practice belongs to quizzes and fact drills (FACT.15), after the
lesson. [jm:the-math-academy-way-faq;
book p. 293; gap: G-LES.4]

**LES.8** After every answer, right or wrong, the learner is told whether it was correct and is
shown the question's full solution before the next question. The solution stays until the learner
chooses to go on; the next question never arrives on a timer, and giving the answer never moves
past the solution by itself. The sources fix only this: going on is the learner's own deliberate
act, made when they have understood the solution; they say nothing of the control used for it, so
any input that asks for the next screen while the solution is shown will do. [book p. 165;
jm:the-math-academy-way-faq; jm:the-core-of-a-super-efficient-learning-process]

**LES.9** The lesson never lowers the bar for a struggling learner: it offers no hints, no
"skip" or "I don't know" answer, and no alternative explanation. A learner who is stuck can look
back at anything earlier in the attempt: the introduction, the worked example of the current KP and
of earlier KPs, and the solutions of questions already answered. They can also open the topic's
prerequisites in reference mode (LES.27). Looking back is not recorded and changes nothing (LES.7).
The "I already know this" choice is made before an attempt starts, never inside one (PLACE.40).
[jm:the-math-academy-way-faq; book p. 426; book p. 464]

**LES.10** Within one attempt, a question already asked in that attempt is not asked again while
the KP's bank still holds one that was not; only a bank smaller than the questions the KP needs
(CONT.13) falls back to LES.24's reuse rule. [gap: G-LES.5]

### The KP pass rule

**LES.11** The number of questions in a KP adapts to the learner: questions continue until the KP
is passed or failed, at least 2 and at most 5 per KP. [jm:the-math-academy-way-faq;
book p. 300; jm:math-academy-podcast-4-part-2]

**LES.12** A KP is passed as soon as the learner has 2 correct answers in it. The two need not be
consecutive, and the KP ends there: a learner who gets the first 2 right answers exactly 2
questions. [jm:math-academy-podcast-4-part-2; jm:math-academy-podcast-6-part-3; gap: G-LES.1]

**LES.13** A KP is failed as soon as passing it within 5 questions has become impossible, which is
at its 4th wrong answer. No question is asked that could not change the outcome.
[jm:the-math-academy-way-faq; jm:math-academy-podcast-4-part-2; gap: G-LES.2]

**LES.14** The rule of LES.12 and LES.13 (2 correct, at most 5 questions) is the same for every
KP, every topic and every learner. [jm:the-math-academy-way-faq; gap: G-LES.3]

**LES.15** The next KP starts only after the current one is passed. [book p. 219;
jm:math-academy-podcast-4-part-2]

### End of an attempt

**LES.16** An attempt passes the lesson when its last KP is passed. Passing needs no particular
accuracy beyond the KP rule: a pass with some wrong answers is a full pass. [book p. 75;
book p. 475; jm:math-academy-podcast-6-part-3; jm:the-math-academy-way-faq]

**LES.17** A passed lesson counts the topic as learned at baseline mastery: topics that need it
may now become available, the topic enters spaced repetition (`repetition`) and may appear in
reviews and quizzes, and no remedial work follows, whatever XP the lesson earned. [book p. 75;
book p. 399; jm:the-math-academy-way-faq]

**LES.18** Failing any KP fails the whole lesson and ends the attempt at once; the remaining KPs
are not run in that attempt. [jm:the-math-academy-way-faq]

**LES.19** A failed attempt records its reach (the position of the KP it failed at). A later
attempt has made further progress than the finished attempt just before it exactly when its reach
is higher, or when it passes. `remediation` uses this to tell a plateau from progress. [book pp. 75–76; book p. 300;
jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; jm:the-math-academy-way-faq]

**LES.20** A failed attempt gives the topic no credit: the topic stays unlearned, topics that need
it stay unavailable, and it does not enter spaced repetition. (Any effect of the failure on other
topics' credit belongs to `fire` and `remediation`.) [book p. 211; gap: G-LES.6]

**LES.21** A failed lesson is not offered again straight away; the learner continues with lessons
on other paths that do not depend on it. When it may return, and what remedial work comes first,
is defined in `remediation` (REM.4 to REM.7). [book p. 211; book p. 300; book p. 313;
jm:different-students-need-different-amounts-of-practice; jm:the-math-academy-way-faq]

**LES.22** An attempt that is left unfinished (the learner stops mid-lesson) is neither passed nor
failed; when the lesson is next shown it continues from the same KP with the answers already given
still counting. [gap: G-LES.7]

### Re-attempts

**LES.23** A new attempt at a previously failed lesson starts again from the first KP, with all
answer counts back at zero. [book pp. 75–76; book p. 301; gap: G-LES.8]

**LES.24** A re-attempt uses the same introduction and worked examples as before but different
questions: it picks questions never asked of the learner (LES.26) while the KP's bank still has
some, and only then reuses the one asked longest ago. Among the questions this allows, the pick is
CONT.12's. [book p. 313; jm:the-math-academy-way-faq;
gap: G-LES.5]

### Benchmarks

**LES.25** The method's yardsticks for a well-built course are that about 95% of lesson attempts
pass the first time, about 99% within two attempts, and about 80% of first failures pass on the
second attempt after the pause. These are checks on content and simulations, not rules the engine
enforces. They are averages over the real learners who use the method as intended, not figures any
single learner must reach. A learner who fails more than one lesson in ten is, by the method's own
reckoning, a sign of misuse (REM.28); such a learner lies outside these yardsticks, and a course is
not judged by how that learner fares. [book p. 305; book p. 397; book p. 431; jm:the-math-academy-way-faq; jm:math-academy-podcast-4-part-2]

**LES.26** A question counts as asked of a learner once it has been shown to them in any task:
a lesson attempt, a review, any assessment of QUIZ.51 (quiz, retake, course exam or its retake,
practice test), a diagnostic or a skip check (PLACE.47). LES.10, LES.24, REV.6,
REV.7, QUIZ.15, PLACE.13 and PLACE.41 all read this one history, so a question seen on the diagnostic is not served
again in the lesson while its bank has others. [book p. 313; jm:the-math-academy-way-faq; gap: G-LES.9]

### Reference mode and flags

**LES.27** Reference mode shows a topic's lesson for reading only: its introduction and the worked
example of every KP, with no practice questions. It is open for any learned topic (GRAPH.12), at
any time except during a quiz or a diagnostic: from the menu, from a review or multistep (REV.10,
CONT.44), and from inside a lesson. A quiz counts as under way from its start until it ends, also
while the learner has left it with its clock still running (QUIZ.16, QUIZ.18). A diagnostic counts
only while the learner is answering it: one paused (PLACE.33) blocks nothing, since no question of
it is held open. Inside a lesson, the lesson lists the topic's direct prerequisites and the current
KP's key prerequisites (GRAPH.15); each listed topic can be opened, learned or not. Opening a
lesson in reference mode starts no attempt, is not recorded and changes no state. [book p. 223; book p. 423; book p. 443; book p. 447; book p. 464;
jm:the-math-academy-way-faq; gap: G-LES.10]

**LES.28** Whenever a piece of content is on screen, the learner can send a flag on it saying what
could be explained better. Any item counts (an introduction, a worked example, a multistep's
context, a question or its solution) wherever it is shown: in a lesson, a review, a multistep, a
quiz or its end-of-quiz solutions, a diagnostic, a fact drill, or reference mode opened from
anywhere. A flag holds the item it is about and the learner's own words, is kept for the course's authors,
and is never evidence about the learner: it changes no outcome, credit, schedule or XP.
[book p. 428; jm:the-math-academy-way-faq; gap: G-LES.11]

## Gaps

**G-LES.1** Whether the 2 correct answers in a KP must be in a row. The founder's wording is "two
correct in a span of five", which does not ask for a streak. Default chosen: any 2 correct answers
within the KP count, consecutive or not. Why: matches the plain reading of the only numeric source
on the method's KPs, and a streak rule would add a condition no source states for them. The
founder's "2 or 3 in a row" (jm:tips-for-learning-math-effectively) is advice for a learner working
textbook exercises alone, with no cap on questions; the later wording about the method's own KPs
counts correct answers within a span. (listed in decisions.md)

**G-LES.2** Whether a KP is failed as soon as 2 correct within 5 has become impossible, or only
after the 5th question. Default chosen: fail at the 4th wrong answer. Why: same outcome either way;
an extra question that cannot change the result only costs the learner time. (listed in
decisions.md)

**G-LES.3** Whether the 2-of-at-most-5 rule varies by KP, topic, course level or learner. The
sources give one range ("2-5") for all lessons. Default chosen: one fixed rule everywhere. Why: no
source describes a variation, and the project allows one default per job. (listed in decisions.md)

**G-LES.4** Whether answer time affects passing a lesson. Sources mention timing only for XP
penalties and timed quizzes, and describe lessons as untimed and scaffolded, with timed practice
saved for quizzes once a skill is shown (book p. 293). Default chosen: timing is ignored for pass
and fail inside a lesson. Why: nothing in the sources ties lesson mastery to time. (listed in
decisions.md)

**G-LES.5** How questions are drawn from a KP's bank. Sources say questions are similar to the
worked example, that a re-attempt changes the questions, and that reviews use other questions from
the same pool. Default chosen: no question twice within one attempt; on a re-attempt prefer
questions not yet asked of this learner, reusing the one asked longest ago only once the bank runs
out (the same fallback as G-REV.4); the pick among allowed questions is CONT.12's. Why: the
simplest rule that satisfies "change up the questions". (listed in decisions.md)

**G-LES.6** Whether a failed attempt earns partial credit for its topic. Sources are silent apart
from a small XP award for a nearly passed task. Default chosen: no topic credit from a failed
attempt. Why: the sources treat the lesson as a pass/fail gate to baseline mastery. (listed in
decisions.md)

**G-LES.7** What happens to an attempt the learner leaves unfinished. Sources are silent. Default
chosen: the attempt is kept and continues where it stopped. Why: simplest choice that neither
fails a learner who did not fail nor throws away correct answers. (listed in decisions.md)

**G-LES.8** Whether a re-attempt restarts at KP 1. The book's worked case has the learner pass
Part 1 again on the re-attempt, but no source states it as a rule. Default chosen: always restart
at KP 1. Why: follows that example, and the earlier KPs are refreshed after the delay. (listed in
decisions.md)

**G-LES.9** Which earlier questions count as already seen. Sources: a re-attempt and a review
change the questions; nothing on questions seen in a diagnostic or a quiz. Default chosen: a
question shown in any task counts as asked (LES.26). Why: one history for every task is the
simplest rule, and it keeps a diagnostic question (taken from the last KP's bank, PLACE.13) from
coming back as practice. (listed in decisions.md)

**G-LES.10** What reference mode shows and for which topics. Sources: the lessons of earlier topics
stay open for reading whenever something is forgotten, a learner can click a prerequisite from a
lesson and learn it that way, and opens the lesson in reference mode when stuck in a review or multistep; quizzes allow
no reference. Nothing says what the mode leaves out or whether lessons not yet reached can be
opened. Default chosen: the introduction and worked examples only, for learned topics, anywhere
but quizzes and diagnostics, plus every prerequisite a lesson lists (its direct prerequisites and
the current KP's key prerequisites, even one whose credit was lost). Why: the sources describe
only looking back at taught material; showing the bank's questions would spend the practice questions (LES.26), and opening untaught lessons ahead
would bypass the frontier (LES.6). A diagnostic blocks reference mode only while it is being
answered, not while paused (Q55): the sources ask the learner to take it without outside help yet
allow breaks, nothing is held open across a pause (PLACE.33), and a paused diagnostic in one course
must not take reference mode away from reviews and lessons the learner does meanwhile (REV.10, book
p. 464). A quiz blocks it until it ends, as its clock runs on when left (QUIZ.18). (listed in
decisions.md)

**G-LES.11** Where a flag goes. Sources: learners are encouraged to flag content that could be
explained better, whenever they find such content, and the authors refine content from that
feedback; no task or screen is named. Default chosen: a flag is open on every content item shown,
in any task or in reference mode (Q56: not only in lessons, which would narrow the source); the flag is
kept with the learner's records, naming the content item, for the authors to collect; the engine
does nothing else with it. Why: the sources give the flag only one use, content repair (CONT.32).
(listed in decisions.md)

## Tests

- LES.1: given a course topic, then it has exactly one lesson with an ordered, non-empty list of KPs.
- LES.2: when a lesson runs, then the screens come as intro, KP1 worked example, KP1 questions, KP2
  worked example, KP2 questions, ... in that order.
- LES.3: given lessons with 2, 3, 4 and 5 KPs, when each is run with all answers right, then every
  KP is run in course order and each lesson passes.
- LES.4: when a KP asks questions, then every question comes from that KP's bank.
- LES.5: during a lesson, no question from another KP of the same lesson or from another topic is
  asked while a KP is running.
- LES.6: given a topic whose prerequisites are not learned, then no lesson for it is offered.
- LES.7: given two learners with the same right/wrong answers but very different answer times,
  then both get the same lesson outcome.
- LES.8: after any answer, the next screen shows the result and the full solution before a new
  question, and it stays until the learner asks to go on, however long that takes; the input that
  gives an answer always returns the result and solution screen, never the next question.
- LES.9: a lesson screen never offers a hint, a skip, or an "I don't know" answer; in KP3 after
  two answers, the learner can view the introduction, the worked examples of KP1 to KP3 and the
  solutions of every question answered so far, and an attempt where they do so ends the same as
  one where they do not.
- LES.10: given a KP bank of 10 questions, when a KP runs to 5 questions, then all 5 are different.
- LES.11: for any answer sequence, a KP asks at least 2 and at most 5 questions.
- LES.12: answers R,R pass the KP after 2 questions; R,W,R pass after 3; W,R,W,R pass after 4;
  W,W,W,R,R pass after 5.
- LES.13: answers W,W,W,W fail the KP after 4 questions with no 5th question asked; R,W,W,W
  still asks a 5th question, and a W there fails the KP after 5.
- LES.14: the same answer sequence gives the same KP outcome in KP1 and KP3, in two different
  topics, and for two different learners.
- LES.15: while KP1 is not passed, no KP2 worked example or question is shown.
- LES.16: a lesson whose 3 KPs are passed with answers R,W,R / R,R / W,R,R is passed, the same as
  a lesson answered without mistakes.
- LES.17: after a pass, the topic counts as learned, a topic whose only missing prerequisite it
  was becomes available, and the topic has a repetition state.
- LES.18: given a 4-KP lesson, when KP2 fails, then the attempt ends failed and no KP3 or KP4
  screen is shown.
- LES.19: an attempt failing at KP2 records reach 2; a later attempt failing at KP3 has made
  further progress; one failing at KP2 or KP1 has not.
- LES.20: after a failed attempt, the topic is not learned, its dependants stay unavailable, and
  it has no repetition state.
- LES.21: right after a failed attempt, the next task offered is not the same lesson; a lesson on
  an unrelated available topic can be offered.
- LES.22: given a learner who answers R in KP2 and stops, when the lesson is shown again, then it
  resumes in KP2 and one more R passes that KP.
- LES.23: given an attempt failed at KP3, when the lesson is attempted again, then it starts at
  KP1 with no answers counted.
- LES.24: given a bank of 10 and 4 questions asked in the failed attempt, then the re-attempt asks
  none of those 4 in that KP; given a bank of 3 all used, then the one asked longest ago is
  repeated.
- LES.25: a simulation over the course with a learner model calibrated to the method reports first-
  try and two-try pass rates; these figures are compared with 95% and 99%, not asserted by the
  engine. A simulated learner whose first-try rate falls below 90% is reported as outside the
  yardstick, not as a failure of the course.
- LES.26: given a question Q of T's last KP shown on the diagnostic and T's lesson later taken,
  then Q is not asked in that KP while its bank has another question.
  Given a question Q of T's last KP shown in a skip check and a diagnostic later asking T, then the
  diagnostic does not show Q while that bank has another question.
- LES.27: given a learner in a lesson on T whose KP2 has key prerequisite K, then the lesson lists
  T's prerequisites and K, and opening K shows K's introduction and worked examples with no
  question, starts no attempt and leaves the record unchanged; during a quiz or diagnostic,
  reference mode cannot be opened; from the menu, a topic not learned cannot be opened. Given a quiz
  started and left with its clock running, then reference mode cannot be opened from the menu until
  the quiz ends; given a diagnostic paused on the menu, then a learned topic opens in reference mode
  (from the menu or a review) and the diagnostic resumes unchanged.
- LES.28: given a learner who flags KP2's worked example with a comment, then the flag is kept
  naming that worked example with the comment, and the attempt's outcome, the topic's credit,
  schedule and XP are the same as without the flag. Given a flag on a review question's solution,
  on a multistep's question, on a quiz question while its clock runs, and on a worked example in
  reference mode opened from the menu, then each is kept naming its item, and the review's outcome,
  the multistep's events, the quiz's score and the record's other state are the same as without it;
  the quiz's clock neither stops nor gains time for the flag.
