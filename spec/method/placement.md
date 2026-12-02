# Placement

**Status:** complete

The diagnostic: a short adaptive exam that estimates which topics of a course and its foundations
a learner already knows, so that lessons start on the knowledge frontier. This area decides when a
diagnostic runs, which topics it can ask about, which question comes next, when it stops, how the
answers become per-topic evidence, what state a placed topic starts with, and how credit given only
conditionally is taken back later; also how a learner refreshes or wipes a placement and how a
changed graph is caught up with. The graph terms (ancestor, descendant, distance, module, leaf
topic, foundations, mastery floor) are `graph.md`; the schedule a placed topic gets is
`repetition.md`; effective encompassing weights are `fire.md` (FIRE.6); which task is offered when
is `selection.md`.

Every term is defined once, in `glossary.md`.

The "I already know this" choice on lessons (PLACE.40 to PLACE.47) belongs here too: the sources
describe it as a quick way to go on adjusting the profile after the diagnostic.

## Statements

### What the diagnostic is for

**PLACE.1** A diagnostic is an adaptive exam that uses the graph to estimate a learner's knowledge
frontier with as few questions as it can; after it, new lessons start on that frontier. [book p. 79; book p. 214; book p. 471; book p. 476; jm:how-to-compress-learning]

**PLACE.2** A diagnostic measures what the learner can do now, comfortably and without help. It
does not teach: it shows no worked examples, hints, lessons or reference material, and it does not
tell the learner whether an answer was right or show a solution. [book p. 443–444; jm:the-math-academy-way-faq; jm:math-academy-podcast-1; gap: G-PLACE.3]

**PLACE.3** The only things a diagnostic uses about an answer are whether it was right and how
long it took. Nothing else about the learner (grades, earlier courses taken elsewhere, their own
claim to know a topic) earns credit. [book p. 95–96; book p. 378; book p. 446; jm:the-math-academy-way-faq]

### When it runs, and what it covers

**PLACE.4** The scope of a first or supplemental diagnostic is every topic of the course and of its
foundations (GRAPH.34) that the learner has not yet learned (GRAPH.12); a refresher's scope also
holds the learned ones (PLACE.36). Mastery floor topics (GRAPH.33) are never in scope: they are
never asked about and never receive evidence. [book p. 79–80; book p. 303; book p. 369; book p. 411; book p. 446; jm:the-math-academy-way-faq; gap: G-PLACE.2]

**PLACE.5** A learner who enrols in a course in which they have learned no topic of the course
itself, or whose profile a clean slate has just wiped (PLACE.38), gets a first diagnostic as their
first task in it, and no lesson of that course is offered until the diagnostic is finished.
Whether it is owed is judged afresh each time the learner enters the course, by enrolling or by
switching back to it: a learner who left before starting it and has since learned a topic of the
course elsewhere (as a foundation or holistic topic of another course, say) owes none, while one
who started it and paused it there resumes it (PLACE.33). Promotion to a next course (GRAPH.37) starts no diagnostic: the promoted learner goes on from the
frontier their own work has reached, and whatever part of the new course they have already placed
out of is exactly the topics it shares with what they learned before, counted as learned there by
GRAPH.2. At any time a learner may ask for a refresher on their current
course (PLACE.36), for instance after a long break, or for a clean slate (PLACE.38). Nothing else
starts a diagnostic, except a supplemental one (PLACE.31). A diagnostic is put on the menu as an
added task (SEL.26). [book p. 79; book p. 214; book p. 441; book p. 446; jm:the-math-academy-way-faq; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; jm:math-academy-podcast-4-part-1; gap: G-PLACE.1]

### The pool

**PLACE.6** Each course has one pool, worked out from the graph alone, before and independently of
any learner, and shared by every diagnostic on that course. Its candidates are the course's topics
and foundations, minus the mastery floor. Wherever the diagnostic needs an order on its candidates
(PLACE.8, PLACE.11), it uses the diagnostic order: first the course's own topics in the order the
course lists them, then its foundations (GRAPH.34) by ascending topic id. [jm:a-recent-lightbulb-moment-in-my-math-academy-work; book p. 375–376; gap: G-PLACE.4]

**PLACE.7** A candidate topic T is covered by a set S when T is in S, or when S holds both an
ancestor of T and a descendant of T that are each at distance 3 or less from T (GRAPH.13), both
being candidates themselves. A candidate with no candidate ancestor, or no candidate descendant,
within distance 3 is covered only by being in S. [book p. 376; jm:a-recent-lightbulb-moment-in-my-math-academy-work; gap: G-PLACE.4]

**PLACE.8** The pool is built by starting from all candidates and going through them once in the
diagnostic order (PLACE.6), dropping each topic whose removal still leaves every candidate covered. The
result covers every candidate, and no topic can be removed from it without breaking that.
[book p. 375–376; jm:a-recent-lightbulb-moment-in-my-math-academy-work; gap: G-PLACE.4]

### Choosing the next question

**PLACE.9** The span of a pool topic P in a running diagnostic is the set of scope topics that a
right or a wrong answer on P would change under PLACE.15 to PLACE.18: P itself, its ancestors and
descendants in scope however far away, the other leaf topics of its module when P is a leaf topic, and the scope
topics joined to P by an effective encompassing weight above 0 in either direction. [book p. 375–376; book p. 379; jm:the-math-academy-way-faq; gap: G-PLACE.5]

**PLACE.10** A pool topic may be asked when it is in scope, has not been asked yet in this
diagnostic, and its span contains at least one topic whose balance is still exactly 0. Each pool
topic is asked at most once per diagnostic, apart from the one re-assessment of PLACE.35. [book p. 446; jm:the-math-academy-way-faq; gap: G-PLACE.5]

**PLACE.11** A pending re-assessment (PLACE.35) is always asked first. Otherwise, of the topics
that may be asked, the next question goes to the one the diagnostic is
least sure about: the smallest absolute balance. Ties go to the topic with the largest worst case:
count the topics at balance 0 that a right answer would move and those a wrong answer would move,
and take the topic whose smaller count is largest. Remaining ties go to the topic first in the
diagnostic order (PLACE.6), so a course topic before a foundation. Because it asks
where it is least sure, a learner should expect to get about half of the questions right, unless
they know nearly all or nearly none of the course. [jm:the-math-academy-way-faq; book p. 375; gap: G-PLACE.5]

**PLACE.12** A diagnostic ends when no pool topic may be asked (PLACE.10) and no re-assessment is
pending (PLACE.35). There is no fixed
number of questions. As a yardstick, the sources report 20 to 40 questions for lower-grade courses
and 40 to 60 for higher-grade ones, each answer informing about 10 topics on average. [book p. 375; book p. 444–446; jm:the-math-academy-way-faq; gap: G-PLACE.6]

### The question asked

