# Writing a course

A course is a folder of plain text files that you can read, review and keep in git. The test
course in `tests/fixtures/course` is a tiny one about mixing paint colours; we walk through it
here. The full rules are in [the course format](../spec/course-format.md).

```
course/
  course.yaml
  topics/
    primaries.yaml
    secondaries.yaml
    mixing.yaml
  media/
    primaries.svg
```

## The course

`course.yaml` names the course and lists its topics in teaching order:

```yaml
id: test.colours
version: 1.0.0
title: Colour mixing (test course)
language: en
authors: [OmaLearn tests]
licence: CC0-1.0
topics: [primaries, secondaries, mixing]
```

The id never changes once people study the course: their records are kept by it.

## A topic

Each topic is one small idea in its own file, named by its id. `secondaries.yaml`:

```yaml
title: Secondary colours
prerequisites: [primaries]
intro: Mixing two primaries gives a **secondary colour**.
knowledgePoints:
  - id: name
    title: Name the secondaries
    items:
      - {id: s1, kind: choice, prompt: Which is a secondary colour?, options: [Green, Red, Blue], correct: 0, solution: Green is yellow and blue.}
      - {id: s2, kind: text, prompt: Name the secondary colour made from red and blue., accept: [purple, violet], solution: Purple.}
      - {id: s3, kind: number, prompt: How many secondary colours are there?, value: 3, solution: "Three: green, orange, purple."}
provenance: {draftedBy: human, sources: [], reviewedBy: [tests]}
```

`prerequisites` are what a learner must know first; together they make the map. A prerequisite
also says how much of it the topic practises: a bare id counts as 0.3 of a review each time the
topic is practised. Write `{topic: primaries, weight: 1}` when every question uses it in full,
and `{topic: primaries, weight: 0}` when it is needed only to understand the topic. Keep topics
small: if a lesson needs more than a few minutes, split it. Each knowledge point needs at least
three questions, and every question a solution that shows the reasoning.

The example above is course format 1. A new course writes `format: 2` in `course.yaml`, and then
a few things change (`spec/course-format.md`): `topics` lists only the course's own topics, and
other topic files in `topics/` are earlier topics it rests on, or the mastery floor; every
course topic names its `module`; a knowledge point of a topic with prerequisites names its
`keyPrerequisites`; and a prerequisite without a `weight` gives no credit at all.

Two optional lists say more about how topics relate. `encompasses: [{topic: area, weight: 0.4}]`
says a topic's questions also practise another one, in part, without needing it first: passing
it counts as some practice of that topic. `interferesWith: [area]` says two topics are easily
mixed up; their reviews then sometimes ask both, so the learner practises telling them apart.

Questions come in four kinds. `choice`, `text` and `number` are checked exactly. A `choice`
needs at least three options: with two, a guess is right half the time. `selfrated`
asks for an explanation and shows a model answer and a rubric, as in `mixing.yaml`:

```yaml
- {id: m1, kind: selfrated, prompt: Explain how to make orange., answer: Mix red and yellow., rubric: [Names red, Names yellow], solution: Red and yellow make orange.}
```

A knowledge point can also have an `explanation` and a worked `example` with steps, as in
`primaries.yaml`. Name a common wrong answer in `misconceptions` to answer it directly.

## Text and pictures

Text is Markdown, with maths between `$` signs. Put pictures in `media/` and refer to them by
a relative path. `primaries.yaml` starts:

```yaml
intro: |
  In paint, the **primary colours** are red, yellow and blue.

  ![Red, yellow and blue](media/primaries.svg)
```

## Check, build, try

```
omalearn course check tests/fixtures/course              # every problem, with file and place
omalearn course graph tests/fixtures/course              # the map, as Mermaid
omalearn course preview tests/fixtures/course mixing     # one topic as a learner sees it
omalearn course build tests/fixtures/course colours.json # the pack every app opens
```

Add the folder or the pack on the Courses page, or drop it on the web page. To share a
course, publish the pack, or host the folder and link `?course=https://…/your-course/`.
