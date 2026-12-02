# Quizzes

**Status:** complete

Scope: the quiz task: when a quiz is offered, which topics and questions it holds, its time
limit and conditions, how it is scored, what follows it (remedial reviews and a retake), and what
its answers feed; and the other timed assessments built the same way: course exams (midterms and
finals) and the practice tests of a test-prep course. How a remedial review runs is `reviews` (REV); how a quiz answer moves a
schedule is `repetition` (REP); implicit credit from quiz answers is `fire`; the menu the quiz is
added to is `selection`; conditional placement credit is `placement`; how quiz accuracy shapes the
learning speed is `speed`; the XP a quiz is worth is `xp`; the review period before a final exam is
`selection` (SEL.31). Reporting of results to parents or authors, and the supervision of an exam
sitting, are outside the engine.

Every term is defined once, in `glossary.md`.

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
outside assessments since the last original quiz ended (or since they began learning, if
they have had none), counted as XP.23 says, and at least 5 topics are eligible (QUIZ.10). XP from
a diagnostic counts toward the 100; XP from any assessment (QUIZ.51) does not. No quiz becomes due while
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

**QUIZ.52** A quiz or retake waiting on the menu is removed from it, unrun, as soon as none of the
topics it could ask would be eligible (QUIZ.10, QUIZ.27) were it started then; QUIZ.8's hold on the
menu goes with it. It produces no events, no remedial reviews and no retake, and leaves the time per
question as it was. For an original quiz the count of QUIZ.6 still runs from the last original
quiz that ended, so a new one is due as soon as QUIZ.6 holds again. [gap: G-QUIZ.3]

### Which topics and questions

**QUIZ.10** A topic is eligible for a quiz when it has a schedule (REP.5), from any course the
learner has learned in, in the enrolled course's graph or in another one whose course pack is
present (REP.7, SEL.8), is not on the mastery floor of the enrolled course (GRAPH.33), and got its
schedule at least 24 hours before the quiz is started. [book p. 293, 403, 409, 415; jm:the-math-academy-way-faq; jm:frequent-low-stakes-quizzes-are-such-a-powerful-learning-tool; gap: G-QUIZ.6]

**QUIZ.11** A topic does not need an explicit review before it can appear on a quiz; implicit
credit from lessons is enough. [book p. 278–279; jm:cognitive-science-of-learning-interleaving]

**QUIZ.12** Every eligible topic can be drawn, however long ago it was learned; a quiz is not
limited to topics learned since the previous quiz. [book p. 288, 403; jm:the-math-academy-way-faq; jm:frequent-low-stakes-quizzes-are-such-a-powerful-learning-tool]

**QUIZ.13** Each question of a quiz is on a different topic, so a quiz with N questions covers N
distinct topics. [book p. 448; jm:the-math-academy-way-faq]

**QUIZ.14** A quiz has 10 questions, or one per eligible topic when fewer than 10 are eligible,
however few that is when the quiz is started (the 5 of QUIZ.6 is only needed for it to become due).
Its topics are drawn from the eligible topics by QUIZ.37, using the session seed, when the quiz is
started. [book p. 223, 288; jm:math-academy-podcast-6-part-3; gap: G-QUIZ.3; gap: G-QUIZ.6]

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
Nothing stands in for an answer: a learner who is unsure gives a best guess (QUIZ.16), and a
question left unanswered stays open until the time limit ends the quiz (QUIZ.22).
[book p. 427, 464–465; jm:the-math-academy-way-faq; gap: G-QUIZ.8]

**QUIZ.20** The learner is not told during the quiz whether an answer was right. When the quiz
ends, they see every question's result and its worked solution. A stepped question still unfolds
part by part (CONT.27), with no part marked, and its result is the whole question's.
[book p. 291, 324; gap: G-QUIZ.8]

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
allows), and the same time per question as the original. Only those of the original's topics that
are eligible (QUIZ.10) when the retake is started are asked: one that has lost its schedule since
(PLACE.29, REM.16) is left out, as a quiz asks only learned topics (QUIZ.2), and the time limit
counts only the questions asked (QUIZ.17). [book p. 293, 313, 322, 404; jm:8-failure-modes-to-watch-out-for-in-math-learning-resources; jm:why-not-just-learn-from-a-textbook; jm:math-academy-podcast-9; jm:math-academy-podcast-1; gap: G-QUIZ.10]

**QUIZ.28** The retake is added to the menu once every remedial review that quiz produced has been
finished (passed or failed) or dropped because its topic lost its schedule (REM.31), and at least 24 hours have passed since the quiz ended. [book p. 313, 324, 404; jm:the-math-academy-way-faq; gap: G-QUIZ.10]

