# Content

**Status:** complete

Scope: how lessons and questions are built and written: what a course must hold for each lesson,
knowledge point and question, which answer formats exist and how they are checked, how long and
how hard a question is, what feedback content carries, and how content is checked and repaired.
How a lesson runs (the KP pass rule, re-attempts) is `lessons` (LES); question choice in reviews
and quizzes is `reviews` (REV) and `quizzes` (QUIZ); the diagnostic is `placement` (PLACE);
prerequisite and key-prerequisite links are `graph` (GRAPH). Those rules are cited here, not
repeated. This area writes no real course material.

Every term is defined once, in `glossary.md`.

## Statements

### What a course holds

**CONT.1** For each topic a course holds one lesson made of an introduction and an ordered list
of knowledge points (LES.1 to LES.3), and for each knowledge point exactly one worked example and
one bank of questions (LES.4, GRAPH.7). Every question holds its statement, its answer format,
what counts as a right answer, and a full worked solution. [book p. 74; book p. 165;
jm:the-math-academy-way-faq]

**CONT.2** The introduction is the smallest amount of explanation that lets the learner follow the
first worked example; it introduces the topic and leads into KP 1, teaches no later KP, and asks
no question. Active problem solving starts within minutes of opening the lesson. [book p. 176;
book p. 189; book p. 466; jm:the-math-academy-way-faq; gap: G-CONT.1]

**CONT.3** Taken together, a lesson's knowledge points cover every kind of problem that a learner
who truly knows the topic could fairly be given on a later test; a lesson does not leave out the
hard kinds to make the topic look easier. Each later KP adds one twist or harder case to the ones
before (LES.3). [book p. 243; book p. 244; book p. 466; jm:math-academy-podcast-4-part-2]

**CONT.4** A topic is narrow: one idea or skill, small enough to be taught in a few knowledge
points. When a topic proves too big for learners to pass, it is split into two or more topics,
the later ones building on the earlier, or a knowledge point is inserted between two that are too
far apart. [book p. 449; book p. 305; jm:how-math-academy-creates-its-knowledge-graph;
jm:math-academy-podcast-4-part-2]

**CONT.5** Content errs towards more scaffolding: when in doubt, steps are made smaller, because
a step too large blocks the learner while a step too small costs only a little time.
[book p. 217; jm:the-math-academy-way-faq; jm:you-can-explain-anything-if-you-break-it-into-small-enough-steps;
jm:8-failure-modes-to-watch-out-for-in-math-learning-resources]

### Worked examples

**CONT.6** A worked example is solved in full: every step is written out, nothing is left for the
learner to infer, and the steps are grouped into short labelled stages (subgoals) so the learner
holds a few meaningful chunks rather than many single moves. [book p. 219;
jm:simple-representative-concrete-examples; jm:8-failure-modes-to-watch-out-for-in-math-learning-resources]

**CONT.7** A worked example uses the smallest instance that still shows the whole method of its
KP, with numbers picked so that every intermediate result stays tidy; it is neither so plain that
the method disappears nor so messy that arithmetic hides it. [jm:simple-representative-concrete-examples;
jm:math-academy-podcast-7-part-1]

**CONT.8** Concrete cases come before general statements: a learner sees worked calculations with
actual numbers before the abstract rule that sums them up, and the reason a procedure works is
taught alongside the procedure, not in a separate block of theory first. [book p. 452;
book p. 454; jm:short-video-transcripts; jm:the-pedagogically-optimal-way-to-learn-math]

**CONT.9** Introductions, worked examples, questions and solutions may carry diagrams, and authors
add one wherever the idea has a useful visual form. [book pp. 220–222]

### Questions

**CONT.10** Every question in a KP's bank is of the same kind as that KP's worked example: a
learner who followed the example and knows the topic's prerequisites can solve it, and it
practises that KP and nothing beyond it. No question in any task asks for a skill its topic's
lesson does not show. [book p. 74; book p. 219; book p. 464; jm:the-math-academy-way-faq]

**CONT.11** The questions of one bank are equally hard and interchangeable; a bank has no internal
order, and difficulty rises only from one KP to the next. [book p. 74; gap: G-CONT.2]

**CONT.12** When a task needs a question from a bank, it takes one at random, using the session
seed, from the questions the rules of its area allow (LES.10, LES.24, REV.6, REV.7, QUIZ.15,
PLACE.13, PLACE.41).
[gap: G-CONT.3]

**CONT.13** Each bank holds at least 10 questions (LES.4). The engine still runs a KP whose bank
is smaller, reusing questions as LES.24 and REV.7 allow; a bank under 10 is an authoring warning,
not an error. [book p. 165; gap: G-CONT.4]

**CONT.14** A question takes its intended learner about one to two minutes; three minutes is a
rare upper end, met only in advanced courses. A question that takes far longer is rewritten:
simpler inputs, a narrower scope, or a split. [jm:math-academy-podcast-6-part-2;
jm:math-academy-podcast-7-part-1; jm:8-failure-modes-to-watch-out-for-in-math-learning-resources;
book p. 399]

**CONT.15** When a procedure is long, a question concentrates on the part that is new in its KP
and leaves out routine parts already practised elsewhere (for instance, it asks only for the set-up
of a calculation); a later KP or topic puts the parts together, and different questions may leave
the tedious part in different places. [jm:math-academy-podcast-6-part-2]

**CONT.16** Questions keep arithmetic burden low: tidy numbers and no needless computation, so that
a wrong answer reflects the skill and not a slip. [jm:math-academy-podcast-7-part-1;
jm:math-academy-podcast-6-part-2; book p. 381]

**CONT.17** The right answers of a bank share no visible pattern that lets a learner produce them
without doing the skill. A question whose final answer can simply be remembered is asked as a
stepped question (CONT.27) or rewritten. [jm:math-academy-podcast-4-part-2; jm:math-academy-podcast-7-part-1]

### Feedback and solutions

**CONT.18** Each question has one full worked solution, written to the same standard as a worked
example (CONT.6). It is the same whatever the learner answered and is shown after every graded
answer, right or wrong (LES.8, REV.11; at the end of a quiz, QUIZ.20). A wrong answer may also get
a wrong-answer note (CONT.41), shown beside the solution, never instead of it. [book p. 165; book p. 428;
jm:the-biggest-lever-you-can-pull-to-make-learning-fun-is-to-not-overwhelm-the-learner;
jm:the-math-academy-way-faq; gap: G-CONT.5]

