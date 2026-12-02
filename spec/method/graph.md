# Graph

**Status:** complete

The knowledge graph: topics, the knowledge points inside each topic's lesson, prerequisite links,
key prerequisite links and encompassing weights, plus the course-level structures built on them
(courses, course sequences and promotion, modules, foundations, holistic mode, mastery floors,
core topics). How credit moves along the
encompassing weights is in `fire.md` and `repetition.md`; how a lesson is passed is in
`lessons.md`; remediation, placement and learning speed use the graph as defined here.

Every term is defined once, in `glossary.md`.

## Statements

### Topics, courses and the graph

**GRAPH.1** The graph is a set of topics joined by typed links between them; the prerequisite
link is one type and the encompassing weight is another. The two are stored separately and
neither is derived from the other. [book p. 69; book p. 78; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures]

**GRAPH.2** A course is a set of topics drawn from the one graph. Courses may share topics. A
learner's state is held per topic, so a topic learned while taking one course counts as learned
in every other course that contains it. Courses of different graphs share no topics and so no
state (REP.7). [book pp. 72–73; book p. 471; book p. 474]

**GRAPH.3** A learner's knowledge profile is one state per topic of the graph. The method keeps no
state per combination of topics (no enumeration of knowledge states). [book p. 474; book pp. 502–503]

**GRAPH.4** Each topic has exactly one lesson, and the lesson is a sequence of knowledge points.
[book p. 74; jm:how-math-academy-creates-its-knowledge-graph]

**GRAPH.5** The knowledge points of a lesson have a fixed order: the first covers the plainest
case and each later one adds a harder variation, the last possibly combining the earlier ones.
A learner works through them in that order (the rule for moving on is in `lessons.md`).
[book p. 74; book p. 219; jm:math-academy-podcast-4-part-2]

**GRAPH.6** A lesson normally has 3 or 4 knowledge points; 2 and 5 occur at the extremes. The
count is authored and not enforced by the engine: any lesson with at least one knowledge point is
accepted. [book p. 165; jm:how-math-academy-creates-its-knowledge-graph; jm:the-most-important-thing-to-understand-about-building-educational-knowledge-graphs; jm:math-academy-podcast-4-part-2; gap: G-GRAPH.6]

**GRAPH.7** Each knowledge point holds one worked example and a bank of practice questions
similar to it. The bank size and how many questions are served belong to `lessons.md`.
[book p. 74; book p. 165; jm:the-math-academy-way-faq]

### Direct prerequisites and readiness

**GRAPH.8** A direct prerequisite link joins two topics as a whole (not knowledge points): topic A
is a direct prerequisite of topic B. [book pp. 69–70; jm:math-academy-podcast-4-part-2]

**GRAPH.9** The direct prerequisite links form a directed acyclic graph: no topic is its own
ancestor. A graph containing a cycle is invalid (GRAPH.30). [jm:math-academy-podcast-4-part-2]

**GRAPH.10** A topic is ready for a learner when every one of its direct prerequisites is learned
(all, not any). A topic with no direct prerequisites is always ready. [book pp. 69–70; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; jm:math-academy-podcast-4-part-1; gap: G-GRAPH.8]

**GRAPH.11** The knowledge frontier of a learner is the set of topics that are not learned and are
ready. A new lesson is only ever started on a frontier topic, so learning a topic can immediately
add its post-requisites to the frontier. [book p. 79; book p. 243; book p. 474; jm:why-knowledge-graphs-are-so-powerful]

**GRAPH.12** For graph purposes a topic is learned when its lesson was passed, when a diagnostic
placed or conditionally placed it (PLACE.21, PLACE.23), or when it is on the mastery floor of the
course being taken. A topic stops being learned only when it loses credit (PLACE.29, REM.16) or a refresher or clean slate takes it (PLACE.37, PLACE.38). [book p. 75; book p. 375; book p. 470; gap: G-GRAPH.8]

**GRAPH.13** Distance is defined only between a topic and one of its ancestors: it is the smallest
number of direct prerequisite links on a chain that runs from the ancestor down to the other topic,
every link taken in its own direction (prerequisite to post-requisite). It does not depend on which
of the two is named first. Two topics of which neither is an ancestor of the other (siblings,
cousins, topics in separate parts of the graph) have no distance, even when an undirected route
joins them, and a route that goes down and back up never counts. Key prerequisite links and
encompassing weights do not shorten it. [book p. 376; gap: G-GRAPH.7]

