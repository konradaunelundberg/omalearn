# Selection

**Status:** complete

Which lessons and reviews a learner is offered at a given moment: the learning frontier as the
only source of new lessons, Spaced Repetition Compression (covering due reviews with as few
tasks as possible, preferring tasks that also teach something new), the balance between lessons
and reviews, and how the offer changes over time. How a lesson runs is `lessons.md`; how a
schedule moves and when a topic is due is `repetition.md`; how much implicit credit a pass sends
to other topics is `fire.md`; what a review task asks is `reviews.md`; quizzes, remedial reviews
and the return of a failed lesson come from `quizzes.md` and `remediation.md`.

Every term is defined once, in `glossary.md`.

## Statements

### The menu

**SEL.1** This area decides which lessons and which reviews are offered. Tasks that other areas
create (the diagnostic, PLACE.5; quizzes and retakes, QUIZ.7 and QUIZ.28; course exams and
practice tests, QUIZ.40, QUIZ.41, QUIZ.45 and QUIZ.48; remedial reviews, REV.27
and REM.11; returned and remedial lessons, REM.7 and REM.17; multisteps, CONT.35; fact drills,
FACT.14) are added to the menu by those areas,
outside the counts of SEL.4 (SEL.26). [book p. 405; book p. 421; jm:the-math-academy-way-faq]

**SEL.2** The offer is a menu, not a queue: the learner may start any offered task, in any order.
The menu lists lessons and then reviews, each in the order this area chose them; the order is a
suggestion with no effect on credit. [book p. 249; book pp. 421–422; jm:the-math-academy-way-faq]

**SEL.3** The menu is worked out from the learner's state and the current time alone. It is worked
out again after every finished task and whenever it is asked for at a later time; SEL.22 says what
carries over from the previous menu. [book p. 421; jm:the-math-academy-way-faq]

**SEL.4** The menu holds at most 3 lessons and at most 3 reviews chosen by this area. [gap: G-SEL.1]

### Candidates

**SEL.5** A lesson candidate is a topic on the learner's knowledge frontier (GRAPH.11) that belongs
to the enrolled course or to its foundations (GRAPH.34), minus every waiting lesson (REM.4 to
REM.7, whether paused or returned), every topic whose lesson remediation has put on the menu as a
remedial lesson (REM.17), and topics held back by SEL.7. While an automatic diagnostic on the
enrolled course (a first one, PLACE.5, or a supplemental one, PLACE.32) is owed or unfinished, no
topic of that course is a candidate. A lesson is never offered on a topic beyond the
frontier, and never on a topic of another course, not even to knock out a due review. [book pp. 211–212; book p. 214; book pp. 314–315; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; jm:how-to-compress-learning]

**SEL.6** A topic on the mastery floor of the enrolled course is offered neither as a lesson nor
as a review (GRAPH.33). [book p. 369; jm:the-math-academy-way-faq]

**SEL.7** Learning goes across the graph rather than up a single path on one day: a frontier topic
is not a lesson candidate while any of its direct prerequisites had its lesson most recently passed
less than 24 hours earlier. A prerequisite counted as learned without a passed lesson (placement, a skip check
(PLACE.47) or the mastery floor) never holds a topic back. [jm:math-academy-podcast-7-part-2; jm:math-academy-podcast-6-part-3; gap: G-SEL.2]

**SEL.8** A review candidate is any topic that has a schedule (REP.4, REP.5), from any course the
learner has taken, in the enrolled course's graph or another (REP.7), due or not yet due, except topics on the enrolled course's mastery
floor and except a topic still in the 24-hour wait after its own failed review (REV.23).
Candidates of other graphs are offered on the menu of a course the learner is enrolled in, also
while its diagnostic is owed or paused; a course not yet enrolled in offers only its diagnostic,
the way in (PLACE.5), and the learner's other graphs keep offering those reviews on their own menus
(REP.7).
[book p. 409; book p. 410; jm:the-math-academy-way-faq; gap: G-SEL.3]

**SEL.9** A failed review leaves its topic due (REP.22) and in the due set, so a lesson that
knocks it out can still cover it at once; but its own review is offered again only after the
24-hour wait of REV.23, never in the same sitting. [book p. 211; book p. 313; gap: G-SEL.3]

### Knocking out due topics

**SEL.10** The predicted outcome of a candidate task is what would happen if the learner passed it
at the current time with every question right (quality 1): its own topic receives the event a
passed lesson (REP.6) or a passed review (REP.12 to REP.21) gives, and every other topic receives
the implicit credit `fire.md` sends for that pass. [book p. 369; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; gap: G-SEL.4]

