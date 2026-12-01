# Selection

**Status:** complete

Which lessons and reviews a learner is offered at a given moment: the learning frontier as the
only source of new lessons, Spaced Repetition Compression (covering due reviews with as few
tasks as possible, preferring tasks that also teach something new), the balance between lessons
and reviews, and how the offer changes over time. How a lesson runs is `lessons.md`; how a
schedule moves and when a topic is due is `repetition.md`; how much implicit credit a pass sends
to other topics is `fire.md`; what a review task asks is `reviews.md`; quizzes, remedial reviews
and the return of a failed lesson come from `quizzes.md` and `remediation.md`.

Terms used here:

- **task**: one unit of work the learner can start: a lesson on a topic, a review on a topic, or
  a task added by another area (a quiz, a remedial review, a review after a quiz).
- **menu**: the set of tasks currently offered to the learner (the method's "dashboard").
- **due set**: the topics that are due at the current time (REP.10).
- **knock out**: a task knocks out a due topic when passing the task would leave that topic no
  longer due, whether the credit is the topic's own or implicit (SEL.11).
- **covering lesson**: a lesson on the menu that knocks out at least one due topic.
- **backlog**: due topics that no lesson on the menu knocks out (SEL.15).
- **review stretch**: a time with a backlog during which the learner has finished fewer than 3
  reviews since their last lesson attempt (SEL.18).
- **enrolled course**: the one course the learner is currently taking.

Every term is defined once in `glossary.md`.

## Statements

### The menu

**SEL.1** This area decides which lessons and which reviews are offered. Tasks that other areas
create (the diagnostic, PLACE.5; quizzes and retakes, QUIZ.7 and QUIZ.28; remedial reviews, REV.27
and REM.11; returned and remedial lessons, REM.7 and REM.17) are added to the menu by those areas,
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
enrolled course is unfinished, no topic of that course is a candidate (PLACE.5). A lesson is never offered on a topic beyond the
frontier, and never on a topic of another course, not even to knock out a due review. [book pp. 211–212; book p. 214; book pp. 314–315; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; jm:how-to-compress-learning]

**SEL.6** A topic on the mastery floor of the enrolled course is offered neither as a lesson nor
as a review (GRAPH.33). [book p. 369; jm:the-math-academy-way-faq]

**SEL.7** Learning goes across the graph rather than up a single path on one day: a frontier topic
is not a lesson candidate while any of its direct prerequisites had its lesson most recently passed
less than 24 hours earlier. A prerequisite counted as learned without a passed lesson (placement or
the mastery floor) never holds a topic back. [jm:math-academy-podcast-7-part-2; jm:math-academy-podcast-6-part-3; gap: G-SEL.2]

**SEL.8** A review candidate is any topic that has a schedule (REP.4, REP.5), from any course the
learner has taken, in the enrolled course's graph or another (REP.7), due or not yet due, except topics on the enrolled course's mastery
floor and except a topic still in the 24-hour wait after its own failed review (REV.23).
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

**SEL.14** Covering lessons are chosen first, one at a time while lesson places remain: each time,
the lesson candidate that knocks out the most due topics not yet knocked out by lessons already
chosen is added, provided it knocks out at least one; ties go by SEL.17. [book p. 77; book p. 260; book p. 369; book p. 421; jm:max-efficiency-learning-in-a-nutshell; jm:the-math-academy-way-faq; gap: G-SEL.5]

**SEL.15** The backlog is the due set minus every topic that some lesson on the menu knocks out.
A due topic that a lesson on the menu knocks out gets no review on the menu. [book p. 405; book p. 421; jm:the-math-academy-way-faq]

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
decides first and this ranking only breaks ties; in SEL.18 this ranking decides alone. [book p. 262; book pp. 303–304; book pp. 391–392; book p. 421; jm:the-math-academy-way-faq; gap: G-SEL.6]

**SEL.18** After the covering lessons and the reviews are chosen, the free lesson places are
filled in the order of SEL.17, unless the learner is in a review stretch: there is a backlog and
the learner has finished fewer than 3 reviews since their last finished lesson attempt. During a
review stretch only covering lessons are offered. [book p. 314; book p. 406; book p. 421; jm:the-math-academy-way-faq; gap: G-SEL.7]

**SEL.19** The count of reviews since the last lesson goes up by 1 for every finished review task
of any kind (passed or failed, including remedial reviews and reviews after a quiz), goes back to
0 whenever a lesson attempt is finished (passed or failed, returned and remedial lessons
included), is not changed by quizzes, retakes or diagnostics, and carries over between sittings. [book p. 406; gap: G-SEL.7]

**SEL.20** So with a backlog, a learner who takes every lesson offered does a lesson at least once
in every 4 tasks; with no backlog, lessons are not limited by this area. This follows from SEL.18
and SEL.19. [book p. 314; book pp. 405–406; jm:the-math-academy-way-faq]

**SEL.21** A due topic is never kept waiting for a lesson that might knock it out later: whenever
it is in the backlog, it is a target of SEL.16 straight away. [book p. 421; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures]

### Over time

**SEL.22** Tasks stay on the menu once offered. When the menu is worked out again, each task still
on the previous menu (and not since finished) is kept first, before any new choice, if it is
still valid: a lesson while its topic is still a lesson candidate and, during a review stretch,
it still knocks out a due topic; a review while its topic is still a review candidate and it
knocks out at least one backlog topic. Kept tasks count towards the places of SEL.4 and towards
what is already knocked out in SEL.14 and SEL.16. A review whose due topics were knocked out
meanwhile is withdrawn. While QUIZ.8 lets the menu show only the quiz, kept tasks are hidden, not
dropped, and come back by this rule once the quiz is started. [book pp. 421–422; jm:the-math-academy-way-faq; gap: G-SEL.8]

**SEL.23** When nothing is due and no lesson candidate exists (for instance at the end of a course
with every reachable topic learned), the menu offers nothing from this area; it never adds reviews
of topics that are not due just to fill the menu. [book p. 262; book p. 405; book pp. 314–315; gap: G-SEL.9]

**SEL.24** Selection has no measure of how similar two topics are. Spreading related material
over time comes only from the 24-hour hold of SEL.7 and from the ranking of SEL.17, which favours
lessons that open more of the course. [book pp. 247–249; book p. 278; book pp. 415–416; gap: G-SEL.10]

**SEL.25** Selection uses only the learner's results (right or wrong, per question, through the
schedules and lesson outcomes) and the times of finished tasks; it never asks the learner for a
preference, a target or a mode. [book p. 264; gap: G-SEL.11]