**GRAPH.14** Authors aim for at most 3 to 4 direct prerequisites per topic, because a learner can
hold only about four chunks in working memory; a topic needing many more is split or reorganised.
This is authoring guidance: the engine accepts a topic with any number of direct prerequisites.
[jm:the-most-important-thing-to-understand-about-building-educational-knowledge-graphs; jm:math-academy-podcast-4-part-1; jm:math-academy-podcast-4-part-2; gap: G-GRAPH.6]

### Key prerequisites

**GRAPH.15** Each knowledge point carries its own list of key prerequisites: topics whose
knowledge that knowledge point uses most directly. The link goes from a knowledge point to a
topic. [book p. 75; book p. 301; book p. 474]

**GRAPH.16** A knowledge point of a topic that has at least one direct prerequisite lists one or
more key prerequisites. A knowledge point of a topic with no direct prerequisites may list none.
Format-1 packs: CONT.39. [book p. 75; jm:how-math-academy-creates-its-knowledge-graph; gap: G-GRAPH.2]

**GRAPH.17** A key prerequisite may be a direct prerequisite of the knowledge point's topic or an
ancestor several links further back; it must be one or the other. A key prerequisite that is
neither makes the graph invalid. [book pp. 300–301; jm:the-most-important-thing-to-understand-about-building-educational-knowledge-graphs; jm:math-academy-podcast-4-part-2; gap: G-GRAPH.1]

**GRAPH.18** Key prerequisites do not add any readiness condition beyond GRAPH.10: readiness is
decided by direct prerequisites alone. [book pp. 69–70; gap: G-GRAPH.1]

**GRAPH.19** The key prerequisites of a topic are the union of the key prerequisites of its
knowledge points. [book p. 368; gap: G-GRAPH.3]

**GRAPH.20** Key prerequisites are the targets of remediation: when a learner is stuck at a
knowledge point (the trigger is in `remediation.md`), the review work goes to that knowledge
point's key prerequisites, not to the whole topic's. [book p. 76; book p. 300; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures; jm:the-math-academy-way-faq]

**GRAPH.21** Authors aim for at most 3 to 4 key prerequisites per knowledge point. As with
GRAPH.14 the engine does not enforce it. [jm:the-most-important-thing-to-understand-about-building-educational-knowledge-graphs; gap: G-GRAPH.6]

### Encompassings

**GRAPH.22** An encompassing weight w on the ordered pair (A, B) states that, on average, solving a
problem of the advanced topic A exercises the fraction w of the simpler topic B. w lies in
[0, 1]; w = 1 is a full encompassing and 0 < w < 1 a partial one. [book p. 366; jm:how-math-academy-creates-its-knowledge-graph; gap: G-GRAPH.3]

**GRAPH.23** There is at most one explicit weight per ordered topic pair. A pair with no explicit
weight has weight 0, except where repetition flow derives a value through intermediate topics
(FIRE.6); an explicit weight always takes precedence over a derived one. [book pp. 367–368; gap: G-GRAPH.3]

**GRAPH.24** Explicit weights are normally set on direct and key prerequisite pairs (the advanced
topic and its direct or key prerequisite), so their number grows linearly with the number of
topics. [book p. 368]

**GRAPH.25** A direct or key prerequisite pair may carry weight 0: the advanced topic needs
familiarity with the idea of the simpler one but gives no practice of it. Such a pair is still a
prerequisite for readiness and still a remediation target. [book p. 368; jm:the-math-academy-way-faq]

**GRAPH.26** Being a prerequisite does not imply being encompassed: a prerequisite pair with no
explicit weight passes no credit. [book p. 78; jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures]

**GRAPH.27** An explicit weight may join topics that are not ancestor and descendant. The case the
sources give is equivalent topics: the same skills taught at two levels in different courses,
where the simpler one is not a prerequisite of the advanced one; a full weight from the advanced
to the simpler lets completing the advanced one credit the simpler one. [book pp. 368–369; book p. 472]

