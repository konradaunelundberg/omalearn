# Quizzes

**Status:** complete

Scope: the quiz task: when a quiz is offered, which topics and questions it holds, its time
limit and conditions, how it is scored, what follows it (remedial reviews and a retake), and what
its answers feed. How a remedial review runs is `reviews` (REV); how a quiz answer moves a
schedule is `repetition` (REP); implicit credit from quiz answers is `fire`; the menu the quiz is
added to is `selection`; conditional placement credit is `placement`; how quiz accuracy shapes the
learning speed is `speed`; the XP a quiz is worth is `xp`. Reporting of quiz results to parents or
authors is outside the engine.

Terms used here:

- **Quiz**: a timed task of several questions, each on a different learned topic, asked without
  teaching, hints or reference material.
- **Original quiz**: a quiz served because one became due (QUIZ.6); as opposed to a retake.
- **Retake**: a second quiz on the same topics as an original quiz, with new questions (QUIZ.27).
- **Eligible topic**: a topic that may appear on a quiz (QUIZ.10).
- **Score**: the fraction of a quiz's questions answered correctly (QUIZ.21).
- **Time per question**: the learner's current time allowance for one quiz question (QUIZ.17);
  a quiz's time limit is this allowance times its number of questions.
- **XP**: the work measure of the `xp` area; about one minute of focused work per XP.

## Statements

### What a quiz is for

**QUIZ.1** Quizzes are a regular part of learning, not a separate exam phase: short quizzes come
often, mixing retrieval, spacing and interleaving in one task. [book p. 223, 285, 287–288; jm:frequent-low-stakes-quizzes-are-such-a-powerful-learning-tool; jm:cognitive-science-of-learning-the-testing-effect; jm:how-to-compress-learning]

**QUIZ.2** A quiz measures how automatic the learner is on topics already learned, under harder
conditions than lessons (timed, fully mixed, after some forgetting), and finds the topics that
need more practice even if the learner could solve them slowly with notes open. [book p. 400, 403–404; jm:the-math-academy-way-faq; jm:frequent-low-stakes-quizzes-are-such-a-powerful-learning-tool]

**QUIZ.3** A quiz gives honest evidence: nothing in the method prepares the learner for the
particular topics just before it, and no part of it is made easier to raise the score. [book p. 404, 458, 463; jm:the-math-academy-way-faq]

**QUIZ.4** Missing some quiz questions is expected and intended; the method aims for learners to
answer roughly 80 to 85 percent of quiz questions correctly. [book p. 343, 404; jm:the-math-academy-way-faq]

**QUIZ.5** Quizzes are a limited dose: most review happens in ordinary reviews and lessons, not
under quiz conditions. [jm:math-academy-podcast-7-part-1; book p. 223]

### When a quiz is offered

**QUIZ.6** An original quiz becomes due when both hold: the learner has earned at least 100 XP
outside quizzes and retakes since the last original quiz ended (or since they began learning, if
they have had none), counted as XP.23 says, and at least 5 topics are eligible (QUIZ.10). XP from
a diagnostic counts toward the 100; XP from quizzes and retakes does not. No quiz becomes due while
another original quiz is on the menu or in progress. [book p. 223, 287, 467; jm:why-not-just-learn-from-a-textbook; jm:8-failure-modes-to-watch-out-for-in-math-learning-resources; gap: G-QUIZ.1]

**QUIZ.7** A due quiz is added to the menu at once, outside the lesson and review places of
`selection` (SEL.1). The menu shows that a quiz is waiting, its number of questions and its time
limit, but never its topics. [book p. 463, 467; jm:the-math-academy-way-faq; gap: G-QUIZ.1]

**QUIZ.8** While a due quiz waits, the learner may do other tasks. Once they have earned 30 XP (XP.23) on
other tasks since the quiz was added, the menu offers only the quiz until it is started; an
unfinished task kept from before (as for lessons and reviews) resumes after the quiz. The quiz is
an added task (SEL.26); hiding the rest of the menu is the one place it overrides SEL.22. [book p. 467; jm:the-math-academy-way-faq; jm:math-academy-podcast-9; gap: G-QUIZ.2]

**QUIZ.9** A quiz runs only once started by the learner; it is never started for them. The method
advises starting a quiz only when there is time to finish it. [book p. 467; jm:the-math-academy-way-faq]

### Which topics and questions