**QUIZ.29** The retake is an offer, not a requirement: the menu never offers only the retake. It
stays on the menu until taken. An earned retake is removed when the next original quiz becomes
due, whether it is on the menu or still waiting for QUIZ.28. [book p. 293; gap: G-QUIZ.10]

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
(PLACE.28) while the rest of the quiz still counts. As for every such failure (PLACE.29), the
answer's failed event is applied first, with its implicit penalty (QUIZ.32), and the credit is
removed right after it, before the next answer's event; a later question in the same quiz on a
topic that has lost its credit gives no event. [book p. 448; jm:the-math-academy-way-faq]

**QUIZ.34** Quiz and retake answers are kept apart from other answers as assessment results, which the
`speed` area weighs separately; weak quiz results with strong lesson results slow the pace.
[book p. 403; jm:math-academy-podcast-6-part-3; jm:math-academy-podcast-clip-transcripts]

**QUIZ.35** Quiz results feed only this learner's own state. A topic's difficulty pooled from
assessment results across many learners is not computed by the engine; where the course pack
gives it, `speed` uses it (SPEED.15). [book p. 410; gap: G-QUIZ.13]

**QUIZ.36** A quiz is not a review for `selection`'s count of reviews since the last lesson
(SEL.19). [book p. 406]

### Spreading the topics of an assessment

**QUIZ.37** The topics of an assessment are drawn one at a time with the session seed. Each draw
is uniform over the topics still available to it (for a quiz, the eligible topics of QUIZ.10 not
yet drawn) whose module (GRAPH.32) has so far been used by the fewest of this assessment's topics;
modules of different graphs are different modules. So no two questions share a module while some
available topic lies in an unused module, and a topic's age plays no part. [book p. 223, 288, 403; jm:the-math-academy-way-faq; jm:math-academy-podcast-6-part-3; gap: G-QUIZ.6]

**QUIZ.38** Marks that two topics are easily confused (SEL.24) play no part in drawing an
assessment's topics: confusable topics may come in the same assessment, where telling them apart
is part of what is practised. [book p. 247–250, 288, 473–474; jm:cognitive-science-of-learning-interleaving; gap: G-QUIZ.14]

### Course exams: midterms and finals

**QUIZ.39** Any course can have course exams for a learner: midterms and a final exam, built from
the course's own questions by the rules of this area, not written separately. Two settings per
learner and course decide which: the final exam, off until switched on, and a list of midterm
markers, course progress values (XP.27) above 0 and below 1, empty until set. The learner can
change them, and so can a parent or teacher who directs the learner's work, as for the daily goal
(XP.24). N evenly spaced midterms are the markers 1/(N+1), 2/(N+1), ..., N/(N+1). [jm:math-academy-podcast-1; jm:math-academy-podcast-9; jm:math-academy-podcast-6-part-3; gap: G-QUIZ.15]

**QUIZ.40** When the enrolled course's progress (XP.27) first reaches a midterm marker set before
that moment, a midterm becomes due and is added to the menu (SEL.26), showing its number of
questions and time limit but never its topics. Markers reached together give one midterm, and no
midterm becomes due while another midterm of the same course is on the menu or in progress; a
marker reached meanwhile is spent. Markers look ahead from when they are set: one set or moved to a
value at or below the course's progress at that moment is spent with no midterm. Markers are judged
only while the course is enrolled; any the course's progress passed while the learner was in another
course (GRAPH.38) count as reached together when it is enrolled again, so one midterm comes then.
[jm:math-academy-podcast-9; gap: G-QUIZ.15]

**QUIZ.41** While a course is in its review period (SEL.31), its final exam becomes due, and is
added to the menu like a midterm, once every topic of the course has had a passed repetition
event, explicit or implicit (REP.13), since the review period began. [jm:math-academy-podcast-6-part-3; jm:math-academy-podcast-1; gap: G-QUIZ.16]

**QUIZ.42** A course exam asks one question on each of its topics (QUIZ.13), drawn by QUIZ.37 from
the eligible topics (QUIZ.10) that belong to the course, when it is started; the question for each
comes by QUIZ.15. It has one question per module of the course holding an eligible topic, but never
fewer than a quiz would have from the same topics (QUIZ.14). Its time limit is the learner's
current time per question (QUIZ.17) times its number of questions. A due course exam or exam retake
is never withdrawn for lack of eligible topics (QUIZ.52 is for quizzes and their retakes): while none
of the topics it could ask is eligible, it stays due, off the menu, and cannot be started; it is back
on the menu as soon as one is. [jm:math-academy-podcast-1; jm:math-academy-podcast-6-part-3; gap: G-QUIZ.17]

