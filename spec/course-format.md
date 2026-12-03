# Course format, version 2

A **course package** is a folder of plain YAML files that people write and review. `omalearn
course build` validates it and writes a **course pack**: one JSON file that every front end loads.
The pack is the YAML normalised to JSON (same field names), plus `format`, `contentVersion` (a
SHA-256 of the pack's canonical JSON without that field) and the topics in a stable order.
Optional lists a topic leaves out (`encompasses`, `interferesWith`) stay out of the pack.

A package says `format: 2` in `course.yaml`. A package without it is **format 1**, the older
format: it still checks, builds and loads, and the few places where the two differ are marked
below and gathered in "Format 1". The graph rules come from `spec/method/graph.md` (statement
ids such as GRAPH.16).

```
my-course/
  course.yaml
  topics/
    <topic-id>.yaml      one file per topic of the graph; the file name is the topic id
  media/                 optional images referenced from Markdown, relative paths
```

The topic files form one knowledge graph. In format 2 the course is the topics `course.yaml`
lists; every other topic file is a topic of the graph **outside the course**: on the course's
mastery floor (taken as learned, GRAPH.33), or a **foundation**, an earlier topic the course rests
on that is not on the floor (GRAPH.34).

Text fields are **Markdown** (CommonMark) with optional TeX math between `$…$` or `$$…$$`.
A package may hold several courses over its one graph (GRAPH.2): the first is `course.yaml`'s
own, and `courses` lists the others (format 2 only; see "Courses of a package").

A course is in one language. A translation is a separate course whose `translationOf` names the
original's id and whose topic ids match it, so learners can switch without losing progress.

This file says what a course may contain. How a lesson must be written (how many knowledge
points, the introduction, examples, question stems, five-option multiple choice, solutions and
voice) is in [`lesson-style.md`](lesson-style.md).

## `course.yaml`

| Field | Type | Required | Meaning |
|---|---|---|---|
| `format` | 1 or 2 | no, default 1 | `2` for this format; leaving it out means format 1 |
| `id` | string `[a-z0-9][a-z0-9.-]*` | yes | Globally unique; use a reverse-domain or `author.name` prefix |
| `version` | semver string | yes | The course's own version |
| `title` | string | yes | |
| `description` | Markdown | no | |
| `language` | BCP 47 tag | yes | e.g. `nb`, `en`, `pt-BR` |
| `translationOf` | course id | no | |
| `authors` | list of strings | yes | |
| `licence` | SPDX id | yes | e.g. `CC-BY-4.0` |
| `topics` | list of topic ids | yes | The course's own topics; order is the suggested teaching order. Other topic files are outside the course (format 1: every topic file is listed here) |
| `masteryFloor` | list of topic ids | no | Topics outside the course that every learner of it is taken to have learned, with everything they rest on (GRAPH.33). None of them, and nothing they rest on, may be in `topics` (format 1: they are listed in `topics` too, and the course is `topics` less the floor and all it rests on) |
| `multisteps` | list of multisteps | no | The course's multistep tasks, in the order they are offered (CONT.30, CONT.35). See below |
| `next` | course id | no | Format 2. The course a learner is promoted into on finishing this one (GRAPH.37): a course of this package |
| `promotionOnly` | bool | no, default false | Format 2. Reached only by promotion (GRAPH.38). The first course is where a new learner starts, so it may not be |
| `holistic` | bool | no, default true | Format 2. `false`: the course has no holistic mode (GRAPH.40) |
| `practiceTest` | map | no | Format 2. The course has practice tests for the outside exam it prepares for (QUIZ.47): `questions`, the full test's number of questions (a whole number from 1 to 1000); `minutes`, its time limit (above 0); `scores`, the estimated score for each number right from 0 to `questions` (`questions` + 1 numbers). Without it the course never offers a practice test |
| `courses` | list | no | Format 2. The package's further courses, below |

### Multistep

One longer task built on a shared context (CONT.30): a run of questions, each linked to one topic
of the graph, answered in order (CONT.44).

| Field | Type | Required | Meaning |
|---|---|---|---|
| `id` | string | yes | Unique among the course's multisteps |
| `title` | string | yes | |
| `context` | Markdown | yes | The shared situation, shown before the first question and beside every question |
| `required` | bool | no, default false | A required multistep must be passed for the course to be complete (CONT.49) |
| `questions` | list of items, ≥1 | yes | Each an item as in a topic (format-2 rules, `id` unique within the multistep) with one more field, `topic`: the topic id it is linked to. No two questions link to the same topic (CONT.30, CONT.31). Usually 8 to 13 questions |

A multistep is offered once its linked topics are all learned (CONT.35, CONT.50); its answers are
practice on their linked topics (CONT.45).

### Courses of a package

Each entry of `courses` is a course over the same topic files:

| Field | Type | Required | Meaning |
|---|---|---|---|
| `id` | string `[a-z0-9][a-z0-9.-]*` | yes | Distinct from the package's `id` and every other course's |
| `title` | string | yes | |
| `description` | Markdown | no | |
| `topics` | list of topic ids | yes | The course's own topics, as `topics` above; each needs its `module` (GRAPH.32) |
| `masteryFloor` | list of topic ids | no | As above, for this course |
| `next`, `promotionOnly`, `holistic`, `practiceTest` | | no | As above |

The courses share one learner profile (spec/record-format.md). The `next` links form a sequence:
finishing a course promotes the learner along it (GRAPH.37). The courses that lead to a course
through `next` links are its lower courses (GRAPH.39); their topics, with all they rest on, that
are not the course's own, its foundations or on its floor are its holistic topics, which the
learner may switch on as extra foundations (GRAPH.40). The graph rules below hold for every
course, each with its own topics and floor; a topic outside one course may be inside another.
A package without `courses` is one course, as before.

Multisteps are listed at the top of `course.yaml` only, beside the first course, and
belong to it: its required multisteps are part of its completion (CONT.49, GRAPH.37).

## `topics/<id>.yaml`

| Field | Type | Required | Meaning |
|---|---|---|---|
| `title` | string | yes | |
| `prerequisites` | list of topic ids or `{topic, weight}` | yes (may be empty) | The direct prerequisites: topics of the graph, in the course or outside it; the links must not form a cycle (GRAPH.9). `weight` (0 to 1) is an explicit encompassing weight: the share of the prerequisite a problem of this topic exercises, so that work here credits it by that share (GRAPH.22). Without `weight` the pair has no explicit weight and this link passes no credit (GRAPH.26); write 0 for a prerequisite that is needed but deliberately never credited (GRAPH.25). Format 1: a prerequisite without `weight` has weight 0.3, and the pack writes it out |
| `strand` | string | no | Broad area; the planner spreads work across strands |
| `module` | string | yes for a topic of the course | Its module: the course's topics are partitioned into modules (GRAPH.32). A module name means one module across the whole graph, whichever course a topic is in. A topic outside the course (such as a foundation) may name one; a topic without a module is a module of its own. Format 1: optional, and a topic without one is a module of its own |
| `level` | number | no, default 0 | Position on the course's difficulty scale |
| `lessonMinutes` | number | no, default 5 | Expected time for the lesson |
| `core` | bool | no, default true | False for a supplemental topic. The mark is the topic's, the same in every course. Every topic of the graph that a core topic rests on, directly or not, is core too, in the course or outside it: foundations and floor topics included (GRAPH.35). A course of two or more topics holds some of each kind (GRAPH.41) |
| `intro` | Markdown | no | Shown before the first knowledge point |
| `encompasses` | list of `{topic, weight}` | no | Explicit weights to topics that are not direct prerequisites: an earlier topic this one rests on indirectly (such as a key prerequisite further back), or a topic it practises without needing it first (GRAPH.24, GRAPH.27). `weight` (0 to 1, format 1: above 0) is the share practised, as for `prerequisites`. A topic is linked at most once across `prerequisites` and `encompasses` (GRAPH.23). The weights must not form a cycle, alone or with the prerequisites, and a topic never encompasses one that rests on it (GRAPH.29) |
| `interferesWith` | list of topic ids | no | Topics easily confused with this one (one side is enough). They are not taught close together, and once both are learned some reviews and quizzes mix their questions so the learner must tell them apart |
| `knowledgePoints` | list, ≥1 | yes | See below |
| `provenance` | `{draftedBy: human\|ai, sources: [..], reviewedBy: [..]}` | yes | So readers can see how the material was made |

### Knowledge point

| Field | Type | Required | Meaning |
|---|---|---|---|
| `id` | string | yes | Unique within the topic |
| `title` | string | yes | |
| `keyPrerequisites` | list of topic ids | yes when the topic has prerequisites | The earlier topics this point uses most directly; remediation for this point goes there (GRAPH.15, GRAPH.20). Each is a direct prerequisite of the topic or rests behind one (GRAPH.17). A topic with prerequisites lists at least one for every point (GRAPH.16); one with none may list none. Format 1: optional, a warning when missing |
| `explanation` | Markdown | no | |
| `example` | `{problem, steps: [{goal?, text}], answer}` | yes (CONT.31) | Its one worked example. Format 1: optional, a load warning when missing (CONT.37) |
| `items` | list | yes | Questions: the point's bank, from which every task (lesson, review, quiz, diagnostic) draws at random (CONT.12). At least one must be one that can be asked (CONT.31); a bank of 10 or more is the aim, and fewer is a style warning counting only items that can be asked (CONT.13). Format 1: at least 3 items |

### Item

Every item has `id` (unique within the topic), `kind`, `prompt` (Markdown) and `solution`
(Markdown, required and not blank: the full solution, shown after every answer, right or wrong;
CONT.18, CONT.31). Every kind is checked by rule (CONT.22).

| `kind` | Extra fields | Checked by |
|---|---|---|
| `choice` | `options: [Markdown]` (at least 2), `correct: index` (one right option) | The chosen option is the right one. Options are shown in one fixed order per item, drawn from the item's identity rather than the session (CONT.24, CONT.25) |
| `select` | `blanks: [{options: [Markdown] (at least 2), correct: index, misconceptions?}]` (at least 1); the prompt marks each blank once, where it belongs, as `[[1]]` to `[[n]]` (counted from 1 in the order of `blanks`), in text or inside TeX math such as an equation, a system or a matrix entry | Drop-down blanks inside the text, answered at once and graded as one: right only if every blank holds its right option. Each blank's options have their own fixed order (CONT.42, CONT.25) |
| `text` | `accept: [string]`, `caseSensitive: bool` (default true), `normalize: [whitespace, punctuation, diacritics]` (default `[whitespace]`) | Exact match against any accepted answer once spacing and the way an operator sign is typed are set aside, and whatever else the author sets aside with `caseSensitive: false` or `normalize` (CONT.26, CONT.48) |
| `number` | `value: number or "a/b"` (a fraction of whole numbers, for a value no decimal writes), `unit: string` | The same value exactly, written in the course language's notation (`,` or `.`) as a decimal or a fraction: for `0.5`, `0.5`, `1/2` and `2/4` are right and `0.51` is not (CONT.26) |
| `expression` | `value: string` (the expected expression), `forms: [string]` (optional) | The same value as `value` at fixed sample points of its variables (single letters), at the points where `value` has one; with `forms`, the answer must also be written as one of them, compared with spacing and the way an operator sign is typed set aside (`·` `×` `*` or a left-out multiplication sign, `−` or `-`); order, brackets and case count, and a sign between two numbers is not left out (CONT.26). Expressions use `+ - * / ^`, `·` `×` `÷` `−`, `²` `³`, brackets, `sqrt(…)` or `√`, `π`, numbers in the course notation and implicit products (`2x`, `x(x+1)`). Each form must have the value of `value` |
| `stepped` | `parts: [item]` (at least 2), each a `choice`, `select`, `text`, `number` or `expression` item without `id` or `solution` | One question in parts answered in order: right only if every part is right, and it ends at the first wrong part (CONT.27) |

**Wrong-answer notes** (CONT.41). A `choice`, `text`, `number` or `expression` item or part, and
each blank of a `select`, may list `misconceptions: [{match, feedback}]`: `feedback` (Markdown) is
shown, after grading and beside the solution, when the answer is wrong and matches `match`. A
choice or blank matches by option (`match`: an option index other than `correct`); the typed
kinds by value, compared as the answer is (`text` a string, `number` a number or `"a/b"`,
`expression` an expression). A note on a right answer is an error. A stepped question has its
notes on its parts; a select question's notes for its wrong blanks are all shown together, in
blank order. In a quiz
the notes come with the solutions at its end.

An `expression` item is shown like a `text` item, its answer typed. A `stepped` item is shown
part by part (`spec/screens.md`, "Item") and is picked from its knowledge point's items like any
other (CONT.12, CONT.27).

`choice` items count a guessing chance in the models: `1/len(options)`. The other kinds count
none.

## Media

Images live in `media/` and are referenced from any Markdown text by a relative path:
`![Red, yellow and blue](media/primaries.svg)` (PNG, JPEG, GIF, WebP or SVG). The build
embeds each referenced file of at most 200 KB (204 800 bytes) in the pack as a `data:` URL, so a
pack with small images is still one self-contained file. A bigger file keeps its relative
path, which resolves against the folder the pack or package was loaded from: ship `media/`
beside the pack. The desktop app copies that folder to `<data>/courses/<course-id>/media/`
when it adds a course; the web version resolves the path against the course's URL.

On the web, `?course=` takes a pack URL or a package folder URL ending in `/`. For a folder
the page reads `course.yaml`, the `topics/<id>.yaml` it lists and the `media/` files their
text refers to, and builds the pack in the browser; no index file is needed. Front ends pass
media to the core's `buildPack` as bytes (the WebAssembly binding takes them base64-encoded).

## Validation (`omalearn course check`)

Errors: unknown fields, missing required fields, unknown topic ids, a `format` other than 1 or 2,
a topic linking to itself, cycles (through `prerequisites` and `encompasses`), a topic linked
twice, a weight out of range, a topic encompassing one that rests on it (GRAPH.29), a key
prerequisite that is neither a prerequisite nor behind one (GRAPH.17), a choice item with fewer
than 2 options or whose `correct` is out of range, a select item without blanks, with a blank of
fewer than 2 options or other than one right option, or whose prompt does not mark each blank
once (CONT.42), a stepped item with fewer than 2 parts, an expression that does not read or a
form without its value, a note whose `match` does not read as an answer of its kind, a knowledge
point with no item that can be asked, duplicate ids. In format 2 also: a knowledge point without
its worked example, an item without a solution or with a blank one (CONT.31), a choice with other
than one right option (CONT.24), a `number` value that is neither a number nor a fraction, a note
whose `match` is a right answer (CONT.41), and the format-1 fields and kinds below (`selfrated`,
`shuffle`, `tolerance`, `relTolerance`; CONT.36). In any format, a multistep without questions,
a multistep question whose `topic` is not in the graph, or two questions of one multistep linked
to the same topic (CONT.31); its questions follow the format-2 item rules. For the courses of a
package: two courses with one id, a `next` that names no course of the package or links that
form a cycle (GRAPH.37), a first course marked `promotionOnly` (GRAPH.38); in format 1, `next`,
`promotionOnly`, `holistic`, `practiceTest` or `courses` at all. A course's `practiceTest` that is
not a map of exactly `questions`, `minutes` and `scores` as above (QUIZ.47).

The graph rules (errors in format 2, warnings in format 1):

- a knowledge point without key prerequisites in a topic that has prerequisites (GRAPH.16);
- a hole: a topic outside the course with a course topic behind it and another ahead of it,
  along prerequisite links (GRAPH.31);
- a topic of the course that is on the mastery floor, being a floor topic or one a floor topic
  rests on (GRAPH.33);
- a supplemental topic that a core topic rests on, anywhere in the graph: in the course, among
  its foundations or on its floor (GRAPH.35).

An invalid graph is refused whole, with every problem listed (GRAPH.30). Loading a pack applies
the same rules: a format-2 pack that breaks one does not load, and a format-1 pack loads with
them as load warnings.

Warnings: a multistep with fewer than 8 or more than 13 questions (CONT.30), a format-2 course of
two or more topics that are all core or all supplemental, naming the course (GRAPH.41, each course
of a package on its own; a pack of it loads with this as a load warning; format 1: no warning),
topics of the course unreachable from the masteryFloor, items without a solution
(format 1), `provenance.reviewedBy` empty while `draftedBy: ai`, a `promotionOnly` course that no
`next` link leads to (GRAPH.38), and the style warning for a
bank of fewer than 10 items that can be asked (CONT.13).

Loading a pack applies the content rules too (CONT.36): a format-2 pack with a knowledge point
without its example does not load; a format-1 pack loads with a load warning naming each
knowledge point without an example (CONT.37), each item without a solution (CONT.37), each item
that is never asked (CONT.38). A knowledge point with no
item that can be asked does not load in any format, nor does a multistep without questions, with
a question linked to a topic not in the graph or two linked to one topic (CONT.31).

## The pack

`format` is the package's (1 or 2). `topics` holds every topic object of the graph: the course's
topics in `course.yaml` order, then the topics outside the course ordered by id. A format-2 pack
also has `courseTopics`, the course's topic ids as `course.yaml` lists them. Defaults are written
out (`level`, `lessonMinutes`, `core`, `keyPrerequisites`, item fields, each further course's
`masteryFloor`), except that a format-2 prerequisite without `weight` stays without one. A course
with multisteps has `multisteps` as `course.yaml` lists them, with `required` and their questions'
item fields written out and media embedded; a course without them has no `multisteps`, so its
content version is unchanged. `next`, `promotionOnly`, `holistic`, `practiceTest` and `courses` are in the pack
only when `course.yaml` has them, so a one-course package builds as before; the pack's `id` is the
package's, and of its first course. A front end that reads a package folder over the
web fetches the listed topics (of every course) and then, in format 2, the topic files that they
and the floors link to through `prerequisites`, `encompasses` and `keyPrerequisites`.

## Format 1

A package without `format` keeps checking, building and loading as before, and its pack is
unchanged (`format: 1`, the same `contentVersion`). Every item kind and field of format 2 may be
used in it too (`expression`, `stepped`, `select`, `forms`, notes on blanks). It differs from
format 2 in this:

- `topics` lists every topic file, floor topics included; a topic file not listed is an error.
  The course is `topics` less the floor and everything the floor rests on.
- A prerequisite without `weight` has weight 0.3, written out in the pack.
- `module` is optional; a topic without one is a module of its own.
- `encompasses` weights are above 0.
- The graph rules above are warnings, and the pack loads with them as load warnings (CONT.36,
  CONT.39: a point without key prerequisites gets no remedial reviews).
- A knowledge point has at least 3 items; its `example` and its items' `solution` are optional,
  with load warnings when missing (CONT.37).
- `choice` may list several right options (`correct: [indices]`) and `shuffle: false`. A choice
  with other than one right option is never asked (CONT.24, CONT.38), and the pack writes
  `correct` as a list.
- `number` items may have `tolerance` (absolute, default 0) or `relTolerance`; an item with
  either is right within it, one without is checked exactly (CONT.26, CONT.48).
- `text` items default to `caseSensitive: false` (CONT.48).
- `selfrated` items (`answer: Markdown`, `rubric: [string]`, graded by the learner) load but are
  never asked (CONT.21, CONT.38), with a load warning.
- `misconceptions` are wrong-answer notes as above and load without a warning (CONT.40, CONT.41).
  A note whose `match` is graded right by these format-1 rules (within `tolerance` or
  `relTolerance`, or an accepted `text` answer under its case setting) is not an error: it is
  never shown, with a warning naming the item. Notes on a stepped or select question itself
  (rather than its parts or blanks) are never shown, with a warning. An item without a solution
  shows, after grading, right or wrong, the right answer and a matching note (CONT.37).