**QUIZ.10** A topic is eligible for a quiz when it has a schedule (REP.5), from any course of the
enrolled course's graph (REP.7), is not on the mastery floor of the enrolled course (GRAPH.33), and got its
schedule at least 24 hours before the quiz is started. [book p. 293, 403, 415; jm:the-math-academy-way-faq; jm:frequent-low-stakes-quizzes-are-such-a-powerful-learning-tool; gap: G-QUIZ.6]

**QUIZ.11** A topic does not need an explicit review before it can appear on a quiz; implicit
credit from lessons is enough. [book p. 278–279; jm:cognitive-science-of-learning-interleaving]

**QUIZ.12** Every eligible topic can be drawn, however long ago it was learned; a quiz is not
limited to topics learned since the previous quiz. [book p. 288, 403; jm:the-math-academy-way-faq; jm:frequent-low-stakes-quizzes-are-such-a-powerful-learning-tool]

**QUIZ.13** Each question of a quiz is on a different topic, so a quiz with N questions covers N
distinct topics. [book p. 448; jm:the-math-academy-way-faq]

**QUIZ.14** A quiz has 10 questions, or one per eligible topic when fewer than 10 are eligible.
Its topics are drawn from the eligible topics uniformly at random without repetition, using the
session seed, when the quiz is started. [book p. 223, 288; jm:math-academy-podcast-6-part-3; gap: G-QUIZ.3; gap: G-QUIZ.6]

**QUIZ.15** The question for a topic comes from that topic's own lesson question banks, so it is
like the lesson's questions but not one of them: one of the topic's KPs is picked with the session
seed, and the question within it is chosen as for reviews (REV.5 to REV.7). [book p. 130, 322; gap: G-QUIZ.7]

### Conditions

**QUIZ.16** A quiz shows no worked examples, no hints and no lesson material, and offers no way to
open a lesson for reference while it runs. The learner is asked to rely on memory alone and to
give a best guess when unsure. [book p. 223, 427; jm:the-math-academy-way-faq]

**QUIZ.17** A quiz has one clock for the whole quiz and no limit per question. Its time limit is
the time per question times its number of questions; the time per question starts at 90 seconds
for every learner, so a 10-question quiz starts with 15 minutes. [book p. 223, 467; jm:why-not-just-learn-from-a-textbook; jm:math-academy-podcast-6-part-3; gap: G-QUIZ.4]

**QUIZ.18** The clock starts when the learner starts the quiz and runs in real time; it cannot be
paused. Leaving the quiz does not stop it. [book p. 467; jm:the-math-academy-way-faq; gap: G-QUIZ.12]

**QUIZ.19** The quiz has no "skip" or "I don't know" answer. Questions come one at a time in the
quiz's order; each needs an answer before the next is shown, and an answer once given is final.
[book p. 464–465; jm:the-math-academy-way-faq; gap: G-QUIZ.8]

**QUIZ.20** The learner is not told during the quiz whether an answer was right. When the quiz
ends, they see every question's result and its worked solution. [book p. 291, 324; gap: G-QUIZ.8]

### Scoring

**QUIZ.21** Each question is right or wrong; there is no partial credit. The score is the number
right divided by the number of questions. Answer time inside the limit plays no part in it.
[book p. 448, 467; jm:how-to-grade-partial-credit; gap: G-QUIZ.9]

**QUIZ.22** A quiz ends when every question is answered or when its time limit is reached,
whichever is first. Any answer given at or after the limit is not accepted; every question not
answered by then counts as wrong. [book p. 467; jm:the-math-academy-way-faq]

**QUIZ.23** If the engine is next asked about the learner at a time past an open quiz's limit, the
quiz is ended as of its limit by QUIZ.22. The learner cannot ask for a fresh attempt instead; the
retake rule of QUIZ.26 applies as for any other score. [book p. 293, 467; jm:the-math-academy-way-faq; gap: G-QUIZ.12]

**QUIZ.24** A quiz passes when its score is at least 0.8; below that the learner did less than
well and earns a retake (QUIZ.26). A pass and the loss of credit on some topics can come from the
same quiz. [book p. 293, 404, 448; jm:the-math-academy-way-faq; gap: G-QUIZ.9]

### Difficulty calibration

**QUIZ.25** Quiz difficulty adapts toward the 80 to 85 percent target through the time per
question. After an original quiz scoring above 0.85, the time per question drops by 10 seconds;
after one scoring below 0.8, it rises by 10 seconds; it always stays between 60 and 120 seconds.
Retakes do not change it. [book p. 343, 404; jm:the-math-academy-way-faq; jm:frequent-low-stakes-quizzes-are-such-a-powerful-learning-tool; jm:math-academy-podcast-6-part-3; gap: G-QUIZ.5]