**SEL.26** Tasks added by other areas (SEL.1) do not take lesson or review places and are not
chosen by SEL.14 to SEL.18; each stays until its own area removes it. They count as already on the
menu when knock-outs are worked out (SEL.15, SEL.16), and they are listed before this area's
lessons and reviews, in the order they were added. [book p. 421; jm:the-math-academy-way-faq; gap: G-SEL.12]

## Gaps

**G-SEL.1** How many tasks the menu offers. The sources describe a menu of diverse tasks but give
no size. Default chosen: at most 3 lessons and at most 3 reviews from this area. Why: a small
choice keeps it a menu; 3 reviews matches the review stretch of SEL.18. (listed in decisions.md)

**G-SEL.2** The same-day depth limit. The sources say stacking several new topics on one path in
a day overloads working memory, that a limiter exists and is quick to cut in ("one a day"), and
that it should one day adapt to accuracy; no numbers. Default chosen: a topic is held back for 24
hours after any of its direct prerequisites was first learned by a lesson, fixed for every
learner. Why: the stated current behaviour; 24 hours puts a night of consolidation in between; no
adaptation rule is described. (listed in decisions.md)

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
exactly 25%. (listed in decisions.md)

**G-SEL.8** When offered tasks leave the menu. The sources say tasks usually stay and also that
reviews vanish after a lesson knocks them out. Default chosen: tasks stay while valid (SEL.22);
non-covering lessons step aside during a review stretch. Why: reconciles both answers with the one
rule that matters, never asking for redundant review. (listed in decisions.md)

