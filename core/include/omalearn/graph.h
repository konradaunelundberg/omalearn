// The knowledge graph: topics, the links between them, and the effective weights by which
// practice on one topic reaches into others. Specification: spec/method/graph.md (GRAPH) and
// spec/method/fire.md (FIRE.6-8).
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

/**
 * The encompassing weight of a prerequisite written without one (a bare id, or no
 * `weight`) in a course pack of format 1, which documented it as that format's explicit
 * default (spec/course-format.md, format 1). Format 2 has no default: such a pair has no
 * explicit weight (GRAPH.26).
 */
constexpr double DEFAULT_PREREQUISITE_WEIGHT = 0.3;

/** Every way in which a set of topic definitions fails to form a usable graph. */
std::vector<GraphProblem> validateTopics(const std::vector<TopicDef> &defs);

/**
 * The graph rules a course pack of format 2 enforces and format 1 only warns about
 * (spec/course-format.md): key prerequisites wherever a topic has prerequisites (GRAPH.16),
 * no hole in the course (GRAPH.31), no course topic on the mastery floor (GRAPH.33) and core
 * topics closed under ancestors anywhere in the graph (GRAPH.35). `defs` is the whole graph; links
 * to unknown topics are skipped and cycles are tolerated, so every violation is listed
 * alongside those of `validateTopics` (GRAPH.30).
 */
std::vector<GraphProblem> validateCourse(const std::vector<TopicDef> &defs, const std::vector<TopicId> &course,
                                         const std::vector<TopicId> &masteryFloor);

/**
 * The warning for a course of two or more topics that are all core or all supplemental, naming
 * the course; empty when it holds both kinds or fewer than two topics (GRAPH.41). Format 2 only.
 */
std::string coreBalanceWarning(const std::vector<TopicDef> &defs, const std::vector<TopicId> &course,
                               const std::string &courseId);

/** Validates the definitions and compiles them. Throws `GraphError` if they are invalid. */
Graph buildGraph(const std::vector<TopicDef> &defs);

/** Flags by index: the topics in `start` and everything they rest on, directly or not. */
std::vector<bool> withFoundations(const Graph &graph, const std::vector<int> &start);

/**
 * For each node, the strongest path to every node it can reach, where the strength of
 * a path is the product of its link weights (FIRE.7). Paths of strength 0 are not kept.
 *
 * `direct[i]` must only link to indices below `i` (std::range_error otherwise).
 * `pinned[i]`, if given, fixes the result for those pairs regardless of what the paths say.
 */
LinkRows maxProductClosure(const LinkRows &direct, const LinkRows &pinned = {});

// --- Queries of spec/method/graph.md for the new engine. Sets over the graph are flags by
// topic index; lists of topics are indices in increasing order.

/**
 * The learned topics for graph purposes (GRAPH.12): those `credited` (passed, placed or
 * conditionally placed, as the caller's learner state says) and those on the mastery floor,
 * which holds `masteryFloor` and every ancestor of it (GRAPH.33).
 */
std::vector<bool> learnedTopics(const Graph &graph, const std::vector<bool> &credited, const std::vector<int> &masteryFloor);

/** Every direct prerequisite of `topic` is learned; true for a topic with none (GRAPH.10). */
bool isReady(const Graph &graph, int topic, const std::vector<bool> &learned);

/** The knowledge frontier: topics not learned and ready (GRAPH.11). */
std::vector<bool> knowledgeFrontier(const Graph &graph, const std::vector<bool> &learned);

/**
 * The fewest direct prerequisite links on a path from one topic to the other, in whichever
 * direction one is an ancestor of the other; 0 for a topic and itself; nothing when neither is
 * an ancestor of the other (GRAPH.13).
 */
std::optional<int> topicDistance(const Graph &graph, int a, int b);

/**
 * The fewest direct prerequisite links (GRAPH.13) from `topic` to each of its ancestors (`up`)
 * or each of its descendants (not `up`), indexed like `Graph::topics`: 0 for the topic itself,
 * -1 for a topic not reached that way.
 */
std::vector<int> linkDistances(const Graph &graph, int topic, bool up);

/** The union of the key prerequisites of the topic's knowledge points (GRAPH.19). */
std::vector<int> topicKeyPrerequisites(const Graph &graph, int topic);

/** The topics of the topic's module, itself included; just itself when it names none (GRAPH.32). */
std::vector<int> moduleOf(const Graph &graph, int topic);

/** No other topic of its module has it as a direct prerequisite (GRAPH.32). */
bool isLeaf(const Graph &graph, int topic);

