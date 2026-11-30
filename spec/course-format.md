# Course format, version 1

A **course package** is a folder of plain YAML files that people write and review. `omalearn
course build` validates it and writes a **course pack**: one JSON file that every front end loads.
The pack is the YAML normalised to JSON (same field names), plus `format`, `contentVersion` (a
SHA-256 of the pack's canonical JSON without that field) and the topics in a stable order.
Optional lists a topic leaves out (`encompasses`, `interferesWith`) stay out of the pack.

```
my-course/
  course.yaml
  topics/
    <topic-id>.yaml      one file per topic; the file name is the topic id
  media/                 optional images referenced from Markdown, relative paths
```

Text fields are **Markdown** (CommonMark) with optional TeX math between `$…$` or `$$…$$`.
A course is in one language. A translation is a separate course whose `translationOf` names the
original's id and whose topic ids match it, so learners can switch without losing progress.

This file says what a course may contain. How a lesson must be written (how many knowledge
points, the introduction, examples, question stems, five-option multiple choice, solutions and
voice) is in [`lesson-style.md`](lesson-style.md).

## `course.yaml`

| Field | Type | Required | Meaning |
|---|---|---|---|
| `id` | string `[a-z0-9][a-z0-9.-]*` | yes | Globally unique; use a reverse-domain or `author.name` prefix |
| `version` | semver string | yes | The course's own version |
| `title` | string | yes | |
| `description` | Markdown | no | |
| `language` | BCP 47 tag | yes | e.g. `nb`, `en`, `pt-BR` |
| `translationOf` | course id | no | |
| `authors` | list of strings | yes | |
| `licence` | SPDX id | yes | e.g. `CC-BY-4.0` |
| `topics` | list of topic ids | yes | Every topic in the course; order is the suggested teaching order |
| `masteryFloor` | list of topic ids | no | Topics the learner is assumed to know already |

## `topics/<id>.yaml`

| Field | Type | Required | Meaning |
|---|---|---|---|
| `title` | string | yes | |
| `prerequisites` | list of topic ids or `{topic, weight}` | yes (may be empty) | Must be in the course; the graph must be acyclic. `weight` (0–1, default 0.3) is how much of the prerequisite this topic practises: reviewing this topic credits it by that fraction. Write 0 for a prerequisite that is needed but not practised (docs/models/graph.md, "Encompassing weights") |
| `strand` | string | no | Broad area; the planner spreads work across strands |
| `module` | string | no | A group of closely related topics within a strand |
| `level` | number | no, default 0 | Position on the course's difficulty scale |
| `lessonMinutes` | number | no, default 5 | Expected time for the lesson |
| `core` | bool | no, default true | False for optional enrichment topics |
| `intro` | Markdown | no | Shown before the first knowledge point |
| `encompasses` | list of `{topic, weight}` | no | Topics this one practises without needing them first, or a corrected weight for an indirect prerequisite. `weight` (above 0, at most 1) is the share practised: passing work here reviews that topic by it. The topic is taught after everything it encompasses, so these links may not form a cycle with the prerequisites |
| `interferesWith` | list of topic ids | no | Topics easily confused with this one (one side is enough). They are not taught close together, and once both are learned some reviews and quizzes mix their questions so the learner must tell them apart |
| `knowledgePoints` | list, ≥1 | yes | See below |
| `provenance` | `{draftedBy: human\|ai, sources: [..], reviewedBy: [..]}` | yes | So readers can see how the material was made |

### Knowledge point

| Field | Type | Required | Meaning |
|---|---|---|---|
| `id` | string | yes | Unique within the topic |
| `title` | string | yes | |
| `keyPrerequisites` | list of topic ids | no | The prerequisites this point leans on most (remediation goes there first) |
| `explanation` | Markdown | no | |
| `example` | `{problem, steps: [{goal?, text}], answer}` | no | A worked example |
| `items` | list, ≥3 | yes | Questions; lessons use the first ones, reviews and quizzes draw from all |

### Item

Every item has `id` (unique within the topic), `kind`, `prompt` (Markdown), `solution`
(Markdown, shown after every answer, right or wrong) and optionally `misconceptions`: a list of
`{match, feedback}` where `match` is a wrong answer in the same form as the correct one.

| `kind` | Extra fields | Checked by |
|---|---|---|
| `choice` | `options: [Markdown]` (at least 3), `correct: index or [indices]`, `shuffle: bool` (default true) | Exact match of the chosen set |
| `text` | `accept: [string]`, `caseSensitive: bool` (default false), `normalize: [whitespace, punctuation, diacritics]` (default `[whitespace]`) | Normalised exact match against any accepted answer |
| `number` | `value: number`, `tolerance: number` (absolute, default 0) or `relTolerance`, `unit: string` | Parsed in the course language's notation (`,` or `.`), within tolerance |
| `selfrated` | `answer: Markdown` (model answer), `rubric: [string]` | The learner compares their answer with the model and rates Again/Hard/Good/Easy; Claude may give a second opinion when installed |

`choice` items count a guessing chance in the models: `1/len(options)` with one correct option,
and with several (the learner is told to choose every right answer, so a guess is any set of
two or more options) `1/(2^n − n − 1)` for `n` options. The other kinds count none. A choice
needs at least 3 options: with 2, guessing alone is right half the time, so the mastery rules
would need five right in a row and a single slip would fail the knowledge point; three options
lose little against more (Rodriguez 2005, a meta-analysis of 80 years of item research) and
need only three in a row.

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

Errors: unknown fields, missing required fields, unknown topic ids, a topic linking to itself,
cycles (through `prerequisites` and `encompasses`), a topic linked twice, a knowledge point
with fewer than 3 items, a choice item with fewer than 3 options or whose `correct` is out of
range, duplicate ids.
Warnings: topics unreachable from the masteryFloor, items without a solution, `provenance.reviewedBy`
empty while `draftedBy: ai`.