**GRAPH.28** Along an encompassing (A, B), repetition credit for success on A flows to B (towards
simpler topics), and a penalty for failure on B flows to A (towards advanced topics). Both pass
through several layers; the amounts and the path rule are in `fire.md`. [book pp. 364–365; book p. 367]

**GRAPH.29** Explicit weights must not form a cycle, no topic has a weight on itself, and the
simpler topic of a weight must not be a descendant of the advanced topic. [gap: G-GRAPH.4]

### Validity

**GRAPH.30** A graph is invalid when any of these holds: the direct prerequisite links have a
cycle (GRAPH.9); a key prerequisite breaks GRAPH.16 or GRAPH.17; a weight breaks GRAPH.22 or
GRAPH.29; a core topic has a supplemental ancestor (GRAPH.35); next-course links break GRAPH.37;
or a course has a hole (GRAPH.31). An invalid graph is rejected as a whole with every
violation listed; the engine does not run on it. [jm:math-academy-podcast-4-part-2; gap: G-GRAPH.5]

**GRAPH.31** A course has a hole when it contains topics X and Y, Y is a descendant of X, and some
topic on a direct prerequisite path from X to Y is not in the course. [jm:math-academy-podcast-4-part-2]

### Course structures

**GRAPH.32** Modules partition the topics of the graph: each topic belongs to exactly one module,
whether it is in a course or not. The author places every topic of a course in a named module; a
topic outside the course (a foundation, say) may be placed in one too, and a topic placed in none
is a module on its own, with no module mates. A leaf topic of a module is a topic of that module
that is not a direct prerequisite of any other topic in the same module, so a module on its own is
its own single leaf topic. A module is known by its name across the whole graph, not per course:
every topic of the graph that names the same module belongs to that one module, whichever courses
contain those topics or none, and a topic shared by several courses still has its one module.
[book p. 371; book p. 376; gap: G-GRAPH.11]

**GRAPH.33** A course may name a mastery floor: topics outside the course that every learner taking
the course is treated as having fully learned, with no further practice or review ever scheduled
for them while taking that course. Every ancestor of a floor topic is on the floor too. A floor
topic that already has a schedule from an earlier course keeps it, but while this course is taken
it is neither reviewed nor quizzed (SEL.6, QUIZ.10). The floor belongs to the course, not to the
learner's profile, so it still holds after a clean slate has wiped any schedule a floor topic had
(PLACE.38). [book p. 369; book p. 475; jm:the-math-academy-way-faq; gap: G-GRAPH.9]

**GRAPH.34** The foundations of a course are the ancestors of its topics that are outside the course
and not on its mastery floor. The diagnostic assesses them alongside the course's own topics.
[book p. 79; book p. 472; book p. 304; gap: G-GRAPH.10]

**GRAPH.35** Each topic of the graph is either core or supplemental. The mark belongs to the topic,
so it is the same in every course that contains the topic. Every ancestor of a core topic is core
too, wherever that ancestor lies: in the course, among its foundations, on its floor or in another
course. Core topics are ordered first; no topic is dropped for being supplemental (the ordering is
SEL.17, whose first tier is this flag). [book pp. 391–392; book p. 470; gap: G-GRAPH.12]

### Changing the graph

**GRAPH.36** When a new version of the graph is loaded, a learner's per-topic state carries over by
topic identity; a topic new to the graph starts with no state, and the state of a topic that no
longer exists is ignored. Profile inferences that rested on the old structure may then be
refreshed by a small supplemental diagnostic (`placement.md`). [book p. 479; jm:the-math-academy-way-faq; jm:math-academy-podcast-4-part-2; gap: G-GRAPH.13]

### Course sequences, holistic mode and core balance