**PLACE.13** A diagnostic question on a topic comes from the topic's last knowledge point (its
hardest kind of problem), so that a right answer shows the whole topic and exercises its
prerequisites. The question is picked from that knowledge point's bank by CONT.12 among the
questions LES.24's rule allows: one never asked of the learner (LES.26) while the bank still has
some, else the one asked longest ago. So a later diagnostic, or one after skip checks, does not
repeat a question the learner has already seen while unseen ones remain. The bank holds plain
questions, not tricky ones (CONT.29), which limits slips. One question is asked per topic; a
stepped one counts as one, unfolding as CONT.27 says with no part marked. [book p. 379; book p. 380–381; book p. 313; book p. 464; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; gap: G-PLACE.7]

**PLACE.14** The learner may answer "I don't know" to any diagnostic question, and is asked to do
so rather than guess or labour over it. This answer exists only on the diagnostic and counts as a
wrong answer. [book p. 443; book p. 447; book p. 464–465; jm:a-huge-component-of-learning-system-design; jm:the-math-academy-way-faq; gap: G-PLACE.8]

### Evidence: the balances

**PLACE.15** At the start of a diagnostic every scope topic has balance 0. Each answer adds to or
takes from balances as below, and the balances only ever change by adding these amounts up; there
is no other combination rule. [book p. 378; gap: G-PLACE.9]

**PLACE.16** Every answer has a weight. A wrong answer (including "I don't know") weighs 1 whatever
its time. A right answer given within 180 seconds weighs 1; a slower right answer weighs 180 / t,
where t is its time in seconds, so it still counts in favour but less the slower it was. [book p. 378; book p. 443; jm:the-math-academy-way-faq; gap: G-PLACE.10]

**PLACE.17** A right answer of weight w on topic P adds w to the balance of P and of every ancestor
of P that is in scope, at full size however far back. A wrong answer of weight w on P takes w from
the balance of P and of every descendant of P in scope, at full size however far ahead. [book p. 379; book p. 375–376; gap: G-PLACE.9]

**PLACE.18** A right answer of weight w on a leaf topic of a module (GRAPH.32) also adds w / 2 to
each other leaf topic of the same module that is in scope, course topic or foundation alike; a
topic that is a module on its own spreads nothing this way. This spread reaches only those leaf
topics, not their ancestors, and wrong answers spread nothing this way. [book p. 375–376; book p. 447; jm:the-math-academy-way-faq; gap: G-PLACE.11]

**PLACE.19** Encompassing weights carry evidence too. A right answer of weight w on P adds
w · W(P, B) to each scope topic B with effective weight W(P, B) > 0 (FIRE.6) that is not an
ancestor of P; a wrong answer of weight w on P takes w · W(A, P) from each scope topic A with
W(A, P) > 0 that is not a descendant of P. [book p. 375; book p. 364; gap: G-PLACE.12]

**PLACE.20** One answer changes each topic's balance at most once: a topic reached by PLACE.17
gets only that amount, and a topic reached by both PLACE.18 and PLACE.19 gets the larger of the two.
[book p. 379; gap: G-PLACE.9]

### Credit at the end

**PLACE.21** When a first or supplemental diagnostic ends, every scope topic with a balance b
above 0 is credited (a refresher ends by PLACE.37 instead):
with b at least 1 it is placed; with b above 0 and below 1 it is conditionally placed. A topic with
balance 0 or less gets nothing and stays unlearned. [book p. 377–379; book p. 470; jm:the-math-academy-way-faq; gap: G-PLACE.13]

**PLACE.22** A credited topic gets a schedule (REP.4) with `reps` = b exactly (no rounding),
`memory` = 1 and `last` = the time the diagnostic ended. The learner's speed does not scale it, and
the credit sends no flow to other topics (FIRe), since the evidence has already been spread. Its
first due time then follows REP.10. A diagnostic that credits many topics at small `b` makes many of
them due about a day later; that backlog is expected and the menu thins it by knock-outs (SEL.11
to SEL.16). [book p. 379; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; gap: G-PLACE.14]

**PLACE.23** Placed and conditionally placed topics both count as learned (GRAPH.12): they are
ready-makers for their post-requisites, they are never offered as lessons while the credit stands,
and they are reviewed, receive implicit credit and penalties, and appear on quizzes like any other
learned topic. [book p. 377; book p. 470; jm:the-math-academy-way-faq]

**PLACE.24** A diagnostic never changes a topic outside its scope, and floor topics keep having no
schedule (GRAPH.33, PLACE.4). So a first or supplemental diagnostic leaves every topic learned
before it (by lesson or by an earlier diagnostic) as it was and can only add credit, while a
refresher, whose scope holds learned topics, can also lower or remove theirs (PLACE.37).
[book p. 441; book p. 446; jm:the-math-academy-way-faq; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; gap: G-PLACE.2]

**PLACE.25** Placement errs low on purpose. Since a wrong answer on a topic cancels a right answer
on anything built on it (PLACE.17), a learner with a hole is placed at the bottom of their lowest
hole, and gets lessons on foundation topics only where they missed that topic or something it
rests on. [book p. 445–447; jm:the-math-academy-way-faq]

**PLACE.26** A diagnostic measures a stricter edge than lessons do: a learner who passed a course's
lessons may still place lower on that course's diagnostic. This is expected and not corrected for:
a refresher (PLACE.36) lowers or removes a learned topic's credit as PLACE.37 gives, with nothing
added back for the lessons passed. [book p. 379–380; gap: G-PLACE.19]

**PLACE.27** If a placed learner meets a lesson whose prerequisite they do not in fact know, they
can open that prerequisite's lesson for reference; viewing it changes no state. [book p. 447–448; jm:the-math-academy-way-faq]

### Conditional credit after the diagnostic

**PLACE.28** Conditional credit is taken back fast. After the diagnostic, each of these is a
failure on a topic Z: a failed review on Z (scheduled or remedial); a quiz question on Z answered
wrong, whatever the quiz's overall result; a multistep question on Z answered wrong, in the same
way (CONT.45); and a lesson attempt that fails at a knowledge point,
which counts as a failure on each key prerequisite (GRAPH.15) of that knowledge point. On a failure
on Z, every conditionally placed topic that is Z or a descendant of Z loses its credit (PLACE.29).
How this meets remediation after a failed lesson is REM.21.
[book p. 377; book p. 440–441; book p. 448; jm:the-math-academy-way-faq; gap: G-PLACE.15]

**PLACE.29** A topic that loses conditional credit loses its schedule and its conditional mark: it
is unlearned again and becomes a lesson candidate once ready (GRAPH.11). The failed event itself is
first handled as usual (repetition and FIRe), then the credit is removed. Only topics that carry a
conditional mark are removed this way; fully placed, firm and lesson-learned topics never are. [book p. 377; book p. 448; jm:the-math-academy-way-faq; gap: G-PLACE.15]