**QUIZ.43** A due course exam waits on the menu until the learner starts it; the menu is never
reduced to it (QUIZ.8 is for quizzes only), and other tasks go on as usual. Whoever may change the
exam settings (QUIZ.39) may give a due exam a start window, a time from which and a time until
which it can be started; outside the window it is shown but cannot be started, and with no window it
can be started at any time. The window is kept per course with the exam settings and holds for
every due exam and exam retake of that course until it is changed or cleared; one that has ended
keeps a later exam from being started until a new window is given. Only the enrolled course's due
exams and exam retakes are on the menu; those of another course stay due, off the menu, until it is
enrolled again. Once started, it runs under QUIZ.16 to QUIZ.23 like a quiz.
[jm:math-academy-podcast-1; jm:math-academy-podcast-9; gap: G-QUIZ.15]

**QUIZ.44** A course exam passes when its score (QUIZ.21) is at least 0.9. Its missed questions get
remedial reviews (QUIZ.26). It does not change the time per question (QUIZ.25). [jm:math-academy-podcast-6-part-3; gap: G-QUIZ.17]

**QUIZ.45** A failed midterm earns one retake by QUIZ.27, QUIZ.28 and QUIZ.30; it is an offer, never
the only task on the menu, and is removed when the course's next midterm becomes due. A failed final
exam earns a retake by QUIZ.27 and QUIZ.28, and every failed final retake earns another the same
way, until a final is passed; a final retake stays on the menu until it is taken. A final retake
asks only the original final's topics (QUIZ.27), never others of the course. A final and its retakes
exist only during the review period (SEL.31): when it ends without a pass they leave the menu. Since
every topic of a final is a course topic, one losing its schedule ends the period, so no final
retake is ever waiting with none of its topics eligible. [jm:math-academy-podcast-6-part-3; jm:math-academy-podcast-1; gap: G-QUIZ.17]

**QUIZ.46** Passing the final exam, original or retake, ends the course's review period, so the
course is complete, its progress is 100% (XP.27), and promotion follows (GRAPH.37); until then the course is not complete, though
its instruction phase is done. A final in progress when its period ends (a topic lost its credit
during it) still counts as passed if it passes, and earns no retake if it fails. Switching the final
exam off ends a review period at once; switching it on for a course whose instruction phase is done
and which has no passed final starts one (SEL.31). Midterms change nothing in selection. [jm:math-academy-podcast-6-part-3; gap: G-QUIZ.16]

### Practice tests

**QUIZ.47** A course may be marked by its author as having practice tests that imitate an outside
exam. The mark gives the full test's number of questions, its time limit, and a score table that
turns a number right out of the full number into an estimated score on that exam.
[jm:math-academy-podcast-7-part-1; jm:math-academy-podcast-6-part-3; jm:the-math-academy-way-faq; gap: G-QUIZ.18]

**QUIZ.48** While a course with practice tests is the enrolled course, a practice test becomes due
each time the learner has earned 500 XP (XP.23) on tasks other than practice tests while that
course was enrolled, counted since the last practice test of that course ended, or from the first
time it was enrolled if none has ended. XP earned while another course is enrolled does not count,
and a change of course neither drops the count nor starts it again: it goes on from where it stood
when the course is enrolled again. A due practice test is added to the menu and waits there until
started, the menu never being reduced to it; no practice test becomes due while another is due or
in progress. One due when the learner moves to another course stays due, off the menu, until the
course is enrolled again, as a course exam does (QUIZ.43). [jm:the-math-academy-way-faq; gap: G-QUIZ.18]

**QUIZ.49** A practice test asks one question on each of its topics (QUIZ.13), drawn by QUIZ.37
from the eligible topics (QUIZ.10) of the course and of its lower courses (GRAPH.39), so its
questions spread over the modules; questions come by QUIZ.15. It has the marked number of questions,
or one per available topic when fewer are available, and then its time limit is the marked one
scaled by the same fraction. It runs under QUIZ.16 to QUIZ.23, and neither uses nor changes the time
per question. A due practice test is never withdrawn for lack of eligible topics: while none of the
course's or its lower courses' topics is eligible, it stays due, off the menu, and cannot be
started; it is back on the menu as soon as one is, as for a course exam (QUIZ.42).
[jm:math-academy-podcast-6-part-3; jm:math-academy-podcast-7-part-1; gap: G-QUIZ.18]

**QUIZ.50** A practice test has no pass or fail and no retake. Its missed questions get remedial
reviews (QUIZ.26). Its estimated score is the table value for its number right, first scaled to the
full number of questions and rounded to the nearest whole number, halves up, when the test was
shorter. While the course is enrolled, the latest estimated score is shown in place of the
course's progress share (XP.27), and before the first practice test the place says there is no
estimate yet. The estimate is a reading of the test's number right and number of questions through
the course's current mark, as progress is a reading of the learner's state through the current
graph: a mark changed by its author changes the estimates shown for earlier tests too, and a course
whose mark is removed shows its progress share like any course without practice tests. [jm:math-academy-podcast-7-part-1; jm:math-academy-podcast-6-part-3; book p. 400; gap: G-QUIZ.18]