**CONT.19** Content carries no hints: a question statement gives nothing away beyond the problem,
and there is no second explanation to fall back on. Each KP has one explanation, its worked example
(LES.9). [book pp. 299–300; book p. 418; book p. 466; jm:short-video-transcripts]

**CONT.20** All explanations are written in advance and fixed; nothing is composed in response to
the learner. The learner's only input that teaching uses is an answer to a question; a flag on
content (LES.28) goes to the authors only. [book p. 466; jm:the-math-academy-way-faq]

**CONT.41** A question may carry wrong-answer notes, each written in advance for one wrong answer
the author foresees: a wrong option of a multiple-choice question or of a drop-down blank, or a
typed answer equal to a given value by the rule of CONT.26. A note says briefly what that answer
points to and what to do differently. When a graded answer matches a note, the note is shown with
the solution (CONT.18); a wrong answer that matches no note gets the solution alone. A note is
never shown before the answer is graded, so it gives nothing away (CONT.19); in a quiz it comes
with the solutions at the end (QUIZ.20). In a stepped question, notes belong to its parts. In a
select question, notes belong to its blanks, and every wrong blank whose answer matches a note
gets that note: all of them are shown together, in the order of the blanks. Notes
are optional. [jm:the-biggest-lever-you-can-pull-to-make-learning-fun-is-to-not-overwhelm-the-learner;
book p. 466; book pp. 299–300; gap: G-CONT.5]

### Answer formats

**CONT.21** Every question is graded by the engine as right or wrong from the learner's answer
alone. No question is graded by the learner themselves, and none asks for the learner's working.
Format-1 packs: CONT.38. [book p. 466; jm:the-biggest-lever-you-can-pull-to-make-learning-fun-is-to-not-overwhelm-the-learner;
jm:the-math-academy-way-faq]

**CONT.22** A question uses one of four answer formats: multiple choice, free response, select
(CONT.42), or stepped. [jm:math-academy-podcast-7-part-1]

**CONT.23** The author picks the format per question. Free response is used where options would
tip the learner off or could be tried one by one against the problem. Multiple choice is used where
they do neither and either typing the answer would be a burden (long or bulky answers) or the
working is long enough that a small slip (a dropped sign, a mis-added pair) is likely: there a
result that matches no option tells the learner at once to recheck, so a slip costs less than a
wrong typed answer would. A course mixes formats. [jm:math-academy-podcast-7-part-1]

**CONT.24** A multiple-choice question, and each drop-down blank of a select question, has at
least 2 options and exactly one right option. The method fixes no option count. Format-1 packs:
CONT.38. [book p. 436; jm:the-math-academy-way-faq; gap: G-CONT.6]

**CONT.25** The position of the right option cannot be predicted. Each multiple-choice question
and each drop-down blank has one order of its options, the same every time and in every task it
is shown in. That order is drawn at random once, from the question's identity (and the place of
the blank or part within it), not from the session seed and not from the order the author wrote,
so across a course the right options fall at random over the positions. In a format-1 pack a
question the author marked as not to be reordered keeps its written order. [book p. 436;
jm:the-math-academy-way-faq; gap: G-CONT.7; gap: G-CONT.13]

**CONT.26** A free-response answer is right when it has the same value as the expected answer:
numbers are compared exactly (so equal fractions and decimals match), and expressions by
evaluating both at several sample points inside their domain. When the question states a required
form, the answer must also be written as one of the forms the author lists; an answer matches a
listed form when the two read the same once spacing and the way an operator sign is typed
(including a multiplication sign written or left out) are set aside. Nothing else is set aside:
order, brackets and letter case count, so an author lists every ordering they accept. An expected
answer that has no value (a word, a name, a label) is a free-response answer too, matched against
the author's listed answers by that same rule, the author listing every written variant they
accept; on a given question the author may also have letter case, punctuation or accents set
aside, a short way of listing those variants. Expected
answers are kept small: a polynomial answer has at most 3 terms, and numbers are tidy.
[jm:math-academy-podcast-7-part-1; gap: G-CONT.8]

**CONT.27** A stepped question shows its parts one at a time; each part is a multiple-choice,
free-response or select answer graded right or wrong, and the next part appears only after a right one. The
whole counts as a single question: right when every part is right, wrong as soon as one part is
wrong, at which point it ends and its full solution is shown. A quiz, a course exam and the
diagnostic ask stepped questions too and unfold them the same way; there a part that unfolds
is not marked right, an early end is not marked wrong, and no solution is shown before the quiz
ends (QUIZ.20) or at all in the diagnostic (PLACE.2), where "I don't know" on any part
(PLACE.14) ends the question as wrong. [jm:math-academy-podcast-7-part-1;
gap: G-CONT.9; gap: G-CONT.27]

**CONT.28** Stepped questions are for skills whose final answer is easy to recall or guess, or where
the learner must be held to the intended method; each part is short enough to be a question of its
own. [jm:math-academy-podcast-7-part-1]

**CONT.42** A select question's text holds one or more blanks, each a drop-down list of options
with one right option, placed inside the text where the missing piece belongs (in a sentence, an
equation, a system or a matrix); an option may be words or mathematics. All blanks are shown
together and answered at once. The question
is graded as one: right when every blank holds its right option, wrong otherwise, and it then
gets its one solution like any other. [jm:math-academy-podcast-7-part-1; gap: G-CONT.17]

### Diagnostic questions

**CONT.29** A course authors no separate diagnostic question: the diagnostic takes its question
from the topic's last KP (PLACE.13). The last KP's questions are therefore written so that each
one, answered right, would satisfy an expert that the topic is known and exercises the topic's
prerequisites, without being a trick or a long chain that invites slips. [book pp. 380–381;
gap: G-CONT.10]

### Multistep tasks