**G-SEL.9** What is offered when nothing is due and no lesson is left. Default chosen: nothing.
Why: the sources serve early reviews only as a way to knock out due ones (or in a test-prep mode,
which is a setting); idle time costs nothing. (listed in decisions.md)

**G-SEL.10** Non-interference between similar topics. The sources say related material should be
spaced apart and tasks kept diverse, but give no similarity measure or separation time for the
engine. Default chosen: no similarity measure; spread comes from SEL.7 and SEL.17. Why: any
measure would be a new mechanism. (listed in decisions.md)

**G-SEL.11** Learner-set targets that pull selection towards chosen topics, course phases (review
period and final exam) and test-prep mode. Described in podcasts and the FAQ as features or plans.
Default chosen: none. Why: each is a learner or course setting, and the project has no settings;
the core method works without them. (listed in decisions.md)

**G-SEL.12** Where tasks from other areas sit on the menu and whether they cover due topics.
Sources: the dashboard shows lessons, reviews, quizzes and remedial tasks together; no order is
given. Default chosen: outside the places of SEL.4, counted as on the menu for knock-outs, listed
first in the order added (SEL.26). Why: those tasks have their own triggers, and an added review or
lesson on a topic already does that topic's work. (listed in decisions.md)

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
  offered as a remedial lesson); a foundation topic on the frontier is; while the automatic
  diagnostic is unfinished, no course topic is offered.
- SEL.6: a topic on the mastery floor is offered neither as a lesson nor as a review, though it is
  learned.
- SEL.7: A passed at time 10.0 is B's only prerequisite: at time 10.5 B is not a candidate; at
  time 11.0 it is. If A was placed out, B is a candidate at once.
- SEL.8: a topic learned in an earlier course of the same graph and due appears as a review
  candidate; so does a due topic of another graph, which no work in the enrolled graph knocks
  out; a topic with no schedule never does.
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
  the covering lessons are L1 then L3; L2 is not chosen as a covering lesson.
- SEL.15: due topic P knocked out by a lesson on the menu has no review on the menu.
- SEL.16: due topic O (memory 0.4, no prerequisites, no lesson knocks it out) and not-yet-due
  topic N (memory 0.7) with W(N, O) = 1: N's review knocks out O with gain 0.6 + 1 = 1.6, O's own
  review has gain 1, so the review offered is on N, not O. Given two
  reviews each knocking out one of two due topics, both are chosen, the larger gain first.
- SEL.17: with no due topics, a supplemental lesson with 5 descendants ranks below a core lesson
  with 0; a foundation lesson ranks below both; two core lessons with equal counts and gain are
  ordered by id.
- SEL.18: backlog present, 1 review finished since the last lesson, no covering lesson: the menu
  has reviews only; after 3 reviews: lessons appear; with no backlog, lessons fill the 3 places.
- SEL.19: review, review, quiz, remedial review gives a count of 3; a failed lesson attempt then
  resets it to 0, as does a finished returned or remedial lesson; a diagnostic leaves it unchanged;
  closing and reopening the app keeps the count.
- SEL.20: simulate a learner with a standing backlog who always takes a lesson when one is on the
  menu: over 40 tasks, at least 10 are lessons.
- SEL.21: a due topic in the backlog with no lesson able to knock it out appears as a review in
  the next menu with a free review place.
- SEL.22: a menu with lessons L1, L2 and review R; the learner finishes L1, which knocks out R's
  topic: R is withdrawn, L2 is kept in its place, and a new lesson fills the free place.
- SEL.23: course finished, nothing due: the menu from this area is empty.
- SEL.24: two frontier topics with the same prerequisites and similar content are offered
  together when the ranking puts both in the top 3; nothing else separates them.
- SEL.25: the menu is the same for two learners with identical results and task times, whatever
  the time each spent per question.
- SEL.26: given a remedial review on P added by remediation and 3 other backlog topics, then the menu
  holds the remedial review first and still up to 3 reviews from this area, none of them on P.