### What every assessment shares

**QUIZ.51** Quizzes, retakes, course exams and their retakes, and practice tests are the
assessments. The answers of every assessment feed the learner's state as quiz answers do (QUIZ.31 to
QUIZ.35): one repetition event per question, flow through the graph, loss of conditional credit,
and assessment answers for `speed`. None of them counts as a review for SEL.19 (QUIZ.36), and only
one assessment is in progress at a time. Their XP is given by XP.7. [book p. 288, 400; jm:math-academy-podcast-6-part-3; gap: G-QUIZ.17]

## Gaps

**G-QUIZ.1** What makes a quiz due. Sources: quick and frequent, an illustrative "15 minutes every
couple of days", XP as the cadence measure (a 30 XP window; practice tests every 500 XP in a test
prep course); about one minute per XP. Default chosen: due after 100 XP earned outside quizzes since
the last original quiz, once at least 5 topics are eligible; one original quiz open at a time
(QUIZ.6, QUIZ.7). Why: at a typical 50 XP a day this is one quiz every couple of days, about an
eighth of study time; counting XP rather than days keeps the share fixed whatever the learner's
pace; 5 topics is the least that makes a mixed quiz. Diagnostic XP counts, since a diagnostic is
work outside quizzes; XP from quizzes, retakes and the other assessments (course exams and practice
tests included) does not, so tests never make more quizzes. The sources give only "quick, frequent",
the illustrative 15 minutes every couple of days and XP-counted cadences (the 30 XP window, practice
tests every 500 XP); "a speed bump when you need them" (podcast 7-1) names no trigger.

**G-QUIZ.2** What happens when the 30 XP window runs out. Sources give the window and say the quiz
has to be taken. Default chosen: after 30 XP on other tasks, the menu offers only the quiz
(QUIZ.8). Why: the simplest reading of a deadline counted in XP; the quiz never expires, so
nothing is lost. The window is the only number and no source says what ends it.

**G-QUIZ.3** Number of questions. Only an illustration of 7 to 12 questions in 15 minutes.
Default chosen: 10, or fewer when fewer topics are eligible (QUIZ.14). Why: the middle of the
illustration; with QUIZ.17 it gives the illustrated 15 minutes; no other count is given. Q27:
topics can lose their schedule while a quiz waits; it is then started with whatever is eligible,
however few, and a waiting quiz or retake with nothing left to ask leaves the menu unrun
(QUIZ.52). Why: QUIZ.14 already scales the quiz down; a quiz with no question measures nothing
(QUIZ.2), and keeping it would leave a menu reduced by QUIZ.8 to a task that cannot start.

**G-QUIZ.4** The time limit and its shape. Sources: one clock for the whole quiz (an interrupted
quiz is ended); illustration of 15 minutes; per-question limits are described only for a
separate facts-practice feature. Default chosen: 90 seconds per question at the start, one clock
for the quiz (QUIZ.17). Why: 15 minutes for 10 questions; scaling with length keeps short quizzes
equally timed. Only the math-facts feature times single questions (FACT.15).

**G-QUIZ.5** How quizzes are made tougher. Sources: difficulty is calibrated toward 80 to 85
percent, tougher after doing well; a properly calibrated time constraint; mechanism not given.
Default chosen: the time per question moves 10 seconds after each original quiz, down above 0.85
and up below 0.8, within 60 to 120 seconds (QUIZ.25). Why: time is the only quiz condition the
sources tie to calibration; the band is the stated target; changing topic or question choice would
need a difficulty measure the sources do not give for a single learner. Podcast 6-3 says
accuracy shapes "what kind of quizzes to give" without a mechanism.

**G-QUIZ.6** Which topics. Sources: all topics the learner has
learned "on the system", not only recent ones, after the lesson is passed, a wide variety and broad
mix, older topics matter, practised enough to expect automaticity, some forgetting set in; for
generated exams the founders count two questions from one module as too close and spread them out
(podcast 6-3). Default chosen: every scheduled topic of every graph the learner has learned in
(with no limit to the enrolled course's graph, which the sources never set, as REP.7 and SEL.8
set none for reviews), off the enrolled course's mastery floor, whose schedule
began at least 24 hours before; drawn with the seed, each draw uniform among the topics whose module
is least used so far (QUIZ.10, QUIZ.14, QUIZ.37). Why: "on the system" covers every course;
spreading over modules is the one spread rule the sources apply to generated tests and the plainest
reading of "wide variety", and within that the draw stays uniform, so old topics count as much as
new; 24 hours keep out topics learned in the same sitting, matching the shortest interval (REP.8).