**PLACE.30** A topic stops being conditional, and is from then on treated like any learned topic,
the first time it passes an explicit repetition event of its own: a passed review on it, or a quiz
or multistep question on it answered right (CONT.45). Implicit credit does not confirm it. After that, failures only move
its schedule back slowly, as for every learned topic (REV.24). [book p. 417; book p. 448; jm:the-math-academy-way-faq; gap: G-PLACE.16]

### Supplemental diagnostics

**PLACE.31** When a new version of the graph is loaded (GRAPH.36) for a learner who has taken a
diagnostic on their current course, every assessment answer they have given on that graph since
their first diagnostic on the course (or since their last clean slate, PLACE.38) is replayed under
PLACE.15 to PLACE.20 on the new graph, from balance 0, over the scope of PLACE.4. The answers
replayed are those of every diagnostic (first, refresher, supplemental; only answers that stand,
PLACE.35) and of every assessment (QUIZ.51), in the order given, each weighed by PLACE.16 from its
time and scored right or wrong as its own task scored it. The targets are the scope topics whose
replayed balance is exactly 0 and that no diagnostic since then asked directly. If some pool topic
of the new pool may then be asked by PLACE.10, with targets in place of topics at balance 0, the
learner gets a supplemental diagnostic. Switching holistic mode on (GRAPH.40) widens the scope and
is handled the same way. [book p. 380; book p. 479; book p. 448–449; jm:the-math-academy-way-faq; gap: G-PLACE.17]

**PLACE.32** A supplemental diagnostic runs by the same rules as any diagnostic, starting from the
replayed balances instead of 0 and asking only about topics not asked before; it usually needs no
more than a few questions. When it ends, or at once when PLACE.31 finds no question to ask, the
scope topics are credited by PLACE.21 and PLACE.22 from their balances, except a topic that has lost
credit since the first diagnostic (PLACE.29, PLACE.37, REM.16), which stays unlearned: the failure
that took its credit came after the answers replayed. It has nothing to do with how well the
learner is doing. Like a first diagnostic it is put on the menu as an added task (PLACE.5), and
while it is owed or unfinished no lesson of the course is offered (SEL.5); it pauses, survives a
course switch and resumes as PLACE.33 says. A topic learned before it starts has left its scope
(PLACE.4) and is not asked. [book p. 380; book p. 448–449; jm:the-math-academy-way-faq; gap: G-PLACE.17]

### Running a diagnostic

**PLACE.33** A diagnostic can be paused and resumed; balances, answers and the questions already
asked are kept. The learner is advised to finish it within one or two days, but no limit is
enforced. A learner who switches to another course part way through leaves the diagnostic paused;
it resumes when they come back to that course. A question shown and left unanswered at the pause
counts as asked (LES.26) but gives no evidence and no XP (XP.8); it is not held open, so on resuming the next
question is picked afresh by PLACE.11 and PLACE.13, and the history steers that pick to another
question of the same knowledge point while the bank has one. [book p. 443; jm:the-math-academy-way-faq; jm:math-academy-podcast-5-part-1; gap: G-PLACE.1]

**PLACE.34** Apart from the one re-assessment of PLACE.35, an answer once given is final: no topic
is asked again, and answers are not checked any other way. [book p. 376; gap: G-PLACE.18]

**PLACE.35** The diagnostic re-assesses answers it suspects were scored wrongly. A wrong answer on a
topic A is suspect while a right answer on a descendant of A stands in the same diagnostic: that
question exercised A (PLACE.13), so the two conflict, and the method names a slip on the simpler
question as the risk. An "I don't know" answer is never suspect; it is the learner's own statement.
A topic with a suspect answer is asked once more, before any other question (PLACE.11), with the
question PLACE.13's rule picks: one not yet asked while the bank has one, else the one asked
longest ago, which may be the very question answered wrong (no answer was shown, PLACE.2), so the
re-assessment is never skipped for want of a fresh question; when several are suspect, the one answered first goes first. The new answer
replaces the old one: the balances are those that the standing answers give by PLACE.15 to
PLACE.20. Each topic is re-assessed at most once per diagnostic, and a re-assessed answer is never
suspect again. [book p. 376; book p. 380–381; book p. 443; book p. 447; gap: G-PLACE.18]

### Refresher and clean slate

**PLACE.36** A refresher is a diagnostic the learner asks for on their current course, to be
combined with the profile they have. Its scope is every topic of the course and its foundations
except the mastery floor, learned or not. It runs like a first diagnostic over the course's pool,
from balance 0 (PLACE.9 to PLACE.20, PLACE.33 to PLACE.35); only its end differs (PLACE.37). It
can place a learner further, as a rusty learner's returning memory allows, and it can peel the
frontier back after forgetting. The learner may ask for it at any time, also with another task
begun and not ended: the request is accepted, the refresher is put on the menu as an added task
(SEL.26), and the begun task stays and resumes as its own area says (LES.22, REV.22; a quiz's clock
runs on, QUIZ.18). A course has one diagnostic at a time: while a first, supplemental or refresher
diagnostic of the course is owed or not ended, the request adds no second one, and the one already
there is the diagnostic the learner takes; once it has ended they may ask again. A diagnostic of
another course, left paused there (PLACE.33), does not stand in the way. [book p. 441; book p. 446; jm:the-math-academy-way-faq; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; jm:math-academy-podcast-5-part-1; gap: G-PLACE.19]

**PLACE.37** When a refresher ends, each scope topic's new value is v = (r + b) / 2: the average of
its `reps` as the refresher ends (r, 0 for a topic unlearned then) and its final balance (b). Work done
while the refresher waited paused (PLACE.33) is in r: a review or lesson passed meanwhile counts
toward it, and a credit lost meanwhile leaves r at 0. With v above
0 the topic is credited as by PLACE.21 and PLACE.22 with v in place of b: its schedule becomes
`reps` = v, `memory` = 1, `last` = the end of the refresher, replacing any earlier schedule, and it
is placed when v is at least 1 and conditionally placed below that, replacing any earlier mark.
With v at 0 or below, a learned topic loses its credit (schedule and marks removed, unlearned, as
in PLACE.29) and an unlearned one stays unlearned. No flow is sent. A task begun and not ended
when the refresher ends meets the new state: a review whose topic the refresher leaves unlearned is
dropped unrun with no event, since a review needs a schedule (REV.1, as REM.31), and so is a lesson
attempt whose topic it credits, since lessons are for unlearned topics (SEL.5). Any other begun task
stays and resumes; a review whose topic is credited again applies its event to the new schedule, and
a quiz, course exam or practice test under way applies its events at its end (QUIZ.31) only to
topics learned then, each answer still counting in its score. [book p. 441; jm:the-math-academy-way-faq; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; gap: G-PLACE.19]