/**
 * The foundations of a course: ancestors of `course` that are outside it and not on the
 * mastery floor, which holds `masteryFloor` and every ancestor of it (GRAPH.34, GRAPH.33).
 */
std::vector<bool> courseFoundations(const Graph &graph, const std::vector<int> &course, const std::vector<int> &masteryFloor);

/**
 * The foundations of a course widened by holistic topics (GRAPH.40): `courseFoundations` plus
 * every topic flagged in `holistic` (empty for none), which counts as a foundation wherever
 * foundations are used while holistic mode is on.
 */
std::vector<bool> widenedFoundations(const Graph &graph, const std::vector<int> &course, const std::vector<int> &masteryFloor,
                                     const std::vector<bool> &holistic);

/**
 * A course's practice-test mark (QUIZ.47): the outside exam's full number of questions, its time
 * limit, and the score table from a number right out of `questions` to the estimated score.
 */
struct PracticeMark
{
    int questions = 0;
    double minutes = 0;
    /** By number right, 0 to `questions`: the estimated score. */
    std::vector<double> scores;
    bool operator==(const PracticeMark &) const = default;
};

/** A course of a graph and its place in a sequence of courses (GRAPH.31, GRAPH.33, GRAPH.37-40). */
struct GraphCourse
{
    /** The course's id, as its package names it. */
    std::string id;
    /** The course's own topics, as listed. */
    std::vector<int> topics;
    /** The mastery floor; it and every ancestor of it are on the floor (GRAPH.33). */
    std::vector<int> masteryFloor;
    /** The next course, an index into the same list of courses, if it names one (GRAPH.37). */
    std::optional<int> next;
    /** Reached only by promotion: no direct enrolment (GRAPH.38). */
    bool promotionOnly = false;
    /** Holistic mode may be switched on, unless the author marked the course otherwise (GRAPH.40). */
    bool holisticAllowed = true;
    /** Marked by its author as having practice tests (QUIZ.47); nothing for none. */
    std::optional<PracticeMark> practice = std::nullopt;
};

/**
 * The courses on a cycle of next-course links, in increasing index order; empty when the links
 * form none (GRAPH.37). A course naming a course outside the list is not checked here.
 */
std::vector<int> courseCycle(const std::vector<GraphCourse> &courses);

/**
 * The lower courses of `course` (GRAPH.39): every course that leads to it through one or more
 * next-course links, in increasing index order. The links must form no cycle.
 */
std::vector<int> lowerCourses(const std::vector<GraphCourse> &courses, int course);

/**
 * The holistic topics of `course` (GRAPH.40): every topic of its lower courses and every ancestor
 * of one, less the course's own topics, its foundations (GRAPH.34) and its mastery floor (GRAPH.33).
 */
std::vector<bool> holisticTopics(const Graph &graph, const std::vector<GraphCourse> &courses, int course);

/**
 * A course is complete when every one of its topics is learned (GRAPH.37, GRAPH.12). `learned`
 * is `learnedTopics`. Required multisteps (CONT.49) are not built, so none is waited on.
 */
bool isCourseComplete(const GraphCourse &course, const std::vector<bool> &learned);

/**
 * Where promotion takes a learner enrolled in `enrolled` (GRAPH.37): while the enrolled course is
 * complete, names a next course and is not `held`, the next course becomes the enrolled one, and so
 * on along the sequence. `learned` is `learnedTopics`; `held` flags, by course, the courses where
 * promotion waits (test-prep mode SEL.29, a review period SEL.31), empty for none. Returns
 * `enrolled` when no promotion happens.
 */
int promotedCourse(const std::vector<GraphCourse> &courses, int enrolled, const std::vector<bool> &learned,
                   const std::vector<bool> &held = {});

/**
 * The effective weights W (FIRE.6): for each topic A, every B with W(A, B) > 0. An explicit
 * weight on the pair wins (GRAPH.23); otherwise the strongest product through the topics A has
 * an explicit weight on (FIRE.7). No cutoff; the learner plays no part (FIRE.8).
 */
LinkRows effectiveWeights(const Graph &graph);

/** W(a, b) read from `effectiveWeights`; 0 when the row has no entry. */
double effectiveWeight(const LinkRows &weights, int a, int b);

/**
 * The topics an event on `topic` reaches through W, with their W, in increasing topic order:
 * on a pass or right answer every B with W(topic, B) > 0 (FIRE.2, SPEED.9), on a fail or wrong
 * answer every A with W(A, topic) > 0 (FIRE.3, SPEED.10). No W <= 0 is returned (FIRE.16).
 */
std::vector<Link> reachedTopics(const LinkRows &weights, int topic, bool passed);

} // namespace omalearn