**G-QUIZ.7** Which question within a topic. Sources: similar to lesson questions, not the same;
retakes use new ones. Default chosen: a KP picked with the seed, question by the review rules
(QUIZ.15). Why: reuses REV.5 to REV.7; no source ranks KPs for quizzes.

**G-QUIZ.8** Order, skipping and feedback inside a quiz. Sources: no "I don't know" button; quizzes
in the research cited give feedback; a tutor goes over the quiz afterwards. Default chosen: one
question at a time, no skipping or going back, results and solutions only at the end (QUIZ.19,
QUIZ.20). Why: simplest flow without a skip; feedback at the end keeps test conditions and still
corrects every mistake before the follow-up reviews. The sources speak of quizzes
followed by corrective feedback and a tutor going over them, never of feedback inside a quiz.

**G-QUIZ.9** The score and the line for "did well". Sources: right or wrong per question, a quiz
can pass overall, a retake after less than well, target 80 to 85 percent. Default chosen: score
= fraction right; pass at 0.8 or more (QUIZ.21, QUIZ.24). Why: the bottom of the target band;
performing within the target is doing well. The 90% of podcast 6-3 is
said of the final exam only (QUIZ.44).

**G-QUIZ.10** Retake scope, timing and limits. Sources: retake after the follow-up reviews, with
different questions of the same types, as an opportunity; failed tasks are retried after a delay
with changed questions. Default chosen: same topics, new questions, same time per question; offered
after all follow-up reviews are finished and 24 hours have passed; optional, dropped when the next
quiz is due; never a second retake; no effect on calibration (QUIZ.25, QUIZ.27 to QUIZ.30). Why:
"retake the quiz" means the same quiz; the 1-day delay matches failed lessons and reviews
(G-REV.5); one retake is what the sources describe; a retake right after reviews would bias
calibration. "Different problems of the same types" (2026) means the same
quiz with new questions. Q26: a topic that lost its schedule since the original is left out of
the retake (QUIZ.27): a quiz asks learned topics (QUIZ.2), and the lost topic is relearned by its
lesson instead. Q28: a retake still waiting for its reviews or its 24 hours is dropped at the next
quiz too (QUIZ.29): the sources never let one quiz's retake outlive the next quiz, and one rule
for both states is the simplest. Q33: a quiz read from an old record (the record contract's
version 1) is an original quiz, and one that did not pass earns its retake like any other: the
retake exists to recheck failed material after its remedial reviews (book p. 293, 404), that
material was failed just the same, and the retake is only an offer, gone at the next quiz.

**G-QUIZ.11** How a quiz answer moves a schedule. Sources: broad assessments advance spaced
repetition; quiz answers are explicit events. Default chosen: one event per question, pass = right,
quality 1 or 0 (QUIZ.31). Why: REP.12 defines quality as the fraction right of the event's
questions, and each quiz question is the only question on its topic.

**G-QUIZ.12** An interrupted quiz. Sources: the quiz was found completed with unanswered questions
wrong, and no do-over is given; elsewhere a low score earns a retake. Default chosen: the clock
runs in real time and the quiz is ended at its limit; the normal retake rule applies (QUIZ.18,
QUIZ.23). Why: matches the reported behaviour; the no-do-over answer refuses a fresh attempt on
request, not the retake every low score earns. The same FAQ (p. 404) promises a
retake after the follow-up reviews, and the 2024 post already had it.

**G-QUIZ.13** Topic difficulty from quiz results across all learners. The book uses it to set
first intervals; the engine has one learner. Default chosen: not pooled by the engine (QUIZ.35); a
figure given with the course pack enters speed (SPEED.15, G-SPEED.6). Why: no population exists in
one learner's record; the `speed` area owns topic difficulty.

**G-QUIZ.14** Confusable topics in an assessment. Sources: non-interference
keeps related material apart while it is being learned (book pp. 247–250, 321) and is applied to
lessons (SEL.24); interleaving on reviews and assessments mixes topics so the learner learns to
match each problem with its technique, similar-looking problems included (book p. 288, glossary
pp. 473–474); no source keeps confusable topics out of one quiz. Default chosen: confusion marks
play no part in the draw (QUIZ.38); module spread (QUIZ.37) still applies. Why: keeping them apart
would remove the discrimination practice the sources want from mixed tests.