**PLACE.38** A learner may ask for a clean slate on their current course at any time, for when
forgetting has made the work far too hard. It wipes the knowledge profile of the graph the course
belongs to: every topic of that graph loses its schedule and marks and becomes unlearned, and what
other areas keep for those topics goes with them (waiting and remedial lessons, outstanding remedial
reviews), as do its stored diagnostic answers and the fact schedules of its topics' facts (FACT.24).
A task begun and not ended that holds a topic of that graph (a lesson attempt, a review, a
diagnostic, a quiz, course exam or practice test, a drill) is dropped unrun, with no events, no
remedial reviews and no retake. A due task not yet begun is not dropped: it meets the wiped state
under its own rules (a quiz or retake left with no eligible topic leaves by QUIZ.52; a final and its
retakes leave with the review period, SEL.31 and QUIZ.45; a midterm, an exam retake or a practice
test stays due, off the menu, until a topic is eligible again, QUIZ.42 and QUIZ.49). A begun task of
another graph neither blocks the request nor is touched: it stays unfinished and resumes as LES.22
and REV.22 say. The mastery floor is a rule of the course, not part of the profile: a floor topic
loses any schedule it held but is still treated as learned while the course is taken (GRAPH.33).
Learning speed is not part of the profile either: the accuracy records (SPEED.6) and the overall
accuracy stay, as do XP already earned, the question history and content flags. The learner then
takes a first diagnostic on the course (PLACE.5) to place them afresh. [book p. 441; book p. 326; jm:the-math-academy-way-faq; jm:math-academy-podcast-5-part-1; gap: G-PLACE.20]

### The result

**PLACE.39** A learner's placement is reported as their progress in the course (XP.27) once the
diagnostic has ended. The share of diagnostic questions answered right is not a measure of
placement, gives no score and is used for nothing: since questions go where the diagnostic is least
sure (PLACE.11), most learners get about half of them right. [book p. 443; jm:the-math-academy-way-faq]

### "I already know this" on a lesson

**PLACE.40** Every lesson the menu offers, whatever put it there (a new, pulled or covering lesson,
or a returned or remedial one from `remediation`), offers two choices while no attempt of it
is under way: start the lesson, or say "I already know this". The second starts a skip check on
the lesson's topic in place of the lesson. It is offered again each time the topic's lesson is on
the menu with no attempt under way, a re-attempt after a failed lesson included. Inside an attempt
it is never offered (LES.9). [book p. 447; jm:the-math-academy-way-faq;
jm:the-future-of-proof-based-courses-on-math-academy; gap: G-PLACE.21]

**PLACE.41** A skip check takes at most 2 answers, one question at a time, all from the topic's
last knowledge point, the topic's hardest kind of problem and the same source as a diagnostic
question (PLACE.13). Each is picked by CONT.12 among the questions LES.24's rule allows (never-asked
ones first, LES.26), and each differs from those already shown in the check. The check shows no introduction, worked
example or hint, has no "I don't know" answer (that answer is the diagnostic's alone, PLACE.14)
and runs no clock. [jm:the-future-of-proof-based-courses-on-math-academy; book p. 447;
jm:the-math-academy-way-faq; gap: G-PLACE.22]

**PLACE.42** After each answer in a skip check the learner is told whether it was right and is
shown the question's full solution, as after a lesson question (LES.8). [jm:the-biggest-lever-you-can-pull-to-make-learning-fun-is-to-not-overwhelm-the-learner;
gap: G-PLACE.22]

**PLACE.43** A skip check passes when both its answers are right. Its first wrong answer ends it at
once as failed, so a wrong first answer means no second question.
[jm:the-future-of-proof-based-courses-on-math-academy; gap: G-PLACE.23]

**PLACE.44** A passed skip check credits the topic as placed, exactly as a diagnostic credit with
balance 1 would (PLACE.21, PLACE.22): a schedule with `reps` = 1, `memory` = 1 and `last` = the time
of the second answer, not scaled by the learner's speed, and no flow sent to other topics. It
carries no conditional mark, so PLACE.28 never takes it back. The topic then counts as learned
(PLACE.23): its lesson leaves the menu (SEL.22), its post-requisites can become lesson
candidates, and if it was a waiting lesson (REM.4) it stops being one, as when its lesson is
passed. [book p. 447; jm:the-math-academy-way-faq;
jm:the-future-of-proof-based-courses-on-math-academy; gap: G-PLACE.24]

**PLACE.45** A failed skip check leaves the learner's state as it was: no credit or schedule
changes, no flow, no failure on any topic (so neither PLACE.28 nor any remediation rule is
triggered), and it is not a lesson attempt. Instead, an attempt of the topic's lesson starts at
once and runs as any attempt does. [book p. 447; gap: G-PLACE.25]

**PLACE.46** A skip check can be paused and resumed exactly like a diagnostic (PLACE.33): an
answer given stands, and a question shown and left unanswered at the pause counts as asked (LES.26)
but gives no answer and no XP (XP.34); it is not held open, so on resuming the next question is picked afresh by
PLACE.41, which steers it to another question of the last knowledge point. While it is paused its
lesson stays on the menu and resuming it is the only choice there. [book p. 447; book p. 443;
gap: G-PLACE.25]

**PLACE.47** A skip check leaves these traces and no others: its questions count as asked (LES.26);
its answers do not count toward accuracy (SPEED.7) and it does not change the count of reviews
since the last lesson (SEL.19); when finished it enters the task history (REM.29) with its topic,
outcome and XP (XP.34); a topic it credits is recorded as learned by a skip check. A topic so
credited is no passed lesson for SEL.7 or SEL.24. [gap: G-PLACE.25]

## Gaps

**G-PLACE.1** When a diagnostic runs. Sources: every new student takes one on joining; a learner
may trigger one at any time, to be averaged into the profile, or a clean slate; one is recommended
after a long break; finish within a day or two; a learner can quit part way and change course.
Nothing says a diagnostic follows promotion; the one passage on promoted learners (podcast 4-1)
expects them to have placed out of most of a test-prep course because the fundamentals course they
finished already covered it, leaving a thin layer of its hardest topics to learn. Default chosen: a first diagnostic, automatic and
blocking that course's lessons, on a course enrolled in with no course topic learned, and after a
clean slate; none on promotion; refreshers and clean slates on request; pausing allowed with no time
limit, a course switch leaving it paused. Why: matches "on joining" and the learner-triggered
options; a promoted learner's frontier already rests on their own work, and no source adds that
trigger. Q54: the credit a promoted learner carries in is the shared topics (GRAPH.2): the course
they finished was the one meant to bring them most of the way, and the source's learners land near
the new course's hardest topics without any test being named. Q32: a learner whose old record (the record contract's version 1) skipped the placement
test owes the first diagnostic only until replay leaves a course topic learned by a passed lesson;
then it is no longer owed, for good. The diagnostic exists to find the frontier of a learner with
no knowledge profile yet (book p. 79, p. 214), the estimate then improves as lessons are done
(p. 214), and PLACE.5 owes none to a learner with a course topic learned; the refresher (PLACE.36)
remains for one who wants it. Q37: a diagnostic question shown and left unanswered at a pause
counts as asked and is not kept open; the resumed diagnostic picks again. Sources: the learner works
without outside help and answers quickly, slow answers earning little (book p. 443, p. 378), so a
question seen across a pause would no longer measure present knowledge or its time; LES.26 already
counts shown questions, and PLACE.33 keeps answers and asked questions, not an open one. Q52:
whether the first diagnostic is owed is judged each time the learner enters the course, so one not
yet started is no longer owed once a course topic has been learned elsewhere, while a started one
resumes (the sources have a learner quit a diagnostic part way, change course and come back); the
reason is Q32's: the diagnostic finds the frontier of a learner with no profile on the course yet.
(listed in decisions.md)

