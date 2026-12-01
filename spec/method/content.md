# Content

**Status:** complete

Scope: how lessons and questions are built and written: what a course must hold for each lesson,
knowledge point and question, which answer formats exist and how they are checked, how long and
how hard a question is, what feedback content carries, and how content is checked and repaired.
How a lesson runs (the KP pass rule, re-attempts) is `lessons` (LES); question choice in reviews
and quizzes is `reviews` (REV) and `quizzes` (QUIZ); the diagnostic is `placement` (PLACE);
prerequisite and key-prerequisite links are `graph` (GRAPH). Those rules are cited here, not
repeated. This area writes no real course material.

Terms used here:

- **Bank**: the set of questions that belongs to one knowledge point (LES.4).
- **Multiple choice**: a question answered by picking one option from a list shown with it,
  including a pick from a drop-down list.
- **Free response**: a question answered by typing a number or an expression.
- **Stepped question**: a question made of ordered parts, where each part is shown only after the
  previous part was answered right (the sources' "dynamic select").
- **Multistep task**: a task built around one context and split into many questions, each on a
  different, already learned topic.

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
seed, from the questions the rules of its area allow (LES.10, LES.24, REV.6, REV.7, QUIZ.15).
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
answer, right or wrong (LES.8, REV.11; at the end of a quiz, QUIZ.20). Content has no separate
message per wrong answer; a format-1 pack's per-answer notes are dropped (CONT.40). [book p. 165; book p. 428;
jm:the-biggest-lever-you-can-pull-to-make-learning-fun-is-to-not-overwhelm-the-learner;
jm:the-math-academy-way-faq; gap: G-CONT.5]

**CONT.19** Content carries no hints: a question statement gives nothing away beyond the problem,
and there is no second explanation to fall back on. Each KP has one explanation, its worked example
(LES.9). [book pp. 299–300; book p. 418; book p. 466; jm:short-video-transcripts]

**CONT.20** All explanations are written in advance and fixed; nothing is composed in response to
the learner. The learner's only input is an answer to a question. [book p. 466; jm:the-math-academy-way-faq]

### Answer formats

**CONT.21** Every question is graded by the engine as right or wrong from the learner's answer
alone. No question is graded by the learner themselves, and none asks for the learner's working.
Format-1 packs: CONT.38. [book p. 466; jm:the-biggest-lever-you-can-pull-to-make-learning-fun-is-to-not-overwhelm-the-learner;
jm:the-math-academy-way-faq]

**CONT.22** A question uses one of three answer formats: multiple choice, free response, or
stepped. [jm:math-academy-podcast-7-part-1]

**CONT.23** The author picks the format per question. Free response is used where options would
tip the learner off or could be tried one by one against the problem; multiple choice where they
do neither and typing the answer would be a burden (long or bulky answers); a course mixes formats.
[jm:math-academy-podcast-7-part-1]

**CONT.24** A multiple-choice question has at least 2 options and exactly one right option. The
method fixes no option count. Format-1 packs: CONT.38. [gap: G-CONT.6]

**CONT.25** The position of the right option cannot be predicted: each time a multiple-choice
question is shown, its options are put in an order drawn from the session seed. [book p. 436;
jm:the-math-academy-way-faq; gap: G-CONT.7]

**CONT.26** A free-response answer is right when it has the same value as the expected answer:
numbers are compared exactly (so equal fractions and decimals match), and expressions by
evaluating both at several sample points inside their domain. When the question states a required
form, the answer must also be written in one of the forms the author lists. Expected answers are
kept small: a polynomial answer has at most 3 terms, and numbers are tidy. [jm:math-academy-podcast-7-part-1;
gap: G-CONT.8]

**CONT.27** A stepped question shows its parts one at a time; each part is a multiple-choice or
free-response answer graded right or wrong, and the next part appears only after a right one. The
whole counts as a single question: right when every part is right, wrong as soon as one part is
wrong, at which point it ends and its full solution is shown. [jm:math-academy-podcast-7-part-1;
gap: G-CONT.9]