### After the quiz

**QUIZ.26** When a quiz (original or retake) ends, its missed topics get remedial reviews by
REV.27; they do not depend on the topic being due. [book p. 293, 300, 400, 404–405, 466; podcast; jm:math-academy-podcast-9; jm:the-math-academy-way-faq]

**QUIZ.27** An original quiz that did not pass earns one retake: a quiz on the same topics, in a
new order, with new questions chosen by QUIZ.15 (so none from the original quiz while the bank
allows), and the same time per question as the original. [book p. 293, 313, 322, 404; jm:8-failure-modes-to-watch-out-for-in-math-learning-resources; jm:why-not-just-learn-from-a-textbook; jm:math-academy-podcast-9; jm:math-academy-podcast-1; gap: G-QUIZ.10]

**QUIZ.28** The retake is added to the menu once every remedial review that quiz produced has been
finished (passed or failed) and at least 24 hours have passed since the quiz ended. [book p. 313, 324, 404; jm:the-math-academy-way-faq; gap: G-QUIZ.10]

**QUIZ.29** The retake is an offer, not a requirement: the menu never offers only the retake. It
stays on the menu until taken, and is removed when the next original quiz becomes due. [book p. 293; gap: G-QUIZ.10]

**QUIZ.30** A retake never earns another retake, whatever its score; its missed questions still
get remedial reviews (QUIZ.26). [book p. 293, 324; gap: G-QUIZ.10]

### What quiz answers feed

**QUIZ.31** Each question produces one repetition event on its topic (REP.13): passed when right,
failed when wrong, with quality 1 or 0, at the time of the answer, or at the time limit for a
question left unanswered. The events are applied when the quiz ends, in answer order, each at its
own time; the speed used for them is read once all the quiz's answers are counted (SPEED.18). [book p. 288; gap: G-QUIZ.11]

**QUIZ.32** Each such event sends implicit credit or penalty through the graph once, in the order
the events occur; the flow follows FIRE.10 and FIRE.24, not a separate quiz rule. [book p. 288; gap: G-QUIZ.11]

**QUIZ.33** A wrong answer on a topic credited only conditionally by placement removes that credit
(PLACE.28) while the rest of the quiz still counts. Its event is not applied, and a later question
in the same quiz on a topic that has lost its credit gives no event. [book p. 448; jm:the-math-academy-way-faq]

**QUIZ.34** Quiz and retake answers are kept apart from other answers as assessment results, which the
`speed` area weighs separately; weak quiz results with strong lesson results slow the pace.
[book p. 403; jm:math-academy-podcast-6-part-3; jm:math-academy-podcast-clip-transcripts]

**QUIZ.35** Quiz results feed only this learner's own state. A topic's difficulty measured from
quiz results across many learners is not available to the engine. [book p. 410; gap: G-QUIZ.13]

**QUIZ.36** A quiz is not a review for `selection`'s count of reviews since the last lesson
(SEL.19). [book p. 406]

## Gaps

**G-QUIZ.1** What makes a quiz due. Sources: quick and frequent, an illustrative "15 minutes every
couple of days", XP as the cadence measure (a 30 XP window; practice tests every 500 XP in a test
prep course); about one minute per XP. Default chosen: due after 100 XP earned outside quizzes
since the last original quiz, once at least 5 topics are eligible; one original quiz open at a
time (QUIZ.6, QUIZ.7). Why: at a typical 50 XP a day this is one quiz every couple of days, about
an eighth of study time; counting XP rather than days keeps the share fixed whatever the learner's
pace; 5 topics is the least that makes a mixed quiz. Diagnostic XP counts, since a diagnostic is
work outside quizzes; quiz and retake XP do not, so quizzes never make more quizzes.

**G-QUIZ.2** What happens when the 30 XP window runs out. Sources give the window and say the quiz
has to be taken. Default chosen: after 30 XP on other tasks, the menu offers only the quiz
(QUIZ.8). Why: the simplest reading of a deadline counted in XP; the quiz never expires, so
nothing is lost.

**G-QUIZ.3** Number of questions. Only an illustration of 7 to 12 questions in 15 minutes.
Default chosen: 10, or fewer when fewer topics are eligible (QUIZ.14). Why: the middle of the
illustration; with QUIZ.17 it gives the illustrated 15 minutes.