**G-PLACE.2** How a later diagnostic combines with the profile. Sources: a triggered diagnostic is
averaged into the existing profile, it can place a rusty learner further and it peels back the
frontier after a break; no averaging rule is given. Default chosen: a first or supplemental
diagnostic changes only unlearned topics; a refresher (PLACE.36, PLACE.37) changes learned ones too.
Why: averaging into the profile and peeling back the frontier are what the sources give a
diagnostic the learner asks for, which is the refresher; a first diagnostic meets no learned topic,
and a supplemental one asks only about topics not asked before (PLACE.32). (listed in decisions.md)

**G-PLACE.3** Whether the learner sees right/wrong during the diagnostic. Sources: helpers must not
comment on correctness; the aim is a placement, not a score. Default chosen: no feedback and no
solutions during it. Why: feedback would teach mid-exam and could change later answers.
(listed in decisions.md)

**G-PLACE.4** The pool. Sources: the smallest set covering course and foundations, "covered"
meaning an ancestor and a descendant in the set each within 3 edges, with further unstated
conditions. Default chosen: the two-sided 3-edge rule, a topic lacking either side must be in the
pool, and a minimal (not minimum) cover found by one pass of removals in the diagnostic order: the
course's topics as the course lists them, then foundations by topic id (the sources give no order
over a course and its foundations). Why: the true minimum is costly to find and the sources give no
algorithm; a fixed order makes it repeatable; the order is the one the course pack already uses and
puts course topics before foundations as lesson ranking does (SEL.17). (listed in decisions.md)

**G-PLACE.5** Which question next. Later source (2026 FAQ): ask where most unsure, to maximise
information gain; the book gives no criterion. Default chosen: smallest absolute balance among pool
topics whose answer could still inform a topic at 0; ties to the topic whose worse outcome (right or
wrong) still moves the most topics at 0, then the diagnostic order (PLACE.6); each topic once. Why: the balance is the
stated confidence measure, and the tie rule halves the unknown region like a search. (listed in
decisions.md)

**G-PLACE.6** When to stop. Sources: it keeps going until every topic has evidence; typical lengths
only. Default chosen: stop when no remaining question could give evidence to a topic still at 0; no
cap. Why: the plain reading of the stated rule; a cap would be a new number. (listed in
decisions.md)

**G-PLACE.7** Which question within a topic. Sources: the most advanced kind of problem, yet not
the hardest instance. Default chosen: a question from the topic's last knowledge point; the choice
within it follows the content area's question rules, with never-asked questions first and then
the one asked longest ago, as for re-attempts, reviews, quizzes and skip checks (LES.24, REV.7,
QUIZ.15, PLACE.41). Why: knowledge points rise in difficulty, so the last is the most advanced
kind. The sources say nothing on which instance a repeated diagnostic shows, but they change the
questions on a re-attempt (book p. 313), never repeat a lesson question in a review (book p. 464)
and give the general aim that questions differ every time so answers cannot be memorised
(jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures); a diagnostic retake is
allowed any time (book p. 445–446), so the rule every other task uses applies here too rather than
a new one. (listed in decisions.md)

**G-PLACE.8** How "I don't know" scores. Sources: missed questions are taken as not known; no
weight given. Default chosen: a wrong answer of weight 1. Why: it is the learner saying they cannot
do it. (listed in decisions.md)

**G-PLACE.9** How propagated evidence is sized and combined. Sources: right answers raise the
topic and all its prerequisites recursively, wrong ones lower it and all its post-requisites; a
"balance" per topic. Default chosen: full weight at every distance, summed, one change per topic
per answer. Why: the plain reading; any decay would be an invented curve. (listed in decisions.md)

**G-PLACE.10** The slow-answer discount. Sources: a slow right answer counts less, beyond an
expected time for someone who knows the topic; learners are told to give up after 3 minutes.
Default chosen: weight 1 up to 180 s, then 180 / t; wrong answers are never discounted. Why: 3
minutes is the only time given, and the discount must stay positive and fall with time.
(listed in decisions.md)

**G-PLACE.11** How much the leaf-topic spread gives. Sources: "some credit" to the other leaf
topics of the module. Default chosen: half the answer's weight, to those topics only. Why: "some"
means less than a direct answer; half of 1 lands below 1, so such topics are only conditionally
placed and are undone quickly if wrong. (listed in decisions.md)

**G-PLACE.12** How encompassings enter the diagnostic. Sources: the diagnostic uses the
encompassings as its strict causal links, without detail. Default chosen: evidence along effective
weights, scaled by the weight, in the same directions as FIRe, for topics not already reached by
prerequisite links. Why: reuses the FIRe weights rather than a new measure. (listed in decisions.md)

**G-PLACE.13** The "just barely" line for conditional completion. Sources: no number. Default
chosen: a final balance above 0 and below 1. Why: one right answer of full weight gives 1, the
normal confident case; anything less came from a slow answer, a partial spread or conflicting
evidence. (listed in decisions.md)

**G-PLACE.14** The schedule a credited topic starts with. Sources: credited with repetitions equal
to the balance; nothing about memory or timing. Default chosen: `reps` = balance, `memory` = 1,
`last` = end of the diagnostic, not scaled by speed, no FIRe flow. Why: the learner just showed the
topic, so memory is full; the balance already includes all spreading. (listed in decisions.md)

**G-PLACE.15** What removes conditional credit and how far. Sources: failing a task that assumes the
topic, missing questions on the topic or its prerequisites, per question in quizzes; credit is
removed from the topic and the more advanced topics on it. Default chosen: a failed review or a
wrong quiz answer on a topic, or a failed lesson knowledge point (counted against each of its key
prerequisites), removes the credit of every conditionally placed topic that is that topic or a
descendant of it; removal deletes the schedule. Why: these are the tasks the sources name; fully
placed and lesson-learned topics follow the slow rules. Q25: the order inside one failure is the
same for every task kind: the failed event and its flow first, then the removal (PLACE.29). The book
(p. 448) names quizzes and multisteps as the same mechanism working per question, with no other
handling, so a wrong quiz or multistep answer is a failure like a failed review (QUIZ.33, CONT.45).
(listed in decisions.md)

