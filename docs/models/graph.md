# Knowledge graph and effective weights

Code: `core/src/model/graph.cpp`, `core/include/omalearn/graph.h`. Specification:
`spec/method/graph.md` (GRAPH) and `spec/method/fire.md` (FIRE.6-8). Tests:
`tests/core/method_graph_tests.cpp`, snapshot in `tests/core/method_golden_tests.cpp`.

## Purpose

The graph says what must be known before what, and how much practising one topic exercises
others. Every other model reads it: placement, remediation and task selection follow
prerequisite links, and repetition credit and speed travel along the effective weights.

## Model

A **topic** is one lesson-sized skill. It has 2-5 **knowledge points** (normally 3 or 4), each a
worked example plus practice on one case, ordered from the simplest case upward.

A **prerequisite link** from topic T to topic P says P must be known before T can be learned. It
carries an **encompassing weight** w in [0, 1]: the fraction of P that is exercised when T is
practised, loosely the probability that a random problem from T contains a random problem from P.

- w = 1: every problem in T practises P in full (multiplying fractions practises multiplying
  whole numbers).
- 0 < w < 1: only part of P appears, or only in some problems.
- w = 0: P is needed to understand T but is not practised by it.

### Encompassing weights

In format 2 a prerequisite written without a weight has no explicit weight and passes no credit
(GRAPH.26); write `weight: 0` for one that is needed but deliberately never credited (GRAPH.25).
Format 1 gave such a prerequisite **0.3** (`DEFAULT_PREREQUISITE_WEIGHT`), and its packs carry
that weight written out, so they load unchanged.

An **extra encompassing link** (`encompasses`) from T to A says the same thing for a topic A that
is not a direct prerequisite. It has two uses: a topic that practises another without requiring
it, and correcting the weight that would be inferred for an indirect prerequisite.

A knowledge point names its **key prerequisites**: the earlier topics that step leans on most
directly. They may be several links back, but must be prerequisites of the topic, directly or
indirectly. They are used for remediation.

### Effective weights

Practising T also exercises topics further down. The **effective weight** W(T, A) (FIRE.6) is the
explicit weight on the pair when there is one, whatever the paths give; otherwise the largest
product w(T, C) · W(C, A) over the topics C that T has an explicit weight on. So credit keeps its
size along a chain of weight-1 links, shrinks along partial ones, and the strongest path counts,
not a sum (FIRE.7). There is no cutoff, and W depends on the graph alone (FIRE.8).
`effectiveWeights(graph)` computes every row once; `reachedTopics` reads who an event reaches.

### Order

Topics are stored in a topological order (every topic after its prerequisites and after everything
it encompasses), with ties broken by level and then id (compared byte by byte as UTF-8), so the
order depends only on the content.
Models refer to topics by their index in this order.

## Why this one

The book describes the same structure: prerequisites, key prerequisites, and encompassing weights
set by hand on direct and key prerequisite links, with credit further down inferred by flow. Two
choices here are ours:

- **Weights live on prerequisite links** rather than in a separate list, because nearly every
  encompassing is also a prerequisite. The separate list exists only for the exceptions.
- **A prerequisite that is already implied by another should be left out** (the content check
  does not catch it yet). The graph stays the smallest that says the same thing, and there is
  one place to state how much of a far-back topic is practised: an extra encompassing link.

Alternatives not taken: storing a full topic-by-topic weight matrix (thousands of topics make
that millions of numbers nobody can review), and inferring weights from which items exercise which
skills. The second is attractive because it replaces judgement with counting; it needs items to
be tagged first and is listed under open questions.

## Parameters

| Name | Meaning | Default | Source |
|---|---|---|---|
| `DEFAULT_PREREQUISITE_WEIGHT` | A format-1 prerequisite's weight when the course gives none | 0.3 | Format 1's documented default (`spec/course-format.md`) |

## Interface

- `validateTopics(defs)` lists every problem: unknown or duplicate topics, self-links, weights
  outside [0, 1], cycles, key prerequisites that are not prerequisites.
- `buildGraph(defs)` returns the compiled `Graph` or throws `GraphError` listing them (GRAPH.30).
- `effectiveWeights(graph)`, `effectiveWeight(W, a, b)` and `reachedTopics(W, topic, passed)`
  give W (FIRE.6); `maxProductClosure(links, pinned)` is the strongest-product computation on its own.
- The queries of `spec/method/graph.md`: `learnedTopics`, `isReady`, `knowledgeFrontier`,
  `topicDistance`, `topicKeyPrerequisites`, `moduleOf`, `isLeaf`, `courseFoundations`.

## Tests

- W equals the definition of FIRE.6 evaluated directly on random graphs.
- The result does not depend on the order topics are given in.
- Full weights pass credit unchanged; partial weights multiply with no cutoff; a weight of 0
  passes none; the strongest path wins; extra links add to W and explicit weights override it.
- Every validation problem is reported with the topic it concerns.

## Known weaknesses and open questions

- **Weights are judgement calls** and they drive how many reviews implicit credit saves.  Nothing
  fitted corrects a wrong one; deriving weights from tagged items would.
- **A partial weight repeats the same part.** A weight of 0.3 usually means the same 30% of the
  simpler topic is exercised every time, so the other 70% gets no implicit practice however often
  the advanced topic is reviewed. Quizzes are meant to catch topics that rest on implicit credit.
- **Simulated results used denser graphs than real ones.** In simulation (before the lab was
  removed), the synthetic graphs reached about 41 topics on average against 7 in the real course
  slice, so simulated results at scale should be read with that in mind.