**G-QUIZ.4** The time limit and its shape. Sources: one clock for the whole quiz (an interrupted
quiz is ended); illustration of 15 minutes; per-question limits are described only for a
separate facts-practice feature. Default chosen: 90 seconds per question at the start, one clock
for the quiz (QUIZ.17). Why: 15 minutes for 10 questions; scaling with length keeps short quizzes
equally timed.

**G-QUIZ.5** How quizzes are made tougher. Sources: difficulty is calibrated toward 80 to 85
percent, tougher after doing well; a properly calibrated time constraint; mechanism not given.
Default chosen: the time per question moves 10 seconds after each original quiz, down above 0.85
and up below 0.8, within 60 to 120 seconds (QUIZ.25). Why: time is the only quiz condition the
sources tie to calibration; the band is the stated target; changing topic or question choice would
need a difficulty measure the sources do not give for a single learner.

**G-QUIZ.6** Which topics. Sources: all learned topics, after the lesson is passed, broad mix,
older topics matter, practised enough to expect automaticity, some forgetting set in. Default
chosen: every scheduled topic off the mastery floor whose schedule began at least 24 hours before,
drawn uniformly with the seed (QUIZ.10, QUIZ.14). Why: uniform draw is the simplest broad mix and
keeps old topics in; 24 hours keep out topics learned in the same sitting, matching the shortest
interval (REP.8).

**G-QUIZ.7** Which question within a topic. Sources: similar to lesson questions, not the same;
retakes use new ones. Default chosen: a KP picked with the seed, question by the review rules
(QUIZ.15). Why: reuses REV.5 to REV.7; no source ranks KPs for quizzes.

**G-QUIZ.8** Order, skipping and feedback inside a quiz. Sources: no "I don't know" button; quizzes
in the research cited give feedback; a tutor goes over the quiz afterwards. Default chosen: one
question at a time, no skipping or going back, results and solutions only at the end (QUIZ.19,
QUIZ.20). Why: simplest flow without a skip; feedback at the end keeps test conditions and still
corrects every mistake before the follow-up reviews.

**G-QUIZ.9** The score and the line for "did well". Sources: right or wrong per question, a quiz
can pass overall, a retake after less than well, target 80 to 85 percent. Default chosen: score
= fraction right; pass at 0.8 or more (QUIZ.21, QUIZ.24). Why: the bottom of the target band;
performing within the target is doing well.

**G-QUIZ.10** Retake scope, timing and limits. Sources: retake after the follow-up reviews, with
different questions of the same types, as an opportunity; failed tasks are retried after a delay
with changed questions. Default chosen: same topics, new questions, same time per question; offered
after all follow-up reviews are finished and 24 hours have passed; optional, dropped when the next
quiz is due; never a second retake; no effect on calibration (QUIZ.25, QUIZ.27 to QUIZ.30). Why:
"retake the quiz" means the same quiz; the 1-day delay matches failed lessons and reviews
(G-REV.5); one retake is what the sources describe; a retake right after reviews would bias
calibration.

**G-QUIZ.11** How a quiz answer moves a schedule. Sources: broad assessments advance spaced
repetition; quiz answers are explicit events. Default chosen: one event per question, pass = right,
quality 1 or 0 (QUIZ.31). Why: REP.12 defines quality as the fraction right of the event's
questions, and each quiz question is the only question on its topic.

**G-QUIZ.12** An interrupted quiz. Sources: the quiz was found completed with unanswered questions
wrong, and no do-over is given; elsewhere a low score earns a retake. Default chosen: the clock
runs in real time and the quiz is ended at its limit; the normal retake rule applies (QUIZ.18,
QUIZ.23). Why: matches the reported behaviour; the no-do-over answer refuses a fresh attempt on
request, not the retake every low score earns.

**G-QUIZ.13** Topic difficulty from quiz results across all learners. The book uses it to set
first intervals; the engine has one learner. Default chosen: not used (QUIZ.35). Why: no population
exists; the `speed` area owns topic difficulty.

## Tests

- QUIZ.1: a learner who keeps working is offered quizzes again and again over time, between
  lessons and reviews.
- QUIZ.2: a quiz served to a learner contains only topics they have learned.
- QUIZ.3: the menu and quiz screens show no topic names before each question is shown.
- QUIZ.4: an original quiz scoring 0.8 or 0.85 (inside the target band) passes and leaves the
  time per question unchanged; only scores outside the band move it (QUIZ.25).
