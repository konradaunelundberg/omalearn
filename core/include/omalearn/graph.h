// The knowledge graph: topics, the links between them, and how far practice on one
// topic reaches into others. Specification: docs/models/graph.md.
#pragma once

#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace omalearn {

/** A topic's id, UTF-8. Ids are ordered byte by byte. */
using TopicId = std::string;

/** A link to another topic, by id, as written by an author. */
struct WeightedLink
{
    TopicId topic;
    /** In [0, 1]. See `TopicDef::prerequisites` for what the number means. */
    double weight = 0;
    /**
     * False for a format-2 prerequisite written without a weight: the pair has no explicit
     * weight (GRAPH.23, GRAPH.26) and `weight` is 0.
     */
    bool explicitWeight = true;
};

/** One step of a lesson: a worked example plus practice on that one case. */
struct KnowledgePointDef
{
    std::string id;
    /**
     * The earlier topics this step leans on most directly. They may lie several links
     * back. Used for remediation when a learner is stuck on this step.
     */
    std::vector<TopicId> keyPrerequisites;
};

struct TopicDef
{
    TopicId id;
    /** Broad area, e.g. "numbers" or "algebra". Used to spread work across areas. */
    std::string strand;
    /** A group of closely related topics within a strand, e.g. "fractions". */
    std::string module;
    /** Position on a common difficulty scale. For school maths this is the grade. */
    double level = 0;
    /** Core topics are the ones much later material depends on; they are taught first (GRAPH.35). */
    bool core = false;
    /** Minutes of focused work a typical serious learner needs for the lesson. */
    double lessonMinutes = 0;
    /**
     * Topics that must be known before this one can be learned.
     *
     * The weight is the encompassing weight: the fraction of the prerequisite that is
     * exercised when this topic is practised. 1 means every problem here practises the
     * prerequisite in full; 0 means the prerequisite is needed to understand this topic
     * but is not practised by it.
     */
    std::vector<WeightedLink> prerequisites;
    /**
     * Implicit-practice links that are not direct prerequisites: a topic that practises
     * another without requiring it, or a correction of the weight that would otherwise be
     * inferred for an indirect prerequisite. Empty when absent.
     */
    std::vector<WeightedLink> encompasses;
    std::vector<KnowledgePointDef> knowledgePoints;
    /** Topics easily confused with this one; they should not be taught close together. */
    std::vector<TopicId> interferesWith;
};

/** A link to another topic by its index in `Graph::topics`. */
struct Link
{
    int topic = 0;
    double weight = 0;
};

using LinkRows = std::vector<std::vector<Link>>;

/**
 * A validated graph, ready for the models. Topics are referred to by index into
 * `topics`, which is in topological order: every topic comes after all its
 * prerequisites and after everything it encompasses.
 */
struct Graph
{
    std::vector<TopicDef> topics;
    /** Only ever looked up, never iterated, so its order does not matter. */
    std::unordered_map<TopicId, int> indexOf;
    /** Direct prerequisites of each topic. */
    LinkRows prerequisites;
    /** Topics that list each topic as a direct prerequisite. */
    LinkRows dependents;
    /**
     * Credit reach, downward: for each topic, every topic that practising it implicitly
     * exercises, with the fraction exercised. Direct and indirect; never the topic itself.
     */
    LinkRows encompassed;
    /** Credit reach, upward: for each topic, every topic whose practice exercises it. */
    LinkRows encompassing;

    int size() const { return static_cast<int>(topics.size()); }
    /** The index of a topic, or nothing if the graph has no such topic. */
    std::optional<int> find(const TopicId &id) const;
};

/**
 * What is wrong with a set of topic definitions. `code` is one of: "duplicate-id",
 * "unknown-topic", "self-link", "duplicate-link", "weight-out-of-range", "bad-number",
 * "no-knowledge-points", "duplicate-knowledge-point", "cycle",
 * "key-prerequisite-not-ancestor", "weight-reversed"; and from `validateCourse`:
 * "no-key-prerequisites", "course-hole", "floor-in-course", "supplemental-ancestor".
 */
struct GraphProblem
{
    std::string code;
    TopicId topic;
    std::string message;
};

/** Thrown by `buildGraph` when the definitions are invalid. */
class GraphError : public std::runtime_error
{
public:
    explicit GraphError(const std::vector<GraphProblem> &problems);
    std::vector<GraphProblem> problems;
};

struct GraphOptions
{
    /** Implicit credit below this fraction is treated as none. Absent: the default. */
    std::optional<double> reachCutoff;
};

constexpr double DEFAULT_REACH_CUTOFF = 0.05;

/**
 * The encompassing weight of a prerequisite written without one (a bare id, or no
 * `weight`) in a course pack of format 1, which documented it as that format's explicit
 * default. Format 2 has no default: such a pair has no explicit weight (GRAPH.26). Learning a topic exercises what it builds on, so implicit review is on by
 * default; 0.3 leans low because over-crediting lets a topic be forgotten unseen, while
 * under-crediting only costs an extra review. Authors write `weight: 0` to turn it off.
 * The reasoning is in docs/models/graph.md, "Encompassing weights".
 */
constexpr double DEFAULT_PREREQUISITE_WEIGHT = 0.3;

/** Every way in which a set of topic definitions fails to form a usable graph. */
std::vector<GraphProblem> validateTopics(const std::vector<TopicDef> &defs);

/**
 * The graph rules a course pack of format 2 enforces and format 1 only warns about
 * (spec/course-format.md): key prerequisites wherever a topic has prerequisites (GRAPH.16),
 * no hole in the course (GRAPH.31), no course topic on the mastery floor (GRAPH.33) and core
 * topics closed under ancestors in the course (GRAPH.35). `defs` is the whole graph; links
 * to unknown topics are skipped and cycles are tolerated, so every violation is listed
 * alongside those of `validateTopics` (GRAPH.30).
 */
std::vector<GraphProblem> validateCourse(const std::vector<TopicDef> &defs, const std::vector<TopicId> &course,
                                         const std::vector<TopicId> &masteryFloor);

/** Validates the definitions and compiles them. Throws `GraphError` if they are invalid. */
Graph buildGraph(const std::vector<TopicDef> &defs, const GraphOptions &options = {});

/** Flags by index: the topics in `start` and everything they rest on, directly or not. */
std::vector<bool> withFoundations(const Graph &graph, const std::vector<int> &start);

/**
 * For each node, the strongest path to every node it can reach, where the strength of
 * a path is the product of its link weights. Paths weaker than `cutoff` are dropped.
 *
 * `direct[i]` must only link to indices below `i` (std::range_error otherwise).
 * `pinned[i]`, if given, fixes the result for those pairs regardless of what the paths say.
 */
LinkRows maxProductClosure(const LinkRows &direct, double cutoff, const LinkRows &pinned = {});

} // namespace omalearn