**SEL.11** A task knocks out a due topic when, in its predicted outcome, that topic would no longer
be due (its memory would be above 0.5, REP.10). Credit that moves a due topic forward but leaves it
due does not knock it out; implicit credit can knock out only through a full encompassing
(FIRE.25, FIRE.28). [book p. 77; book p. 258; book p. 405; book p. 413; jm:the-math-academy-way-faq; gap: G-SEL.4]

**SEL.12** The gain of a task is the total, over every topic of the learner's profile, of the rise
in `reps` in its predicted outcome. Gain measures how far a task pushes future reviews back across
the whole profile, beyond the due topics it knocks out. [book p. 262; book pp. 385–386; book p. 410]

**SEL.13** A topic that accepts no implicit credit (its learning speed is below 1; `fire.md`) can
only be knocked out by its own review, so while due it always needs an explicit review. This
follows from SEL.10 and SEL.11; no extra rule. [book pp. 263–264; book p. 302]

### Building the menu

**SEL.14** Covering lessons are chosen first (after any pulled lessons, SEL.28), one at a time
while lesson places remain: each time,
the lesson candidate that knocks out the most due topics not yet knocked out is added, provided it
knocks out at least one; ties go by SEL.17. A due topic counts as already knocked out here when a
lesson already on the menu (kept by SEL.22, pulled by SEL.28, added by another area, or chosen
earlier in this step) or a review added by another area (SEL.26) knocks it out. A review kept from
the previous menu (SEL.22) does not count: a due topic that a lesson can knock out is given the
lesson, and the kept review is then withdrawn by SEL.22. An added review counts because it stays
until finished whatever lessons are offered (REM.13), so a lesson chosen only for its topic would
spare no review. [book p. 77; book p. 260; book p. 369; book p. 421; jm:max-efficiency-learning-in-a-nutshell; jm:the-math-academy-way-faq; gap: G-SEL.5; gap: G-SEL.12]

**SEL.15** The backlog is the due set minus every topic that some lesson on the menu knocks out.
A due topic that a lesson on the menu knocks out gets no review on the menu. Due topics of the
learner's other graphs (SEL.8) are in the backlog like any other, so they can start a review
stretch (SEL.18); since no lesson of this graph can knock them out, they leave it only by their own
reviews (REP.7), as a topic that accepts no implicit credit does (SEL.13). [book p. 405; book p. 421; jm:the-math-academy-way-faq]

**SEL.16** Reviews are then chosen one at a time while review places remain and some backlog topic
is not yet knocked out by the reviews already chosen: each time, the review candidate that knocks
out the most such topics is added. Ties go to the larger gain (SEL.12), then to the earlier due
time of the review's own topic, then to the smaller topic id. A review on a topic that is not yet
due is chosen this way when it knocks out a due topic and gains more than that topic's own review.
[book p. 77; book p. 258; book p. 279; book pp. 385–386; book p. 410; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; gap: G-SEL.5]

**SEL.17** Lesson candidates are ranked by importance, in this order: first the tier (core topics
of the enrolled course, then its supplemental topics, then foundation topics), then the number of
due topics knocked out, then the number of enrolled-course topics that are descendants of the
topic, then the gain (SEL.12), then the smaller topic id. In SEL.14 the count of new knock-outs
decides first and this ranking only breaks ties; in SEL.18 and SEL.28 this ranking decides,
with close lessons last (SEL.24). [book p. 262; book pp. 303–304; book pp. 391–392; book p. 421; jm:the-math-academy-way-faq; gap: G-SEL.6]

**SEL.18** After the covering lessons and the reviews are chosen, the free lesson places are
filled in the order of SEL.17, close lessons last (SEL.24), unless the learner is in a review stretch: there is a backlog and
the learner has finished fewer than 3 reviews since their last finished lesson attempt. During a
review stretch only covering lessons are offered. Each step judges the stretch on the backlog
(SEL.15) as it stands when that step runs: the keeping of lessons (SEL.22) and the pulled lessons
(SEL.28) on the backlog left by the added tasks and the kept lessons that are still lesson
candidates, before any new covering lesson; this fill on the backlog left once the covering lessons
are chosen too. When the fill finds the stretch over, the lessons skipped for it earlier in the
same working-out come first: kept lessons (SEL.22), then pulled lessons (SEL.28), then the other
candidates. [book p. 314; book p. 406; book p. 421; book p. 422; jm:the-math-academy-way-faq; jm:math-academy-podcast-1; gap: G-SEL.7; gap: G-SEL.8; gap: G-SEL.11]

