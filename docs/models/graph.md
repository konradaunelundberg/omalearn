# Knowledge graph and credit reach

Code: `core/src/model/graph.cpp`, `core/include/omalearn/graph.h`. Tests: `tests/core/engine_tests.cpp`.

## Purpose

The graph says what must be known before what, and how much practising one topic exercises
others. Every other model reads it: the knowledge belief follows prerequisite links, the
memory model spreads review credit along encompassing links, and task selection uses both.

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

A prerequisite written without a weight gets **0.3** (`DEFAULT_PREREQUISITE_WEIGHT`). Most
prerequisites are practised in part by what rests on them, so 0 would throw away the implicit
repetition that makes a dense graph cheap to review; but an author who leaves the weight out has
not judged how much, and the two errors cost differently. Too little credit costs one extra
review; too much lets a topic be forgotten while it is counted as practised. So the default leans
low: under a third of a full review, and with the ladder's `min(1, t / interval)` discount an
on-time lesson climbs P by 0.3 rungs. Write `weight: 0` for a prerequisite that is needed but
not practised, and a higher weight where the author knows better. Packs built before the default
carry their weights written out and are unchanged.

An **extra encompassing link** (`encompasses`) from T to A says the same thing for a topic A that
is not a direct prerequisite. It has two uses: a topic that practises another without requiring
it, and correcting the weight that would be inferred for an indirect prerequisite.

A knowledge point names its **key prerequisites**: the earlier topics that step leans on most
directly. They may be several links back, but must be prerequisites of the topic, directly or
indirectly. They are used for remediation.

### Credit reach

Practising T also exercises topics further down. The **reach** of T is, for every topic A below it,

    reach(T, A) = max over paths from T down to A of the product of the link weights on the path

where the links are prerequisite links and extra encompassing links. Then, for each extra
encompassing link T → A with weight w, reach(T, A) is set to exactly w, whatever the paths give.
Values below the cutoff (0.05) are dropped: such a small share of a review would not move a
review date enough to matter.

So credit travels unhindered along a chain of weight-1 links and fades along partial ones. The
maximum is used, not a sum or a noisy-or across paths, because different paths to the same topic
usually run through the same shared material and are not independent pieces of practice.

Both directions are stored: `encompassed[T]` (what T exercises) for passing credit down, and
`encompassing[A]` (what exercises A) for passing a failure up and for finding tasks that would
cover a due review.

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
| `reachCutoff` | Reach below this is treated as none | 0.05 | Judgement; open question: how small a share still matters to the memory model |
| `DEFAULT_PREREQUISITE_WEIGHT` | A prerequisite's weight when the course gives none | 0.3 | Judgement, leaning low because over-credit costs more than under-credit; see [Encompassing weights](#encompassing-weights) |

## Interface

- `validateTopics(defs)` lists every problem: unknown or duplicate topics, self-links, weights
  outside [0, 1], cycles, key prerequisites that are not prerequisites.
- `buildGraph(defs, options)` returns the compiled `Graph` or throws `GraphError` listing them.
- `maxProductClosure(links, cutoff, pinned)` is the reach computation on its own; the knowledge
  belief reuses it on prerequisite links.

## Tests

- Reach equals a brute-force search over every path on random graphs.
- Upward reach is the exact mirror of downward reach.
- The result does not depend on the order topics are given in.
- Full weights pass credit unchanged; partial weights multiply; a weight of 0 passes none; the
  strongest path wins; extra links add reach and corrections override it.
- Every validation problem is reported with the topic it concerns.

## Known weaknesses and open questions

- **Weights are judgement calls** and they drive how many reviews implicit credit saves. The
  memory model fits one global gain on top of them, which corrects a systematic bias but not an
  individual wrong weight. Deriving weights from tagged items would fix that.
- **A partial weight repeats the same part.** A weight of 0.3 usually means the same 30% of the
  simpler topic is exercised every time, so the other 70% gets no implicit practice however often
  the advanced topic is reviewed. Quizzes are meant to catch topics that rest on implicit credit.
- **Simulated results used denser graphs than real ones.** In simulation (before the lab was
  removed), the synthetic graphs reached about 41 topics on average against 7 in the real course
  slice, so simulated results at scale should be read with that in mind.