**CONT.28** Stepped questions are for skills whose final answer is easy to recall or guess, or where
the learner must be held to the intended method; each part is short enough to be a question of its
own. [jm:math-academy-podcast-7-part-1]

### Diagnostic questions

**CONT.29** A course authors no separate diagnostic question: the diagnostic takes its question
from the topic's last KP (PLACE.13). The last KP's questions are therefore written so that each
one, answered right, would satisfy an expert that the topic is known and exercises the topic's
prerequisites, without being a trick or a long chain that invites slips. [book pp. 380–381;
gap: G-CONT.10]

### Multistep tasks

**CONT.30** A course may hold multistep tasks. Each is built on one context and split into
roughly 8 to 12 questions, each on a different topic and each solvable from that topic's lesson;
each question is graded right or wrong on its own like any other. A course pack may hold them, but
they are not served as tasks (CONT.35). [jm:the-future-of-multistep-tasks-on-math-academy;
book p. 218; book p. 288; book p. 448]

### Checking and repairing content

**CONT.31** A course fails to load when a lesson has no knowledge point, a knowledge point has no
worked example or an empty bank, a question has no solution or no right answer, or a
multiple-choice question does not have exactly one right option. The numeric guidelines of this
area (KP count, bank size, question length, answer size) are authoring warnings only.
Format-1 packs: CONT.36. [gap: G-CONT.11]

**CONT.32** Content is judged by learners' results at the level of topic, KP and question. When
more than a small share of learners fail somewhere (the yardsticks are in LES.25), the content is
repaired by adding scaffolding: a clearer explanation or worked example, an extra KP, or a split
topic (CONT.4). It is never repaired by lowering the bar, such as easier questions than the topic
needs or hints. [book pp. 304–305; jm:math-academy-podcast-4-part-2]

**CONT.33** A repair that raises lesson pass rates counts only if the gain also shows in reviews,
quizzes and later topics that build on the topic; a gain seen only inside the lesson suggests the
lesson primes the answers rather than teaching. [book p. 458; jm:the-math-academy-way-faq]

**CONT.34** Formats and tools the sources describe only as plans are not part of the method here:
no "I already know this" shortcut, no timed fact drills, no coding questions.
[jm:the-future-of-proof-based-courses-on-math-academy; jm:the-future-of-math-facts-practice-on-math-academy;
jm:what-is-the-limiting-factor-to-producing-more-courses-more-quickly]

**CONT.35** Multistep tasks (CONT.30) are not served: no area offers them as a task, and they give
no repetition events, XP or speed answers. A pack holding them still loads.
[jm:the-future-of-multistep-tasks-on-math-academy; gap: G-CONT.12]

### Older course packs (format 1)

**CONT.36** A pack in the older course format 1 keeps loading when it breaks the rules listed in
CONT.37–CONT.40: each such break is a load warning naming the item, not an error, and is handled
as those statements say. Every other rule of CONT.31 still fails the load, including a KP left with
no question that can be served. A pack in any later format is held to CONT.18, CONT.21, CONT.24,
CONT.31 and GRAPH.16 in full. [gap: G-CONT.13]

**CONT.37** In a format-1 pack, a KP with no worked example runs without one: its questions follow
the screen before it directly. A question with no solution shows, once graded, only whether the
answer was right and what the right answer is. [jm:the-biggest-lever-you-can-pull-to-make-learning-fun-is-to-not-overwhelm-the-learner;
gap: G-CONT.13]

**CONT.38** In a format-1 pack, a question graded by the learner and a multiple-choice question with
more than one right option are never served, as with CONT.35: no task asks them, they are not part
of their KP's bank (so not counted by CONT.13), and they give no repetition events, XP or speed
answers. [book p. 466; jm:the-math-academy-way-faq; gap: G-CONT.14]

**CONT.39** In a format-1 pack, a KP of a topic with direct prerequisites may list no key
prerequisites. Every rule that reads key prerequisites treats its list as empty: a plateau on that
KP creates no remedial review (REM.11), and the waiting lesson returns once the 24-hour pause and
readiness of REM.15 hold. [book p. 467; gap: G-CONT.15]

