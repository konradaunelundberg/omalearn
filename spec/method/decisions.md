# Decisions on gaps

Every place the sources leave open, the choice made, and why. The owner reads this file; a
choice can be overturned here and the spec follows.

| Gap | Choice | Why | Date |
|---|---|---|---|
| G-LES.1 | 2 correct answers in a KP pass it, consecutive or not | only numeric source says "two correct in a span of five", no streak | 2026-12-01 |
| G-LES.2 | A KP fails at its 4th wrong answer (as soon as 2 of 5 is impossible) | same outcome as asking a 5th question; saves learner time | 2026-12-01 |
| G-LES.3 | One fixed rule (2 correct, at most 5 questions) for every KP, topic and learner | sources give one range for all; no variation described | 2026-12-01 |
| G-LES.4 | Answer time plays no part in passing or failing a lesson | sources tie timing only to XP penalties and quizzes | 2026-12-01 |
| G-LES.5 | No repeated question within an attempt; re-attempts prefer questions not yet asked, reusing only when the bank runs out | simplest rule matching "change up the questions" on re-attempt | 2026-12-01 |
| G-LES.6 | A failed attempt gives its topic no credit | sources treat the lesson as a pass/fail gate to baseline mastery | 2026-12-01 |
| G-LES.7 | An unfinished attempt is kept and resumes where it stopped | sources silent; neither fails the learner nor discards correct answers | 2026-12-01 |
| G-LES.8 | A re-attempt always restarts at KP 1 with counts reset | follows the book's worked example of a re-attempt | 2026-12-01 |
| G-GRAPH.1 | A key prerequisite must be a direct prerequisite or an ancestor of its topic; it adds no readiness condition | All source examples lie back along the prerequisite chain; readiness stays on direct links | 2026-12-01 |
| G-GRAPH.2 | Knowledge points of a topic with no prerequisites need no key prerequisite | There is no earlier topic to point to | 2026-12-01 |
| G-GRAPH.3 | One encompassing weight per ordered topic pair, in [0, 1], unset = 0; topic key prerequisites = union over its knowledge points | Repetition state is per topic; no source gives a rule to combine per-knowledge-point weights | 2026-12-01 |
| G-GRAPH.4 | Weights: no self weight, no cycle, simpler topic never a descendant of the advanced one | A cycle or reversed pair would send a topic's credit back to itself | 2026-12-01 |
| G-GRAPH.5 | An invalid graph (cycle, bad key prerequisite, bad weight, course hole) is rejected whole, listing every violation | Simplest safe choice; the method validates each change before it goes live | 2026-12-01 |
| G-GRAPH.6 | Knowledge-point count and the 3-4 direct / key prerequisite limits are authoring guidance, not enforced | Sources give them as heuristics with exceptions | 2026-12-01 |
| G-GRAPH.7 | Distance = fewest direct prerequisite links | The book counts prerequisite edges; key prerequisites lie on such paths | 2026-12-01 |
| G-GRAPH.8 | Learned for readiness = passed, placed out (fully or conditionally) or on the mastery floor; no-prerequisite topics always ready | Conditional completion counts as completion until undone; floor topics are treated as mastered | 2026-12-01 |
| G-GRAPH.9 | Mastery floor authored per course as a topic list, extended to all ancestors | Sources give criteria but no computable rule or number of courses | 2026-12-01 |
| G-GRAPH.10 | Foundations = ancestors of course topics outside the course, minus the floor | Plain reading of the book's lower-grade prerequisites cut at the floor | 2026-12-01 |
| G-GRAPH.11 | Modules = authored partition of a course; leaf topic = no post-requisite inside its module | Terms used but undefined in the sources | 2026-12-01 |
| G-GRAPH.12 | Core/supplemental is an authored flag (default core), validated closed under ancestors within the course | The selection algorithm is private; closure under ancestors is the one stated property | 2026-12-01 |
| G-GRAPH.13 | On a graph change, learner state carries over by topic id; new topics start empty; removed topics ignored | Sources give no mapping rule; this loses no valid state | 2026-12-01 |
| G-REP.1 | The first passed lesson is the topic's first repetition event, applied to reps 0, memory 0; a failed lesson creates no schedule | Reuses the one update rule; gives the lesson-quality and speed effect on the first interval that the sources describe | 2026-12-01 |
| G-REP.2 | Interval anchors 1, 7, 14, 30, 60 days at reps 1 to 5, doubling after; 1 day at reps 1 or below; geometric interpolation between | The only concrete ladder in the sources; expands; reaches a year by reps 8; handles fractional reps | 2026-12-01 |
| G-REP.3 | Memory decays (half-life = interval) from the last event to now, then the credit is added, clamped to 0..1 | Days are defined from the previous repetition; a ceiling of 1 makes the due moment one interval after a full repetition | 2026-12-01 |
| G-REP.4 | A topic is due when current memory is at or below 0.5 | Exactly one interval after a full repetition under half-life decay | 2026-12-01 |
| G-REP.5 | Event quality q = fraction correct; time taken and reference use are not inputs | Accuracy is the signal the sources describe as current; the 2025 timing/reference signals are a stated plan only | 2026-12-01 |
| G-REP.6 | Raw credit +q on a pass, -(1-q) on a fail | Sources give only the direction; linear, bounded by 1, a perfect pass is one repetition | 2026-12-01 |
| G-REP.7 | Early passes scale by min(1, (1-m)/0.5); fails are never discounted | Full credit exactly when due, none right after a repetition; an early fail is evidence of weak memory and should count in full | 2026-12-01 |
| G-REP.8 | decay = max(1, days since last event / interval), applied to fails only | The plain overdue ratio; 1 when on time, large after long breaks (summer slide) | 2026-12-01 |
| G-REP.9 | No re-teach trigger in the repetition model; overdue fails drive reps toward 0 | No trigger mechanism is described; re-learning and diagnostics belong to remediation and placement | 2026-12-01 |
| G-REP.10 | No mastery thresholds on reps | Display only; no thresholds are given and no decision uses them | 2026-12-01 |
| G-FIRE.1 | Effective weight: explicit weight if set (an explicit 0 blocks), else the strongest path's product of weights; implicit events do not re-send | Product reads "unhindered on full, fading on partial"; strongest path never double counts and stays in [0, 1] | 2026-12-01 |
| G-FIRE.2 | Penalties climb with the same effective weight W(advanced, failed topic) as credit | One weight per pair; no other scaling is given | 2026-12-01 |
| G-FIRE.3 | Implicit raw credit = W times the source's raw credit; the receiver's own early discount, decay, speed and last apply | Reuses the one update rule; discount and decay describe the receiver's memory | 2026-12-01 |
| G-FIRE.4 | Speed below 1 blocks incoming credit only: penalties still arrive, and credit still reaches topics beyond the blocked one | The source names credit only; deeper credit is evidence about the source work | 2026-12-01 |
| G-FIRE.5 | Every explicit repetition event (lesson pass, review, quiz event) sends flow once, in event order; a failed lesson sends nothing; no per-answer flow | One rule at the repetition model's grain; a failed lesson has no event | 2026-12-01 |
| G-FIRE.6 | Only topics with a schedule receive; flow never creates a schedule; unlearned topics still pass flow through | Nothing to update without a schedule; new topics are learned by lessons | 2026-12-01 |
| G-FIRE.7 | No minimum credit: any W above 0 is applied, W = 0 sends no event | The book's one example applies small credit; a threshold would be a new parameter | 2026-12-01 |
| G-REV.1 | A review passes at 3 correct answers with its last two answers correct; same rule for every topic and learner | Simplest rule passing the FAQ's late-success sequence and failing its late-struggle one; needs a majority of 5 and repeated success | 2026-12-01 |
| G-REV.2 | A review ends as soon as its outcome is settled (pass, or pass no longer reachable within 5) | Further questions could not change the result; gives 3 questions when perfect, up to 5 when struggling | 2026-12-01 |
| G-REV.3 | Questions go to the least-used KP, not the previous question's KP when there is a choice, seed breaks ties | Simplest even, interleaved spread over the topic's KPs | 2026-12-01 |
| G-REV.4 | Never a question from the lesson or earlier reviews while unasked ones remain; then the one asked longest ago | Matches G-LES.5; reuse only on an exhausted bank | 2026-12-01 |
| G-REV.5 | After a failed review, no new explicit review of that topic for 1 day | Sources give a delay with changed questions but no length; 1 day is the shortest interval and the lesson retry delay | 2026-12-01 |
| G-REV.6 | Failed scheduled or quiz-remedial reviews never bring back the lesson | Only failed key-prerequisite remedial reviews are said to; matches G-REP.9 | 2026-12-01 |
| G-REV.7 | Remedial reviews follow the scheduled-review rules; when not due they are early events | Sources describe no difference; the early discount already covers them | 2026-12-01 |
| G-REV.8 | After a quiz, one remedial review per topic with a miss, however many misses | One review already tests the whole topic | 2026-12-01 |
| G-REV.9 | An unfinished review is kept and resumes | Matches G-LES.7 | 2026-12-01 |
| G-REV.10 | Full solution shown after every review answer, as in lessons | Sources mention feedback in review practice; one feedback behaviour for all practice | 2026-12-01 |
| G-REV.11 | A review's repetition event: time of the last answer, q = fraction right | REP.12 defines q so; the outcome is known at the last answer | 2026-12-01 |
| G-SEL.1 | The menu holds at most 3 lessons and 3 reviews chosen by selection | Sources give a menu of diverse tasks but no size; 3 reviews matches the review stretch | 2026-12-01 |
| G-SEL.2 | A topic is held back for 24 hours after a direct prerequisite was first passed as a lesson; fixed for all learners | Sources describe a same-day depth limit, currently strict, with no numbers or calibration rule | 2026-12-01 |
| G-SEL.3 | A failed review's own review returns only after 24 hours; implicit knock-out may clear it sooner | Same delay as a failed lesson; an immediate retry after seeing the solution tests short-term memory | 2026-12-01 |
| G-SEL.4 | A candidate's effect is predicted as a pass with every question right; knock-out = the topic stops being due | Reuses the repetition and fire rules and the due threshold; no new number | 2026-12-01 |
| G-SEL.5 | Compression is greedy: covering lessons first, then reviews, most due topics knocked out first, gain as tie-break | Algorithm is private; simplest cover; gain carries the preference for a review on a newer topic | 2026-12-01 |
| G-SEL.6 | Lesson importance: tier (core, supplemental, foundation), knock-outs, course descendants, gain, id, in that order | Core first and foundations when needed are stated orderings; the two named factors follow | 2026-12-01 |
| G-SEL.7 | With a backlog, lessons that knock out nothing wait until 3 reviews have been finished since the last lesson attempt | Later source: a lesson forced every ~3 reviews; gives the 25% minimum | 2026-12-01 |
| G-SEL.8 | Offered tasks stay while valid; knocked-out reviews leave; non-covering lessons step aside during a review stretch | Reconciles "tasks usually stay" with "reviews vanish after a lesson" | 2026-12-01 |
| G-SEL.9 | Nothing is offered when nothing is due and no lesson candidate exists | Early reviews are served only to knock out due ones or in test-prep mode (a setting) | 2026-12-01 |
| G-SEL.10 | No similarity measure between topics; spread comes from the 24-hour hold and the ranking | Sources give no measure or separation time for the engine | 2026-12-01 |
| G-SEL.11 | No learner-set targets, course phases or test-prep mode | Each is a setting; the project has none; the core method works without them | 2026-12-01 |