**SEL.19** The count of reviews since the last lesson goes up by 1 for every finished review task
of any kind (passed or failed, including remedial reviews and reviews after a quiz), goes back to
0 whenever a lesson attempt is finished (passed or failed, returned and remedial lessons
included), is not changed by quizzes, retakes, diagnostics or skip checks (PLACE.47), and carries over between sittings.
Each course's menu has its own count, of the tasks begun from it and the tasks of its own graph:
a review of another graph begun from this menu counts here (and in its own graph's count, since
that graph's menu offered it too), while tasks begun from another graph's menu on that graph's
topics do not count here. [book p. 406; gap: G-SEL.7]

**SEL.20** So with a backlog, a learner who takes every lesson offered does a lesson at least once
in every 4 tasks; with no backlog, lessons are not limited by this area. This follows from SEL.18
and SEL.19. [book p. 314; book pp. 405–406; jm:the-math-academy-way-faq]

**SEL.21** A due topic is never kept waiting for a lesson that might knock it out later: whenever
it is in the backlog, it is a target of SEL.16 straight away. [book p. 421; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures]

### Over time

**SEL.22** Tasks stay on the menu once offered. When the menu is worked out again, each task still
on the previous menu (and not since finished) is kept, before any new choice of its kind, if it is
still valid. A lesson is valid while its topic is still a lesson candidate and, during a review
stretch (judged as SEL.18 says, before new covering lessons), it still knocks out a due topic. If
the stretch no longer holds when SEL.18's fill is judged (the covering lessons left no backlog),
the lessons withdrawn for it in this working-out are kept after all, in the previous menu's order
while lesson places remain, before the fill takes new candidates (and before the pulled
lessons skipped for the stretch, SEL.28). A
review is valid while its topic is still a review candidate and it knocks out at least one backlog
topic (SEL.15, after all lessons of this working-out are chosen) that no added review (SEL.26)
and no kept review before it in the previous menu's order already knocks out, so two reviews never
stand for one due topic; an early review (SEL.30) is valid instead while test-prep mode or the
review period still holds and its topic is still a candidate of SEL.30. Kept tasks count towards
the places of SEL.4; kept lessons count towards what is already knocked out in SEL.14 and SEL.16,
kept reviews only in SEL.16 (SEL.14). A review whose due topics were knocked out meanwhile, by a
finished task or by a lesson now on the menu, is withdrawn. While QUIZ.8 lets the menu show only
the quiz, kept tasks are hidden, not dropped, and come back by this rule once the quiz is started. [book pp. 421–422; jm:the-math-academy-way-faq; gap: G-SEL.8]

**SEL.23** When nothing is due and no lesson candidate exists (for instance at the end of a course
with every reachable topic learned), the menu offers nothing from this area; outside test-prep
mode (SEL.29) and the review period (SEL.31) it never adds reviews of topics that are not due just
to fill the menu. [book p. 262; book p. 405; book pp. 314–315; book p. 409; jm:math-academy-podcast-6-part-3; gap: G-SEL.9]

**SEL.24** Related lessons are kept apart in time and on the menu. A lesson candidate is close
when its topic shares a module (GRAPH.32) with, or is marked in the course pack as easily confused
with (either side of the mark), a topic whose lesson is on the menu or was passed less than 3
days earlier. Where SEL.18 and SEL.28 fill lesson places, every candidate that is not close is
taken, in their order, before any close one; a close lesson is still offered when no other
candidate is left. Covering lessons (SEL.14) and reviews are chosen without this rule. Each lesson
taken counts for the closeness of the next choice. A lesson on the menu here means any lesson
task on it: kept, pulled, covering, and the returned and remedial lessons added by other areas
(SEL.26); since the aim is a varied menu as a whole, who put a lesson there does not matter. [book pp. 247–249; book p. 278; book p. 321; book p. 422; jm:the-math-academy-way-faq; jm:math-academy-podcast-6-part-3; gap: G-SEL.10]

**SEL.25** Selection uses the learner's results (right or wrong, per question, through the
schedules and lesson outcomes), the times of finished tasks, the course phase (SEL.31), and two
things the learner sets: gravity marks (SEL.27) and test-prep mode (SEL.29). It asks for no other
preference. [book p. 264; book p. 451; jm:math-academy-podcast-7-part-2; gap: G-SEL.11]