**G-PLACE.16** When conditional credit becomes firm. Sources: credit is kept as long as tasks that
assume the topic are passed; no end point. Default chosen: at the topic's first passed explicit
review or right quiz answer. Why: that is the first direct evidence after the diagnostic.
(listed in decisions.md)

**G-PLACE.17** Supplemental diagnostics. Sources: given after graph changes, on topics not asked
directly whose balance is 0 once every assessment answer from the first diagnostic on is
counted; at most a handful of questions. Default chosen: replay every standing diagnostic
answer and every assessment answer (QUIZ.51) on that graph since the first diagnostic (or the last
clean slate), each weighed and propagated as a diagnostic answer; ask by the normal rules about
topics never asked; then credit the scope by PLACE.21, except topics that lost credit since. Why:
"assessment" is what the sources call quizzes and the diagnostic; lessons and reviews are not
replayed; a later failure outweighs older answers. Q50: owed or unfinished, it holds back the
course's lessons as a first diagnostic does: the sources give it to bring an out-of-date profile
back up to date (book p. 380), their tutor assesses before teaching when the scope widens (book p.
457), it runs by the rules of any diagnostic, and at a handful of questions the wait is short. (listed in decisions.md)

**G-PLACE.18** Re-checking suspect answers. Sources: answers suspected of being scored wrongly are
detected and assessed again, with no trigger or form given; the two conflicts the sources name are
an advanced topic right with a simpler one wrong, and right but slow; silly mistakes are the risk
they name. Default chosen: a wrong answer (not "I don't know") on a topic with a right answer on a
descendant is asked once more, first, with a new question (else the one asked longest ago, as
everywhere else, even the same one), the new answer replacing the old; slow
answers are left to their weight (PLACE.16). Why: the only conflict that can mark a single answer as
false from right/wrong data; the replacement reads "re-assessing" literally. Q80: a one-question
bank re-asks that question rather than skipping, because the named risk is a slip, which a second
try of the same question still catches (no answer was shown), and an exhausted bank reuses the
oldest question in every other task (G-PLACE.7, G-LES.5, G-REV.4). (listed in
decisions.md)

**G-PLACE.19** How a refresher is averaged in. Sources: a triggered diagnostic is averaged into the
profile; a diagnostic credits a topic with repetitions equal to its balance. Default chosen: scope
includes learned topics; at the end v = (reps at its end + final balance) / 2 per scope topic, credited
as a diagnostic credit when above 0, credit removed when 0 or below. Why: the plain mean of the
old and the new value, both measured in repetitions by the sources' own rule; no other formula is
given. Q81: r is the topic's `reps` when the refresher ends, not when it started. Sources: the
diagnostic is averaged into the profile the learner has; that profile includes reviews and lessons
done while the refresher waited, and taking the starting value would throw that evidence away when
the refresher's credit replaces the schedule. Q87: the sources let the learner trigger it
whenever they choose and note that learners click around freely (podcast 5-1); tasks left
unfinished are kept (LES.22, REV.22), so a begun task never blocks the request, as for the clean
slate (G-PLACE.20). One diagnostic per course at a time: the sources speak of the diagnostic, never
of two at once, and a second one over the same scope would measure nothing the open one does not;
an owed first diagnostic already places the learner, with no profile yet to average into. At its
end a begun task holding a topic it changes follows the rules for topics that lose or gain credit:
a review needs a schedule (REV.1, REM.31), a lesson is for an unlearned topic, and a timed
assessment runs on to its end. (listed in decisions.md)

**G-PLACE.20** What a clean slate wipes. Sources: it wipes the existing profile and has the learner
take a diagnostic to recalibrate; the book counts knowledge profiles and learning speeds as separate
traits of a learner (p. 326). Default chosen: every topic state of the course's graph, with what
other areas keep per topic, tasks begun on it and the stored diagnostic answers; XP, the question
history, content flags and the accuracy records behind learning speed stay; then a first diagnostic.
Why: the profile is per graph (GRAPH.3); effort already done and the record of asked questions are
not knowledge, and speed measures how fast the learner learns, which forgetting over a break does
not change (Q83). Due tasks not yet begun are not the profile: each already has a rule for topics
that lose their schedule, so the wipe adds none (Q84). The floor is set by the course for every
learner taking it, and the new diagnostic does not assess it (GRAPH.34), so it holds after the wipe
(Q85). The sources say only that the clean slate is in the settings and that learners click around
freely; tasks left unfinished are kept (LES.22, REV.22), so a begun task of another graph is left as
it is and the request is never refused for it (Q86). (listed in decisions.md)

**G-PLACE.21** Where "I already know this" is offered. Sources: a button on lessons (2024), on any
lesson the learner receives, to keep adjusting the profile after the diagnostic (book p. 447, FAQ
2026). Default chosen: on every lesson task of the menu, of any kind, while no attempt of it is
under way, re-attempts included; never inside an attempt. Why: "any lesson" is the sources' own
scope; inside an attempt the lesson is already teaching, and an attempt offers no skip (LES.9).
(listed in decisions.md)

**G-PLACE.22** How a skip check asks. Sources: a couple of questions from the last knowledge point,
credit if both are right (2024); a couple of advanced questions on the topic (2026, same rule
reworded). Default chosen: exactly 2 questions from the last KP, picked as lesson questions are; no
example, hint, "I don't know" or clock; per-answer feedback as in a lesson. Why: "both" fixes the
count; the last KP is the hardest kind (LES.3) and the diagnostic's own source (PLACE.13);
feedback after every problem is the method's rule outside timed tests; a learner unsure of the
topic simply takes the lesson. (listed in decisions.md)

**G-PLACE.23** Whether a skip check stops early. Sources: credit only when both are right. Default
chosen: the first wrong answer ends it. Why: a second answer can no longer change the outcome, and
the sources want the check fast. (listed in decisions.md)

**G-PLACE.24** What the credit is. Sources: the learner "gets credit"; the check exists to fine-tune
the profile after the diagnostic. Default chosen: the diagnostic's own credit at balance 1 (placed,
not conditional, no flow). Why: the later source frames the check as diagnostic follow-up asking the
diagnostic's kind of question; 1 is the smallest balance the diagnostic counts as placed, and
diagnostic credit sends no flow (PLACE.22); no other form of credit is described. (listed in
decisions.md)

**G-PLACE.25** What follows a failed check, and the check as a task. Sources: none beyond the button
and its rule. Default chosen: a failed check changes nothing and the lesson starts at once; pause
and resume as a diagnostic, a question left unanswered at the pause counting as asked and picked
afresh (Q39); questions enter the asked history; answers do not count toward accuracy
or the review count; task history entry; the credited topic's origin recorded. Why: the lesson is
what the learner would otherwise have taken; no source gives a check any cost or effect beyond
credit; diagnostic answers are treated the same way (SPEED.7, SEL.19). Q39: the check is the
learner's evidence of the topic for the profile, the diagnostic's kind (book p. 447), and that
evidence is worked without outside resources (book p. 443); a question seen across a pause could be
looked up, so it no longer shows present knowledge. The check runs no clock, so the timing half of
Q37's reason does not apply, but this half does, and one rule for an open question at a pause fits
the diagnostic (G-PLACE.1) and fact drills (G-FACT.11). (listed in decisions.md)

