# Sources

Every source the method spec cites. Spec statements cite by id: `book p. N` or `jm:<slug>`.
The copies are in `reference/` (git-ignored, never published).

## The Math Academy Way

Justin Skycak, *The Math Academy Way*, working draft, 2024. Local copy
`reference/math-academy-way/book.txt` (page numbers are the book's).

Finding page N in book.txt: each page starts with a form feed and a running header, `N | The Math Academy Way – Working Draft` on even pages and `The Math Academy Way – Working Draft | N` on odd ones; the page's text follows its header. Page 1 (the title) has no header; the last is p. 510. `grep -nE '^\s*N \| The Math|Working Draft \| N$' book.txt` finds it. The table of contents (book.txt lines 46–650) uses the same numbers.

Sections (from the book's contents; Key Papers and Additional Resources sections and sub-sections omitted; a section's range runs to the page before the next entry; titles of 10+ words shortened with …):

- pp. 21–22 Preface
- pp. 23–98 Part I. Preliminaries
  - pp. 25–38 Ch. 1 The Two-Sigma Solution
    - p. 25 Bloom’s Two-Sigma Problem
    - p. 26 The Core Essence of Bloom’s Two-Sigma Problem
    - pp. 27–30 Talent Development vs Traditional Schooling
    - p. 31 Talent Development is Prohibitively Expensive
    - pp. 32–35 Stages of Talent Development
  - pp. 39–52 Ch. 2 The Science of Learning
    - pp. 39–40 Cognitive Learning Strategies
    - pp. 41–42 The Persistence of Tradition
    - pp. 43–47 A Common Theme Preventing Adoption
    - pp. 48–50 Technology Changes Everything
  - pp. 53–68 Ch. 3 Core Science: How the Brain Works
    - pp. 53–55 Sensory, Working, and Long-Term Memory
    - p. 56 Design Constraints
    - pp. 57–62 Case Study: Information Flow During a Computation
    - pp. 63–65 Neuroscience of Working Memory
  - pp. 69–80 Ch. 4 Core Technology: the Knowledge Graph
    - pp. 69–73 Understanding the Knowledge Graph
    - pp. 74–80 Using the Knowledge Graph
  - pp. 81–98 Ch. 5 Accountability and Incentives
    - pp. 81–82 Accountability and Incentives are Necessary but Absent in Education
    - pp. 83–93 What Happens in the Absence of Accountability and Incentives
    - pp. 94–95 Math Academy is Held Accountable for Student Learning
- pp. 99–172 Part II. Addressing Critical Misconceptions
  - pp. 101–104 Ch. 6 The Persistence of Neuromyths
    - p. 101 Neuromyths are Common Misconceptions about the Brain
    - p. 102 Why Neuromyths Persist
  - pp. 105–138 Ch. 7 Myths & Realities about Individual Differences
    - pp. 105–113 People Differ in Learning Speed, Not Learning Style
    - pp. 114–134 Your Mathematical Potential Has a Limit … Higher Than You Think
  - pp. 139–158 Ch. 8 Myths & Realities about Effective Practice
    - pp. 139–147 Effective Practice Does Not Emulate the Professional Workplace
    - pp. 148–155 Effective Practice Requires Effort
  - pp. 159–172 Ch. 9 Myths & Realities about Mathematical Acceleration
    - p. 159 Acceleration is Often Misunderstood
    - pp. 160–162 Developmental Appropriateness
    - pp. 163–164 Depth of Learning
    - pp. 165–166 Continuity of Courses
    - pp. 167–169 Relevance to Students’ Futures
- pp. 173–328 Part III. Cognitive Learning Strategies
  - pp. 175–188 Ch. 10 Active Learning
    - pp. 175–176 Definition and Importance
    - pp. 177–182 Case Studies
    - p. 183 Neuroscience of Active Learning
    - pp. 184–185 Persistence of Misconceptions
  - pp. 189–190 Ch. 11 Direct Instruction (in progress)
    - pp. 189–190 Active Learning Should Not Imply Unguided Learning …
  - pp. 191–206 Ch. 12 Deliberate Practice
    - pp. 191–193 Definition and Importance
    - pp. 194–195 Effort is Required
    - pp. 196–198 Discomfort is Required
    - pp. 199–200 Long-Term Compounding
    - pp. 201–202 Misinterpretations of Deliberate Practice
  - pp. 207–216 Ch. 13 Mastery Learning
    - pp. 207–208 Mastery Learning is Underused
    - pp. 209–211 Implementing Mastery Learning
    - pp. 212–214 Knowledge Frontier as Zone of Proximal Development
  - pp. 217–224 Ch. 14 Minimizing Cognitive Load
    - pp. 217–218 The Learning Staircase
    - pp. 219–221 Micro-Scaffolding
    - pp. 222–223 The Expertise Reversal Effect
  - pp. 225–240 Ch. 15 Developing Automaticity
    - pp. 225–228 Importance of Automaticity
    - pp. 229–231 Case Study: Computing Exponents With vs Without Automaticity …
    - pp. 232–235 Automaticity, Creativity, and Higher-Level Thinking
    - pp. 236–237 Neuroscience of Automaticity
  - pp. 241–246 Ch. 16 Layering
    - pp. 241–242 Facilitation and Structural Integrity
    - pp. 243–244 How We Layer
  - pp. 247–250 Ch. 17 Non-Interference
    - p. 247 Associative Interference
    - pp. 248–249 Non-Interference
  - pp. 251–270 Ch. 18 Spaced Repetition (Distributed Practice)
    - pp. 251–255 Retaining Knowledge Indefinitely
    - pp. 256–257 Spaced Repetition is Underused
    - pp. 258–259 Spaced Repetition Improves Generalization
    - pp. 260–261 Spaced Repetition Compression
    - pp. 262–263 Calibrating to Individual Students and Topics
    - pp. 264–267 Spaced Repetition vs Spiraling
  - pp. 271–284 Ch. 19 Interleaving (Mixed Practice)
    - p. 271 Interleaving vs Blocking
    - pp. 272–274 Benefits of Interleaving
    - pp. 275–277 Desirable Difficulty: Why Interleaving is Underused
    - pp. 278–280 Micro- and Macro-Interleaving
  - pp. 285–298 Ch. 20 The Testing Effect (Retrieval Practice)
    - p. 285 Retrieval is the Most Effective Method of Review
    - p. 286 Spaced Retrieval Practice
    - p. 287 The Testing Effect is Underused
    - pp. 288–293 Reducing Anxiety and Promoting a Growth Mindset
  - pp. 299–306 Ch. 21 Targeted Remediation
    - p. 299 High-Granularity, High-Integrity Remediation
    - pp. 300–301 Corrective Remediation
    - p. 302 Preventative Remediation
    - p. 303 Foundational Remediation
    - pp. 304–306 Content Remediation
  - pp. 307–316 Ch. 22 Gamification
    - pp. 307–308 Importance of Gamification
    - pp. 309–311 Incentivizing Quantity and Quality of Work
    - p. 312 Closing Loopholes
    - pp. 313–315 Progress vs XP
  - pp. 317–328 Ch. 23 Leveraging Cognitive Learning Strategies Requires Technology
    - pp. 317–318 High-Level Context
    - pp. 319–322 Resistance to Additional Effort
    - p. 323 Tutoring the King’s Kid …
    - pp. 324–328 Heterogeneity of Student Knowledge Profiles
- pp. 329–360 Part IV. Coaching
  - pp. 331–336 Ch. 24 Parental Support (in progress)
    - p. 331 Why Parental Support is (Usually) Necessary
    - p. 331 The Bare Minimum: Incentives and Accountability
    - pp. 332–333 Icing on the Cake: Relationships and Values (in progress)
    - p. 334 The Platonic Ideal
    - pp. 335–336 The Launchpad (in progress)
  - pp. 337–344 Ch. 25 In-Task Coaching (in progress)
    - p. 337 Over-Reliance on Reference Material (in progress)
    - p. 338 Under-Reliance on Reference Material (in progress)
    - p. 338 The Problems with Multitasking (in progress)
    - pp. 339–344 Calibrating Praise (in progress)
  - pp. 345–352 Ch. 26 Developing Habit (in progress)
    - pp. 345–346 The Importance of Habit (in progress)
    - pp. 347–352 The Mechanics of Habit Formation (in progress)
  - pp. 353–358 Ch. 27 Incentives and Motivation (in progress)
    - pp. 353–356 Intrinsic Motivation is Not a Proxy For Performance (in progress)
    - pp. 357–358 Maintaining Motivation in a High-Performance, High-Accountability Climate (in progress)
  - pp. 359–360 Ch. 28 Lessons from Legendary Coaches (in progress)
    - pp. 359–360 John Wooden (in progress)
- pp. 361–394 Part V. Technical Deep Dives
  - pp. 363–374 Ch. 29 Technical Deep Dive on Hierarchical Spaced Repetition (HSRS)
    - pp. 363–366 Fractional Implicit Repetition (FIRe)
    - pp. 367–368 Setting Encompassing Weights
    - p. 369 Spaced Repetition Compression
    - pp. 370–371 Student-Topic Learning Speeds
    - pp. 372–374 High-Level Structure
  - pp. 375–382 Ch. 30 Technical Deep Dive on Diagnostic Exams
    - p. 375 Minimizing the Number of Questions
    - pp. 376–378 Knowledge Confidence and Conditional Completion
    - p. 379 Conservative vs. Aggressive Edge of Mastery
    - p. 380 Supplemental Diagnostics
    - pp. 380–382 Selecting Good Diagnostic Questions
  - pp. 383–390 Ch. 31 Technical Deep Dive on Learning Efficiency
    - pp. 383–384 What is Learning Efficiency?
    - pp. 385–390 Factors that Impact Learning Efficiency
  - pp. 391–394 Ch. 32 Technical Deep Dive on Prioritizing Core Topics
    - p. 391 Core and Supplemental Topics
    - pp. 392–394 The Mathematical Foundations Sequence
- pp. 395–468 Part VI. Frequently Asked Questions
  - pp. 397–422 FAQ: The Practice Experience
    - pp. 397–403 Active Learning, Scaffolding, and Automaticity
    - pp. 404–413 Spaced Repetition
    - pp. 414–415 Interleaving
    - pp. 416–420 Remediation
    - pp. 421–422 Task Dashboard
  - pp. 423–432 FAQ: Student Behavior
    - pp. 423–425 Usage of Paper and Pencil
    - pp. 426–427 Reliance on Reference Material
    - pp. 428–432 Adult Guidance
  - pp. 433–442 FAQ: XP and Practice Schedules
    - pp. 433–435 XP System
    - pp. 436–442 Practice Schedules
  - pp. 443–458 FAQ: Diagnostics and Curriculum
    - pp. 443–448 Diagnostics
    - pp. 449–458 Curriculum
  - pp. 459–468 FAQ: Miscellaneous
    - pp. 459–461 Math Academy Itself
    - pp. 462–468 Features that Do Not Exist for a Good Reason
- pp. 469–480 Glossary
- pp. 481–498 References
- pp. 499–510 Notes for Future Additions
  - p. 499 Habit and Habit-Formation Mechanisms
  - p. 500 Coaching Science
  - p. 500 Direct Instruction
  - p. 501 Goldilocks Zone
  - p. 501 CS Education
  - p. 502 Knowledge Spaces
  - pp. 503–504 Spaced Repetition Visualization
  - p. 505 Chunking
  - p. 505 Biological Basis of Neuroplasticity
  - p. 506 Automaticity and Intuition
  - p. 506 More Case Studies
  - p. 506 Spaced Repetition in Math vs Language
  - p. 507 Disambiguating Interleaving, Non-Interference, and Spaced Repetition
  - p. 507 Visualization of Macro-Interleaving
  - p. 507 Grade Inflation
  - p. 508 Elaborative Interrogation
  - p. 508 Optimal Manual Teaching
  - pp. 508–510 Miscellaneous Resources to Check Out

## Podcast

`podcast` — interview transcript, `reference/math-academy-way/podcast.txt`. Cite as `podcast`.

## justinmath.com

Fetched with `tools/cleanroom/justinmath.py fetch <slug>` into `reference/justinmath/<slug>.md`.

| Id | Title | Areas | Summary |
|---|---|---|---|
| jm:layering-building-structural-integrity-in-knowledge | Layering: Building Structural Integrity in Knowledge | graph, fire, science | 2024-02: book chapter: building on prior knowledge exercises and strengthens it |
| jm:the-double-edged-nature-of-hierarchical-knowledge | The Double-Edged Nature of Hierarchical Knowledge | graph, fire | 2024-02: book chapter: dependencies make maths hard to enter but easy to maintain |
| jm:i-think-incrementally-working-through-a-knowledge-graph-is-the-right-model-for-cs-education | I think incrementally working through a knowledge … | graph | 2024-10: the graph approach also suits CS, even project-heavy courses |
| jm:how-math-academy-creates-its-knowledge-graph | How Math Academy Creates its Knowledge Graph | graph, content | 2024-11: how topics are scoped and prerequisite and encompassing links are set |
| jm:can-math-academys-structure-be-used-to-teach-other-subjects | Q&A: Can Math Academy’s Structure Be Used … | graph | 2024-12: the graph-based approach should carry over to hierarchical subjects like CS |
| jm:prereq-yourself-before-you-wreck-yourself | Prereq Yo’ Self Before You Wreck Yo’ … | graph, science | 2024-12: solid prerequisites keep working memory under capacity |
| jm:thoughts-about-prerequisite-knowledge | Thoughts About Prerequisite Knowledge | graph, speed | 2024-12: missing prerequisites masquerade as low ability |
| jm:the-importance-of-learning-your-prerequisites | The Importance of Learning Your Prerequisites | graph, science | 2025-02: mastery learning, centred on prerequisites, has large effects |
| jm:math-academy-podcast-4-part-1 | The Unreasonable Effectiveness of the Knowledge Graph … | graph | 2025-11: podcast: skills behind problem solving can be enumerated in a graph |
| jm:math-academy-podcast-4-part-2 | Knowledge Graph Engineering: Mental Models & War … | graph, content | 2025-12: podcast: graph design, avoiding too many prerequisites into one topic, rewiring a live graph |
| jm:the-most-important-thing-to-understand-about-building-educational-knowledge-graphs | The Most Important Thing to Understand About … | graph | 2025-12: a central subtlety in building learning graphs that learners can actually use |
| jm:the-best-model-organism-for-learning | Learning Is a Balancing Act | graph, science | 2026-04: figure skating: foundations enable advanced skills, which in turn strengthen foundations |
| jm:aha-moments-indicate-missing-prerequisites | “Aha” Moments Indicate Missing Prerequisites | graph, remediation | 2026-05: in a well-built sequence, learning feels obvious; frequent surprises mean gaps |
| jm:why-hierarchical-subjects-feel-harder | Why Hierarchical Subjects Feel Harder | graph | 2026-10: hard subjects depend heavily on earlier knowledge |
| jm:why-knowledge-graphs-are-so-powerful | Why Knowledge Graphs Are So Powerful | graph, selection | 2026-10: a graph shows exactly what a learner is ready for next |
| jm:how-to-learn-effectively-on-your-own | Q&A: How to Learn Effectively On Your … | lessons, repetition | 2023-12: self-study: work examples, practise until two or three correct in a row, then review on a schedule |
| jm:student-bite-size-vs-curriculum-portion-size | Student Bite Size vs Curriculum Portion Size | lessons, speed | 2024-06: right-sized steps give similar step rates even when total speed differs |
| jm:different-students-need-different-amounts-of-practice | Different Students Need Different Amounts of Practice | lessons, speed | 2024-07: practice amount should follow each learner's performance on each topic |
| jm:higher-math-textbooks-and-classes-are-typically-not-aligned-with-the-cognitive-science-of-learning | Higher Math Textbooks and Classes are Typically … | lessons, science | 2024-07: problem-solving grows from more foundational skills; advanced texts leave big leaps |
| jm:who-needs-worked-examples-you-eventually | Who Needs Worked Examples? You, Eventually. | lessons | 2024-07: everyone hits a level where worked examples are needed |
| jm:best-description-of-explicit-instruction | The Best Description of Explicit Instruction I’ve … | lessons, science | 2024-08: explicit instruction means clarity, small steps and low working-memory load |
| jm:efficient-learning-is-about-balancing-a-tradeoff | Efficient Learning is About Balancing a Tradeoff | lessons, speed | 2024-10: every explanation and problem costs time; keep instruction lean and practice sufficient |
| jm:mistakes-that-knowledgeable-people-make-when-teaching | Mistakes That Knowledgeable People Make When Teaching | lessons | 2024-10: compact notation is not simplicity, and the general method should not come first |
| jm:simple-representative-concrete-examples | Simple, Representative Concrete Examples | lessons, content | 2024-10: good materials use small but representative worked examples |
| jm:the-necessity-of-grinding-through-concrete-examples-before-jumping-up-a-level-of-abstraction | The Necessity of Grinding Through Concrete Examples … | lessons | 2024-10: concrete examples must come before abstraction |
| jm:introduction-to-the-expertise-reversal-effect | Introduction to the Expertise Reversal Effect | lessons, science | 2024-12: techniques that help experts hurt beginners and vice versa; novices need direct instruction |
| jm:the-biggest-lever-you-can-pull-to-make-learning-fun-is-to-not-overwhelm-the-learner | The Biggest Lever You Can Pull to … | lessons | 2025-01: not overwhelming learners matters most for enjoyment; three steps for scaffolding practice |
| jm:the-top-killer-of-math-motivation-is-not-disinterest-but-overwhelm | The #1 Killer of Math Motivation is … | lessons | 2025-01: overwhelm, not boredom, kills motivation; start from solid foundations |
| jm:the-whole-point-of-instruction | The Whole Point of Instruction | lessons | 2025-06: instruction exists to make a steep skill hierarchy climbable |
| jm:intuition-through-repetition | Intuition Through Repetition | lessons, science | 2025-10: run concrete numbers through procedures until they feel natural |
| jm:yes-you-need-to-work-through-concrete-examples | Yes, You Need To Work Through Concrete … | lessons | 2025-12: concrete examples are needed despite feeling tedious |
| jm:you-can-explain-anything-if-you-break-it-into-small-enough-steps | You Can Explain Anything If You Break … | lessons | 2025-12: small conceptual steps make hard ideas accessible |
| jm:math-academy-podcast-6-part-2 | On The Rails and Out Of Scope … | lessons, content | 2026-01: podcast: short one-to-two-minute problems keep learners on track with many reps |
| jm:learning-is-bridge-building | Learning is Bridge Building | lessons, graph | 2026-09: small steps let everyone cross gaps too wide to jump |
| jm:direct-instruction-vs-discovery-learning | Direct Instruction > Discovery Learning | lessons, science | 2026-10: guided instruction beats leaving novices to discover methods themselves |
| jm:the-active-learning-loop | The Active Learning Loop | lessons | 2026-10: a diagram of the instruct-practise-review loop (image post) |
| jm:memory-vs-time-graphs | Memory vs Time Graphs | repetition, science | 2022-09: visualises spacing and other strategies as memory curves over time |
| jm:spaced-repetition-vs-spiraling | Spaced Repetition vs Spiraling | repetition, overview | 2024-03: book chapter: spiral curricula approximate spacing; spaced repetition optimises it per learner |
| jm:spaced-repetition-is-more-than-memorization-its-also-generalization | Spaced repetition is more than memorization – … | repetition, science | 2024-08: spaced, mixed review also builds generalisation |
| jm:spaced-repetition-might-as-well-be-called-wait-training | Spaced repetition is so similar to weight … | repetition | 2024-09: the waiting makes recall harder, like adding weight |
| jm:long-term-retention-requires-short-term-forgetting | Long-Term Retention Requires Short-Term Forgetting | repetition, science | 2025-02: recalling a partly faded memory strengthens it, like lifting a heavy weight |
| jm:the-vision-for-version-2-of-math-academys-spaced-repetition-system | Spaced Repetition 2.0: Accounting For and Discouraging … | repetition, reviews | 2025-10: planned v2: detect and discourage reliance on reference material during reviews |
| jm:you-can-do-spaced-repetition-in-math | You Can Do Spaced Repetition in Math | repetition | 2026-10: spacing works in maths with problems instead of flashcards, though harder to schedule |
| jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures | Hierarchical Spaced Repetition (HSRS): Spaced Repetition Compression … | fire, repetition, selection | 2023-10: main technical post: hierarchical spaced repetition, implicit credit flowing to prerequisites, repetition compression (FIRe) |
| jm:paper-idea-a-theory-of-optimal-learning-efficiency-in-hierarchical-knowledge-structures | Paper Idea: A Theory of Optimal Learning … | fire, speed | 2024-06: outline of a formal theory of learning efficiency in hierarchical structures |
| jm:what-people-think-maximum-efficiency-learning-should-feel-like-vs-what-it-actually-feels-like | What People Think Maximum-Efficiency Learning Should Feel … | selection, science | 2024-06: peak efficiency makes tasks as hard as can still be overcome promptly |
| jm:why-learning-becomes-inefficient-when-problems-are-excessively-challenging | The Problem with “Think Really Hard, Struggle … | selection, science | 2024-07: hard challenge problems waste time before foundations are solid |
| jm:dont-hold-students-hostage-to-the-calendar | Don’t Hold Students Hostage to the Calendar | selection, graph | 2026-09: advance by what is mastered and what prerequisites allow, not by grade |
| jm:review-should-feel-challenging | Review Should Feel Challenging | reviews, repetition | 2024-05: successful recall of a fuzzy memory extends retention more than of a clear one |
| jm:go-through-the-question-bank-breadth-first-not-depth-first | Go Through the Question Bank Breadth-First, not … | reviews, science | 2024-10: cycle across a problem bank instead of drilling one type, for spacing and mixing |
| jm:how-to-grade-partial-credit | Q&A: How to Grade Partial Credit | quizzes | 2024-03: answers a teacher on rubric-based partial credit in tests |
| jm:frequent-low-stakes-quizzes-are-such-a-powerful-learning-tool | Frequent, low-stakes quizzes are such a powerful … | quizzes | 2024-09: quizzes bundle retrieval, spacing and interleaving, locate weak spots and, when timed, test automaticity |
| jm:self-reports-of-learning-are-ridiculously-unreliable | Self-Reports of Learning Are Ridiculously Unreliable | quizzes, science | 2025-08: only measured performance reliably shows learning |
| jm:you-need-to-measure-learning | You Need to Measure Learning | quizzes | 2026-09: measuring learning protects learners from being unprepared |
| jm:its-easy-to-think-you-know-the-prerequisites-when-in-fact-you-dont | It’s easy to think you know the … | placement, remediation | 2024-08: past grades overstate prerequisite knowledge; gaps hide behind them |
| jm:a-recent-lightbulb-moment-in-my-math-academy-work | A Recent Lightbulb Moment in my Math … | placement | 2025-07: speeding up the diagnostic's question-pool selection about twentyfold for custom courses |
| jm:critique-of-paper-an-astonishing-regularity-in-student-learning-rate | Critique of Paper: “An astonishing regularity in … | speed, science | 2023-11: disputes a paper claiming learners learn at similar rates; its method hides differences |
| jm:people-differ-in-learning-speed-not-learning-style | People Differ in Learning Speed, Not Learning … | speed, science | 2024-01: book chapter: people differ in speed and working memory, not style; same practice, different amounts |
| jm:the-key-to-learning-fast | The Key to Learning Fast | speed, graph | 2024-10: fast learning comes from less friction, mainly from knowing prerequisites |
| jm:why-learning-efficiency-is-so-important | Why Learning Efficiency is Such a Big … | speed | 2025-02: higher efficiency lifts the point where progress per effort becomes too low to continue |
| jm:mental-overtraining-is-a-thing | Q&A: Is Mental Overtraining A Thing? | speed, science | 2025-09: high cognitive load without recovery can cause overtraining symptoms |
| jm:a-grade-level-of-learning-can-be-compressed-much-shorter-than-a-year | A Grade Level of Learning Can Be … | speed | 2025-10: a year of school content fits in far less time when wasted time is removed |
| jm:learning-rate-differences-exist | Learning Rate Differences Exist | speed | 2026-01: about 2x learning-rate spread between 25th and 75th percentiles, likely underestimated |
| jm:how-to-think-about-learning-efficiency | How to Think About Learning Efficiency | speed | 2026-09: analogy: same distance, faster road; efficiency depends on conditions like prerequisites |
| jm:learn-math-much-faster | Learn Math Much Faster | speed, selection | 2026-09: raise learning without more time by working only on what the learner is ready for |
| jm:the-math-death-spiral-how-knowledge-gaps-lead-to-student-failure | The Math Death Spiral: How Knowledge Gaps … | remediation | 2024-07: accumulated gaps reach a tipping point where learners give up |
| jm:if-youre-making-silly-mistakes-then-you-need-more-practice | If You’re Making Silly Mistakes Then You … | remediation, science | 2024-10: careless errors signal too little practice; error rates compound up the hierarchy |
| jm:your-missing-foundations-will-wait-for-you | Your Missing Foundations Will Wait For You | remediation | 2025-03: skipped prerequisites eventually block progress |
| jm:the-least-efficient-learning-strategy | The Least Efficient Learning Strategy | remediation | 2025-08: ask which prerequisite is missing, not whether you are dumb |
| jm:why-focus-on-filling-in-prerequisite-knowledge | Q&A: Why focus on filling in prerequisite … | remediation, graph | 2025-09: explicit prerequisites help most where learners generalise less on their own |
| jm:how-learning-debt-starts | How Learning Debt Starts | remediation | 2026-01: learning debt begins when adults let compensating hacks slide |
| jm:math-academy-podcast-6-part-1 | Why Can’t College Students Do Middle School … | remediation | 2026-01: podcast: college students lacking middle-school maths |
| jm:math-academy-podcast-6-part-3 | Learning Debt and Skill Insolvency (podcast #6, … | remediation, speed | 2026-01: podcast: learning debt; accuracy (assessment and non-assessment, averaged) calibrates the learner |
| jm:students-dont-need-a-million-different-explanations | Students Don’t Need a Million Different Explanations | remediation, lessons | 2026-05: the apparent need for other explanations is usually missing prerequisites |
| jm:a-math-concept-doesnt-need-different-explanations | A Math Concept Doesn’t Need Different Explanations | remediation, lessons | 2026-09: needing many explanations usually signals missing prerequisites, not a bad explanation |
| jm:learning-debt-compounds | Learning Debt Compounds | remediation | 2026-09: uncorrected workarounds become debts that grow with time |
| jm:silly-mistakes-mean-you-need-more-practice | Silly Mistakes Mean You Need More Practice | remediation | 2026-09: inconsistent basic skills must be shored up before stacking harder ones |
| jm:the-ghost-of-learning-gaps-past | The Ghost of Learning Gaps Past | remediation | 2026-09: unlearned times tables make everything later harder |
| jm:the-potholes-of-learning | The Potholes of Learning | remediation | 2026-09: finding a blocking gap mid-topic and fixing it |
| jm:they-hate-the-cognitive-friction-of-missing-prerequisites | They Hate the Cognitive Friction of Missing … | remediation | 2026-10: dislike of maths is mostly friction from missing prerequisites |
| jm:the-utility-of-gamification-in-learning | The Utility of Gamification in Learning | xp | 2024-02: book chapter: game elements raise learning, engagement and enjoyment |
| jm:record-for-most-work-done-on-math-academy-on-a-single-date-as-of-july-2024 | Record for Most Work Done on Math … | xp | 2024-07: a record day of 834 XP, roughly 834 minutes of work |
| jm:what-is-the-highest-sustainable-daily-xp-on-math-academy | What’s the Highest Sustainable Daily XP on … | xp | 2024-07: about 50-60 XP a day, i.e. minutes of serious work, is sustainable |
| jm:timescales-for-tracking | Timescales For Tracking | xp | 2024-10: track effort, consistency, progress and transformation on different timescales |
| jm:self-reported-study-time-is-incredibly-unreliable | Self-Reported Study Time is Incredibly Unreliable | xp | 2024-12: self-reported study time includes much idle time |
| jm:we-are-working-on-streaks | We’re Working On Streaks! | xp | 2025-01: streaks measure habit, not progress, but help with showing up |
| jm:how-to-get-learners-to-perceive-their-progress | How to Get Learners to Perceive Their … | xp | 2025-02: help learners see progress by comparing with where they were months ago |
| jm:is-there-a-maximum-daily-math-study-duration | Q&A: Is there a maximum daily math … | xp, speed | 2025-05: more productive volume gives more progress, short of burnout |
| jm:a-little-gamification-can-go-a-long-way | A Little Gamification Can Go A Long … | xp | 2025-12: light game framing alone, without elaborate mechanics, can lift engagement |
| jm:math-academy-podcast-5-part-2 | Getting Kids To Do Hard Things (podcast … | xp | 2025-12: podcast: motivating kids to do hard work, including gamification |
| jm:the-optimal-training-schedule | The Optimal Training Schedule | xp, science | 2026-10: about thirty minutes four days a week of full-effort work is enough for real progress |
| jm:who-does-what-at-math-academy | Q&A: Who Does What at Math Academy | content, overview | 2024-08: roles: content team writes lessons, worked examples and questions; Skycak builds the algorithms |
| jm:the-future-of-proof-based-courses-on-math-academy | The Future of Proof-Based Courses on Math … | content | 2024-09: the curriculum is still being built out toward proof-based courses |
| jm:the-future-of-math-facts-practice-on-math-academy | The Future of Math Facts Practice on … | content, quizzes | 2024-11: plans for timed fact-retrieval practice extending beyond times tables |
| jm:yes-you-need-to-be-automatic-on-math-facts | Yes, You Need to be Automatic on … | facts | 2025-10: facts recall needed at every level; rapid flashcard-style training announced as coming |
| jm:when-should-students-memorize-math-facts | When Should Students Memorize Math Facts? | facts | 2024-10: grasp roughly what a fact means before memorising it |
| jm:students-need-to-memorize-math-facts | Students Need To Memorize Math Facts | facts | 2026-01: recomputing a fact trains the procedure, not recall of the fact |
| jm:why-4x8-and-6x8-are-perhaps-surprisingly-some-of-the-hardest-multiplication-facts-for-students-to-remember | Why 4x8 and 6x8 Are … Hardest … | facts | 2024-05: related facts interfere; learn them apart, then mix |
| jm:what-happens-when-students-dont-know-their-math-facts | What Happens When Students Don't Know … | facts | 2026-09: missing facts make later algebra and calculus slow |
| jm:if-you-want-to-learn-algebra-you-need-to-have-automaticity-on-basic-arithmetic | If You Want to Learn Algebra … | facts, speed | 2024-05: automaticity on arithmetic; understanding, untimed, then timed practice |
| jm:the-future-of-multistep-tasks-on-math-academy | The Future of Multistep Tasks on Math … | content, xp | 2024-11: plans for multistep tasks that combine learned skills |
| jm:what-is-the-limiting-factor-to-producing-more-courses-more-quickly | Q&A: What’s the limiting factor to MA … | content | 2025-09: new course types need new infrastructure: coding, test prep, proofs, fact drills |
| jm:math-academy-podcast-7-part-1 | 2025 in Review: Content Production (podcast #7, … | content | 2026-02: podcast: 2025 content releases |
| jm:8-failure-modes-to-watch-out-for-in-math-learning-resources | 8 Failure Modes to Watch Out for … | content, lessons | 2026-10: lists eight ways learning materials waste effort, starting with missing scaffolding between steps |
| jm:the-counterintuitive-nature-of-effective-learning-strategies | The Counterintuitive Nature of Effective Learning Strategies | science, reviews | 2022-09: spacing and mixing feel odd in teaching conversation but work |
| jm:how-can-you-reconcile-cognitive-activation-with-cognitive-load-minimization | Q&A: How Can You Reconcile Cognitive Activation … | science, lessons | 2023-10: reconciles demanding tasks with keeping cognitive load low |
| jm:study-sessions-should-be-short-and-frequent-as-opposed-to-long-and-sparse | Study Sessions Should be Short and Frequent … | science, xp | 2023-11: short frequent sessions build habit, keep focus and limit forgetting |
| jm:blooms-two-sigma-problem | Bloom’s Two-Sigma Problem | science | 2024-01: Bloom's finding that tutored students outperform almost all classroom students |
| jm:cognitive-science-of-learning-how-the-brain-works | Cognitive Science of Learning: How the Brain … | science | 2024-01: book chapter: sensory, working and long-term memory and how information flows between them |
| jm:effective-learning-requires-intense-effort | Effective Learning Requires Intense Effort | science | 2024-01: book chapter: testing, repetition and computation are effortful and necessary |
| jm:the-story-of-the-science-of-learning | The Story of the Science of Learning | science | 2024-01: book chapter: the science is advanced; practice in schools lags |
| jm:tips-for-learning-math-effectively | Tips for Learning Math Effectively | science, repetition | 2024-01: four pillars: solve problems, build on prior work, review, and well-spaced quality practice |
| jm:a-brief-history-of-mastery-learning | A Brief History of Mastery Learning | science, overview | 2024-02: book chapter: history of mastery learning, its proven gains and why schools rarely adopt it |
| jm:active-learning-if-youre-active-half-the-time-thats-still-not-enough | Active Learning: If You’re Active Half the … | science | 2024-02: elite skaters spend far more practice time active than passive; half active is too little |
| jm:cognitive-science-of-learning-developing-automaticity | Cognitive Science of Learning: Developing Automaticity | science | 2024-02: book chapter: automaticity frees working memory for higher-level thinking |
| jm:cognitive-science-of-learning-interleaving | Cognitive Science of Learning: Interleaving (Mixed Practice) | science | 2024-02: book chapter: mixed practice beats blocked practice, which gives false mastery |
| jm:cognitive-science-of-learning-minimizing-associative-interference | Cognitive Science of Learning: Minimizing Associative Interference | science, selection | 2024-02: book chapter: similar items learned close together interfere; separate them in time |
| jm:cognitive-science-of-learning-minimizing-cognitive-load | Cognitive Science of Learning: Minimizing Cognitive Load | science, lessons | 2024-02: book chapter: overload when task load exceeds working memory; scaffold in small steps |
| jm:cognitive-science-of-learning-spaced-repetition | Cognitive Science of Learning: Spaced Repetition (Distributed … | science, repetition | 2024-02: book chapter: spaced reviews consolidate memory and slow forgetting |
| jm:cognitive-science-of-learning-the-testing-effect | Cognitive Science of Learning: The Testing Effect … | science, quizzes | 2024-02: book chapter: retrieval beats rereading and combines with spacing |
| jm:deliberate-practice-the-most-effective-form-of-active-learning | Deliberate Practice: The Most Effective Form of … | science | 2024-02: book chapter: deliberate practice as the strongest form of active learning |
| jm:the-neuroscience-of-active-learning-and-automaticity | The Neuroscience of Active Learning and Automaticity | science | 2024-02: book-era post: neural basis of active learning and automaticity |
| jm:what-counts-as-active-learning | What Counts as Active Learning? | science | 2024-02: book chapter: every learner must be engaged on all material |
| jm:active-learning-and-cognitive-load | The Goal of Active Learning is NOT … | science | 2024-05: active learning aims at retrieval while keeping cognitive load low, not raising it |
| jm:the-vicious-cycle-of-forgetting | The Vicious Cycle of Forgetting | science, repetition | 2024-05: moving material to long-term memory requires unaided retrieval |
| jm:when-does-the-learning-happen | When Does the Learning Happen? | science | 2024-05: learning is a gain in a reproducible skill, built by active practice |
| jm:which-cognitive-psychology-findings-are-solid-that-can-be-used-to-help-students-learn-better | Which Cognitive Psychology Findings are Solid, That … | science | 2024-05: the robust, widely replicated cognitive strategies |
| jm:following-along-vs-learning | “Following Along” vs Learning | science | 2024-07: being able to follow material is not learning; reproducing and using it is |
| jm:how-to-know-when-you-are-practicing-at-the-edge-of-your-ability | How to Know When You are Practicing … | science, selection | 2024-07: signs that practice is too hard, not only too easy |
| jm:the-anatomy-of-effective-practice | The Anatomy of Effective Practice | science | 2024-07: effective practice is active, individual, repetitive, with feedback, at the edge |
| jm:the-greatest-breakthrough-in-the-science-of-education-over-the-last-century | The Greatest Breakthrough in the Science of … | science | 2024-07: working memory versus long-term memory explains effective teaching |
| jm:the-pedagogically-optimal-way-to-learn-math | The Pedagogically Optimal Way to Learn Math | science, selection | 2024-07: deliberate practice over chasing hardest problems |
| jm:critique-of-paper-the-problems-with-deliberate-practice | Critique of Article: “The Problems With Deliberate … | science | 2024-08: rebuts an article against deliberate practice |
| jm:fast-correct-answers-do-matter-in-mathematics | Fast, Correct Answers Do Matter in Mathematics | science, quizzes | 2024-08: speed and accuracy on low-level skills matter because they free working memory |
| jm:resolving-confusion-about-deliberate-practice | Resolving Confusion about Deliberate Practice | science | 2024-08: clarifies "edge of ability" and per-rep adjustment in deliberate practice |
| jm:true-active-learning-means | True active learning means… | science | 2024-08: active learning means every learner engaged on every item |
| jm:ways-people-get-retrieval-practice-wrong | The 2 Most Common Ways that People … | science | 2024-08: retrieval needs prior encoding and must be unaided |
| jm:what-implies-learning | What Implies Learning | science | 2024-09: engagement, effort or comfort do not imply learning; measured gains do |
| jm:complete-individualization-an-often-forgotten-yet-critical-component-of-true-deliberate-practice | Complete Individualization: an Often-Forgotten yet Critical Component … | science | 2024-10: studies of parts of deliberate practice omit full individualisation and understate it |
| jm:if-you-dont-practice-retrieving-information-from-memory-it-dissipates-almost-entirely | If you don’t practice retrieving information from … | science | 2024-10: looking things up instead of recalling leaves almost nothing retained |
| jm:the-importance-of-automaticity-is-blatantly-obvious-yet-weirdly-controversial-in-education | The Importance of Automaticity is Blatantly Obvious … | science | 2024-10: automaticity on foundations matters in any hierarchical skill |
| jm:automaticity-is-the-road-to-intuition | Automaticity is the Road to Intuition | science | 2024-11: automaticity and intuition describe the same deeply known state; reps build both |
| jm:how-to-get-stuff-to-stick-in-your-brain | How To Get Stuff To Stick In … | science | 2024-11: always try recalling before looking something up |
| jm:its-good-to-self-explain-but-you-still-need-to-solve-problems | It’s Good to Self-Explain, But You Still … | science | 2024-11: self-explanation helps but does not replace solving problems |
| jm:a-sanity-check-for-effective-study-techniques | A Sanity Check for Effective Study Techniques | science | 2024-12: test study habits by imagining an unforgiving quiz at the end of each session |
| jm:active-problem-solving-is-where-the-learning-happens | Active Problem-Solving is Where The Learning Happens | science | 2024-12: easy fluency while reading is not learning; solving problems is |
| jm:comfortable-fluency-in-consumption-is-not-a-proxy-for-learning | Comfortable Fluency in Consumption is Not a … | science | 2024-12: smooth reading is passing through working memory; retention needs later retrieval |
| jm:the-best-mental-model-for-serious-structured-learning | The Best Mental Model for Serious Structured … | science | 2024-12: serious study is like hard physical training |
| jm:try-to-recall-from-memory | Try to Recall From Memory | science | 2024-12: try recall before checking a reference; peek only at the needed piece |
| jm:you-can-effectively-turn-long-term-memory-into-an-extension-of-working-memory | You Can Effectively Turn Long-Term Memory Into … | science | 2024-12: automatic low-level skills extend effective working memory |
| jm:deliberate-practice-has-a-strict-definition | Deliberate Practice Has a Strict Definition | science | 2025-01: deliberate practice needs individualised feedback cycles at the edge of ability |
| jm:retrieval-practice-is-f-ing-obvious | Retrieval Practice is F*cking Obvious | science | 2025-01: retrieval-based practice beats re-reading, with no real debate in the research |
| jm:what-learning-actually-is-at-a-concrete-physical-level-in-the-brain | What Learning Actually Is – at a … | science | 2025-01: learning as lasting change in neural connections |
| jm:challenges-one-might-encounter-while-leveraging-effective-pedagogical-techniques | Challenges One Might Encounter While Leveraging Effective … | science | 2025-03: responses to a tutor's list of practical problems applying evidence-based techniques |
| jm:variety-by-way-of-repetition | Variety by Way of Repetition | science | 2025-04: one focused mission still yields variety |
| jm:dont-bloat-the-feedback-loop | Don’t Bloat the Feedback Loop | science, lessons | 2025-06: practice needs high rep volume; slow group activities give too few reps |
| jm:recall-first-reason-second | Recall First, Reason Second | science | 2025-06: to build automaticity, recall a result before deriving it |
| jm:an-ml-model-is-a-decent-first-order-approximation-of-a-human-learner | A ML Model is a Decent First-Order … | science | 2025-08: human learners share ML failure modes such as poor generalisation and wasted data |
| jm:the-need-to-practice-retrieving-from-memory | The Need to Practice Retrieving From Memory | science | 2025-08: retention means regenerating from memory, so practise that |
| jm:math-academy-podcast-8-part-2 | Failure Modes in Teaching (podcast #8, Part … | science | 2026-03: podcast: teaching failure modes such as missing fluency |
| jm:recall-before-rereading | Recall Before Rereading | science | 2026-04: recall first, reread only to check |
| jm:being-talked-at-is-not-learning | Being Talked at for an Hour Is … | science | 2026-05: listening to an hour of talk is not effective practice |
| jm:a-good-grade-is-not-equal-to-mastery | A Good Grade is Not Equal to … | science | 2026-09: high test marks after cramming do not show durable mastery |
| jm:all-learning-comes-down-to-memory | All Learning Comes Down to Memory | science | 2026-09: learning, even deep understanding, is memory; against anti-memorisation advice |
| jm:much-practice-little-progress | Much Practice, Little Progress | science | 2026-09: time spent near a skill is not practice of it |
| jm:practice-more-often-not-longer | Practice More Often, Not Longer | science, xp | 2026-09: several short sessions a week beat one long one |
| jm:the-case-for-mastery-learning | The Case for Mastery Learning | science | 2026-09: fixed time gives varied results; mastery learning fixes results and varies time |
| jm:why-you-need-to-interleave-practice | Why You Need to Interleave Practice | science, reviews | 2026-09: blocked practice gives away which method to use; mixing forces that choice |
| jm:effective-learning-requires-deliberate-practice | Effective Learning Requires Deliberate Practice | science | 2026-10: learning centres on effortful practice aimed at improving performance |
| jm:students-need-to-recall-information | Students Need to Recall Information | science | 2026-10: reminding students of prior material robs them of retrieval |
| jm:taking-detailed-notes-does-not-cause-learning | Taking Detailed Notes Does Not Cause Learning | science | 2026-10: copying notes is not learning; retrieval is |
| jm:the-8-laws-of-learning | The 8 Laws of Learning | science | 2026-10: Wooden's list: explain, demonstrate, imitate, then repeat many times |
| jm:can-you-automate-a-math-teacher | Can You Automate a Math Teacher? | overview | 2023-10: argues the teaching job can be automated for many students, with large gains |
| jm:leveraging-cognitive-learning-strategies-requires-technology | Leveraging Cognitive Learning Strategies Requires Technology | overview, science | 2024-02: book chapter: teachers cannot apply these strategies at scale; software must |
| jm:the-tip-of-math-academys-technical-iceberg | The Tip of Math Academy’s Technical Iceberg | overview, fire, selection | 2024-06: the expert system hides many edge cases and counterintuitive effects |
| jm:why-not-just-learn-from-a-textbook | Why Not Just Learn from a Textbook, … | overview | 2024-07: why self-study from textbooks or open courses is less efficient |
| jm:a-thermodynamic-engine-that-converts-mental-effort-into-knowledge | A Thermodynamic Engine that Converts Mental Effort … | overview | 2024-09: frames the system as an engine turning effort into skill; points to the technical write-ups |
| jm:max-efficiency-learning-in-a-nutshell | Max-Efficiency Learning in a Nutshell | overview, fire, selection | 2024-10: summary: bite-size problems, implicit credit to components, task choice along the graph |
| jm:how-i-would-go-about-learning-a-subject-where-no-full-fledged-adaptive-learning-system-is-available | How I Would Go About Learning an … | overview, science | 2024-11: what to do without an adaptive system, e.g. LLM-assisted self-study, and its limits |
| jm:a-huge-component-of-learning-system-design | A Huge Component of Learning System Design | overview | 2025-04: the system must stay robust to emotional reactions learners have to hard training |
| jm:math-academy-podcast-1 | The Long Game: Building Minds and Machines … | overview | 2025-10: podcast: ML course status and wider topics |
| jm:math-academy-is-the-digital-cognitive-equivalent-of-a-physical-gym | For a While, YouTube Thought I Was … | overview | 2025-11: usage and retention data look like a gym's |
| jm:math-academy-podcast-2 | Teach Like Your Life Depends On It … | overview, lessons | 2025-11: podcast: how a tutor would teach if their life depended on it |
| jm:math-academy-podcast-3 | Waging War on Mediocrity: Tales From the … | overview, xp | 2025-11: podcast: getting new ideas past school bureaucracies |
| jm:the-core-of-a-super-efficient-learning-process | The Core of a Super-Efficient Learning Process | overview, lessons | 2025-11: short explicit instruction, immediate practice with feedback until solid, then mix and review |
| jm:math-academy-podcast-5-part-1 | Building Without Bloat (podcast #5, Part 1) | overview | 2025-12: podcast: team and building without bloat |
| jm:math-academy-podcast-7-part-2 | Earning the Right to Scale (podcast #7, … | overview | 2026-02: podcast: scaling lessons, including task-processing load |
| jm:how-to-compress-learning | How To Compress a Grade Level’s Worth … | overview, placement, selection | 2026-03: seven steps: diagnose, graph, mastery gating, minimal doses, spaced review, new work replacing old review |
| jm:math-academy-podcast-8-part-1 | Role of Teachers in the Math Academy … | overview | 2026-03: podcast: role of teachers when the system handles mechanics |
| jm:math-academy-podcast-clip-transcripts | Math Academy Podcast Clip Transcripts | overview | 2026-05: transcribed podcast clips on many topics |
| jm:short-video-transcripts | Short Video Transcripts | overview | 2026-05: transcripts of short videos on many learning topics |
| jm:math-academy-podcast-9 | From Families to Schools (podcast #9) | overview | 2026-06: podcast: from families to schools |
| jm:the-main-value-proposition-of-math-academy | The Main Value Proposition of Math Academy | overview | 2026-09: known learning strategies are finally applied together by the system |
| jm:the-math-academy-way-faq | The Math Academy Way FAQ | overview, lessons, repetition, quizzes, placement, xp | 2026-10: FAQ from the book covering the whole practice experience; key reference |

## Sources by area

Where each area of the spec should look first. Book sections, then posts, most important first;
**primary** marks the sources a note-taker must read in full. Pages from p. 6 to p. 20 are the
table of contents and never count as coverage. Dates matter when sources disagree: the book is a
2024 draft; `jm:the-math-academy-way-faq` (2026-10) is a later revision of the book's FAQ part
(pp. 397–468) and wins over it. The book-draft posts (marked "book chapter" in the table above)
repeat book chapters: cite the book.

`podcast` adds little mechanism to any area (mostly motivation, history, one remark that the graph
links each point of failure to weak prerequisites); use it only for colour.

### graph

- **primary** book pp. 69–80 (Ch. 4): topics, lessons split into knowledge points, key
  prerequisites per knowledge point, encompassings, the frontier.
- **primary** book pp. 367–368: how encompassing weights are set (fractional, per link).
- book pp. 300–301: key prerequisites tracked per part of each lesson (used for remediation).
- book pp. 241–244 (Ch. 16 Layering): why topics build on one another.
- book pp. 391–394 (Ch. 32): core vs supplemental topics, the foundations sequence.
- book pp. 469–480 Glossary (entries for topic, knowledge point, key prerequisite, encompassing).
- book p. 502 note on knowledge spaces (theory background only).
- **primary** jm:how-math-academy-creates-its-knowledge-graph: topic scope, how prerequisite and
  encompassing links are chosen.
- **primary** jm:the-most-important-thing-to-understand-about-building-educational-knowledge-graphs,
  jm:math-academy-podcast-4-part-1, jm:math-academy-podcast-4-part-2: knowledge points, key
  prerequisites, limits on prerequisites per topic, changing a live graph.
- jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures: the graph as the
  spaced-repetition model sees it.
- jm:the-double-edged-nature-of-hierarchical-knowledge, jm:why-knowledge-graphs-are-so-powerful,
  jm:can-math-academys-structure-be-used-to-teach-other-subjects, jm:thoughts-about-prerequisite-knowledge:
  background and rationale.

### lessons

- **primary** book pp. 74–76: lesson structure; each knowledge point has a worked example then
  questions; failing twice at the same knowledge point triggers remedial reviews.
- **primary** book pp. 299–301 (Ch. 21): failed lesson is paused, other work in between, re-attempt;
  second failure at the same place gives key-prerequisite reviews. Pass rates on first and second
  tries.
- **primary** jm:the-math-academy-way-faq, sections Active Learning/Scaffolding and Remediation
  (later version of book pp. 397–403 and 416–420).
- book pp. 207–214 (Ch. 13 Mastery Learning): only serve lessons whose prerequisites are mastered.
- book pp. 217–223 (Ch. 14): learning staircase, micro-scaffolding, expertise reversal (worked
  examples fade).
- book pp. 278–280: lessons are blocked practice, one KP at a time; reviews and quizzes micro-interleave, and breadth-first paths macro-interleave across lessons.
- book p. 435 (and the FAQ post's XP section): failing twice at the same worked example; how often
  referring back to the example affects grading.
- jm:different-students-need-different-amounts-of-practice, jm:student-bite-size-vs-curriculum-portion-size:
  practice amount follows performance.
- jm:the-core-of-a-super-efficient-learning-process, jm:math-academy-podcast-6-part-2,
  jm:math-academy-podcast-2, jm:math-academy-podcast-7-part-2: short instruction then practice
  with feedback; short problems; not too many new topics in one day.
- **Thin:** the exact in-lesson pass rule (how many questions per knowledge point, how many wrong
  answers end a lesson) is not stated in the book's main text. Grep the FAQ post and podcast
  transcripts for "in a row", "knowledge point", "fail", "wrong"; expect a gap.

### repetition

- **primary** book pp. 363–374 (Ch. 29 HSRS deep dive), especially pp. 372–374: the per-topic
  model, repetitions, pass/fail deltas, decay, speed terms.
- **primary** jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures (2023-10):
  the main technical description; compare with Ch. 29 and note any differences.
- book pp. 251–267 (Ch. 18): why spacing, compression, calibration per student and topic,
  spaced repetition vs spiralling.
- book pp. 285–286 (Ch. 20): reviews are retrieval, spaced retrieval.
- jm:the-math-academy-way-faq, Spaced Repetition section (later version of book pp. 404–413).
- jm:review-should-feel-challenging, jm:long-term-retention-requires-short-term-forgetting,
  jm:spaced-repetition-might-as-well-be-called-wait-training: why intervals grow and recall should
  be effortful.
- jm:the-vision-for-version-2-of-math-academys-spaced-repetition-system (2025-10): planned
  changes; a later source, but describes a plan, not the method in use.
- **Thin:** concrete interval numbers and initial values. Ch. 29 gives formulas in words; check
  whether the 2023 post gives more numbers.

### fire

- **primary** book pp. 363–369: FIRe; credit flows down to encompassed topics, failure penalties
  flow up to encompassing topics; setting encompassing weights; non-ancestor encompassings.
- **primary** jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures: the same
  text (the weighted diagrams are images, absent from the copy: no worked numbers), plus the
  speed < 1 rule and HN clarifications.
- book pp. 263–264: no incoming implicit credit when learning speed < 1.
- book pp. 383–385: full-encompassing chains, theoretical maximum and minimum learning efficiency.
- book pp. 77–78, 260–261, 405–413: implicit repetition in plain terms, reviews "knocked out" by
  later lessons.
- book p. 373: how failed repetitions change the model (also repetition).
- jm:max-efficiency-learning-in-a-nutshell, jm:the-tip-of-math-academys-technical-iceberg:
  summaries, edge cases.
- jm:paper-idea-a-theory-of-optimal-learning-efficiency-in-hierarchical-knowledge-structures:
  formal framing only.
- **Thin:** the discount rules (when implicit credit is reduced, e.g. for speed or early
  repetitions) are spread over a few lines; grep the book and the 2023 post for "discount".

### selection

- **primary** book p. 369, pp. 260–262 and pp. 385–386 (repetition compression): choose tasks whose
  implicit credit covers the most due reviews; p. 262 adds fending off future reviews and climbing
  evenly; p. 77 the smallest covering set.
- **primary** book pp. 212–214 and p. 79: new lessons only from the knowledge frontier.
- book pp. 248–249 (Ch. 17 Non-Interference): keep similar topics apart in time.
- book pp. 278–280: macro-interleaving across tasks; why not every topic gets an explicit review.
- book pp. 386–387: the frontier running ahead of due reviews.
- book pp. 313–315: hard rule of a lesson at least ~25% of the time; end-of-course slowdown.
- book pp. 303–304: course topics first, missing foundations when they block progress.
- book p. 272: interleaved review picks topics due or closest to due.
- book pp. 405–406, 409–410, 414–416 (FAQ, same text in the FAQ post): explicit reviews only when
  no knock-out; a lesson forced every ~3 reviews; spread across the skill tree.
- book pp. 391–394: core topics prioritised.
- jm:the-math-academy-way-faq, Task Dashboard section (later version of book pp. 421–422): reviews
  vanish when lessons knock them out; balancing reviews and new lessons.
- jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures,
  jm:max-efficiency-learning-in-a-nutshell, jm:how-to-compress-learning,
  jm:why-knowledge-graphs-are-so-powerful, jm:dont-hold-students-hostage-to-the-calendar.
- jm:math-academy-podcast-7-part-2: limits on stacking dependent new topics in one day.
- jm:math-academy-podcast-6-part-3: the same-day throttle is calibrated by accuracy.
- **Thin:** no algorithm is published for the mix of lessons, reviews and quizzes in the task
  queue, nor for ranking frontier topics. Grep the book for "task", "queue", "dashboard",
  "prioritiz" and expect gaps.

### reviews

- **primary** book pp. 404–413 FAQ Spaced Repetition, and its later version in
  jm:the-math-academy-way-faq: when explicit reviews appear, their relation to implicit credit,
  follow-up reviews after quizzes.
- book pp. 278–279: reviews interleave the original problem types and component skills.
- book p. 300 and pp. 416–417: remedial reviews (after a failed lesson, after a missed quiz
  question).
- book pp. 372–374: what counts as a passed repetition.
- jm:review-should-feel-challenging, jm:go-through-the-question-bank-breadth-first-not-depth-first,
  jm:the-vision-for-version-2-of-math-academys-spaced-repetition-system (reference material during
  reviews).
- book p. 182 (about 4 questions per review, adaptive), pp. 222–223 (no worked example, mixed
  problems), p. 272 (review the due topics), p. 414 (order of right and wrong decides a pass),
  p. 464 (review questions come from the lesson's pool, never one already answered).
- jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures HN section (3–5 questions),
  jm:math-academy-podcast-7-part-1 and jm:math-academy-podcast-6-part-3 (reviews untimed,
  non-assessment accuracy), jm:math-academy-podcast-2 (no worked example in reviews).
- **Thin:** the content and length of a review task (how many questions, from which knowledge
  points, what counts as passing) is barely described. Grep "review" around pp. 278–279, 405–413
  and the FAQ post; expect gaps.

### quizzes

- **primary** book pp. 403–404 (FAQ) and the later FAQ post (same text): quizzes cover all learned
  topics, are timed, fully interleaved, difficulty calibrated to 80–85% accuracy, followed by
  reviews on missed questions and a retake.
- book p. 223 (no scaffolding, timed, no reference), p. 130 (questions like lesson ones),
  pp. 278–279 (no explicit review needed before a topic is quizzed), pp. 285–294 (Ch. 20: testing
  effect, broad mixture p. 288, timed only after untimed success, retake if less than well p. 293).
- book p. 300 and p. 405: every missed quiz question -> immediate review on its topic.
- book p. 322 and p. 324: retake with different but similar questions; p. 313 re-attempts.
- book p. 427 (no reference), p. 448 (one topic per question; conditional credit), p. 458 (no
  priming), p. 463 (no topic list), pp. 464–465 (no "I don't know"), p. 467 (time-out marks
  unanswered wrong, no do-over, ~30 XP window), p. 410 (topic difficulty from quiz results).
- jm:frequent-low-stakes-quizzes-are-such-a-powerful-learning-tool,
  jm:8-failure-modes-to-watch-out-for-in-math-learning-resources and
  jm:why-not-just-learn-from-a-textbook ("say, 15 minutes every couple days"; retake with new
  problems), jm:math-academy-podcast-6-part-3 and jm:math-academy-podcast-clip-transcripts
  (assessment vs non-assessment accuracy, averaged), jm:math-academy-podcast-9 (retake with new
  questions, 30 XP window), jm:math-academy-podcast-7-part-1 (quizzes as a limited dose).
- **Thin:** quiz trigger/frequency, length, time limit, topic choice, the calibration mechanism and
  the retake threshold are not given as numbers (only illustrative "15 minutes", "7–12 questions").

### placement

- **primary** book pp. 375–382 (Ch. 30): few questions, knowledge confidence, conditional
  completion, conservative vs aggressive edge, supplemental diagnostics, choosing questions.
- **primary** jm:the-math-academy-way-faq, Diagnostics section (later version of book pp. 443–449;
  adds one entry: questions chosen for information gain, about half answered right).
- book pp. 79–80, p. 214, pp. 303–304: diagnostic finds the frontier, also tests foundations.
- book pp. 368–369 and p. 411 (mastery floor bounds what the diagnostic assesses).
- book p. 417 (and FAQ post): how fast a failed task peels back the knowledge profile after the
  diagnostic, depending on evidence; pp. 440–441: conditionally completed credit, diagnostic after
  a break; pp. 464–465: "I don't know" only on the diagnostic; glossary pp. 470, 471, 479.
- jm:a-recent-lightbulb-moment-in-my-math-academy-work: the diagnostic pool (compress, then select
  during the exam).
- jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures (HN replies): new
  diagnostic after a break; answers flow through the graph rather than a Bayesian model.
- jm:its-easy-to-think-you-know-the-prerequisites-when-in-fact-you-dont, jm:how-to-compress-learning,
  jm:the-future-of-proof-based-courses-on-math-academy (planned "I already know this" button).
- **Thin:** no question-selection formula or stopping rule with numbers; time weighting has no
  threshold. The posts add little; expect gaps.

### speed

- **primary** book pp. 370–373: student-topic learning speeds (ratio of ability speedup to
  difficulty slowdown; ability = recency-weighted accuracy propagated through the graph, with a
  neighbourhood prior; difficulty = population assessment accuracy) and how they scale
  spaced-repetition updates.
- **primary** book pp. 262–264: calibrating to students and topics (2x/0.5x example, speed < 1
  shuts off implicit credit, only observed performance counts).
- **primary** jm:math-academy-podcast-6-part-3 (~15:00–24:30): accuracy is the main signal;
  assessment and non-assessment accuracies averaged; per-topic accuracy propagated.
- book pp. 383–389 (Ch. 31): learning efficiency, work multipliers, pace^0.1 relation, benchmarks.
  Glossary p. 475 (learning efficiency, learning rate), p. 308.
- book pp. 105–114 (Ch. 7): people differ in learning speed.
- book p. 302: preventative remediation uses speed.
- book FAQ pp. 403, 405–406, 409, 440 (superseded by the FAQ post, same text): quizzes set the pace,
  review wave, reviews spread out with performance, completion date.
- jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures,
  jm:cognitive-science-of-learning-spaced-repetition (older wording),
  jm:people-differ-in-learning-speed-not-learning-style (book chapter),
  jm:different-students-need-different-amounts-of-practice,
  jm:student-bite-size-vs-curriculum-portion-size,
  jm:critique-of-paper-an-astonishing-regularity-in-student-learning-rate,
  jm:learning-rate-differences-exist, jm:thoughts-about-prerequisite-knowledge,
  jm:paper-idea-a-theory-of-optimal-learning-efficiency-in-hierarchical-knowledge-structures,
  jm:math-academy-podcast-1 (right/wrong is the current input).
- **Thin:** no functional form from accuracy to speed, no recency weighting, no propagation weights;
  topic difficulty needs population data; timing is never an input.

### remediation

- **primary** book pp. 299–306 (Ch. 21): corrective, preventative, foundational, content remediation.
- **primary** book pp. 416–420 FAQ Remediation, superseded by the FAQ post's Remediation section:
  pause and retry, key-prerequisite reviews, then lessons, slow peel-back.
- book pp. 75–76: worked example of targeted remedial review.
- book p. 404: quiz follow-up reviews and retake; p. 293 and p. 300 (each missed quiz question ->
  remedial review; retake if less than "well").
- book p. 211, p. 313: retry another day; re-attempt with new questions after a delay.
- book p. 377, p. 417, p. 440, p. 448, glossary p. 470: conditionally completed topics fall back
  fast; well-evidenced topics are peeled back slowly (anti-gaming, also p. 312).
- book p. 409 (struggle slows pace, more frequent reviews), p. 431 (warning signs: more than 1 in
  10 lessons failed), p. 435 and p. 467 (twice at the same worked example -> prerequisite reviews
  before the re-attempt), p. 466 (never lower the bar), p. 474 and p. 479 (glossary).
- book pp. 127–131: causes of struggle (missing foundations, practice, motivation).
- jm:individualized-spaced-repetition-in-hierarchical-knowledge-structures ("plateaus", 2023
  wording of the trigger), jm:different-students-need-different-amounts-of-practice ("a day's
  rest"), jm:the-most-important-thing-to-understand-about-building-educational-knowledge-graphs
  (key prerequisites per knowledge point).
- jm:math-academy-podcast-6-part-3: planned final exam, retake after remediation below about 90%;
  throttle after repeated failures.
- jm:aha-moments-indicate-missing-prerequisites, jm:why-focus-on-filling-in-prerequisite-knowledge,
  jm:the-math-death-spiral-how-knowledge-gaps-lead-to-student-failure,
  jm:if-youre-making-silly-mistakes-then-you-need-more-practice,
  jm:silly-mistakes-mean-you-need-more-practice,
  jm:students-dont-need-a-million-different-explanations: rationale.
- jm:math-academy-podcast-6-part-1: only about university remedial courses; context, no mechanism.

### xp

- **primary** book pp. 307–315 (Ch. 22): 1 XP about one minute of focused work, scaled awards
  by performance band, penalties, closing loopholes, progress vs XP.
- **primary** book pp. 433–442 FAQ XP and Practice Schedules, superseded by the FAQ post's
  sections of the same name.
- book pp. 387–389: pace (XP per weekday), efficiency multiplier, course XP benchmarks, minimum pace.
- book pp. 49–50 (course length in XP), pp. 152–153 (optional weekly leaderboards), p. 406 (lower
  pace -> wave of reviews), p. 419 (pass without full XP), pp. 431–432 (warning signs: negative XP,
  half or fewer XP per minute), p. 440 (completion date), p. 451, p. 467 (30 XP quiz window).
- book pp. 345–352 (Ch. 26), p. 499: habits, streaks (in progress).
- jm:what-is-the-highest-sustainable-daily-xp-on-math-academy, jm:timescales-for-tracking,
  jm:we-are-working-on-streaks, jm:how-to-get-learners-to-perceive-their-progress,
  jm:the-utility-of-gamification-in-learning (book chapter), jm:math-academy-podcast-5-part-2,
  jm:math-academy-podcast-2 (negative XP, honeymoon penalty ramp ~48:55), jm:study-sessions-should-be-short-and-frequent-as-opposed-to-long-and-sparse,
  jm:self-reported-study-time-is-incredibly-unreliable, jm:is-there-a-maximum-daily-math-study-duration,
  jm:record-for-most-work-done-on-math-academy-on-a-single-date-as-of-july-2024, jm:math-academy-podcast-3
  (class XP targets and accountability), jm:the-future-of-multistep-tasks-on-math-academy (100 XP per multistep),
  jm:the-optimal-training-schedule, jm:practice-more-often-not-longer, `podcast` (course XP totals).
- **Thin (confirmed in S2.xp):** no source gives per-task XP values, band thresholds, bonus size or
  the penalty trigger; only the honeymoon ramp (podcast-2) has numbers.

### content

- **primary** book pp. 74–76: knowledge point = worked example plus questions; difficulty rises
  through the lesson.
- **primary** book pp. 217–223 (Ch. 14): small steps, scaffolding, fading worked examples.
- book pp. 304–306: content remediation (fixing lessons from data).
- book pp. 397–403 and the FAQ post: worked examples, why answers are short, reference material.
- book pp. 380–382: what makes a good diagnostic question.
- book pp. 449–458 FAQ Curriculum.
- jm:how-math-academy-creates-its-knowledge-graph, jm:math-academy-podcast-4-part-2,
  jm:simple-representative-concrete-examples, jm:8-failure-modes-to-watch-out-for-in-math-learning-resources,
  jm:math-academy-podcast-7-part-1 (answer formats, multiple choice), jm:the-future-of-multistep-tasks-on-math-academy,
  jm:you-can-explain-anything-if-you-break-it-into-small-enough-steps, jm:who-does-what-at-math-academy.
- book p. 165: lesson = introduction + 3–4 KPs, "10+" questions with full solutions per KP.
- book pp. 176, 182, 189: minimum effective dose of explanation, ~3 practice per worked example.
- book pp. 243–244: a lesson covers every problem type of its topic; application, connection and
  multi-part topics. book p. 448: one topic per multistep/quiz question.
- book pp. 299–300, 418, 428, 436, 464, 466 (FAQ): no hints, no re-explanation, solution after
  every graded answer, answer-position check, review questions from the lesson's pool.
- jm:math-academy-podcast-6-part-2 (problems of one to two minutes),
  jm:the-biggest-lever-you-can-pull-to-make-learning-fun-is-to-not-overwhelm-the-learner (feedback
  on every problem), jm:short-video-transcripts (hints as crutch; concrete examples first),
  jm:the-pedagogically-optimal-way-to-learn-math, jm:the-future-of-proof-based-courses-on-math-academy.
- **Thin:** answer formats (multiple choice, free response, dynamic select) appear only in
  jm:math-academy-podcast-7-part-1 (09:35–34:00).

### facts

- **primary** jm:the-future-of-math-facts-practice-on-math-academy: the one design source (small
  sets, per-question timing, misses re-asked later, hardest facts, prerequisite facts first).
- **primary** book pp. 400–401 / jm:the-math-academy-way-faq (automaticity paragraph after the
  layering answer): recalculating learners need flashcard-style practice built into the system.
- jm:yes-you-need-to-be-automatic-on-math-facts, jm:math-academy-podcast-1 (~1:59–2:06),
  jm:fast-correct-answers-do-matter-in-mathematics and
  jm:if-you-want-to-learn-algebra-you-need-to-have-automaticity-on-basic-arithmetic (timed only
  after untimed success), book pp. 288–289, book pp. 247–248 and
  jm:why-4x8-and-6x8-are-perhaps-surprisingly-some-of-the-hardest-multiplication-facts-for-students-to-remember
  (interference), book pp. 384–385 (flashcards and plain spaced repetition),
  jm:math-academy-podcast-7-part-1 (rapid-fire problem practice in SAT prep),
  jm:math-academy-podcast-8-part-2 (~52:30, a times-table check at five seconds a question).
- Colour: jm:when-should-students-memorize-math-facts, jm:students-need-to-memorize-math-facts,
  jm:what-happens-when-students-dont-know-their-math-facts, jm:the-future-of-proof-based-courses-on-math-academy,
  jm:what-is-the-limiting-factor-to-producing-more-courses-more-quickly, book p. 236.
- **Status:** every source through the FAQ of 2026-10 gives fact practice as being built, with a
  described design; the SAT prep rapid-fire practice is described as live (2026-02) with no rules.