**SEL.26** Tasks added by other areas (SEL.1) do not take lesson or review places and are not
chosen by SEL.14 to SEL.18; each stays until its own area removes it. Added lessons and reviews
count as already on the menu when knock-outs are worked out (SEL.14, SEL.15, SEL.16, and so the
review stretch of SEL.18), and for closeness (SEL.24); they are listed before this area's
lessons and reviews, in the order they were added. [book p. 417; book p. 421; book p. 422; jm:the-math-academy-way-faq; gap: G-SEL.12]

### Gravity: topics the learner wants sooner

**SEL.27** The learner (or a parent or teacher acting for them) may put a gravity mark on a topic
of the enrolled course, to reach it sooner, and may take a mark off at any time. A course holds at
most 5 gravity marks; a further mark is refused until one is taken off. Marks belong to their course:
they are kept when the learner moves to another course, count only towards their own course's
limit, and pull only while their course is the enrolled course. A mark on a learned topic stays
but pulls nothing. [jm:math-academy-podcast-1; jm:math-academy-podcast-5-part-1; jm:math-academy-podcast-7-part-2; gap: G-SEL.11]

**SEL.28** A lesson candidate (SEL.5) is pulled when its topic is an unlearned gravity topic of
the enrolled course or an unlearned ancestor of one. Gravity never offers a topic beyond the
frontier or held back by SEL.7: the prerequisites on the way are learned first, one layer a day.
Pulled lessons take lesson places before every other new choice (after kept tasks, SEL.22, and
before covering lessons, SEL.14), one at a time in the order of SEL.17 with close lessons last
(SEL.24); during a review stretch (SEL.18) only pulled lessons that knock out at least one due
topic are taken. If the stretch no longer holds when SEL.18's fill is judged (the covering lessons
left no backlog), the pulled lessons skipped for it come back with their priority: after the kept
lessons restored by SEL.22 and before the fill takes other candidates, in the same order, while
lesson places remain. The rest of the menu is built as before. [jm:math-academy-podcast-1; jm:math-academy-podcast-5-part-1; jm:math-academy-podcast-7-part-2; jm:math-academy-podcast-6-part-3; gap: G-SEL.11]

### Test-prep mode and the review period

**SEL.29** Test-prep mode is a setting of a course for a learner, off until the learner switches
it on, and switched off again only by the learner. It is meant for keeping a finished course fully
fresh before an outside exam. The learner may switch it for any course they could choose (GRAPH.38),
not only the enrolled one, so a learner going back to a finished course can switch it on first and
stay there instead of being promoted onward (GRAPH.37). While it is on for the enrolled course, the learner is not promoted
(GRAPH.37) and early reviews are offered (SEL.30); lessons are offered as usual. [book p. 409; book p. 451; jm:the-math-academy-way-faq; gap: G-SEL.13]

**SEL.30** While test-prep mode is on for the enrolled course, or that course is in its review
period (SEL.31), the review places left free once SEL.16 has run are filled with early reviews.
An early-review candidate is a review candidate (SEL.8) that is a topic of the enrolled course, is
not due, and has no review or added task on it on the menu. Candidates are taken lowest current
memory (REP.9) first, then the smaller topic id. An early review is an ordinary review task
(`reviews.md`); its effect on the schedule follows the early discount (REP.15, REP.16), and it
counts in SEL.19 like any review. [book p. 272; book p. 409; book p. 451; jm:the-math-academy-way-faq; gap: G-SEL.13]

**SEL.31** A course that ends in a final exam has two phases for a learner: the instruction
phase, while lessons and reviews run as above, and then a review period, from the moment its
instruction phase is done (GRAPH.37) until its final exam is passed. During the review period this
area offers no lessons, keeps the learner enrolled in the course, and offers reviews by SEL.16 and
SEL.30. The period's reviews carry course progress from 97% toward 99% (XP.27). A course ends in a final exam for a learner while its final exam setting is on (QUIZ.39);
the final is offered by QUIZ.41, a fail is followed by QUIZ.45, and a pass ends the period
(QUIZ.46). The period lasts only while the instruction phase stays done: when a course topic loses
its credit (PLACE.29, PLACE.37, PLACE.38, REM.16) the period ends at once, lessons are offered
again, and a waiting final or final retake leaves the menu unrun; when the phase is done again a
new period begins, and QUIZ.41 counts from its start. [jm:math-academy-podcast-6-part-3; jm:math-academy-podcast-1; jm:math-academy-podcast-9; gap: G-SEL.14]

