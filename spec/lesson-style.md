# Lesson style

These rules say how every OmaLearn lesson is built and written. They are not suggestions. A lesson
that breaks one is wrong and gets fixed, however good it reads. The aim is that two authors
given the same topic write nearly the same lesson, so that quality comes from the rules and not
from taste.

The rules come from a close study of a mature mastery-learning course (screens of lessons,
reviews and quizzes) and from the research behind it: worked examples before practice, one new
element at a time, retrieval with immediate full feedback, and spaced mixed review. Rules marked
**[checked]** are reported by `omalearn course check` as warnings starting with `style:`. The
course format itself allows more, so old courses keep loading, but a course written to these
rules has no style warnings. The rest are checked by a reviewer, using
the checklist at the end.

Words: **must** and **never** are absolute. A *topic* is one lesson. A *knowledge point* (KP) is
one skill inside it. An *item* is one question.

## 1. Scope of a topic

1.1. A topic teaches one procedure or one concept, which a learner can name in four to eight words.
Examples: "Dividing Fractions", "The Distributive Property", "Calculating the Mean of a Data Set".

1.2. The title is in Title Case. It is either a gerund phrase ("Dividing…", "Calculating…",
"Solving…") or a noun phrase starting with "The". Never a question, never a colon.

1.3. If the procedure has more than five variants, split it into two topics (rule 2.1). The first
topic's KPs become prerequisites of the second.

1.4. Everything a topic uses but does not teach must be reachable through `prerequisites`.
A topic never re-teaches a prerequisite. It recalls it in a single "Remember that…" sentence
(rule 3.2).

## 2. Knowledge points

2.1. A topic has usually **3 or 4** KPs; 2 and 5 occur only at the extremes (GRAPH.6). Use 3 as the
default, 4 when the procedure has that many cases, 2 only for a narrow procedure and 5 only when the
topic cannot be split. **[checked: 2 to 5]** The engine itself runs any topic with at least one KP.

2.2. KP 1 is the plainest case of the procedure: the one shown in the introduction.

2.3. Each later KP is the KP before it plus **exactly one** complication. Allowed complications:
- a preparation step before the procedure (writing a whole number as a fraction, converting a
  mixed number, moving terms),
- a larger or more general object (more terms, more digits, a negative),
- a degenerate or edge case (a zero, no solution, an answer that is a whole number).

Two complications at once is two KPs.

2.4. A KP title is the topic's action applied to the KP's case, in Title Case, at most 10 words:
"Dividing a Fraction by a Fraction", "Dividing a Whole Number by a Fraction". A complication may
appear as a suffix: "…by Reorganizing", "…When Factoring Is Required".

2.5. A KP gets its own teaching text (`explanation`) only when its complication is a new idea, not
just an added step. Adding a preparation step is not a new idea. When present, the explanation
follows rules 3.3 to 3.6 and is at most 120 words.

2.6. Every KP has exactly one worked example (section 4) **[checked]** and at least **10** items
(section 5), each with a full solution (LES.4, CONT.13). **[checked]** A KP with fewer items still
runs, reusing items; the shortfall is a warning, not an error (CONT.13). The format itself needs
only one item that can be asked (format 1: at least 3; `course-format.md`).

## 3. The introduction

3.1. The introduction teaches KP 1 and nothing else. It is 60 to 160 words of prose, not counting
display math.

3.2. It opens in one of four ways, with no greeting and no motivation paragraph:
- the rule or definition, stated in one or two sentences;
- "Remember that …", recalling one prerequisite fact the procedure depends on, followed by the
  rule;
- "Consider …", introducing an object;
- "Suppose we want to …", introducing a task.

3.3. Then comes "For example," (or "For example, suppose we want to calculate") and one complete
worked instance, written with the same step script as KP 1's example (rule 4.3) but with different
numbers.

3.4. It ends with the "Therefore, …" sentence that states the result. Optionally, a single
**Caution:** or **Note:** paragraph follows, with the label in bold. Use Caution for the most common
mistake and Note for a fact the learner will need later. Never both.

3.5. No headings, lists, tables or links inside the introduction. A diagram is allowed, and
expected, wherever the idea has a useful visual form (CONT.9); the same holds for examples, items
and solutions.