## Tests

- PLACE.1: given a fresh learner on a course, when the diagnostic finishes, then every lesson
  offered afterwards is on a topic whose prerequisites are all learned.
- PLACE.2: given a running diagnostic, when an answer is submitted, then the next screen says
  nothing about correctness and shows no solution, example or hint.
- PLACE.3: given two learners with identical answers and times but different stated grades, then
  their placements are identical.
- PLACE.4: given course {C}, foundation F→C and floor topic E→F, when the diagnostic runs, then E is
  never asked and gets no schedule; given F already learned, then F is not asked and keeps its state;
  when the learner asks for a refresher instead, then F is in its scope and E still is not.
- PLACE.5: given a learner enrolling in a course with no course topic learned, then the first task is
  the diagnostic and no lesson of that course is offered until it ends; given one course topic
  learned by lesson, then no diagnostic is started automatically; given a learner promoted from X to
  its next course Y with no topic of Y learned, then no diagnostic starts and Y's frontier lessons
  are offered. Given X = {A, B} naming Y = {A, B, C} with C after B, a learner promoted
  from X to Y, then no diagnostic starts, A and B are learned in Y with their schedules, and C is
  the first lesson offered. Given an old (version 1) record enrolled without the placement test, then after
  replay of its enrolment alone the diagnostic is owed; after replay of a passed lesson on a course
  topic it is not, and still is not after that topic loses its credit; given such a record with only
  failed lessons, then it is still owed. Given a learner who enrols in Y (no topic of Y learned),
  switches to X before starting the diagnostic, learns topic T of Y there and switches back to Y,
  then no diagnostic is owed; the same learner without T learned owes it again; one who answered a
  question of it before switching resumes it on return, T learned or not.
- PLACE.6: given two learners on the same course, then their pools are identical. Given a course
  listing B then A, foundations G and E, and floor topic D, then the diagnostic order is B, A, E, G
  and D is not in it.
- PLACE.7: given a chain A→B→C→D→E, then C is covered by {A, E}; given the chain A→B→…→H, then D is
  not covered by {A, H} (H is 4 links away) but is covered by {A, G}; A, having no ancestor, is
  covered only by being in the set.
- PLACE.8: given chain A→B→C in course order A, B, C, then the pool is {A, C}; removing either breaks
  coverage. Given foundation F and course topics A, B, C (course order A, B, C) with F→A→B→C, then
  the pass goes A, B, C, F: A and B are dropped, C and F stay, and the pool is {F, C}.
- PLACE.9: given A→P→D, P a leaf of module {P, L} with L a leaf, and W(P, X) = 0.5, then the span of P
  is {A, P, D, L, X}.
- PLACE.10: given P already asked, then P is never asked again in that diagnostic; given every topic
  in P's span already nonzero, then P is not asked.
- PLACE.11: given a pool chain T1→…→T7 all at 0, then the first question is on T4 (a right answer
  moves 4 topics, a wrong one 4); given candidates at balances 0.5 and −2, then the 0.5 one is asked
  first. Given foundation F and course topic C with F→C, each a module of its own, no encompassing
  weights, pool {F, C}, both at 0, then both tie on
  balance and worst case (1 each) and the first question is on C, the course topic.
- PLACE.12: given a chain A→B→C with pool {A, B, C}, when B is answered right and then C wrong, then the
  diagnostic ends after these two questions.
- PLACE.13: given a topic with 3 knowledge points, then its diagnostic question comes from the third.
  Given KP3's picked question is stepped with 2 parts, when part 1 is right, then part 2 shows with
  the same `number` and nothing marked; a wrong part 1 ends it and the next topic's question follows.
  Given KP3's bank q1..q10 with q1..q9 shown before (q1 longest ago), when a diagnostic asks the
  topic, then it shows q10; given all ten shown before, then it shows q1; given none shown, then
  over many seeds every question is shown at some point.
- PLACE.14: given "I don't know" on P, then the balances change exactly as for a wrong answer on P.
- PLACE.15: given A→B, when B is answered right and A wrong, then A's balance is 0 and B's is 0.
- PLACE.16: right in 120 s: weight 1; right in 360 s: weight 0.5; wrong in 600 s: weight 1.
- PLACE.17: given A→B→C→D, when C is answered right in 60 s, then A, B, C are at +1 and D at 0; when B
  is then answered wrong, then B is 0, C is 0, D is −1, A stays +1.
- PLACE.18: given module {P, L1, L2} with all three leaf topics and L1's prerequisite K, when P is
  answered right with weight 1, then L1 and L2 are at +0.5 and K is unchanged; when P is answered
  wrong, then L1 and L2 are unchanged.
- PLACE.18: given course {C} with foundations F and G in module {F, G}, both leaf topics, and
  foundation E in no module, when F is answered right with weight 1, then G is at +0.5; when E is
  answered right, then no other topic gains through a module.
- PLACE.19: given W(P, B) = 0.4 with B not an ancestor of P, when P is answered right with weight 1,
  then B gains 0.4; given W(A, P) = 0.5 with A not a descendant, when P is answered wrong, then A
  loses 0.5.
- PLACE.20: given B both a leaf sibling of P and W(P, B) = 0.8, when P is answered right with weight
  1, then B gains 0.8, not 1.3.
- PLACE.21: balances 2, 1, 0.6, 0, −1 give placed, placed, conditionally placed, unlearned,
  unlearned.
- PLACE.22: given balance 2.5 at a diagnostic ending at day 0 and speed 2, then the schedule is
  reps 2.5, memory 1, last 0; no other schedule changes at that moment.
- PLACE.23: given A→B with A conditionally placed, then B is on the frontier and A's lesson is not
  offered.
- PLACE.24: given topic T learned by lesson with reps 3, when a supplemental diagnostic runs and every
  answer is wrong, then T's schedule is unchanged; when a refresher runs instead, then T's state
  follows PLACE.37.
- PLACE.25: given A→B with B answered right and A answered wrong, then neither is credited and A's
  lesson is offered.
- PLACE.26: given every course topic learned by lesson, T among them at reps 1, when the learner asks
  for a refresher and its only answer on T is wrong (b = −1), then T loses its credit (v = 0) and its
  lesson is offered again; given the same learner when a supplemental diagnostic runs, then no learned
  topic is in its scope and none of their states changes.
- PLACE.27: given a placed learner opening a prerequisite's lesson for reference, then no state
  changes.
- PLACE.28: given A→X with A placed and X conditionally placed, when a review on A is failed, then X
  loses its credit; when instead a quiz with a wrong answer on X is passed overall, then X loses its
  credit; when instead a lesson on Y fails at a KP whose key prerequisites include X, then X loses
  its credit; when instead a review on X is passed, then nothing is removed.