## Gaps

**G-SEL.1** How many tasks the menu offers. The sources describe a menu of diverse tasks but give
no size. Default chosen: at most 3 lessons and at most 3 reviews from this area. Why: a small
choice keeps it a menu; 3 reviews matches the review stretch of SEL.18. (listed in decisions.md)

**G-SEL.2** The same-day depth limit. The sources say stacking several new topics on one path in
a day overloads working memory, that a limiter exists and is quick to cut in ("one a day"), and
that it should one day adapt to accuracy; no numbers. Default chosen: a topic is held back for 24
hours after any of its direct prerequisites was first learned by a lesson, fixed for every
learner, for gravity and ordinary selection alike. Why: the stated current behaviour ("one a
day", quick to cut in); 24 hours puts a night of consolidation in between; the loosening by
accuracy is a stated plan with no rule; the working-memory reason the sources give holds whatever
pulls the learner along a path. (listed in decisions.md)

**G-SEL.3** Whether a failed review is offered again at once. The sources say a failed lesson
waits until another day and a failure keeps the topic due; nothing on reviews. Default chosen: its
own review waits 24 hours; implicit knock-out may still clear it sooner. Why: same delay as a
failed lesson, and an immediate retry right after seeing the solution measures short-term
memory. (listed in decisions.md)

**G-SEL.4** How a candidate's effect is predicted, and how much credit counts as a knock-out. Not
given. Default chosen: predict a pass with every question right, using the repetition and fire
rules as written; a knock-out means the topic stops being due (which implicit credit achieves only
through a full encompassing, G-FIRE.8). Why: the method expects tasks to be
passed; reuses the existing rules and the existing due threshold, adding no new number.
(listed in decisions.md)

**G-SEL.5** The compression algorithm (greedy or exact cover, how coverage and gain are weighed).
The sources name the aims (cover the due reviews with few tasks, lessons first; then fend off
future reviews) but keep the algorithm private. Default chosen: greedy, lessons before reviews,
most due topics knocked out first, gain as the tie-break. Why: simplest cover method; puts lessons
first as the sources require; gain carries the p. 410 preference for a review on a newer topic.
(listed in decisions.md)

**G-SEL.6** How lesson importance combines its factors. The sources name knock-out amount and
how much later content depends on the topic, "other factors", core topics first and foundations
when needed. Default chosen: strict order tier, knock-outs, enrolled-course descendants, gain, id.
Why: core first and foundations last are stated as orderings; the two named factors follow in the
order given; ids make it deterministic. (listed in decisions.md)

**G-SEL.7** How the lesson share is enforced. The sources give "a lesson at least about 25% of the
time" and later "a lesson forced every ~3 reviews on average", not the mechanism. Default chosen:
a count of reviews since the last lesson attempt; with a backlog, non-covering lessons wait until
it reaches 3. Why: the later source's wording, counted in tasks; 3 reviews then a lesson gives
exactly 25%. With several graphs (Q59), each course's menu keeps its own count: the tasks of its
graph plus the reviews of other graphs begun from it, since those served its backlog (SEL.15);
the sources have one dashboard, so this is the closest reading. (listed in decisions.md)

**G-SEL.8** When offered tasks leave the menu. The sources say tasks usually stay and also that
reviews vanish after a lesson knocks them out. Default chosen: tasks stay while valid (SEL.22);
non-covering lessons step aside during a review stretch; early reviews stay while their mode or
period holds. Why: reconciles both answers with the one
rule that matters, never asking for redundant review. Order within one working-out (Q30, sources
silent on it): the stretch is judged step by step on the backlog as it then stands (SEL.18); a
kept lesson withdrawn for the stretch is kept after all when the covering lessons end it, since
p. 422 keeps offered tasks and the stretch then no longer holds by its own definition; a kept
review stays only if it knocks out a backlog topic that no added review or earlier kept review
already covers, since p. 421 never offers a review made redundant by another task on the menu.
A kept review does not hold off a new lesson that can knock out its topic (SEL.14): p. 421 says
reviews leave the menu exactly when new lessons open up that knock them out. (listed in
decisions.md)

**G-SEL.9** What is offered when nothing is due and no lesson is left. Default chosen: nothing,
except in test-prep mode and the review period (SEL.30). Why: the sources serve an explicit review
only when no lesson can knock it out, keep knowledge fully fresh only through test-prep mode, and
describe a learner at the end of a course's lessons as simply waiting; idle time costs nothing.
(listed in decisions.md)

**G-SEL.10** How related lessons are kept apart. The sources say related material is spaced out in
time and the menu holds diverse, non-overlapping tasks, but give the engine no measure; the
founders call two questions of one module too similar and to be spread out, and the study the book
cites separated related lists by 3 days. Default chosen: a candidate is close when it shares a
module, or an author's confusion mark, with a lesson on the menu or one passed in the last 3 days;
close lessons go last when places are filled, never barred. Why: module is the closeness the
sources themselves use, the author's mark names the most related pairs directly, 3 days is the
sources' own separation, and ordering keeps compression and the frontier untouched. (listed in
decisions.md)