3.6. The bold weight is used for exactly two things: a term at the point where it is defined
("the **reciprocal**"), and the Caution/Note label.

## 4. Worked examples

4.1. Each KP has one example. Its `problem` is worded exactly like the KP's first item stem
(rule 5.5), with different numbers.

4.2. The example is solved in 2 to 5 steps. Each step does **one** transformation and has a `goal`:
an imperative phrase of at most eight words ("Multiply the numerators and the denominators").

4.3. Each step's text is one sentence of prose, ending in a colon, then one display block with the
transformation. The sentence starts with a fixed connective in this order: **First,** for the
first step; **Now,** for the second; **Then,** for any middle step; **Finally,** for the last.
With only two steps, use First and Finally.

4.4. Inside a display, one line is one transformation. Multi-line displays use `aligned` and are
aligned on the relation sign. The display ends with the sentence's punctuation inside it (a
period or comma).

4.5. The `answer` is one sentence: "Therefore, ⟨original expression⟩ = ⟨result⟩." It repeats the
original problem, never "the answer is".

4.6. The step script (the sentence of each step with the numbers taken out) is the **template**
for the KP. It is used word for word in the introduction (KP 1), in the example, and in the
solution of every item in the KP. A KP that adds a step to the previous KP's script keeps the
previous wording unchanged and adds one sentence; only the connectives move.

4.7. Example numbers are small: whole numbers up to 12 in inputs, up to 100 in intermediate
results, and an answer that is a whole number or a proper fraction with a denominator up to 12
(adjusted per topic, but stated in the generator).

## 5. Items

5.1. Kinds: the four answer formats of CONT.22: multiple choice (`choice`), free response
(`text`, `number` or `expression`), select (`select`, drop-down blanks in the text, CONT.42) and
stepped (`stepped`, CONT.27). `selfrated` is never used: every item is graded by the engine
(CONT.21), and format 2 refuses it in any course.

5.2. The author picks each item's format on its own merits (CONT.23). Free response when options
would hint at the answer or could each be checked back against the problem (a value that can be
substituted, for instance); multiple choice or select when they do neither and either typing the
answer would be a chore (a long or bulky answer) or the working is long enough to invite a small slip,
which an answer matching no option then flags at once (a short answer at the end of a long
computation, for instance); stepped when the final answer is easy to recall or guess,
or the learner must be held to the method (CONT.28). A KP's items may mix formats, and a course
does. Together the items are the KP's bank. In the lesson the KP asks until the learner has 2 right answers or
can no longer get them within 5 questions, so 2 to 5 items (LES.11 to LES.13), each drawn at random
from the bank (CONT.12): any item may be the first one a learner sees. Reviews and quizzes draw
from the same bank (REV.5, QUIZ.15), and so does the diagnostic for the last KP (rule 5.8). Every
item in a KP is therefore the same difficulty.

5.3. Every item in a KP practises exactly that KP: the same template, new numbers. No item
practises two KPs, and no item is a word problem unless the KP is about word problems.

5.4. An item is never easier than the KP's example. Same number ranges (rule 4.7), same count of
steps.

5.5. Stems are fixed per kind (a part of a `stepped` item follows the rule for its own kind):
- `choice`: a direct question, "What is ⟨expression⟩?", or "Which of the following …?" when the
  answer is not a value.
- free response (`text`, `number`, `expression`): a sentence to complete, with the required form in bold:
  "In **simplest form**, ⟨expression⟩ = ". The bold phrase names the exact form the checker
  accepts.

5.6. Stems never use "you", never contain hints, never say "easy", "simple" or "just", and never
refer to the example.

5.7. No two items in a KP have the same answer, and none has the example's answer. **[checked
by the generator]**

5.8. A course has no separate diagnostic questions: the diagnostic asks from the topic's last KP
(CONT.29). Every item of the last KP must therefore work as a diagnostic question. Answered right,
it would satisfy an expert that the whole topic is known, and it exercises the topic's
prerequisites. It is never a trick, and never a long chain of steps that invites slips.

## 6. Multiple choice

6.1. Every `choice` item has exactly **5** options. **[checked]** (The format itself accepts 3 or
more.)