**G-QUIZ.15** Course exam settings, midterm timing and scheduling. Sources: Math Academy has
midterms and finals generated like quizzes, with retakes; taken where a school wants them and not
yet on for everyone; a learner cannot yet ask for one from the screen; midterms first came N evenly
spaced per learner, then at progress markers chosen for the class (a 50% mark, fine to take at 53%);
unlike quizzes they have no 30 XP window but are scheduled by the teacher into class time, a start
date and a class period (podcasts 1, 6-3, 9). Default chosen: per learner and course, a final exam
switch (off) and midterm markers (none), changed by the learner or the adult directing the work as
for the daily goal; a midterm due when progress first reaches a marker; one midterm at a time; an
optional start window; exams wait without being forced (QUIZ.39, QUIZ.40, QUIZ.43). Why: the
settings are the closest single-learner form of "if you're taking a final exam" and of school-chosen
markers; N evenly spaced is one way to fill the markers; the start window is the teacher's
scheduling reduced to what the engine can check (when it may start); supervision of the sitting
stays outside. Q71: the window stays with the course until changed, not with one exam: the sources
want exams sat in class, never begun at home unscheduled (podcasts 1, 9), and a window that has ended
holds the next exam until the adult sets its time, which is their per-exam scheduling and
postponing; one lapsing with each exam would leave the next open to any start. Q73: exams and
markers are the enrolled course's only, as progress (XP.27), the review period's early reviews
(SEL.30) and practice tests (QUIZ.48) are; an exam due in a course left for another waits for the
return. Q74: markers look ahead; the sources set them for the class before it gets there (podcast
9), and one set below the learner's progress was never reached after it was set; the late start
the source allows (50% taken at 53%) is a due midterm waiting, which it does.

**G-QUIZ.16** When the final exam is offered. Sources: a pure review period after the instruction
phase, then the final; how much review is needed was an open question for the founders; one
learner's remaining review period was read from data as about 170 XP, four or five days, so it
varies by learner (podcasts 1, 6-3). Default chosen: the final becomes due once every course topic
has had a passed explicit or implicit repetition event since the period began (QUIZ.41); passing it
ends the period (QUIZ.46). Why: no length is given; a review of the whole course before a
whole-course exam is the literal reading of "pure review period", it is met by the period's own
early reviews (SEL.30) lowest memory first, and its length then depends on the course and the
learner, as the sources' example shows. Q70: a topic that loses its credit ends the period, and the
count restarts with the next one (G-SEL.14). Q76: until a final is passed the course is not
complete, only its instruction phase done (GRAPH.37, G-GRAPH.14); a final already running when its
period ends is scored as usual, but only a pass counts, since a retake belongs to a period.

**G-QUIZ.17** Course exam length, pass line, retakes and effects. Sources:
generated like quizzes, with retakes; below about 90% on the final means remediation on the misses
and then the final again; midterms and finals help set the pace; questions too close in one module
should be spread. Default chosen: one question per course module with an eligible topic, never fewer
than a quiz; the quiz time per question; pass at 0.9 for midterms and finals; misses get remedial
reviews; a failed midterm gets one optional retake, a failed final gets retakes until one passes;
answers count as quiz answers; no recalibration; quiz XP per question (QUIZ.42, QUIZ.44, QUIZ.45,
QUIZ.51, XP.7). Why: one question per module covers the whole course without a new number and is
the module spread taken to its end; 0.9 is the one exam number given, used for midterms too since
they are built the same way; "take the final again" until passed keeps the review period finite in
purpose; a midterm retake follows the quiz pattern; calibration stays tied to original quizzes only. Q72:
an exam or exam retake with no eligible topic stays due off the menu instead of leaving it as a quiz
does (QUIZ.52): it is due because of the course (a marker, the period), not a topic count; the lack
is brief (a topic learned in the last day is eligible a day later, one that lost credit comes back
by its lesson); withdrawing a final would bring it straight back (QUIZ.41 still holds) and
withdrawing a midterm would lose a marker the adult chose; no exam holds the menu (QUIZ.43), the
reason QUIZ.52 removes quizzes. Q75: a final retake keeps the original's topics (QUIZ.27), as the
source's "take the final again" asks; while its period lasts they cannot all lose their schedules
(that ends it), so none needs rebuilding.

**G-QUIZ.18** Practice tests. Sources: the SAT prep
course, reached by promotion from the fundamentals course, shows an estimated SAT score instead of a
progress percentage and gives full-length mock exams every 500 XP, made from questions already in
the system to imitate the real exam and spread across modules; they are not aimed at weak points;
timed assessments are followed up on every missed question (FAQ; podcasts 6-3, 7-1; book p. 400).
Default chosen: an author's mark per course with the full length, time limit and score table; due
every 500 XP of other work while the course is enrolled, waiting without being forced; topics from
the course and its lower courses spread by module; no pass, fail or retake; remedial reviews on
misses; the latest estimate shown in place of the progress share; quiz XP per question, banded as
passed at the quiz line (QUIZ.47 to QUIZ.50, XP.7, XP.10). Why: length, time and score scale belong
to the outside exam, so the author supplies them; 500 XP is the stated cadence; lower courses hold
the fundamentals the outside exam also covers; the follow-up reviews are the method's answer to any
missed timed question; nothing in the sources forces, passes or retakes a practice test.
Silent too on leaving the course, on a due test with no eligible topic, and on a changed score
table (Q77-Q79). Chosen: the 500 XP count is of work done while the course is enrolled and pauses
while another course is, and a due test waits off the menu, as a course exam does (QUIZ.43); a due
test with no eligible topic waits off the menu, as a course exam does (QUIZ.42); the estimate is
read from the recorded number right through the current mark, so nothing beyond right or wrong per
question is kept. Why: "every 500 XP" is the course's own cadence, so time spent elsewhere neither
earns nor erases a test; both exam rules are already in the spec, so no new mechanism is added;
the estimate is a display drawn from right-or-wrong answers, like progress, and a corrected table
gives the learner a better estimate.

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
  passed 25 hours before can be; a mastery-floor topic never is; a topic learned in a course of
  another graph, whose pack is present, can be; one of a graph whose pack is missing never is.