**CONT.30** A course may hold multistep tasks. Each sets out one context, a richer applied or
problem-solving scenario than a single question, and walks through it in an ordered series of
questions, roughly 8 to 12 (a later source puts the usual range at 8 to 13). Each question is
linked to one topic, a different topic for every question, and applies a skill that topic's lesson
teaches to the context; the series is scaffolded so that each question is one such step. A
multistep's questions are its own, not drawn from KP banks, and each has a format of CONT.22, a
right answer and a full solution like any other question. [jm:the-future-of-multistep-tasks-on-math-academy;
jm:math-academy-podcast-1; book p. 218; book pp. 243–244; book p. 288; book p. 448]

**CONT.35** A multistep becomes due when two things hold: the learner has earned 100 XP, counted
as XP.23 says, since the last multistep was added to their menu (or since they began learning, if
none has been), and the enrolled course holds a multistep they can take, meaning one they have
not finished (for a required one, not passed: CONT.51) whose linked topics are all learned
(GRAPH.12). The first such multistep in the
course's order is then added to the menu as an added task (SEL.26). A course with no multistep
the learner can take serves none. Each course of a graph holds its own multisteps, as it holds its
own topics: only the enrolled course's are served, and a required one counts toward the completion
and progress of the course that holds it alone (CONT.49). After a promotion or a change of course,
the new course's multisteps are served and the old course's are not, until the learner returns to
it; one already on the menu stays there until finished (CONT.43). [jm:the-future-of-multistep-tasks-on-math-academy;
jm:math-academy-podcast-1; gap: G-CONT.12]

**CONT.43** A waiting multistep is an offer: the learner may do other tasks first, and nothing
hides the rest of the menu for it. It stays on the menu until it is finished, and no other
multistep becomes due while one waits or is under way. [jm:math-academy-podcast-1; gap: G-CONT.12]

**CONT.44** A multistep shows its context, then its questions one at a time in order. Every
question is asked, whatever the earlier answers were; after each graded answer the learner is told
whether it was right and sees its solution (CONT.18, CONT.41) before the next question. There is
no clock, no hint and no "I don't know". When stuck, the learner may open the lesson of the
question's linked topic in reference mode (LES.27); this is not recorded and changes nothing (as REV.10). A
multistep left unfinished resumes at its next unanswered question. [book p. 218; book p. 448;
book p. 464; jm:the-math-academy-way-faq; gap: G-CONT.18]

**CONT.45** Each answer in a multistep gives one repetition event on the question's linked topic
(REP.13): passed with quality 1 when right, failed with quality 0 when wrong, at the time of the
answer. As with a quiz (QUIZ.31), the events are applied when the multistep is finished, in answer
order, each at its own time; an unfinished multistep applies none yet. Each event sends implicit credit or penalty as QUIZ.32 says, and a wrong answer on a topic
credited only conditionally removes that credit (PLACE.28) as QUIZ.33 says, while the rest of the
multistep still counts; a right answer on such a topic makes its credit firm as PLACE.30 says
for a quiz question. The answers are practice answers for `speed` (SPEED.7), counted when the
multistep is finished, in answer order, just before its events are applied, as a quiz's answers
are; nothing of an unfinished multistep is counted yet. Since every question is asked and an
unfinished run resumes (CONT.44), a multistep never counts a question as left unanswered.
[book p. 448; jm:the-math-academy-way-faq; gap: G-CONT.18]

**CONT.46** A multistep passes overall when at least 80 percent of its questions are right (the
quiz bar of QUIZ.24). Passed or not, a finished optional multistep (one not marked required,
CONT.49) is done: it is not offered again, earns
no retake and creates no remedial review. It is neither a lesson nor a review for SEL.19, it
knocks out no due topic for `selection` (SEL.11), and it does not count toward course completion
or progress (XP.26, XP.27). A required multistep is passed the same way; what follows is CONT.52.
[book p. 448; jm:math-academy-podcast-1; gap: G-CONT.19]

**CONT.47** A multistep's nominal XP is 1.5 per question, rounded as XP.7 rounds a quiz's. Its
award follows XP.10, XP.11 and XP.14 as for a quiz, with pass and fail as CONT.46 says. Its award
counts toward the XP clocks of QUIZ.6 and CONT.35 like any other positive award (XP.23).
[book p. 309; book p. 311; gap: G-CONT.20]