6.2. `shuffle` is never written (format 2 refuses it). The correct option is listed first in the
file (`correct: 0`), which keeps review simple. The learner never sees the written order: each
item shows its options in one fixed order drawn from the item's identity (CONT.25), so the correct
option's position is balanced across the course without the author's help.

6.3. Each of the four distractors is the result of **one named mistake**, written as a YAML comment
beside the item: "multiplied without taking the reciprocal". A distractor with no mistake behind
it is not allowed. The comment is for the reviewer; a mistake worth telling the learner about also
gets a wrong-answer note (rule 7.3).

6.4. Distractors specific to the KP's complication come first (for example "ignored the whole
numbers" in the mixed-number KP), then the topic's general mistakes.

6.5. No option may equal the correct answer in value. In particular, never offer the unsimplified
form of the correct answer: it is not wrong, only unfinished.

6.6. All options have the same form as the correct one (all fractions in simplest form, or all
whole numbers mixed with fractions as they arise). Where the topic has a degenerate answer
("No solution", "Undefined"), it is an option in every item of that KP, right or wrong.

## 7. Solutions (feedback)

7.1. Every item has a `solution`, shown after every answer, right or wrong. **[checked]** There is
one solution per item, never a separate one for a wrong answer; a wrong-answer note (rule 7.3) is
shown beside it, never in its place.

7.2. The solution is the full template from rule 4.6 with the item's numbers, ending with the
"Therefore, …" sentence. It never says "as in the example", never says "Correct!", never praises
or scolds.

7.3. Wrong-answer notes (`misconceptions`) are optional (CONT.41). Each is written in advance for
one wrong answer the author foresees: a wrong option, a wrong option of a drop-down blank, or a
typed answer with a given value. It names in one or two sentences what that answer suggests went
wrong and what to do instead, and follows the voice of rule 7.2 (no scolding). It is shown with the
solution after grading, never before. A note's mistake is the one in the distractor's comment
(rule 6.3); a wrong answer no note foresees gets the solution alone.

## 8. Voice and typography

8.1. First person plural: "we", "let's". Never "you", never "I". **[checked]**

8.2. Present tense, plain declarative sentences. No exclamation marks, jokes, stories, emoji,
rhetorical questions or praise. **[checked: exclamation marks outside math]**

8.3. Mathematics is always in LaTeX: `$…$` inline, `$$…$$` on its own lines for display.
Multiplication is `\times` up to grade 7 and juxtaposition or `\cdot` after it, consistently per
course. Division is `\div` in arithmetic topics. Fractions are `\frac`, never `a/b` in prose.

8.4. American spelling and terms in English courses, matching the grade-level standard the course
names ("greatest common factor", not "highest common factor").

8.5. Numbers inside prose are in math mode too: "their greatest common factor, $3$".

## 9. Generation

9.1. A topic whose items follow a numeric template is **generated**, not typed: a script under
`tools/lessons/` holds the templates, picks the numbers by stated rules, does the arithmetic and
writes the YAML. The YAML carries a header saying so. Fix the generator, never the output.

9.2. The generator states its number rules in code (ranges, "answer is a proper fraction", "the
product needs simplifying in KP 1") and asserts them.

9.3. The generator is deterministic: fixed seeds, so the output is identical on every run.

9.4. `provenance.draftedBy` is `ai` or `human` truthfully. `reviewedBy` stays empty until a person
has read every item and checked it against this file.

## 10. Reviewer checklist

A reviewer signs off a topic (adds their name to `reviewedBy`) only after every answer is yes.

1. Can the topic be named in eight words, and is it one procedure? (1.1)
2. Does each KP add exactly one complication to the one before? (2.3)
3. Does the introduction open with one of the four openings and teach only KP 1? (3.1–3.2)
4. Does every step follow First / Now / Then / Finally, one transformation each? (4.3)
5. Is every solution the template, word for word, with new numbers? (4.6, 7.2)
6. Does every KP have at least 10 items, each at least as hard as its example, each in a format
   whose options give nothing away? (2.6, 5.2, 5.4)
7. Would each item of the last KP, answered right, show that the whole topic is known? (5.8)
8. Does every choice item have five options, each wrong one tied to a named mistake? (6.1, 6.3)
9. Is there no "you", no praise, no exclamation mark anywhere? (8.1–8.2)
10. Did you work every answer by hand? (all)