**G-SEL.11** Gravity details. Sources: learners, parents and teachers put gravity on a few
topics, which pulls the learner along their prerequisites as fast as possible without skipping
any, limited to five or seven per course, kept per course, with a same-day depth throttle.
Default chosen: at most 5 marks per course on enrolled-course topics; pulled lessons take places
first, in the usual ranking, under SEL.7 and the review stretch. Why: 5 is the first figure given
and matches "a handful"; putting pulled lessons first is the "as soon as possible" of the sources;
keeping the throttle and the forced reviews changes which lessons are offered, not the balance.
A pulled lesson skipped for a review stretch comes back with its priority when the covering
lessons end the stretch (Q31, sources silent on the order): the stretch was the only thing holding
it back, the sources ask for the pull "as quickly as possible", and SEL.22 treats a kept lesson
withdrawn for the stretch the same way; kept lessons come first, as kept tasks precede new choices.
(listed in decisions.md)

**G-SEL.12** Where tasks from other areas sit on the menu and whether they cover due topics.
Sources: the dashboard shows lessons, reviews, quizzes and remedial tasks together; no order is
given. Default chosen: outside the places of SEL.4, counted as on the menu for knock-outs, listed
first in the order added (SEL.26). Why: those tasks have their own triggers, and an added review or
lesson on a topic already does that topic's work. This holds in SEL.14 too (Q29): an added review
stays until finished (REM.13; remedial reviews are assigned at once, book p. 417), so unlike a
kept review it cannot be made redundant, and a lesson chosen only for its topic would spare no
review. Added lessons also count for closeness (SEL.24, Q30): the diverse spread of p. 422 is a
property of the whole menu. (listed in decisions.md)

**G-SEL.13** Test-prep mode details. Sources: a learner enables it in a course to stay on that
course's content instead of being promoted and gets many early reviews for a few weeks, to be fully
fresh for an outside exam; reviews are best picked among topics due or closest to due. Default
chosen: per course, off until switched on, off only by the learner; free review places filled with
early reviews of the enrolled course's learned topics, lowest memory first; lessons unchanged; it
can be switched for any course the learner could choose, so it can be on before they go back to a
finished course (Q49). Why: the book's own rule for picking review topics; the existing early
discount prices the reviews; nothing in the sources stops lessons; the sources make it the way to
stay in a finished course instead of promotion, which must then be possible on going back too. (listed in decisions.md)

**G-SEL.14** The review period before a final exam. Sources: courses with a final exam get an
instruction phase, then a pure review period, then the final, remediation and a retake below about
90%; the exam is generated like a quiz; length and trigger are not given. Default chosen: the
period runs from the end of the instruction phase to a passed final, offers reviews only (due ones, then early ones
as in test-prep mode) and keeps the learner enrolled; the exam itself, its setting and when it is
offered are `quizzes.md`'s (QUIZ.39 to QUIZ.46, G-QUIZ.15 to G-QUIZ.17). Why:
"pure review" read literally, filled with the one early-review rule the sources give. Q70: a topic
losing its credit during the period ends it, with its count and any waiting final, and a later
end of the instruction phase starts a new one from nothing. Why: the sources order the phases,
instruction first and the review period after it (podcast 6-3); a topic to relearn needs a lesson,
which the period never offers; and a final taken after the whole course has been reviewed since its
last topic was learned is the plain reading of a review period that comes before the final.
(listed in decisions.md)

## Tests

Unless stated: one learner, speed 1 on every topic, one enrolled course, times in days, menu worked
out at time `t`. "Knocks out" is computed with the stated `fire.md` credit.

- SEL.1: given a quiz added by `quizzes.md` and 3 due topics, when the menu is worked out, then it
  holds the quiz plus up to 3 reviews from this area.
- SEL.2: given a menu with a lesson L and a review R, when the learner starts R first, then R
  runs and L stays on the menu.