**GRAPH.37** Courses of one graph may form a sequence: a course may name one next course, another
course of the same graph that a learner goes on to after this one. A course's instruction phase
is done for a learner when every one of its topics is learned (GRAPH.12) and every required
multistep it holds is passed (CONT.49); this is judged on those alone, never on progress (XP.27),
which with the final exam on stays short of the whole course until a final is passed. The course is complete when its instruction phase is done and, if it ends in a final exam
for the learner (SEL.31), a final of it has been passed (QUIZ.46); a passed final stays passed, so
an instruction phase done again later (after a topic lost its credit) completes the course with no
new final. With the final exam off, complete and instruction phase done are the same. When the enrolled course becomes complete and names a next course, the
learner is promoted: the next course becomes the enrolled course at once, and if it is complete
too, promotion goes on along the sequence. Choosing a course (GRAPH.38) that is already complete
and names a next course promotes the learner in the same way, at once. A learner who wants to stay
in a finished course, to keep it fresh, does so with test-prep mode, which they may switch on for
that course before or as they choose it (SEL.29). Promotion keeps the whole profile: topics of the
finished course stay learned and keep their schedules (REP.7), and the next course's topics that
were learned before count as learned in it (GRAPH.2), so the learner starts it past them, with no
placement test (PLACE.5). A complete course that names no
next course stays the enrolled course. While the learner has test-prep mode on for the enrolled
course (SEL.29) no promotion happens, and during a review period (SEL.31) the course is not yet
complete, so none happens then either. Next-course links must not
form a cycle and must name a course of the same graph. [book pp. 72–73; book p. 409; book p. 451; jm:the-math-academy-way-faq; jm:math-academy-podcast-4-part-1; jm:math-academy-podcast-6-part-3; gap: G-GRAPH.14]

**GRAPH.38** A course may be marked as reached only by promotion: a learner cannot enrol in it
directly, only by completing a course whose next course it is (GRAPH.37). The case the sources give
is a test-prep course open only to learners who finished the fundamentals course before it. Any
other course of the graph can be chosen by the learner at any time, which switches the enrolled
course (REP.7). [jm:math-academy-podcast-4-part-1; gap: G-GRAPH.14]

**GRAPH.39** The lower courses of a course are the courses that lead to it through next-course
links, over any number of links: the course whose next course it is, the one before that, and so
on. [book p. 457; jm:the-math-academy-way-faq; gap: G-GRAPH.15]

**GRAPH.40** Holistic mode widens a course to cover the learner's gaps in lower-course material that
the course itself does not need. Its holistic topics are every topic of its lower courses (GRAPH.39)
and every ancestor of one, less the course's own topics, its foundations (GRAPH.34) and its mastery
floor (GRAPH.33). While holistic mode is on, the holistic topics count as foundations of the course
wherever foundations are used: they are in the diagnostic's scope (PLACE.4), they can be lesson
candidates (SEL.5), and they rank in the foundation tier (SEL.17). A course allows holistic mode
unless its author marks it as not allowing it, as university-level courses are marked, or it has no
holistic topics (no lower course, or lower courses that add nothing beyond the course, its
foundations and floor): there the mode would change nothing, so it is not offered. Where it is
allowed, the mode is off until the learner switches it on, and the learner may switch it on or off
at any time. Switching it on widens the scope as a new graph version does, so PLACE.31 decides
whether a supplemental diagnostic is needed. Switching it off takes the holistic topics out of the
scope again; what was learned there stays learned and scheduled (REP.7), and nothing more is taught
there. [book p. 457; jm:the-math-academy-way-faq; gap: G-GRAPH.15]

**GRAPH.41** Each course holds some of both kinds of topic: its core topics (GRAPH.35) are neither
all of its topics nor none of them. How many of each is for the author. A course of two or more
topics whose topics are all core, or all supplemental, is still accepted, with a warning naming the
course. [book pp. 391–392; gap: G-GRAPH.16]

## Gaps

**G-GRAPH.1** Whether a key prerequisite must lie behind the topic in the prerequisite graph, and
whether it gates readiness. Default chosen: it must be a direct prerequisite or an ancestor, and it
adds no readiness condition. Why: every example in the sources lies some steps back along the
prerequisite chain; requiring it keeps readiness on direct links alone (as the book's arrows
describe) while guaranteeing a key prerequisite was learned before the lesson starts. The sources
place key prerequisites several steps back along the hierarchy, up to three or four links away, and
describe none elsewhere; the book's ancestors by direct or key prerequisite paths are then the same
set as by direct links alone, so no sourced ancestor is lost.