- PLACE.29: given X→Y→Z with X and Z conditionally placed and Y placed, when a review on X fails,
  then X's failed event is applied, then X and Z have no schedule and are unlearned, and Y keeps its
  schedule; given X learned by lesson with no conditional mark, then a failure never removes it;
  given X conditionally placed and a quiz or multistep answered wrong on X, then X's failed event
  and its penalty are applied before X loses its credit, exactly as for the failed review.
- PLACE.30: given X conditionally placed, when a review on X is passed and a later review on X is
  failed, then X keeps a schedule (only `reps` falls).
- PLACE.31: given a learner with a finished diagnostic and a new graph adding topic N between two
  topics that were never asked, with replayed balance 0 at N, then a supplemental diagnostic is
  given; given the new graph changes nothing the replay depends on, then none is given; given a
  right quiz answer since the diagnostic on a descendant of N, then N's replayed balance is that
  answer's weight and no supplemental is given for N.
- PLACE.32: given a supplemental diagnostic owed on the enrolled course, then no lesson of that
  course is offered until it ends, and after it ends lessons are offered again; given one with a
  question asked and the learner switching course and back, then it resumes.
- PLACE.32: given a supplemental diagnostic, then it never asks a topic asked on an earlier
  diagnostic, and it starts from the replayed balances; given an unlearned topic T with replayed
  balance 1 that lost conditional credit after the first diagnostic, then T stays unlearned; given a
  new topic with replayed balance 1 and no question needed, then it is placed at once.
- PLACE.33: given a diagnostic paused after 5 answers and resumed two days later, then the next
  question is the one PLACE.11 picks from the 5 kept answers; given a switch to another course and
  back, then the same diagnostic resumes. Given question q on topic T shown and the diagnostic
  paused unanswered, then q counts as asked, no balance moved, and on resuming T is asked with
  another question of its bank (q again only if the bank holds no other).
- PLACE.34: given a right answer on P, then P is never asked again in that diagnostic, whatever
  later answers show.
- PLACE.35: given A→D, when A is answered wrong and then D right, then the next question is on A, with
  a question not asked before; when that answer is right, then the balances are those of D right and
  A right alone (A at +2, D at +1), and A is never asked a third time; given A answered "I don't
  know" and D right, then A is not asked again; given A's last knowledge point holds a single
  question, when A is answered wrong and then D right, then A is asked again with that same
  question, and its new answer replaces the old.
- PLACE.36: given a learner with topic T learned by lesson, when they ask for a refresher, then T is in
  its scope and may be asked; given T on the mastery floor, then it is not.
- PLACE.36: given a review of T begun and left after 2 answers, when the learner asks for a
  refresher, then it is accepted and on the menu, and the review is still there and resumes with
  its 2 answers. Given a first diagnostic owed on the course, or a supplemental one owed, or a
  refresher paused, when the learner asks for a refresher, then no diagnostic is added and the one
  there is the one offered. Given a first diagnostic paused on course B, a refresher asked on
  course A is accepted and B's stays paused.
- PLACE.37: at the end of a refresher, reps 3 and balance 1 give reps 2, placed; unlearned and balance 2
  give reps 1, placed; reps 1 and balance −1 give 0, the topic loses its credit; conditionally placed
  with reps 0.5 and balance 1 give 0.75, conditionally placed; in every credited case memory is 1 and
  last is the refresher's end; given T at reps 3 when a refresher starts, paused while a review on T
  passes and leaves reps 4, and b = 1 at its end, then v = 2.5 (not 2).
- PLACE.37: given a review of T begun and left unfinished, a refresher ending with v = 0 for T drops
  it with no event; one ending with v = 2 keeps it, and when it passes its event applies to the
  schedule at reps 2. Given a lesson attempt on unlearned L begun and left after KP1, a refresher
  crediting L drops the attempt with no event and L is learned.
- PLACE.38: given a learner with learned topics in graph G and in graph H, when they ask for a clean
  slate on a course of G, then every topic of G is unlearned with no schedule, H is unchanged, XP is
  unchanged, and the next task is a first diagnostic on the course.
- PLACE.38: given topic T of G with practice accuracy 0.6 and assessment accuracy 0.9, after a clean
  slate on G both are still 0.6 and 0.9, and the overall accuracy is unchanged.
- PLACE.38: given a review of a G topic left unfinished, it is gone after a clean slate on G with no
  event; given a quiz waiting unbegun whose eligible topics are all in G, it leaves the menu by
  QUIZ.52 with no retake; given one with an eligible topic in H, it stays and asks only H topics;
  given a due practice test of the course, it stays due, off the menu, and is back once the new
  diagnostic credits a topic of the course.
- PLACE.38: given a course of G with floor topic F (F had a schedule from an earlier course), after a
  clean slate F has no schedule but is still treated as learned: the diagnostic does not ask F, and
  once it ends, an unlearned course topic C whose only prerequisite is F is a lesson candidate.
- PLACE.38: given a review of a topic of H begun and left unfinished, a clean slate on a course of G
  is accepted, and the review of H is still there afterwards and resumes with its answers.
- PLACE.39: given a diagnostic with 20 of 40 answers right that credits 30 of 100 course topics, then
  the reported placement is 30% and nothing reports 50%.
- PLACE.40: given a menu with a new lesson L1 and a re-attempt lesson L2, then both offer "I already
  know this"; once an attempt of L1 is started, no screen of it offers the choice.
- PLACE.41: given a topic of 3 KPs whose KP3 bank holds q1..q10, q1 asked before, when a skip check
  is chosen, then 2 questions are drawn from q2..q10, different from each other, with no worked
  example shown and no "I don't know" or timer on the screen.
- PLACE.42: after each skip-check answer, right or wrong, the screen says which and shows the
  solution before going on.
- PLACE.43: right then right: passed; wrong first: failed after 1 question; right then wrong: failed.
- PLACE.44: a check passed at time t gives the topic a schedule (1, 1, t) with no conditional mark;
  a parent topic's schedule is unchanged; a later failed review on the topic leaves it learned; the
  lesson is gone from the menu and a post-requisite whose other prerequisites are learned becomes a
  lesson candidate.
- PLACE.45: a failed check leaves every schedule, mark and remediation state as before, and the next
  screen is the first screen of a lesson attempt on the topic.
- PLACE.46: a check paused after its first right answer resumes on its second question; if q2 was
  shown and left unanswered at the pause, q2 counts as asked and the resumed check shows another
  question of the last KP (q3), and right on q3 passes it; meanwhile the lesson's only choice is to
  resume.
- PLACE.47: after a failed check, both questions shown count as asked, the topic's and overall
  accuracies and the review count are unchanged, and the task history lists a failed skip check
  with 1 XP; after a passed one the topic's origin reads "skip check" and a post-requisite is not
  held back by SEL.7.