**CONT.40** In a format-1 pack, a note written for a particular wrong answer (a misconception
message) is never shown; after a graded answer the learner sees the question's one solution as
CONT.18 says, whatever the answer was. [book p. 165; book p. 428; gap: G-CONT.16]

## Gaps

**G-CONT.1** What the introduction holds. Sources: a lesson opens with an introduction, then the
first worked example; its contents are not described. Default chosen: it introduces the topic,
leads into KP 1, teaches no later KP and asks no question. Why: the smallest reading of "minimum
effective dose" before KP 1's own worked example. (listed in decisions.md)

**G-CONT.2** Whether questions in one bank differ in difficulty. Sources: KPs rise in difficulty;
within a KP every question is like the worked example. Default chosen: equal and interchangeable.
Why: the sources describe no ordering inside a KP, and equal questions make every pick fair.
(listed in decisions.md)

**G-CONT.3** How a question is picked among those allowed. Sources: silent. Default chosen:
uniformly at random with the session seed. Why: simplest fair choice that is still reproducible.
(listed in decisions.md)

**G-CONT.4** What happens when a bank has fewer than 10 questions. Sources give only "10+".
Default chosen: run it, reusing questions as LES.24 and REV.7 allow, and warn the author. Why:
small test courses keep working, and the source number stays the target. (listed in decisions.md)

**G-CONT.5** Whether feedback differs by the wrong answer given. Sources: a full solution after
every graded answer, right or wrong. Default chosen: one solution per question, no per-option
messages. Why: the sources describe nothing more, and the full solution already shows what to do.
(listed in decisions.md)

**G-CONT.6** How many options a multiple-choice question has. Sources give no number. Default
chosen: any count from 2 up, exactly one right. Why: no source fixes a count. (listed in decisions.md)

**G-CONT.7** How the right option's position is kept unpredictable. Sources: a check over the
question store that right answers are spread at random over the positions. Default chosen: shuffle
the options with the session seed each time they are shown. Why: gives the same guarantee with no
separate check. (listed in decisions.md)

**G-CONT.8** When a free-response answer counts as right. Sources: compare by evaluating at sample
points; no tolerance or form rule. Default chosen: exact value equality for numbers, sample-point
agreement for expressions, plus a match against the author's listed forms when the question names a
required form. Why: the only checking method the sources describe, and a form demand must be
visible in the question. (listed in decisions.md)

**G-CONT.9** How a stepped question is scored. Sources: each part unfolds after a right answer to
the previous one; scoring unstated. Default chosen: one question, right only when every part is
right, ending at the first wrong part. Why: keeps one right-or-wrong result per question, which
every pass rule assumes. (listed in decisions.md)

**G-CONT.10** Whether the diagnostic question is authored separately. Sources give criteria, not a
place. Default chosen: none is authored; the diagnostic uses the last KP's bank, written to meet the
criteria. Why: no extra content type, and PLACE.13 already points at that KP. (listed in decisions.md)

**G-CONT.11** What the engine does with content that breaks the rules. Sources: silent. Default
chosen: missing structure is an error; numeric guidelines are warnings. Why: the engine cannot run a
KP without a worked example or a question without an answer, but it can run a short bank.
(listed in decisions.md)

**G-CONT.12** Whether and how multistep tasks are served. Sources: described as a format being
rolled out, with no rule for when one is served, how it passes or what it credits. Default chosen:
not served (CONT.35). Why: any serving or scoring rule would be a new mechanism; quizzes already
give mixed practice across topics. (listed in decisions.md)

**G-CONT.13** What happens to older (format 1) packs that break the structure rules. Sources:
silent; the project requires old packs to keep loading. Default chosen: warnings, not errors; a KP
without a worked example goes straight to its questions; a question without a solution shows right
or wrong and the right answer. A KP with nothing servable still fails. Why: the least the engine
can do and still run the pack; the sources ask at minimum for feedback on whether an answer was
right. (listed in decisions.md)

