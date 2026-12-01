# Decisions on gaps

Every place the sources leave open, the choice made, and why. The owner reads this file; a
choice can be overturned here and the spec follows.

| Gap | Choice | Why | Date |
|---|---|---|---|
| G-LES.1 | 2 correct answers in a KP pass it, consecutive or not | only numeric source says "two correct in a span of five", no streak | 2026-12-01 |
| G-LES.2 | A KP fails at its 4th wrong answer (as soon as 2 of 5 is impossible) | same outcome as asking a 5th question; saves learner time | 2026-12-01 |
| G-LES.3 | One fixed rule (2 correct, at most 5 questions) for every KP, topic and learner | sources give one range for all; no variation described | 2026-12-01 |
| G-LES.4 | Answer time plays no part in passing or failing a lesson | sources tie timing only to XP penalties and quizzes | 2026-12-01 |
| G-LES.5 | No repeated question within an attempt; re-attempts prefer questions never asked (LES.26), reusing the one asked longest ago only when the bank runs out; pick among allowed by CONT.12 | simplest rule matching "change up the questions" on re-attempt | 2026-12-01 |
| G-LES.6 | A failed attempt gives its topic no credit | sources treat the lesson as a pass/fail gate to baseline mastery | 2026-12-01 |
| G-LES.7 | An unfinished attempt is kept and resumes where it stopped | sources silent; neither fails the learner nor discards correct answers | 2026-12-01 |
| G-LES.8 | A re-attempt always restarts at KP 1 with counts reset | follows the book's worked example of a re-attempt | 2026-12-01 |
| G-LES.9 | A question counts as asked once shown in any task (lesson, review, quiz, retake, diagnostic); one history serves every area | simplest single history; keeps diagnostic questions from returning as practice | 2026-12-01 |
| G-GRAPH.1 | A key prerequisite must be a direct prerequisite or an ancestor of its topic; it adds no readiness condition | All source examples lie back along the prerequisite chain; readiness stays on direct links | 2026-12-01 |
| G-GRAPH.2 | Knowledge points of a topic with no prerequisites need no key prerequisite | There is no earlier topic to point to | 2026-12-01 |
| G-GRAPH.3 | One encompassing weight per ordered topic pair, in [0, 1], unset = 0; topic key prerequisites = union over its knowledge points | Repetition state is per topic; no source gives a rule to combine per-knowledge-point weights | 2026-12-01 |
| G-GRAPH.4 | Weights: no self weight, no cycle, simpler topic never a descendant of the advanced one | A cycle or reversed pair would send a topic's credit back to itself | 2026-12-01 |
| G-GRAPH.5 | An invalid graph (cycle, bad key prerequisite, bad weight, course hole) is rejected whole, listing every violation | Simplest safe choice; the method validates each change before it goes live | 2026-12-01 |
| G-GRAPH.6 | Knowledge-point count and the 3-4 direct / key prerequisite limits are authoring guidance, not enforced | Sources give them as heuristics with exceptions | 2026-12-01 |
| G-GRAPH.7 | Distance = fewest direct prerequisite links on a directed chain between a topic and its ancestor; other pairs (siblings) have none | The book counts prerequisite edges; key prerequisites lie on such paths | 2026-12-01 |
| G-GRAPH.8 | Learned for readiness = passed, placed or conditionally placed (PLACE.21), or on the mastery floor; no-prerequisite topics always ready | Conditional completion counts as completion until undone; floor topics are treated as mastered | 2026-12-01 |
| G-GRAPH.9 | Mastery floor authored per course as a topic list, extended to all ancestors | Sources give criteria but no computable rule or number of courses | 2026-12-01 |
| G-GRAPH.10 | Foundations = ancestors of course topics outside the course, minus the floor | Plain reading of the book's lower-grade prerequisites cut at the floor | 2026-12-01 |
| G-GRAPH.11 | Modules = authored partition of the graph's topics: required in a course, optional outside it, none = a module on its own; leaf topic = no post-requisite inside its module; module names graph-wide, not per course | Terms used but undefined in the sources; foundations come from courses with modules; no module = no spread, the cautious reading | 2026-12-01 |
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
| G-REP.11 | One profile per graph; separate graphs share nothing; "earlier courses" (REP.7, FIRE.17, SEL.8, QUIZ.10) means earlier courses of the same graph; a graph not being studied keeps its schedules and offers nothing until the learner returns | Sources assume one graph for all courses; disjoint graphs cannot credit each other, and a cross-graph menu is not described. A learner-wide menu is left open | 2026-12-01 |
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
| G-REV.5 | After a failed review, no new explicit review of that topic for 24 hours | Sources give a delay with changed questions but no length; 24 hours is the shortest interval and the lesson retry delay | 2026-12-01 |
| G-REV.6 | Failed scheduled or quiz-remedial reviews never bring back the lesson | Only failed key-prerequisite remedial reviews are said to; matches G-REP.9 | 2026-12-01 |
| G-REV.7 | Remedial reviews follow the scheduled-review rules; when not due they are early events | Sources describe no difference; the early discount already covers them | 2026-12-01 |
| G-REV.8 | (retired: a quiz asks one question per topic, QUIZ.13, so one remedial review per missed question; see REV.27) | the choice no longer arises | 2026-12-01 |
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
| G-SEL.12 | Tasks added by other areas (diagnostic, quiz, retake, remedial review or lesson) sit outside the places, count as on the menu for knock-outs, and are listed first in the order added | They have their own triggers; an added task on a topic already does that topic's work | 2026-12-01 |
| G-SPEED.1 | Speedup = accuracy / 0.8; baseline speed 1 at 80% accuracy | Book gives a ratio only; the podcast calls 80% accuracy typical of average aptitude | 2026-12-01 |
| G-SPEED.2 | Recency weighting: running average, step 0.1 per full-weight answer | Simplest recency weighting; remembers about one lesson of answers | 2026-12-01 |
| G-SPEED.3 | Per topic, quiz and non-quiz accuracies kept apart and averaged; lessons, reviews, quizzes count; placement answers do not | Podcast's averaging applied per topic; placement answers concern untaught topics | 2026-12-01 |
| G-SPEED.4 | Answers propagate one step to every topic with effective weight W > 0, weighted by W (right down, wrong up) | Reuses fire's weights and directions; sources give no weights | 2026-12-01 |
| G-SPEED.5 | Starting accuracy = mean over neighbours with records, else learner's mean, else 0.8; fixed at creation | Unweighted mean is the simplest combination of the named neighbourhood | 2026-12-01 |
| G-SPEED.6 | Topic difficulty neutral (slowdown 1) for every topic | Needs many learners' data; book says ability alone suffices if measured well | 2026-12-01 |
| G-SPEED.7 | Speed floor 0.5; maximum 1.25 from the formula | Speed 0 would freeze a schedule; 0.5 is the book's slow example | 2026-12-01 |
| G-SPEED.8 | Speed 1 with no data (the REP.18 default) | Baseline is the neutral assumption before evidence | 2026-12-01 |
| G-SPEED.9 | Answer time plays no part in speed | Sources measure ability by accuracy only | 2026-12-01 |
| G-SPEED.10 | Speed read at each repetition event, after its task's answers are counted | Only use of speed; latest evidence is best | 2026-12-01 |
| G-SPEED.11 | Speed acts only through REP.18 and FIRE.18, not on lessons, questions or scaffolding | The only uses the sources give | 2026-12-01 |
| G-SPEED.12 | No learning-efficiency percentage or pace factor computed | No formula published; no decision depends on them | 2026-12-01 |
| G-QUIZ.1 | A quiz is due after 100 XP (XP.23) earned outside quizzes and retakes since the last original quiz, diagnostic XP included, once 5 topics are eligible; one open at a time | About one quiz every couple of days at a typical pace; XP is the cadence measure the sources use; quizzes never make more quizzes | 2026-12-01 |
| G-QUIZ.2 | After 30 XP of other work while a quiz waits, the menu offers only the quiz | Simplest reading of the stated 30 XP window; the quiz never expires | 2026-12-01 |
| G-QUIZ.3 | 10 questions, fewer when fewer topics are eligible | Middle of the illustrated 7 to 12 | 2026-12-01 |
| G-QUIZ.4 | One clock per quiz, 90 seconds per question at the start (15 minutes for 10) | Matches the illustrated 15 minutes; only a whole-quiz clock is described | 2026-12-01 |
| G-QUIZ.5 | Calibration moves the time per question 10 s after each original quiz (down above 0.85, up below 0.8), within 60 to 120 s | Time is the only quiz condition tied to calibration; band is the stated 80 to 85% target | 2026-12-01 |
| G-QUIZ.6 | Eligible: scheduled, off the mastery floor, schedule at least 24 hours old; topics drawn uniformly with the seed | Simplest broad mix keeping old topics; 24 hours keep out same-sitting topics | 2026-12-01 |
| G-QUIZ.7 | A KP picked with the seed, question by the review rules | Reuses REV.5 to REV.7; no KP ranking given | 2026-12-01 |
| G-QUIZ.8 | Questions one at a time, no skip or going back, results and solutions only at the end | No skip button exists; end feedback keeps test conditions | 2026-12-01 |
| G-QUIZ.9 | Score = fraction right; a quiz passes at 0.8, below earns a retake | Bottom of the target band counts as doing well | 2026-12-01 |
| G-QUIZ.10 | One optional retake on the same topics with new questions, after all follow-up reviews and 24 hours; dropped at the next quiz; no calibration effect | Sources describe one retake after the reviews; 24 hours matches G-REV.5 | 2026-12-01 |
| G-QUIZ.11 | Each quiz question is one repetition event: pass = right, quality 1 or 0, at the answer time | REP.12 quality over the event's questions; one question per topic | 2026-12-01 |
| G-QUIZ.12 | The quiz clock runs in real time and ends the quiz at its limit; the normal retake rule still applies | Matches the reported interrupted quiz; the refusal is of a do-over on request | 2026-12-01 |
| G-QUIZ.13 | No cross-learner topic difficulty from quizzes | One learner, no population | 2026-12-01 |
| G-PLACE.1 | Diagnostic is automatic only on a course with no course topic learned (blocks its lessons until done); otherwise on request; pausable, no time limit | Matches "on joining" and the retake advice; no trigger the sources do not describe | 2026-12-01 |
| G-PLACE.2 | A diagnostic covers only unlearned topics and never changes learned ones; a retake only adds credit; no averaging, no wipe | Averaging rule not given; a wipe is a destructive second mode; post-break loss is handled by reviews | 2026-12-01 |
| G-PLACE.3 | No right/wrong feedback or solutions during the diagnostic | Helpers must not comment on correctness; feedback would teach mid-exam | 2026-12-01 |
| G-PLACE.4 | Pool = minimal cover (ancestor and descendant each within 3 links, else in pool), one removal pass in course order | No algorithm given; true minimum is costly; fixed order is repeatable | 2026-12-01 |
| G-PLACE.5 | Next question: smallest absolute balance among pool topics that can still inform a topic at 0; ties to best worst-case count, then course order; each topic once | Later source: ask where most unsure; balance is the stated confidence | 2026-12-01 |
| G-PLACE.6 | Stop when no question could inform a topic still at 0; no question cap | Plain reading of "evidence for every topic"; a cap is a new number | 2026-12-01 |
| G-PLACE.7 | Diagnostic question from the topic's last knowledge point | Most advanced kind of problem; KPs rise in difficulty | 2026-12-01 |
| G-PLACE.8 | "I don't know" = wrong answer of weight 1 | Sources treat missed questions as not known | 2026-12-01 |
| G-PLACE.9 | Propagated evidence at full weight at every distance, summed, once per topic per answer | Plain reading of the balance; decay would be invented | 2026-12-01 |
| G-PLACE.10 | Right answer weight 1 up to 180 s, then 180 / t; wrong answers never discounted | 3 minutes is the only time in the sources | 2026-12-01 |
| G-PLACE.11 | Leaf-topic spread gives half the answer weight to sibling leaf topics only | "Some credit"; lands below 1 so it is only conditional | 2026-12-01 |
| G-PLACE.12 | Encompassings carry diagnostic evidence scaled by effective weight, FIRe directions, for topics not reached by prerequisite links | Sources name encompassings without detail; reuses FIRe weights | 2026-12-01 |
| G-PLACE.13 | Conditionally placed = final balance above 0 and below 1 | One fast right answer gives 1, the confident case | 2026-12-01 |
| G-PLACE.14 | Credited topic starts with reps = balance, memory 1, last = diagnostic end; no speed scaling, no FIRe flow | Sources give reps only; topic just shown; balance already spread | 2026-12-01 |
| G-PLACE.15 | Failed review or wrong quiz answer on Z, or failed lesson KP (on each key prerequisite Z), removes credit of conditionally placed Z and its conditionally placed descendants; schedule deleted | The tasks the sources name; firm topics follow the slow rules | 2026-12-01 |
| G-PLACE.16 | Conditional credit becomes firm at the topic's first passed review or right quiz answer | First direct evidence after the diagnostic | 2026-12-01 |
| G-PLACE.17 | Supplemental diagnostic replays stored diagnostic answers on the new graph; asks only never-asked topics | Sources do not say how later task answers feed balances | 2026-12-01 |
| G-PLACE.18 | No re-checking of suspect diagnostic answers | No trigger or form given; weak credit is undone fast anyway | 2026-12-01 |
| G-CONT.1 | The introduction leads into KP 1, teaches no later KP and asks no question | sources name an introduction but not its contents; smallest "minimum dose" reading | 2026-12-01 |
| G-CONT.2 | Questions in one KP bank are equally hard and interchangeable; difficulty rises only between KPs | no ordering inside a KP is described; makes every pick fair | 2026-12-01 |
| G-CONT.3 | Among the questions an area's rules allow, the pick is uniform at random with the session seed | sources silent; simplest fair and reproducible choice | 2026-12-01 |
| G-CONT.4 | A bank under 10 questions still runs (reuse per LES.24/REV.7) with an authoring warning | sources give only "10+"; small courses keep working | 2026-12-01 |
| G-CONT.5 | One full solution per question, the same for right and wrong answers; no per-option messages | sources describe only the full solution after every answer | 2026-12-01 |
| G-CONT.6 | Multiple choice: any count of options from 2, exactly one right | no source fixes an option count | 2026-12-01 |
| G-CONT.7 | Options are shuffled with the session seed each time shown | sources describe an offline check that right answers are randomly placed; shuffling gives the same guarantee | 2026-12-01 |
| G-CONT.8 | Free response: exact value for numbers, sample-point agreement for expressions, plus a listed-forms match when the question names a form | sample points are the only check described; no tolerance or form rule given | 2026-12-01 |
| G-CONT.9 | A stepped (dynamic select) question is one question: right only if every part is right, ends at the first wrong part | keeps one right/wrong result per question | 2026-12-01 |
| G-CONT.10 | No separately authored diagnostic question; the last KP's bank is written to meet the diagnostic criteria | sources give criteria, not a place; PLACE.13 already uses that KP | 2026-12-01 |
| G-CONT.11 | Missing structure (no worked example, empty bank, no solution or right answer, not exactly one right option) fails loading; numeric guidelines only warn | the engine cannot run the former but can run the latter | 2026-12-01 |
| G-CONT.12 | Multistep tasks may sit in a pack but are not served and credit nothing | Sources describe them as a format being rolled out, with no serving or scoring rule; any rule would be a new mechanism | 2026-12-01 |
| G-CONT.13 | Format-1 packs only: structure breaks are load warnings; a KP without a worked example goes straight to its questions; a question without a solution shows right/wrong and the right answer; a KP with nothing servable still fails | old packs must keep loading; least the engine can do and still run them | 2026-12-01 |
| G-CONT.14 | Format-1 self-graded and multi-answer questions load with a warning, are never served and credit nothing (like CONT.35) | neither gives an engine-graded right or wrong answer; partial credit or self-rating would be a new mechanism | 2026-12-01 |
| G-CONT.15 | Format-1 KPs with no key prerequisites: list treated as empty, plateau gives no remedial reviews, lesson returns on pause and readiness alone | guessing key prerequisites would invent links the author did not make | 2026-12-01 |
| G-CONT.16 | Format-1 per-answer misconception notes are dropped with a warning; only the one solution is shown | sources describe only the full solution after every answer; per-answer feedback would be a new mechanism | 2026-12-01 |
| G-REM.1 | A failed lesson waits 24 hours from its last answer, no exception | "another day" in the sources; same wait as G-SEL.3 and G-REV.5 | 2026-12-01 |
| G-REM.2 | A paused lesson whose conditions hold is put on the menu outside the lesson places, stays until attempted; learner picks when | return is certain without being forced | 2026-12-01 |
| G-REM.3 | Plateau = failed again with reach equal or lower than the attempt just before; target = latest failed KP; higher reach counts as a first failure | later FAQ wording "without getting any further" | 2026-12-01 |
| G-REM.4 | Only scheduled key prerequisites get remedial reviews; none left means the plateau is handled as a first failure | floor topics are never reviewed; no fallback target described | 2026-12-01 |
| G-REM.5 | Lesson returns after the 24-hour pause, all remedial reviews finished and every key prerequisite of the failed KP learned | one pause rule; foundations before the re-attempt | 2026-12-01 |
| G-REM.6 | Failed remedial review on P: P alone loses credit and schedule, P's lesson goes on the menu, a new pass gives a fresh schedule from reps 0 | slowest form of "peeling back" the sources allow | 2026-12-01 |
| G-REM.7 | Third and later failures follow the same rules, no cap, no other escalation | sources say only "and so on" | 2026-12-01 |
| G-REM.8 | An existing review of the topic on the menu serves as the remedial one; a review failed under 24 hours ago delays it until the wait ends | no duplicate tasks; REV.23 applies to all reviews | 2026-12-01 |
| G-REM.9 | Misuse warning signs trigger no engine action | sources give them as advice only | 2026-12-01 |
| G-XP.1 | Nominal XP fixed by task size: lesson 4 per KP, review (any kind) 4, quiz 1.5 per question rounded half up; no per-learner calibration, time taken never changes it | no per-task numbers in the sources; matches described question counts at about a minute each | 2026-12-01 |
| G-XP.2 | Diagnostic gives 1 XP per question asked, "I don't know" included, no bands or penalty, awarded at the end | real work, but must not pay guesses over honest "I don't know" | 2026-12-01 |
| G-XP.3 | Band from pass/fail and wrong count: passed with 0 / 1 / 2+ wrong = bonus / full / most; failed with at least half right = a little; else zero | six bands named without thresholds; one miss loses the bonus | 2026-12-01 |
| G-XP.4 | Band awards 1.5, 1, 0.75, 0.25, 0 times nominal, rounded half up | natural readings of bonus, full, most, a little | 2026-12-01 |
| G-XP.5 | Re-attempts and retakes earn by the same rules and nominal | no source describes a difference; new questions already stop farming | 2026-12-01 |
| G-XP.6 | Rushed = wrong answer under 15 s; blown off = failed task with at least 3 rushed answers; passed tasks never | only right/wrong plus time; a pattern that defeats the task, never an honest slip | 2026-12-01 |
| G-XP.7 | Full penalty -10 for the first blown-off task in a run, -20 for each further one; run ends at a task not blown off | -10 is the one sourced size; "more if it continues" needs a larger repeat amount, twice is the smallest clear step (A1 audit: kept, reason restated) | 2026-12-01 |
| G-XP.8 | Result of a blown-off task says so and gives applied and, while capped, full penalty | sources want warnings, give no rule | 2026-12-01 |
| G-XP.9 | Award settled at finish, never revised; total has no floor; days are local days | XP is earned on completing a task; a floor would cancel penalties; a daily target needs the learner's own days (A1 audit: kept, reason restated) | 2026-12-01 |
| G-XP.10 | Quiz XP clocks (QUIZ.6, QUIZ.8) count positive awards only | the clocks stand for work done; a penalty is no work and the sources give it no effect on scheduling (A1 audit: kept, reason restated) | 2026-12-01 |
| G-XP.11 | Daily goal is a setting the learner, a parent or a teacher may change: any whole number of XP from 1 up, 40 until first set, a change holds at once; no effect beyond display (XP.24) | A1 audit: changed. Was a fixed 40 with no setting, dropping the sourced setting. Sources say parents, teachers and learners set the goal and give no bounds; 40 is their baseline pace and school figure | 2026-12-01 |
| G-XP.12 | Pace = XP of the last 28 local days / their weekdays (shorter span for new learners) | four whole weeks weigh every weekday equally | 2026-12-01 |
| G-XP.13 | Completion date: unlearned topics' lesson XP x recent all-XP/lesson-XP ratio (2 without history), divided by recent XP per day; progress = learned share of course topics | follows the sources' two steps (remaining XP from recent performance, then pace) and grows with review load; 2 sits inside lessons-at-least-a-quarter (A1 audit: kept, reason restated) | 2026-12-01 |
| G-XP.14 | No streaks | A1 audit: changed. Leagues were dropped here and are restored (G-XP.15); streaks stay out because the sources give them only as planned, with no rules | 2026-12-01 |
| G-XP.15 | Weekly leagues (XP.29-33): take part unless opted out; tiers from 1 up, no cap, start at 1; one league per tier per week; Monday-Sunday local week, net week XP; top and bottom quarter (rounded up) move one tier, up needs week XP > 0; no move in a league of one or on a full tie; no teaching effect | A1 audit: restored (had been dropped as needing other learners). Sources give optional weekly leagues of similar ability with promotion near the top and demotion near the bottom; tier is the ability measure they imply; "near" read as a quarter | 2026-12-01 |