- QUIZ.11: a topic learned 3 days ago with no review yet can be drawn.
- QUIZ.12: with 20 eligible topics, each in a module of its own, of which 15 were learned before the
  previous quiz, those 15 are drawn with the same probability as the other 5.
- QUIZ.13: no quiz has two questions on the same topic.
- QUIZ.14: with 30 eligible topics a quiz has 10 questions; with 7 it has 7, one per topic; the
  same seed and state give the same topics; a quiz due with 5 eligible topics, 2 of which lose
  their schedule before it is started, starts with 3 questions and a limit of 3 times the time per
  question.
- QUIZ.15: a quiz question on topic T comes from one of T's KP banks and is not a question the
  learner answered in T's lesson while the bank has another.
- QUIZ.16: quiz screens offer no hint, worked example or lesson link.
- QUIZ.17: a 10-question quiz for a new learner has a 900-second limit; a 6-question quiz 540.
- QUIZ.18: a quiz started at t and left alone ends at t + its limit, not later.
- QUIZ.19: the screen offers no skip; the next question appears only after an answer; an earlier
  answer cannot be changed; an attempt to answer "I don't know" marks nothing and leaves the same
  question open.
- QUIZ.20: no right/wrong is shown until the quiz ends; then each question shows its result and
  solution. A stepped question answered R,W shows part 2 after part 1, then the next
  question, with no part marked; the summary lists it once, wrong.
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
  question repeated from the original while each bank has others; if T3 lost its schedule
  (PLACE.29) before the retake is started, the retake asks T1, T2 and T4..T10, 9 questions in 9
  times the time per question, and its score is out of 9. A failing quiz replayed from a version-1
  record earns a retake the same way, offered once its remedial reviews are done and 24 hours have
  passed, and dropped when the next quiz (another version-1 quiz included) takes its place.
- QUIZ.28: the retake does not appear while one of the quiz's remedial reviews is unfinished, nor
  before 24 hours after the quiz ended; it appears once both hold.
- QUIZ.29: with a retake on the menu, other tasks are still offered; when the next quiz becomes
  due, the retake is gone; an earned retake whose remedial reviews are still unfinished when the
  next quiz becomes due is gone too and never appears.
- QUIZ.30: a retake scoring 0.3 earns no further retake but adds remedial reviews for its misses.
- QUIZ.31: a right answer on topic A at time t gives A a passed event with quality 1 at t; an
  unanswered question on B gives B a failed event with quality 0 at the time limit.
- QUIZ.32: a right answer on A, which encompasses B, credits B by FIRE.14 before the next answer's
  event is applied.
- QUIZ.33: given X conditionally placed and Y learned by lesson with W(Y, X) > 0, a wrong answer on
  X gives X a failed event whose penalty reaches Y (FIRE.14), then X loses its credit and schedule
  (PLACE.28) while Y keeps its schedule; a later right answer in the same quiz on a conditionally
  placed descendant of X gives no event; the quiz still passes on a score of 0.9.
- QUIZ.34: the speed area receives quiz and retake answers marked as assessment answers.
- QUIZ.31 (timing): a quiz answered right on A at t1 and B at t2 applies A's event at t1 then B's at
  t2, both at quiz end, with the speed counted after both answers.
- QUIZ.52: a quiz waiting on the menu, held there alone by QUIZ.8, whose every eligible topic
  loses its schedule, leaves the menu unrun: lessons and reviews are offered again, no event, remedial
  review or retake follows, the time per question is unchanged, and a new quiz is due once 5 topics
  are eligible again; a retake whose topics have all lost their schedule likewise leaves the menu.
- QUIZ.35: two learners with identical histories get identical quizzes and schedules whatever
  other learners did.