- QUIZ.5: over a run of 1000 XP with 30 topics learned, quiz tasks are far fewer than review tasks.
- QUIZ.6: with 99 XP earned since the last quiz and 12 eligible topics, no quiz is due; after 1
  more XP one is. With 200 XP and 4 eligible topics, none is due until a 5th topic becomes eligible.
  With 60 XP from a diagnostic, 30 from a retake and 40 from lessons, 100 count and a quiz is due.
- QUIZ.7: when a quiz becomes due, the menu holds it in addition to up to 3 lessons and 3 reviews,
  showing "10 questions, 15 minutes" and no topics.
- QUIZ.8: with a quiz added, after 29 XP on other tasks the menu still holds other tasks; after
  30 XP it holds only the quiz.
- QUIZ.9: a quiz on the menu for a week without being started stays unstarted, produces no events
  and no remedial reviews.
- QUIZ.10: a topic whose lesson was passed 2 hours before the quiz starts is never drawn; one
  passed 25 hours before can be; a mastery-floor topic never is; a topic of another graph never is.
- QUIZ.11: a topic learned 3 days ago with no review yet can be drawn.
- QUIZ.12: with 20 eligible topics of which 15 were learned before the previous quiz, those 15 are
  drawn with the same probability as the other 5.
- QUIZ.13: no quiz has two questions on the same topic.
- QUIZ.14: with 30 eligible topics a quiz has 10 questions; with 7 it has 7, one per topic; the
  same seed and state give the same topics.
- QUIZ.15: a quiz question on topic T comes from one of T's KP banks and is not a question the
  learner answered in T's lesson while the bank has another.
- QUIZ.16: quiz screens offer no hint, worked example or lesson link.
- QUIZ.17: a 10-question quiz for a new learner has a 900-second limit; a 6-question quiz 540.
- QUIZ.18: a quiz started at t and left alone ends at t + its limit, not later.
- QUIZ.19: the screen offers no skip; the next question appears only after an answer; an earlier
  answer cannot be changed.
- QUIZ.20: no right/wrong is shown until the quiz ends; then each question shows its result and
  solution.
- QUIZ.21: 7 right of 10 gives score 0.7, whatever the time taken per answer.
- QUIZ.22: 6 answered (5 right) of 10 when the clock runs out gives score 0.5; an answer sent 1
  second after the limit is rejected.
- QUIZ.23: a learner leaves after 3 answers and returns a day later: the quiz is ended as of its
  limit, the 7 unanswered are wrong, and a retake follows by QUIZ.27, not a fresh quiz.
- QUIZ.24: score 0.8 passes with no retake; 0.7 earns a retake.
- QUIZ.25: time per question 90; an original quiz scores 0.9: next is 80; then 0.7: back to 90;
  then 0.82: stays 90. At 60, a score of 1.0 leaves it 60. A retake scoring 1.0 changes nothing.
- QUIZ.26: a quiz missing topics A and B adds one remedial review on A and one on B straight
  away, even if neither is due.
- QUIZ.27: an original quiz on topics T1..T10 scoring 0.6 earns a retake on T1..T10 with no
  question repeated from the original while each bank has others.
- QUIZ.28: the retake does not appear while one of the quiz's remedial reviews is unfinished, nor
  before 24 hours after the quiz ended; it appears once both hold.
- QUIZ.29: with a retake on the menu, other tasks are still offered; when the next quiz becomes
  due, the retake is gone.
- QUIZ.30: a retake scoring 0.3 earns no further retake but adds remedial reviews for its misses.
- QUIZ.31: a right answer on topic A at time t gives A a passed event with quality 1 at t; an
  unanswered question on B gives B a failed event with quality 0 at the time limit.
- QUIZ.32: a right answer on A, which encompasses B, credits B by FIRE.14 before the next answer's
  event is applied.
- QUIZ.33: a wrong answer on a conditionally placed topic removes its credit (PLACE.28) and gives
  no repetition event, while the quiz still passes on a score of 0.9.
- QUIZ.34: the speed area receives quiz and retake answers marked as assessment answers.
- QUIZ.31 (timing): a quiz answered right on A at t1 and B at t2 applies A's event at t1 then B's at
  t2, both at quiz end, with the speed counted after both answers.
- QUIZ.35: two learners with identical histories get identical quizzes and schedules whatever
  other learners did.
- QUIZ.36: review, quiz, review gives a reviews-since-lesson count of 2.