**CONT.49** A course may mark any of its multisteps as required (the sources' required projects);
one not marked is optional, as CONT.46 says. A required multistep is a unit of the course beside
its topics: the course is complete (GRAPH.37) only when every course topic is learned and every
required multistep has been passed, and course progress and the completion estimate count it
(XP.26, XP.27). Once passed it stays passed, even if a linked topic later loses its credit.
[jm:math-academy-podcast-1; gap: G-CONT.21]

**CONT.50** A required multistep is a node of the graph: its prerequisites are the topics its
questions link to, and it can be taken once all of them are learned (as CONT.35). No topic has it
as a prerequisite, and it has no repetition schedule, implicit credit or diagnostic question of its
own; its answers act on its linked topics only (CONT.45). [jm:math-academy-podcast-1;
gap: G-CONT.22]

**CONT.51** Required and optional multisteps are served by one rule, CONT.35 and CONT.43: one at a
time, on the same 100 XP clock, the first one the learner can take in the course's order. A
required multistep can be taken while its prerequisites are learned and it is not yet passed. One
addition: when selection offers nothing (SEL.23) and a required multistep can be taken, it is added
to the menu at once, without waiting for the clock, so a course whose topics are all learned can
still be completed. Selection offers nothing when the menu as it works it out holds no lesson and
no review of its own (SEL.23's outcome); tasks added by other areas (SEL.26: a waiting quiz or
retake, a returned or remedial lesson, an owed diagnostic) do not hold the addition back, since the
multistep only joins them as an offer (CONT.43). [jm:math-academy-podcast-1; gap: G-CONT.23]

**CONT.52** A required multistep runs, gives repetition events and earns XP as any multistep does
(CONT.44, CONT.45, CONT.47), and passes at the bar of CONT.46. Passed, it is done and never offered
again. Failed, it stays not passed: it can be taken again and returns by CONT.51 as a new run of
all its questions from the first, with no limit on runs. It creates no remedial review of its own
(its wrong answers already fail their topics' events, CONT.45), knocks out no due topic (SEL.11)
and does not move SEL.19's count. [jm:math-academy-podcast-1; book p. 448; gap: G-CONT.24]

### Checking and repairing content

**CONT.31** A course fails to load when a lesson has no knowledge point, a knowledge point has no
worked example or an empty bank, a question has no solution or no right answer, or a
multiple-choice question or drop-down blank does not have exactly one right option. It also fails
when a multistep has no question, links a question to a topic that is not in the graph, or links
two of its questions to the same topic. The numeric guidelines of this area (KP count, bank size,
question length, answer size, a multistep's question count outside 8 to 13) are authoring
warnings only. Format-1 packs: CONT.36. [book p. 448; gap: G-CONT.11]

**CONT.32** Content is judged by learners' results at the level of topic, KP and question, as the
content report gives them (REM.30). When
more than a small share of learners fail somewhere (the yardsticks are in LES.25), the content is
repaired by adding scaffolding: a clearer explanation or worked example, an extra KP, or a split
topic (CONT.4). It is never repaired by lowering the bar, such as easier questions than the topic
needs or hints. [book pp. 304–305; jm:math-academy-podcast-4-part-2]

**CONT.33** A repair that raises lesson pass rates counts only if the gain also shows in reviews,
quizzes and later topics that build on the topic; a gain seen only inside the lesson suggests the
lesson primes the answers rather than teaching. [book p. 458; jm:the-math-academy-way-faq]

**CONT.34** No question asks for program code. The sources mention coding questions only as a
new kind of item inside the projects of a machine-learning course that was still unreleased, its
code editor and checker unfinished, and they never say what makes a code answer right. Every
question therefore uses a format of CONT.22, required multisteps (CONT.49) included. Two other
features the sources describe as being built do come with rules and are part of the method: the
"I already know this" choice on lessons (PLACE.40 to PLACE.47) and timed fact practice (`facts`,
FACT.1 to FACT.24). [jm:math-academy-podcast-1; jm:math-academy-podcast-7-part-1;
jm:the-future-of-proof-based-courses-on-math-academy; jm:the-future-of-math-facts-practice-on-math-academy;
jm:what-is-the-limiting-factor-to-producing-more-courses-more-quickly; gap: G-CONT.25]

### Older course packs (format 1)

**CONT.36** A pack in the older course format 1 keeps loading when it breaks the rules listed in
CONT.37 to CONT.40: each such break is a load warning naming the item, not an error, and is handled
as those statements say. Every other rule of CONT.31 still fails the load, including a KP left with
no question that can be served. A pack in any later format is held to CONT.18, CONT.21, CONT.24,
CONT.25, CONT.26, CONT.31 and GRAPH.16 in full. Format-1 items that later formats do not allow but
that still give a right-or-wrong answer are served as CONT.25 and CONT.48 say. [gap: G-CONT.13]

**CONT.37** In a format-1 pack, a KP with no worked example runs without one: its questions follow
the screen before it directly. A question with no solution shows, once graded, whether the answer
was right, what the right answer is, and a matching wrong-answer note if it has one (CONT.40). [jm:the-biggest-lever-you-can-pull-to-make-learning-fun-is-to-not-overwhelm-the-learner;
gap: G-CONT.13]

**CONT.38** In a format-1 pack, a question graded by the learner and a multiple-choice question with
more than one right option are never served: no task asks them, they are not part
of their KP's bank (so not counted by CONT.13), and they give no repetition events, XP or speed
answers. This rules what is served; it does not reach back. Answers on such questions that a
record already holds, from before they stopped being served, stand on replay like any other
recorded answer: they join the question history, count in their task's answers and its speed, and
the task keeps its recorded outcome and XP (XP.22). [book p. 466; jm:the-math-academy-way-faq;
gap: G-CONT.14; gap: G-CONT.26]

**CONT.39** In a format-1 pack, a KP of a topic with direct prerequisites may list no key
prerequisites. Every rule that reads key prerequisites treats its list as empty: a plateau on that
KP creates no remedial review (REM.11), and the waiting lesson returns once the 24-hour pause and
readiness of REM.15 hold. [book p. 467; gap: G-CONT.15]

**CONT.40** In a format-1 pack, a note written for a particular wrong answer (a misconception
message) is a wrong-answer note (CONT.41): after a graded answer it matches, it is shown with the
question's solution, or with the right answer where CONT.37 applies. It loads without a warning,
unless its answer is itself graded right by the format-1 rules (for instance within the author's
tolerance, or differing from an accepted answer only in letter case, CONT.48): such a note can
never match a wrong answer, so it is never shown, and the pack loads with a warning naming the
item (CONT.36), not an error. A pack in a later format refuses a note on a right answer.
[jm:the-biggest-lever-you-can-pull-to-make-learning-fun-is-to-not-overwhelm-the-learner;
book p. 466; gap: G-CONT.16]

**CONT.48** In a format-1 pack, a number question may carry a tolerance the author set, absolute or
relative; an answer whose value lies within it is right. A number question without one is
compared exactly (CONT.26). A format-1 typed short answer keeps the leeway that format gave it
when the author wrote none (letter case set aside), as if the author had set it aside under
CONT.26. [jm:math-academy-podcast-7-part-1; gap: G-CONT.13]

## Gaps

**G-CONT.1** What the introduction holds. Sources: a lesson opens with an introduction, then the
first worked example; its contents are not described. Default chosen: it introduces the topic,
leads into KP 1, teaches no later KP and asks no question. Why: the smallest reading of "minimum
effective dose" before KP 1's own worked example, which is where the sources put the first
explanation of the skill. (listed in decisions.md)

**G-CONT.2** Whether questions in one bank differ in difficulty. Sources: KPs rise in difficulty;
within a KP every question is like the worked example. Default chosen: equal and interchangeable.
Why: the sources describe no ordering inside a KP, and say its questions are all of the worked
example's kind and that a review may use any question of the pool (book p. 464), which only holds
if they are alike. (listed in decisions.md)

**G-CONT.3** How a question is picked among those allowed. Sources: review questions come from the
same pool as the lesson's (book p. 464), and no order of picking is described. Default chosen:
uniformly at random with the session seed. Why: rests on CONT.11 (the questions of a bank are
interchangeable), so no question is favoured, and the seed keeps runs reproducible as the core
requires. (listed in decisions.md)

**G-CONT.4** What happens when a bank has fewer than 10 questions. Sources give only "10+".
Default chosen: run it, reusing questions as LES.24 and REV.7 allow, and warn the author. Why:
"10+" describes the courses as built, not a rule that stops a smaller bank; the source number stays
the target, and nothing sourced is held back. (listed in decisions.md)

**G-CONT.5** What feedback carries beyond the solution. Sources: a full solution after every graded
answer (book p. 165, p. 428); feedback on every problem says whether it was right and, if not, what
to do differently
(jm:the-biggest-lever-you-can-pull-to-make-learning-fun-is-to-not-overwhelm-the-learner);
explanations are written in advance and served at the right moment (book p. 466); what lowers the
bar is help before the answer (book pp. 299–300). No source says how a wrong answer's feedback is
tied to the answer. Default chosen: one solution per question, the same for every answer, plus
optional authored notes, each for one foreseen wrong answer, shown with the solution after grading
(CONT.41). Why: the closest reading of the "if not, what to do differently" clause that stays within
fixed, pre-written content. No source says what a select question with several wrong blanks shows.
Default chosen: every wrong blank whose answer has a note gets it, all shown together in blank
order. Why: the clause asks, for each problem answered wrong, what to do differently; each wrong
blank is its own foreseen slip, so withholding a note leaves that slip without it, and notes are
brief and come after grading, beside the solution that is shown anyway. A stepped question ends at
its first wrong part, so it shows at most one note. (listed in decisions.md)

**G-CONT.6** How many options a multiple-choice question has. Sources give no number. Default
chosen: any count from 2 up, exactly one right. Why: no source fixes a count; one right option is
what grading right or wrong by the engine needs (book p. 466), and the answer-letter remark (book
p. 436) assumes several letters. (listed in decisions.md)

**G-CONT.7** How the right option's position is kept unpredictable. Sources: answer choices carry
letters, and a check over the stored questions makes sure right answers are spread at random over
the positions (book p. 436); nothing says the order changes between showings. Default chosen: one
fixed order per question (and per drop-down blank), drawn at random once from the question's
identity, so the stored positions are random by construction; format-1 items marked not to be
reordered keep their order. Why: keeps the sources' picture of a fixed order per question and
reaches the random spread without a separate statistical check, whose threshold the sources do not
give.
(listed in decisions.md)

**G-CONT.8** When a free-response answer counts as right. Sources: compare by evaluating at sample
points (jm:math-academy-podcast-7-part-1); no tolerance or form rule. Default chosen: exact value
equality for numbers, sample-point agreement for expressions, plus a match against the author's
listed forms when the question names a required form, where a match ignores only spacing and how an
operator sign is typed (a multiplication sign written or left out included), so order and brackets
count; an answer with no value is matched against listed answers by the same rule, with letter case,
punctuation or accents set aside only where the author asks, as a short way of listing variants.
Why: value checking is the only method the sources describe; a form demand (and a value-less answer)
cannot be judged by value, and a written-form match is the least extra needed to grade such a
question right or wrong from the answer alone (CONT.21), with the demand visible in the question.
Typed answers with no value are free response, so no authored question goes unserved; the match is
strict beyond spacing and sign typing, any further leeway being the author's own listing. (listed in
decisions.md)

**G-CONT.9** How a stepped question is scored. Sources: each part unfolds after a right answer to
the previous one; scoring unstated. Default chosen: one question, right only when every part is
right, ending at the first wrong part. Why: keeps one right-or-wrong result per question, which
every pass rule assumes; the sources show a part only after the one before was right, so a wrong
part leaves nothing more to show. A part may also be a select answer. (listed in decisions.md)

**G-CONT.27** Stepped questions in a quiz, a course exam and the diagnostic (Q43). Sources: the
format unfolds each part only after a right answer to the one before, and is how a topic whose
final answer is obvious gets tested at all; they never discuss it inside a test with no feedback.
Default chosen: asked there like any question, unfolding the same way; no part marked, no
solution until the quiz ends (none in the diagnostic). Why: the unfolding is the only behaviour
the sources give the format; showing later parts after a wrong one would be a new behaviour and
can put the earlier part's result on screen; leaving stepped questions out would leave such
topics untested by quizzes and the diagnostic (QUIZ.21, PLACE.13). The learner can tell a part
was right from the next one appearing; that tells them nothing the end of the quiz would not, and
no solution or explanation is given mid-test. (listed in decisions.md)

**G-CONT.10** Whether the diagnostic question is authored separately. Sources give criteria, not a
place. Default chosen: none is authored; the diagnostic uses the last KP's bank, written to meet the
criteria. Why: the book asks for the most advanced question type of each topic (book p. 379) and,
within it, the simplest question that convinces an expert and uses every prerequisite (book pp.
380–381); the last KP is that type, and its bank is written to the criteria. (listed in
decisions.md)

**G-CONT.11** What the engine does with content that breaks the rules. Sources: silent. Default
chosen: missing structure is an error; numeric guidelines are warnings. Why: the engine cannot run a
KP without a worked example or a question without an answer, but it can run a short bank; the
sources require the structure (book p. 74, p. 165) and give the numbers only as typical values.
(listed in decisions.md)

**G-CONT.12** When a multistep is served. Sources: one is served every time the learner completes
100 XP, in courses that have enough of them (jm:the-future-of-multistep-tasks-on-math-academy,
2024-11, "right now, I think"); a later podcast calls them supplemental and recalls "every 120,
150 XP, however much" (jm:math-academy-podcast-1, 2025-10), without fixing a number. Which
multistep, and what happens while one waits, are not described. Default chosen: due after 100 XP
(counted as XP.23) since the last was added; only when one is takable (unfinished, every linked
topic learned, since each question uses a skill learned before); the first takable one in course
order; an offer that stays until finished, with no second one due meanwhile. Why: 100 is the only
value given as the setting, and the later remark is an explicit guess; "learned" is the condition
the sources state; course order is the author's own sequence; the one-at-a-time rule is the one
QUIZ.6 uses for quizzes.
(listed in decisions.md)

**G-CONT.13** What happens to older (format 1) packs that break the structure rules. Sources:
silent; the project requires old packs to keep loading. Default chosen: warnings, not errors; a KP
without a worked example goes straight to its questions; a question without a solution shows right
or wrong and the right answer. A KP with nothing servable still fails. Items that a later format
forbids but that still grade to right or wrong are served: options marked not to be reordered keep
their order (CONT.25), a number tolerance the author set is honoured, and a typed short answer
keeps the format's default leeway (letter case set aside) (CONT.48). Why: the least
the engine can do and still run the pack; the sources ask at minimum for feedback on whether an
answer was right, and a fixed option order or an author's tolerance still gives an engine-graded
answer (CONT.21).
(listed in decisions.md)

**G-CONT.14** Self-graded and multi-answer questions in format-1 packs. Sources: every answer is
checked by the system, one right or wrong result per question (book p. 466), and the answer formats
are the four of CONT.22 (jm:math-academy-podcast-7-part-1); none is graded by the learner and none
asks for a set of options. Default chosen: loaded with a warning, never served, no credit. Why: a
self-graded question breaks the sourced rule that the system grades every answer; a pick-several
question is a format no source describes, and serving it would add one. Nothing sourced is
dropped.
(listed in decisions.md)

**G-CONT.15** Format-1 KPs that list no key prerequisites although their topic has prerequisites.
Sources: every KP has key prerequisites, used to target remediation. Default chosen: treat the list
as empty; a plateau gives no remedial reviews and the lesson returns on time and readiness alone.
Why: guessing key prerequisites (for example all direct prerequisites) would invent links the
author did not make, and remediation in the sources always goes to the KP's own key prerequisites
(book p. 467). (listed in decisions.md)

**G-CONT.16** Per-answer misconception notes in format-1 packs. Sources: as G-CONT.5. Default
chosen: they are wrong-answer notes (CONT.41) and are shown after a matching graded answer, with the
solution. A note whose answer the format-1 rules grade right (an author's tolerance, letter case
set aside, CONT.48) can never be shown: it loads with a warning, not an error. Why: they are what
CONT.41 describes, already authored; a note is for a wrong answer (CONT.41), and format-1 breaks
are warnings so old packs keep loading (CONT.36). (listed in decisions.md)

**G-CONT.17** How a select question with several blanks is graded. Sources: static and dynamic
select questions with drop-downs set inside text and equations (jm:math-academy-podcast-7-part-1);
no scoring rule. Default chosen: one question, right only when every blank is right. Why: the same
rule as a stepped question (G-CONT.9), keeping one right-or-wrong result per question as every
pass rule assumes. (listed in decisions.md)

**G-CONT.18** How a multistep runs and what its answers do. Sources: one part at a time (book p.
218); every question tied to a different topic, a wrong one costing that topic credit while the task
can still pass (book p. 448); when stuck, open the lesson in reference mode (book p. 464). Clock,
skipping, feedback timing, unfinished runs and the speed use of answers are not described. Default
chosen: all questions asked in order; right/wrong and solution after each, as in reviews (REV.11);
no clock; reference allowed; resume where it stopped (as LES.22, REV.22); one repetition event per
answer as quiz answers give (QUIZ.31 to QUIZ.33); answers count as practice answers. Why: each piece
is the rule the sources give for the nearest task: reviews for an open-book task with feedback,
quizzes for per-topic events in a mixed task (book p. 448 puts the two together). The answers
are counted for speed when the multistep ends, just before its events (Q48), as a quiz's are: speed
is read at each event after its task's answers are counted (SPEED.18), the events wait for the end,
and so one moment serves both; counting as each answer is given would let an unfinished run change
speeds while its own events are still held back. (listed in decisions.md)

**G-CONT.19** When a multistep passes, and what follows an optional one. Sources: a multistep can
pass "overall" (book p. 448), with no threshold given; multisteps served beside a course's topics
are supplemental, and a course can be completed without them (jm:math-academy-podcast-1); no
retake or remediation is described for them. Required multisteps are CONT.49 to CONT.52
(G-CONT.21 to G-CONT.24). Default chosen: every multistep passes at 80 percent right, the bar
QUIZ.24 uses for the other mixed task; an optional one is finished either way, with no retake, no
remedial review, no count toward completion or progress, and it knocks out no due topic. Why: a
number the spec already uses for a mixed assessment; anything after a failed optional multistep
would be a mechanism the sources do not describe; and as an optional offer it must not hold back
due reviews. (listed in decisions.md)

**G-CONT.20** What a multistep earns in XP. Sources: XP stands for minutes of focused work (book p.
309) and is banded by how well a task went (book p. 311); no figure for a multistep is given.
Default chosen: 1.5 XP per question, banded as a quiz, with CONT.46's pass. Why: a multistep is
scored like a quiz (CONT.46), so it is paid by the quiz's per-question rule rather than a new
figure. (listed in decisions.md)

**G-CONT.21** What a required multistep counts toward. Sources: projects become units of a course
just as topics are; every one must be passed, and they enter completion and progress
(jm:math-academy-podcast-1); no formula. Default chosen: complete means every topic learned and
every required multistep passed; progress and the estimate count each as one more unit (XP.26,
XP.27); a pass is never undone. Why: the plainest reading of "as a topic is" for the two measures
the sources name; nothing sourced takes a project's pass away. (listed in decisions.md)

**G-CONT.22** Where a required multistep sits in the graph. Sources: projects are graph nodes
linked to the rest and handled by the graph traversals (jm:math-academy-podcast-1); the links are
not described. Default chosen: its prerequisites are its linked topics; nothing depends on it; no
schedule, credit or diagnostic of its own. Why: a multistep may be taken once its linked topics
are learned (CONT.35), which is exactly a prerequisite link; any link onward, schedule or credit
would be invented. (listed in decisions.md)

**G-CONT.23** How a required multistep is served. Sources: multisteps come one every so many XP
(jm:math-academy-podcast-1, jm:the-future-of-multistep-tasks-on-math-academy); projects are worked
into task selection, with no rule given. Default chosen: the CONT.35 rule for all multisteps, plus
an immediate offer when selection has nothing to offer, read as selection's own outcome (no lesson
and no review of its own), whatever tasks other areas have added. Why: the one sourced serving
rule; the addition only keeps completion reachable once every topic is learned and no XP is being
earned. Added tasks do not hold it back (Q47): a required multistep is a unit of the course like a
topic (jm:math-academy-podcast-1), and a topic's lesson stands on the menu beside a waiting quiz or
remedial lesson rather than waiting for it; the multistep is only an offer (CONT.43) and hides
nothing, so offering it costs the added tasks nothing; and the test stays one fact of selection.
(listed in decisions.md)

**G-CONT.24** What follows a failed required multistep. Sources: every project must be passed
(jm:math-academy-podcast-1); a multistep passes overall (book p. 448); no retake or remediation
rule. Default chosen: it stays open and returns by CONT.51 as a fresh full run, any number of
times; no remedial review of its own. Why: a unit that must be passed has to come back until it
is, as a failed lesson does; the per-topic failed events (CONT.45) already drive the topics'
reviews, so a further remedial step would be new. (listed in decisions.md)

**G-CONT.25** Coding questions. Sources: the machine-learning course's projects include steps
where the learner writes Python, checked in the browser by an editor and evaluation system that was
still being finished (2025-10); the course waited on that coding interface in 2026-02; no later
source mentions it. Nothing says how a code answer is judged right or wrong, what feedback it
gets, how long it takes or how a course pack holds it. Default chosen: no coding questions; every
question uses a CONT.22 format. Why: the only described use is one unreleased course's projects,
and a format with no rule for its right-or-wrong result would have to be invented whole, which the
method forbids. (listed in decisions.md)

**G-CONT.26** Recorded answers on questions no longer served (Q42). Sources: nothing on records
kept by an earlier engine, or on questions whose format later stops being served. Default chosen:
CONT.38 rules serving only; answers a record already holds on such questions stand on replay
(question history, the task's answers and speed, its recorded outcome and XP). Why: the learner
did that work and replay already keeps old tasks' recorded passes and XP (XP.22, G-REP.1);
dropping the answers would tie replay to what the current pack serves and could leave a recorded
task with no answers at all. Nothing new is added. (listed in decisions.md)

## Tests

- CONT.1: given a course pack, then every topic has one lesson with an introduction and at least one
  KP, every KP one worked example and a bank, and every question a format, a right answer and a
  solution.
- CONT.2: when a lesson starts, then the introduction screen asks no question and the first
  question comes after KP 1's worked example.
- CONT.3: authoring review: for a topic, a list of the problem kinds a test on it could fairly ask is
  each matched to a KP.
- CONT.4: authoring review: a topic whose first-try pass rate stays well under the LES.25 yardstick
  is split or given an extra KP, and the course still loads.
- CONT.5: authoring review: a reviewer who finds a step a learner cannot bridge from the example
  marks the lesson for more scaffolding.
- CONT.6: authoring review: every worked example shows every step with stage labels, and no step
  says that a result "follows" without showing it.
- CONT.7: authoring review: every intermediate result in a worked example is a tidy number.
- CONT.8: authoring review: a lesson's first general rule appears after at least one worked
  calculation with actual numbers.
- CONT.9: given a worked example and a solution that each include a diagram, then both load and
  show it.
- CONT.10: authoring review: every question of a KP is solved with only that KP's example and the
  topic's prerequisites.
- CONT.11: given a bank, when questions are drawn in any order, then the KP outcome depends only on
  the right/wrong sequence, never on which question was drawn.
- CONT.12: given the same learner state and seed, the same question is picked; given many seeds on
  a bank of 10 with none excluded, every question is picked at some point.
- CONT.13: given a KP with a bank of 3, then the course loads with a warning and the lesson runs.
- CONT.14: authoring review: in trials, the median time on a question is at most 2 minutes (3 for
  advanced courses).
- CONT.15: authoring review: a question in a KP that adds one step to a long procedure asks only for
  the result of that step or of the short chain around it.
- CONT.16: authoring review: no question needs arithmetic beyond what its KP teaches.
- CONT.17: authoring review: the right answers of a bank are not all the same value or shape.
- CONT.18: given a question answered right and the same question answered wrong, then the same
  solution is shown both times; with a wrong-answer note matching the wrong answer, the note is
  shown as well and the solution is still there.
- CONT.19: a question screen in any task shows no hint and no alternative explanation.
- CONT.20: given the same content and the same answers, the same screens and texts are shown.
- CONT.21: every question type in a course pack is graded by the engine to right or wrong; a pack
  with a self-graded question fails to load (in a format-1 pack: CONT.38).
- CONT.22: given one question of each of the four formats, then each loads and is graded right or
  wrong.
- CONT.23: authoring review: a free-response question has no options; a multiple-choice question's
  right option cannot be found by substituting each option back into the problem; a question with a
  short typed answer but a long working (an integral with untidy numbers) may be multiple choice.
- CONT.24: a multiple-choice question with 2 options loads; one with 1 option or with two right
  options fails to load, and so does a select question with a blank of two right options (in a
  format-1 pack the two-right multiple-choice one loads with a warning: CONT.38).
- CONT.25: one question shown in a lesson, a review and a quiz under different seeds has the same
  option order each time; over 200 questions of 4 options, each written with its right option
  first, the right option lands in every position; a format-1 question marked not to be reordered
  is shown in its written order.
- CONT.26: expected 1/2: answers 0.5 and 2/4 are right, 0.51 is wrong; expected x^2 + 2x: answer
  x(x + 2) is right; with a required form that lists only x^2 + 2x, answer x(x + 2) is wrong and
  x^2+2x is right, and so is x^2 + 2*x; listing x(x+2), answer x*(x + 2) is right and (x+2)x is
  wrong; expected answer "rhombus" listed: "rhombus " is right, "Rhombus" and "square" wrong, and
  "Rhombus" is right when the author set letter case aside for that question.
- CONT.27: a stepped question of 3 parts answered R,R,R is one right answer; answered R,W it ends
  after part 2, shows its solution and counts as one wrong answer; a part that is a select answer
  is graded as CONT.42.
  In a quiz the same question answered R,W ends after part 2 and the next question follows with no
  part marked and no solution until the quiz's summary; it counts as one wrong answer there. In
  the diagnostic, R then "I don't know" ends it as one wrong answer, nothing marked or solved.
- CONT.28: authoring review: each part of a stepped question asks for one result of the method.
- CONT.29: given a topic with 3 KPs, then the diagnostic question on it comes from KP 3's bank and no
  separate diagnostic item is read from the pack.
- CONT.30: given a multistep task of 10 questions, then it loads with its context, each question
  names a different topic, has its own solution and is graded right or wrong, and none of them is
  ever drawn into any other task.
- CONT.31: a pack with a KP that has no worked example fails to load, as does one with a multistep
  linking two questions to the same topic; a pack with a 4-question bank, a 6-KP lesson or a
  multistep of 5 questions loads with warnings.
- CONT.32: authoring review: a fix for a KP with a low pass rate adds an explanation, an example, a
  KP or a split, and does not make its questions easier than the topic needs.
- CONT.33: authoring review: after a fix, review and quiz accuracy on the topic are compared with
  before, not only the lesson pass rate.
- CONT.34: every question served, in required multisteps too, is in a CONT.22 format and none asks
  for code; a lesson on the menu offers "I already know this" (PLACE.40); a pack with fact sets
  serves fact drills (FACT.14).
- CONT.35: a course with multisteps M1 then M2, M1 linked to an unlearned topic, M2 to learned
  ones: at 99 XP no multistep is on the menu; at 100 XP M2 is added as an added task; a course
  with no takable multistep never adds one, and adds M1 once its topics are all learned and 100 XP
  have been earned. Courses X (multistep MX) and Y (multistep MY, required), X naming Y: after
  promotion to Y only MY is served; MY's pass counts in Y's progress and completion and not in X's,
  and X can be complete with MY never taken.
- CONT.36: a format-1 pack with a KP lacking a worked example loads with one warning naming it; the
  same pack in a later format fails to load; a format-1 KP whose only questions are self-graded
  fails to load; a format-2 pack with a tolerance or a not-to-be-reordered mark fails to load.
- CONT.37: in a format-1 pack, a lesson on a KP with no worked example shows its first question
  with no example screen before it; a question with no solution, answered wrong, shows "wrong" and
  the right answer and nothing else, or also its note when a wrong-answer note matches.
- CONT.38: a format-1 KP with 8 engine-graded questions, 1 self-graded and 1 with two right options
  loads with 2 warnings; over many seeds and tasks only the 8 are ever asked; CONT.13 counts a bank
  of 8. A version-1 record with a passed lesson whose answers include one right answer on
  the self-graded question replays with that answer in the lesson's answers, its question in the
  question history, and the lesson's recorded pass and XP kept, the same as before the pack marked
  it unserved.
- CONT.39: a format-1 topic T with prerequisite P, KP2 listing no key prerequisite: T plateaus at
  KP2; then no remedial review is created, and T's lesson returns 24 hours after the last failure
  while T is ready.
- CONT.40: a format-1 question with a note for wrong option B loads with no warning; answered B,
  it shows the solution and the note; answered C, the solution alone. A format-1 number question
  expecting 3.14 with tolerance 0.01 and a note on 3.15 loads with a warning naming the item;
  answered 3.15, it is right and no note is shown. The same note in a format-2 pack fails the load.
- CONT.41: a multiple-choice question with a note on option B: answered B, the note is shown with
  the solution after grading, never before; answered right, no note; a free-response question with
  a note on value 4: answered 8/2, the note is shown; in a quiz the note appears only in the
  results at the end; a stepped question shows the note of the part answered wrong; a select
  question with notes on blanks 1 and 3, answered wrong in all three blanks with the noted
  options, shows the notes of blanks 1 and 3, in that order, with its one solution.
- CONT.42: a select question with 3 blanks answered right, right, wrong is one wrong answer and
  shows its one solution; all three right is one right answer; all blanks are on one screen; a
  blank inside an equation whose options are expressions shows them as mathematics.
- CONT.43: with a multistep waiting, the menu still offers its lessons and reviews; after another
  200 XP no second multistep is added; once it is finished, the next takable one is added at once,
  since more than 100 XP have been earned since the first was added.
- CONT.44: a multistep of 10 questions answered with question 2 wrong still asks questions 3 to
  10, showing right or wrong and the solution after each; left after question 4 and reopened, it
  shows question 5; no screen of it has a clock or an "I don't know".
- CONT.45: a multistep answered right on topic A and wrong on topic B, when finished, gives A a
  passed event and B a failed one at their answer times; B, credited conditionally by placement,
  has its failed event and its penalty (FIRE.14) applied first and then loses that credit and its
  schedule (PLACE.29); a multistep left unfinished after 4 answers has changed no schedule and no
  speed accuracy; once finished, all its answers count in the speed accuracies as practice, in
  answer order, before its events are applied (so the events read speeds that include them).
- CONT.46: a multistep of 10 questions with 8 right passes and one with 7 right fails; either way
  it is never offered again, no retake or remedial review is created, SEL.19's count is unchanged
  and course progress is the same as before it.
- CONT.47: a multistep of 10 questions has nominal 15 XP; all right earns 23, 9 right 15, 8 right
  11, 6 right 4, 3 right 0; the award counts toward the next quiz's 100 XP.
- CONT.49: a course with topics A, B and required multistep M (linked to A and B): with A and B
  learned and M not passed, progress is 2 of 3 and the course is not complete (no promotion);
  once M passes it is complete; A later losing credit leaves M passed.
- CONT.50: M is not takable while A is unlearned; no topic lists M as a prerequisite; the
  diagnostic never asks about M.
- CONT.51: with A and B learned, no lesson candidate and nothing due, M is added to the menu at
  once with only 20 XP earned since the last multistep; with lessons still offered it waits for
  100 XP like an optional one; with no lesson candidate and nothing due but a quiz (or a remedial
  lesson) waiting, M is still added at once, beside it, and the quiz stays on the menu.
- CONT.52: M answered with 7 of 10 right fails, gives its events and XP, creates no remedial
  review, and is offered again by CONT.51 starting at question 1; passed on that run, it is never
  offered again.
- CONT.48: a format-1 number question expecting 3.14 with tolerance 0.01: 3.15 is right, 3.16
  wrong; with no tolerance, 3.15 is wrong; a format-1 typed answer listing "rhombus" with no case
  setting accepts "Rhombus".