- QUIZ.36: review, quiz, review gives a reviews-since-lesson count of 2.
- QUIZ.37: with 30 eligible topics in 12 modules, a 10-question quiz uses 10 different modules;
  with 25 eligible topics in 4 modules, a 10-question quiz takes 3, 3, 2 and 2 topics from them
  (in some order); a topic alone in its module of another graph counts as its own module.
- QUIZ.38: two eligible topics marked as easily confused, in different modules, can both be drawn
  into one quiz; removing the mark does not change the draw for the same seed and state.
- QUIZ.39: a new learner has the final exam off and no midterm markers on every course; setting 3
  evenly spaced midterms gives markers 0.25, 0.5 and 0.75.
- QUIZ.40: with a marker at 0.5, progress going from 0.48 to 0.51 adds one midterm to the menu
  showing its length and time but no topics; a diagnostic taking progress from 0.2 to 0.8 past
  markers 0.25 and 0.5 adds one midterm; reaching 0.75 while that midterm is still on the menu adds
  none. At progress 0.6, setting markers 0.25, 0.5 and 0.75 adds no midterm, and reaching 0.75 adds
  one; moving the 0.75 marker to 0.55 at progress 0.7 adds none. Enrolled in course B while course A
  (marker 0.5, progress 0.4) gains shared topics up to 0.6: no midterm of A while in B, one on
  choosing A again.
- QUIZ.41: final exam on, instruction phase just done: no final is offered while one course topic
  has had no passed event since then; after a passed early review of it (or a passed implicit event
  from one), the final is added.
- QUIZ.42: a course with 14 modules holding eligible topics gives a 14-question exam over 14
  different modules, with a limit of 14 times the time per question; one with 3 such modules and 20
  eligible topics gives 10 questions; topics of other courses are never on it. A midterm due when
  every learned course topic got its schedule within the last 24 hours is not on the menu and cannot
  be started, stays due, and is on the menu once the first of them is 24 hours old.
- QUIZ.43: with a due midterm, after 200 XP of other work the menu still holds lessons and reviews;
  with a start window from Thursday 11:15 to 12:15 the exam cannot be started on Wednesday or at
  12:16 Thursday, and can at 11:30. Taken then, the next midterm due on Monday is shown but cannot be
  started until the window is changed; with the window cleared it can be started at once. With
  course A's midterm due, choosing course B takes it off the menu; choosing A again brings it back.
- QUIZ.44: an exam scoring 0.9 passes; 0.85 fails; its 3 misses get 3 remedial reviews; the time per
  question is the same before and after.
- QUIZ.45: a midterm at 0.8 earns one optional retake, removed when the next midterm becomes due; a
  retake at 0.5 earns none. A final at 0.8 earns a retake; that retake at 0.85 earns another; one at
  0.95 earns none and ends the review period. A final retake asks only topics of the original final;
  a course topic losing its credit while it waits ends the period and takes the retake off the menu.
- QUIZ.46: passing the final of a course naming a next course promotes the learner at once;
  passing the final of a course naming none takes its progress from 99% to 100%;
  switching the final exam off during a review period brings back lessons and promotion; switching it
  on for a course whose every topic is learned and with no passed final starts a review period, and
  for one whose final was passed starts none. During the review period the course is not complete.
  A final during which a conditional topic loses its credit: passed at 0.9, no retake and, once the
  topic is relearned, the course is complete with no new period; failed, no retake follows.
- QUIZ.47: a course with no practice-test mark never offers a practice test.
- QUIZ.48: in a marked course, 499 XP from any tasks other than practice tests (lessons, reviews,
  quizzes, multisteps, fact drills) since enrolment give no practice test, 500 give one; XP from
  that practice test does not count toward the next 500; the menu with a practice test waiting still
  offers other tasks after 100 XP. 300 XP in the marked course, 400 XP in another course, then back:
  200 more XP make a test due, 199 do not. A test due when the learner moves to another course is
  not on the menu while the other course is enrolled, and is back on it, still due, on return.
- QUIZ.49: a mark of 44 questions in 70 minutes with 60 eligible topics in the course and its lower
  courses gives 44 questions over as many modules as possible; with 22 eligible topics it gives 22
  questions in 35 minutes; a topic of a course outside the sequence is never on it. A test due
  while no topic of the course or its lower courses is eligible is not on the menu and cannot be
  started; once one topic is eligible it is on the menu with 1 question.
- QUIZ.50: a 22-question test with 20 right scales to 40 of 44 and shows the table value for 40 in
  place of the progress share; no retake follows; the 2 misses get remedial reviews; before any test
  the place says there is no estimate yet. After the author changes the table value for 40, the
  same record shows the new value; with the mark removed it shows the progress share.
- QUIZ.51: a wrong midterm answer gives its topic a failed repetition event and a wrong assessment
  answer for speed; review, final exam, review gives a reviews-since-lesson count of 2; while a
  practice test is in progress no quiz can be started.