**G-GRAPH.2** Key prerequisites for a topic with no prerequisites. Default chosen: none required.
Why: such a topic has no earlier topic to point to; requiring one would force a false link. No
source example has one.

**G-GRAPH.3** Whether encompassing weights sit on knowledge-point links (one post) or on topic pairs
(the book). Default chosen: one weight per ordered topic pair, in [0, 1], unset means 0; the topic's
key prerequisites are the union over its knowledge points. Why: repetition state is per topic, the
book describes topic-pair edges, and per-point weights would need a combining rule no source gives;
the range follows from the weight being a fraction. The one post that hangs weights on
knowledge-point links still defines each weight over the topic pair, as the share of the
prerequisite topic that a problem of the post-requisite topic exercises, so one value per pair keeps
its meaning.

**G-GRAPH.4** Rules on encompassing weights beyond their range. Default chosen: no self weight,
no cycle among weights, and the simpler topic is never a descendant of the advanced one. Why:
credit flows to simpler topics and penalties to advanced ones; a cycle or a reversed pair would
send a topic's own credit back to itself. The sources draw every weight from an
advanced topic to a simpler one, which these rules only restate.

**G-GRAPH.5** What the engine does with an invalid graph (the sources name cycles and course holes,
mention a few other unnamed checks, and an undescribed self-healing). Default chosen: reject the
whole graph and list every violation. Why: simplest safe choice; the method itself validates each
change before it goes live. The self-healing the sources mention is not described, so
nothing of it can be built. The checks of GRAPH.30 include the core-mark and next-course rules of
GRAPH.35 and GRAPH.37.

**G-GRAPH.6** Whether the per-lesson knowledge point count and the 3 to 4 limits on direct and key
prerequisites are enforced. Default chosen: not enforced; they are authoring guidance. Why: the
sources present them as design heuristics with known exceptions. Every source gives
these numbers as an author's comfort limits with named exceptions, never as a rule the system
applies.

**G-GRAPH.7** Whether distance counts key prerequisite links, and whether it follows link
direction. Default chosen: shortest chain of direct prerequisite links, followed in their own
direction, between a topic and its ancestor; no distance between other pairs. Why: the book counts
prerequisite edges, and key prerequisites always lie on such chains (G-GRAPH.1); its one use of
distance measures how far an ancestor or a descendant of a topic lies from it, which only needs
directed chains, and an undirected measure would be a second notion the sources never use.

**G-GRAPH.8** What counts as learned for readiness. Default chosen: passed, placed or conditionally
placed (PLACE.21) or on the mastery floor; a topic with no prerequisites is always ready. Why:
conditional completion is described as completion that can later be undone, and floor topics are
treated as mastered. A podcast lets a topic open when its prerequisites are mastered or at least
proficient, which conditional credit is.