**G-CONT.14** Self-graded and multi-answer questions in format-1 packs. Sources: every answer is
checked by the system, one right or wrong result per question. Default chosen: loaded with a
warning, never served, no credit, as multistep tasks (CONT.35). Why: neither yields an
engine-graded right or wrong answer; any partial-credit or self-rating rule would be a new
mechanism. (listed in decisions.md)

**G-CONT.15** Format-1 KPs that list no key prerequisites although their topic has prerequisites.
Sources: every KP has key prerequisites, used to target remediation. Default chosen: treat the list
as empty; a plateau gives no remedial reviews and the lesson returns on time and readiness alone.
Why: guessing key prerequisites (for example all direct prerequisites) would invent links the
author did not make. (listed in decisions.md)

**G-CONT.16** Per-answer misconception notes in format-1 packs. Sources: feedback is the full
worked solution after every answer, right or wrong; no per-answer message is described, and
feedback that adapts to the learner is set against the method. Default chosen: dropped with a load
warning. Why: the full solution already shows what to do differently next time, and showing notes
by answer would add a mechanism the sources do not have. (listed in decisions.md)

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
  solution is shown both times.
- CONT.19: a question screen in any task shows no hint and no alternative explanation.
- CONT.20: given the same content and the same answers, the same screens and texts are shown.
- CONT.21: every question type in a course pack is graded by the engine to right or wrong; a pack
  with a self-graded question fails to load (in a format-1 pack: CONT.38).
- CONT.22: given one question of each format, then each loads and is graded right or wrong.
- CONT.23: authoring review: a free-response question has no options; a multiple-choice question's
  right option cannot be found by substituting each option back into the problem.
- CONT.24: a multiple-choice question with 2 options loads; one with 1 option or with two right
  options fails to load (in a format-1 pack the two-right one loads with a warning: CONT.38).
- CONT.25: given one question shown under many seeds, the right option appears in every position.
- CONT.26: expected 1/2: answers 0.5 and 2/4 are right, 0.51 is wrong; expected x^2 + 2x: answer
  x(x + 2) is right; with a required form that lists only x^2 + 2x, answer x(x + 2) is wrong.
- CONT.27: a stepped question of 3 parts answered R,R,R is one right answer; answered R,W it ends
  after part 2, shows its solution and counts as one wrong answer.
- CONT.28: authoring review: each part of a stepped question asks for one result of the method.
- CONT.29: given a topic with 3 KPs, then the diagnostic question on it comes from KP 3's bank and no
  separate diagnostic item is read from the pack.
- CONT.30: given a multistep task of 10 questions, then each question names a different topic and
  each is graded right or wrong.
- CONT.31: a pack with a KP that has no worked example fails to load; a pack with a 4-question bank
  or a 6-KP lesson loads with warnings.
- CONT.32: authoring review: a fix for a KP with a low pass rate adds an explanation, an example, a
  KP or a split, and does not make its questions easier than the topic needs.
- CONT.33: authoring review: after a fix, review and quiz accuracy on the topic are compared with
  before, not only the lesson pass rate.
- CONT.34: no task offers a "skip, I know this" choice, a timed fact drill, or a coding question.
- CONT.35: given a pack with a multistep task, then it loads, and no menu over any learner state
  offers the multistep task.
- CONT.36: a format-1 pack with a KP lacking a worked example loads with one warning naming it; the
  same pack in a later format fails to load; a format-1 KP whose only questions are self-graded
  fails to load.
- CONT.37: in a format-1 pack, a lesson on a KP with no worked example shows its first question
  with no example screen before it; a question with no solution, answered wrong, shows "wrong" and
  the right answer and nothing else.
- CONT.38: a format-1 KP with 8 engine-graded questions, 1 self-graded and 1 with two right options
  loads with 2 warnings; over many seeds and tasks only the 8 are ever asked; CONT.13 counts a bank
  of 8.
- CONT.39: a format-1 topic T with prerequisite P, KP2 listing no key prerequisite: T plateaus at
  KP2; then no remedial review is created, and T's lesson returns 24 hours after the last failure
  while T is ready.
- CONT.40: a format-1 question with a note for wrong option B, answered B, then shows the same
  solution as when answered right, and not the note; the pack loads with a warning.