- SEL.3: given the same state and time, two calls give the same menu; given a later time at which
  a new topic has become due, the menu changes.
- SEL.4: given 10 lesson candidates, 10 backlog topics none of which knocks out another, then the
  menu has 3 reviews and at most 3 lessons.
- SEL.5: given topic B whose only prerequisite A is not learned, B is never offered; given a topic
  of another course on the frontier that would knock out a due topic, it is not offered; given a
  topic paused after a failed attempt, it is not offered by this area (nor while returned or
  offered as a remedial lesson); a foundation topic on the frontier is; while the automatic first
  or supplemental diagnostic is owed or unfinished, no course topic is offered.
- SEL.6: a topic on the mastery floor is offered neither as a lesson nor as a review, though it is
  learned.
- SEL.7: A passed at time 10.0 is B's only prerequisite: at time 10.5 B is not a candidate; at
  time 11.0 it is. If A was placed out, B is a candidate at once.
- SEL.8: a topic learned in an earlier course of the same graph and due appears as a review
  candidate; so does a due topic of another graph, which no work in the enrolled graph knocks
  out; a topic with no schedule never does. Given a due topic of graph B, then a course of
  another graph not yet enrolled in offers only its diagnostic; once enrolled, with the diagnostic
  owed or paused, the review of B is offered beside it.
- SEL.9: topic X fails its review at time 5.0 and stays due: at 5.5 no review of X is offered; a
  lesson that knocks out X may be; at 6.0 a review of X can be offered.
- SEL.10: a lesson candidate on A with W(A, P) = 1, due topic P at memory 0.3: its predicted pass
  sends P credit 1 and gives P a predicted memory of 1.
- SEL.11: in that case the lesson knocks out P; with W(A, P) = 0.6 instead, P's predicted memory is
  0.5 (FIRE.28), still due, and P is not knocked out; with W(A, P) = 1 and P's speed below 1, P gets
  nothing and is not knocked out.
- SEL.12: a review on a topic at memory 0.7 with `reps` 2 predicts a rise of 0.6 in its `reps`
  (REP.15); with no implicit credit elsewhere, its gain is 0.6.
- SEL.13: a due topic with speed below 1 is never knocked out by a lesson; it gets a review.
- SEL.14: due topics P, Q, R; lesson L1 knocks out P and Q, L2 knocks out Q, L3 knocks out R:
  the covering lessons are L1 then L3; L2 is not chosen as a covering lesson. With a remedial
  review on R added by remediation, only L1 is chosen as a covering lesson (L3 would spare no
  review). With a review on R kept from the previous menu instead, L3 is still chosen and the kept
  review on R is withdrawn.
- SEL.15: due topic P knocked out by a lesson on the menu has no review on the menu. Given no due
  topic in this graph, one due topic B1 of another graph, 0 reviews since the last lesson and no
  covering lesson, then the menu offers B1's review and no lesson; while B1's review is left
  undone no lesson is offered, and once it is passed the backlog is empty and lessons return.
- SEL.16: due topic O (memory 0.4, no prerequisites, no lesson knocks it out) and not-yet-due
  topic N (memory 0.7) with W(N, O) = 1: N's review knocks out O with gain 0.6 + 1 = 1.6, O's own
  review has gain 1, so the review offered is on N, not O. Given two
  reviews each knocking out one of two due topics, both are chosen, the larger gain first.
- SEL.17: with no due topics, a supplemental lesson with 5 descendants ranks below a core lesson
  with 0; a foundation lesson ranks below both; two core lessons with equal counts and gain are
  ordered by id.
- SEL.18: backlog present, 1 review finished since the last lesson, no covering lesson: the menu
  has reviews only; after 3 reviews: lessons appear; with no backlog, lessons fill the 3 places.
  0 reviews since the last lesson, due topic P, no kept lesson knocks out P, a new lesson L does:
  L is chosen as a covering lesson, the backlog is then empty, so the free places are filled,
  first with any kept lesson and then any pulled lesson skipped for the stretch, then by SEL.17.