**G-GRAPH.9** How the mastery floor is chosen (the sources give two criteria and "a few courses
back", no number). Default chosen: authored per course as a list of topics, extended to all their
ancestors. Why: no computable rule is given; anything below a floor topic is further back still. The
later FAQ only adds "a few courses back" with no number, and its plan to remove the floor is not yet
done.

**G-GRAPH.10** The exact set of a course's foundations. Default chosen: ancestors of course topics
outside the course, minus the floor. Why: matches the book's description of lower-grade
prerequisites, cut where the floor says no assessment is needed. Holistic mode (GRAPH.40)
adds the lower-course topics the course does not need.

**G-GRAPH.11** What a module is, what a leaf topic is, and whether topics outside a course have
modules. Default chosen: modules are an authored partition of the graph's topics, required for a
course's topics and optional elsewhere, a topic with none being a module on its own; a leaf topic
is one with no post-requisite inside its module. Why: the sources use both terms without defining
them; they compress a course together with its foundations for the diagnostic and spread leaf
credit within modules there, and foundations come from lower courses that have modules of their
own. A missing module on an outside topic gives it no module mates, which spreads no credit and
borrows no speed, the cautious reading. Module names are graph-wide, because the learner's state
is held per topic of the graph (GRAPH.2) and each topic has exactly one module; scoping names per
course would give a shared topic one module per course, which the partition rules out.

**G-GRAPH.12** How core topics are found (the sources keep the algorithm private). Default chosen:
an authored mark on each topic of the graph, a topic not marked supplemental being core, closed
under all its ancestors in or out of the course (GRAPH.35); the balance is GRAPH.41. Why: the book
states both conditions over the knowledge graph and all of a core topic's ancestors; with the
algorithm private, an authored mark held to those two conditions is the nearest buildable form.
Selection uses it as its first ranking tier (SEL.17).

**G-GRAPH.13** How learner state survives a change to the graph (the sources only say topics are
swapped in live and supplemental diagnostics exist). Default chosen: carry state by topic identity,
nothing for new topics, ignore removed ones. Why: simplest rule that loses no valid state; a split
topic shows up as new topics that the learner meets again. The supplemental diagnostic
the sources name for this is PLACE.31.

**G-GRAPH.14** Course sequences and promotion. Sources: a learner who completes a course moves on
to the next one and is promoted to it unless test-prep mode is on; some courses can be reached only
by promotion; the book shows courses in an ordered course graph. Not given: how the next course is
named, what complete means, or what a complete course with no next course does. Default chosen:
each course may name one next course of the same graph; complete means every course topic learned;
promotion is immediate and runs on while the next course is complete as well; with no next course
the learner stays; a course may be marked promotion-only; next-course links form no cycle. Why:
every passage speaks of a single next course; all topics learned is the one completion measure the
method keeps (XP.27); a cycle would put a course below itself (GRAPH.39). Q49: choosing a course
that is already complete promotes as completing it does, and staying is by test-prep mode: the
sources make test-prep mode the way a learner keeps working in a finished course rather than
moving on to the next (book p. 451), so promotion is what a complete course does unless that mode
is on. Q54: promotion brings no placement test; the part of the next course the learner has
placed out of is the topics shared with what they already learned (GRAPH.2), which the source's
test-prep example expects to be most of it (podcast 4-1). Q76: for a course with the final exam
on, learning every topic finishes only the instruction phase, and the course is complete once a
final is passed; the source says the old 100% now marks the end of the instruction phase, one of
several grades of finishing a course (podcast 6-3). A passed final is not asked for again when a
lost topic is relearned: the sources give one final per course, after its review period.

**G-GRAPH.15** Holistic mode. Sources: in it a learner also closes gaps in earlier-grade material
their current course does not rest on; university courses switch it off, and the sources' tutor
example has the learner ask for it, with an assessment of the lower material first. Not given: which
courses are lower, who switches it on, its default, or how the added topics are taught. Default
chosen: lower courses are those leading to the course by next-course links (GRAPH.39); the added
topics are treated exactly as foundations; allowed unless the course is marked otherwise, off until
the learner switches it on; switching on runs PLACE.31's check. Why: the sources call the
alternative the natural course of things and frame holistic filling as a request; the foundations
already hold missing lower-grade knowledge a course rests on, so reusing them adds no mechanism; the
floor stays out because its topics count as mastered for anyone in the course. Q51: a course with no
holistic topics does not offer the mode: the sources define it only by the lower-grade gaps it
fills, so where there are none it has nothing to do.

**G-GRAPH.16** How the balance of core and supplemental topics is held. Sources: each standard
course must have some of both, the book naming all-core and all-supplemental as the cases to avoid,
with the balance varying by course and some courses mostly core. Not given: any amount, or which
courses are standard. Default chosen: a warning when a course of two or more topics is all core or
all supplemental; no amount checked. Why: those two extremes are the only checkable part of the
condition, and a warning flags them without refusing a course the sources might not count as
standard.

## Tests

- GRAPH.1: given a graph where A is a direct prerequisite of B and no weight is set, when the
  weight of (B, A) is read, then it is 0 (prerequisite link and weight are independent).
- GRAPH.2: given courses C1 = {A, B} and C2 = {B, D} and a learner who passed B in C1, when the
  learner takes C2, then B is learned there. Given C3 = {B'} in a different graph, passing B in C1
  leaves B' not learned.
- GRAPH.3: given a graph of n topics, when a new learner's profile is created, then it has exactly
  n entries, one per topic.
- GRAPH.4: given a topic, when its lesson is loaded, then there is exactly one lesson with an
  ordered list of knowledge points.
- GRAPH.5: given a lesson with KPs 1, 2, 3, when a learner starts it, then KP 1 is served first,
  and KP 3 is never served before KP 2.
- GRAPH.6: given lessons with 1, 2 and 6 knowledge points, when the graph is loaded, then all are
  accepted; a lesson with 0 knowledge points is rejected.
- GRAPH.7: given a KP, when it is loaded, then it has one worked example and at least one question.
- GRAPH.8: given a graph file, when loaded, then every direct prerequisite link names two topics;
  a link that names a knowledge point as either end is rejected.
- GRAPH.9: given links A→B, B→C, C→A, when loaded, then the graph is rejected naming the cycle.
- GRAPH.10: given A and B both direct prerequisites of C and only A learned, then C is not ready;
  after B is learned C is ready; a topic with no prerequisites is ready for a new learner.
- GRAPH.11: given A→B and a learner who just passed A, then B is on the frontier and A is not; no
  new lesson is started on a topic off the frontier.
- GRAPH.12: given A→B with A conditionally placed, then B is ready; given A on the
  course's floor, then B is ready.
- GRAPH.13: given A→B→C→D and a key prerequisite link from a KP of D to A, then distance(A, D) = 3.
- GRAPH.13: given A→B→C→D, then distance(D, A) = distance(A, D) = 3.
- GRAPH.13: given A→B and A→C, then B and C have no distance (neither is an ancestor of the other),
  while distance(A, B) = 1.
- GRAPH.13: given A→B→C→D→T and also A→Z and T→Z, then distance(A, T) = 4 (the route A, Z, T goes
  down and back up and does not count).
- GRAPH.14: given a topic with 7 direct prerequisites, when loaded, then it is accepted.
- GRAPH.15: given KP 1 of T keyed to A and KP 2 keyed to B, when KP 2 is inspected, then its key
  prerequisites are {B} only.
- GRAPH.16: given T with a direct prerequisite and a KP with no key prerequisite, then the graph is
  rejected; given a topic with no prerequisites and KPs with no key prerequisites, it is accepted;
  the first case in a format-1 pack is accepted with a warning (CONT.39).
- GRAPH.17: given A→B→C and a KP of C keyed to A, then accepted; keyed to an unrelated topic Z,
  then rejected.
- GRAPH.18: given A→B→C, a KP of C keyed to A, and a learner with B learned but A reset to not
  learned, then C is still ready.
- GRAPH.19: given KP 1 of T keyed to {A}, KP 2 keyed to {A, B}, then T's key prerequisites are
  {A, B}.
- GRAPH.20: given KP 1 keyed to A and KP 2 keyed to B, when the learner is stuck at KP 2, then the
  remediation targets B and not A.
- GRAPH.21: given a KP with 6 key prerequisites (all valid ancestors), when loaded, then accepted.
- GRAPH.22: given weights 1, 0.4 and 0 on three pairs, then they are full, partial and none; a
  weight of 1.2 or -0.1 is rejected.
- GRAPH.23: given two explicit weights for the same ordered pair, then rejected; given no weight for
  a pair with no path between them, then the weight read is 0.
- GRAPH.24: given an authored graph, when weights are counted, then the engine accepts them on
  direct and key prerequisite pairs without any extra condition.
- GRAPH.25: given A→B with weight (B, A) = 0, then B is not ready until A is learned, a KP of B can
  name A as key prerequisite, and success on B gives A no credit.
- GRAPH.26: given A→B with no weight, when B is passed, then A receives no repetition credit.
- GRAPH.27: given topics S (lower course) and S' (higher course), not related by prerequisites,
  with weight (S', S) = 1, when S' is completed, then S receives credit.
- GRAPH.28: given weight (A, B) = 1, when A is passed then B gains credit; when B is failed then A
  is penalised; neither happens with weight 0.
- GRAPH.29: given weights (A, B) and (B, A), then rejected; given A→B and a weight (A, B) (simpler
  topic B is a descendant of A), then rejected; given weight (A, A), then rejected.
- GRAPH.30: given a graph with a cycle and a course hole, when loaded, then it is rejected and
  both violations are listed.
- GRAPH.31: given A→M→B and course {A, B}, then the course has a hole at M; course {A, M, B} has
  none.
- GRAPH.32: given module {A, B, C} with A→B and A→C, then B and C are leaf topics and A is not.
- GRAPH.32: given course {C} in module M and outside topics F→C with F in module N = {F, G} and E→F
  with no module, then F and G are the leaf topics of N, E is a module on its own and its only leaf,
  and E has no module mates.
- GRAPH.32: given courses X = {A, B} and Y = {B, C} of one graph with A and C naming module M and B
  naming module N, then A and C are module mates (the same M, though in different courses) and B has
  one module, N, in both courses.
- GRAPH.33: given floor {F} and E→F with E outside the course, then E and F are learned for every
  learner of the course and no review is ever scheduled for either; after a clean slate on the
  course's graph both are still learned, with no schedule.
- GRAPH.34: given course {C}, outside topics E→F→C, floor {E}, then the foundations are {F}.
- GRAPH.35: given A→B in a course, B core and A marked supplemental, then the graph is rejected;
  an unmarked topic is core.
- GRAPH.35: given course {B} with foundation F→B, B core and F marked supplemental, then the graph is
  rejected; with F unmarked it is accepted and F is core.
- GRAPH.36: given a learner who learned A and B, and a new graph version that keeps A, removes B
  and adds N, then A is still learned, B's state is ignored, and N has no state.
- GRAPH.37: given courses X = {A} and Y = {B} of one graph, X naming Y as next, and a learner
  enrolled in X, when A becomes learned, then the enrolled course is Y and A keeps its schedule.
- GRAPH.37: given X = {A} and Y = {A, B}, X naming Y, when A becomes learned in X, then the
  enrolled course is Y, A is learned in Y, B is the next lesson offered, and no diagnostic starts.
- GRAPH.37: given X → Y → Z by next-course links and a learner in X who already learned every topic
  of Y, when X becomes complete, then the enrolled course is Z.
- GRAPH.37: given X naming no next course, when X becomes complete, then X stays enrolled; given X
  naming Y and test-prep mode on for X, when X becomes complete, then X stays enrolled.
- GRAPH.37: given X naming Y, a learner enrolled in Y who already completed X, when they choose X,
  then the enrolled course is Y again at once; given the same with test-prep mode switched on for X
  first, then X stays enrolled.
- GRAPH.37: given X naming Y with the final exam on for X, when every topic of X is learned, then
  X's instruction phase is done but X is not complete and stays enrolled; when its final is passed,
  X is complete and the enrolled course is Y. Given X naming no next course whose final was passed,
  when a topic of X loses its credit and is relearned, then X is complete again with no review
  period or final. Given X with the final exam on, every topic learned and progress at 97%, then
  X's instruction phase is done.
- GRAPH.37: given X naming Y and Y naming X, then the graph is rejected; X naming a course of another
  graph is rejected.
- GRAPH.38: given Y marked promotion-only and X naming Y, then a learner cannot enrol in Y directly,
  and a learner who completes X is enrolled in Y.
- GRAPH.39: given W → X → Y by next-course links, then the lower courses of Y are {W, X}, and W has
  none.
- GRAPH.40: given lower course X = {L, M} with L→M, course Y = {C} with M→C, holistic mode on for Y,
  and a topic N of X with no link to C, then N is a holistic topic, L and M are not (they are
  foundations of Y), and N can be a lesson candidate once ready; with the mode off it never is.
- GRAPH.40: given X = {N} lower than Y and N on Y's mastery floor, then N is not a holistic topic.
- GRAPH.40: given Y marked as not allowing holistic mode, or Y with no lower course, or Y whose only
  lower course X holds only topics that are Y's own or its foundations, then the mode is not offered
  and cannot be switched on; given
  a learner who learned holistic topic N and then switches the mode off, then N stays learned and
  keeps its schedule, and no lesson is offered on other holistic topics.
- GRAPH.40: given a learner with a finished diagnostic on Y, when holistic mode is switched on, then
  PLACE.31 runs with the widened scope.
- GRAPH.41: given a course of three topics all core, then it loads with a warning naming the course;
  with one supplemental topic, no warning; a course of one topic gets no warning.