- SEL.19: review, review, quiz, remedial review gives a count of 3; a failed lesson attempt then
  resets it to 0, as does a finished returned or remedial lesson; a diagnostic leaves it unchanged;
  closing and reopening the app keeps the count. In course A, a review of another graph B begun
  from A's menu raises A's count by 1 (and B's); a review of B, or a lesson of B, done from B's
  own menu leaves A's count unchanged.
- SEL.20: simulate a learner with a standing backlog who always takes a lesson when one is on the
  menu: over 40 tasks, at least 10 are lessons.
- SEL.21: a due topic in the backlog with no lesson able to knock it out appears as a review in
  the next menu with a free review place.
- SEL.22: a menu with lessons L1, L2 and review R; the learner finishes L1, which knocks out R's
  topic: R is withdrawn, L2 is kept in its place, and a new lesson fills the free place.
  Kept lesson K knocks out nothing, 0 reviews since the last lesson, P newly due and a new lesson L
  knocks out P: K is withdrawn for the stretch, L is chosen, the backlog is empty, so K is kept
  after all before any new fill lesson. Same, but a second due topic Q that no lesson knocks out:
  K stays withdrawn, L is chosen, a review on Q is offered. Kept reviews R1 (on P) then R2 (on N,
  knocking out P only), P still due and in the backlog: R1 is kept, R2 withdrawn.
- SEL.23: course finished, nothing due, test-prep mode off, no final exam: the menu from this
  area is empty.
- SEL.24: no backlog; candidates ranked A1, A2, A3, B1 by SEL.17, A1-A3 in module A, B1 in
  module B: the menu offers A1, B1, then A2 (A2 and A3 are close once A1 is taken). If a lesson of
  module B was passed 2 days ago, B1 is close too and the menu is A1, A2, A3; 4 days ago, it is not.
  Topics X and Y in different modules with X marked as confused with Y: with Y's lesson on the
  menu, X goes after every candidate that is not close. A covering lesson is chosen though close.
  With a returned lesson of module A on the menu (added by remediation) and no backlog: candidates
  A1 and B1 give B1 first, then A1.
- SEL.25: the menu is the same for two learners with identical results, task times, gravity marks
  and modes, whatever the time each spent per question.
- SEL.26: given a remedial review on P added by remediation and 3 other backlog topics, then the menu
  holds the remedial review first and still up to 3 reviews from this area, none of them on P.
  P due and a lesson candidate whose only knock-out is P: it is not chosen as a covering lesson;
  with P the only due topic, there is no backlog and so no review stretch.
- SEL.27: with 5 marks on course C, a 6th is refused; after one is taken off, it is accepted. The
  learner moves to course D: C's marks stay, D accepts 5 of its own, and C's marks pull nothing
  until C is enrolled again. A mark on a learned topic pulls no lesson.
- SEL.28: gravity on T, whose unlearned ancestors on the frontier are P1 (ranked 5th by SEL.17)
  and P2 (ranked 9th): with no backlog, P1 and P2 take the first two lesson places, the third goes
  by SEL.14 and SEL.18. P1 passed at 10.0 and its dependent Q leads to T: Q is not offered before
  11.0. During a review stretch, P1 is offered only if it knocks out a due topic. A topic beyond the
  frontier with gravity on it is never offered. 0 reviews since the last lesson, due topic D,
  pulled P1 knocks out nothing, a new lesson L knocks out D, candidate C ranks above P1 by SEL.17:
  P1 is skipped, L is chosen, the backlog is empty, so P1 takes the next place before C. With a
  kept lesson K also withdrawn for the stretch: L, then K, then P1. Same, but a second due topic
  that no lesson knocks out: P1 stays skipped.
- SEL.29: test-prep mode is off for a new learner; switched on for course C, C stays enrolled when
  complete though it names a next course; switched off, promotion follows (GRAPH.37). Enrolled in
  D, the learner switches it on for the complete course C (which names D as next) and then chooses
  C: C stays enrolled.
- SEL.30: test-prep mode on, nothing due, course topics A (memory 0.6), B (0.9), C (0.7), D
  (0.95) learned: the menu offers early reviews of A, C, B in that order. A topic of another course
  or a foundation topic is not offered early. With one backlog topic, it takes the first review
  place and two early reviews follow. Mode off: no early review.
- SEL.31: with the final exam off (QUIZ.39), completing a course never starts a review period.
  With it on, a passed early review of a topic not yet reviewed in the period raises progress
  (XP.27); a lesson never does, as none is offered.
  Given a course with the final exam on whose instruction phase the learner has just finished: the menu holds no
  lesson, due reviews first, then early reviews of the course, and the learner stays enrolled until
  the final is passed. In that period, with 5 of the course's 6 topics passed since it began and the
  final not yet due, a conditional course topic fails a review and loses its credit: the menu offers
  its lesson again and no early review; after the lesson is passed a new period begins, and the
  final becomes due only once all 6 topics have passed since then. A final waiting on the menu
  when a topic loses its credit leaves it unrun.
