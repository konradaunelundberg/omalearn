// The course format (spec/course-format.md): checking a course package, building it into
// a course pack, and loading a pack for the models.
#pragma once

#include "omalearn/graph.h"

#include <nlohmann/json.hpp>

#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace omalearn {

/** The files of a course package: path relative to its folder ("course.yaml", "topics/x.yaml") to text. */
using PackageFiles = std::map<std::string, std::string>;

struct Issue
{
    bool error = true;
    /** The file, e.g. "topics/fractions.yaml". */
    std::string file;
    /** Where in the file, e.g. "knowledgePoints[0].items[2].correct"; empty for the whole file. */
    std::string where;
    std::string message;
};

/** "error: topics/x.yaml: items[2]: message". */
std::string issueText(const Issue &issue);

/** Every error and warning in a package, errors first. An empty list means it is clean. */
std::vector<Issue> validate(const PackageFiles &files);

/** Thrown by `buildPack` and `loadPack` when the input is not a valid course. */
class CourseError : public std::runtime_error
{
public:
    explicit CourseError(std::vector<Issue> issues);
    std::vector<Issue> issues;
};

/** The course pack of a package: deterministic for the same files. Throws `CourseError` on any error. */
nlohmann::json buildPack(const PackageFiles &files);

/**
 * A course as its pack names it: its own topics and its mastery floor (GRAPH.33, GRAPH.34), and
 * its place in the package's sequence of courses (GRAPH.37, GRAPH.38, GRAPH.40).
 */
struct CourseDef
{
    std::string id;
    std::string title;
    /** The topics the course takes a learner through. */
    std::vector<TopicId> topics;
    /** Topics assumed mastered by anyone taking the course, with all they depend on. */
    std::vector<TopicId> masteryFloor;
    /** The id of the next course, a course of the same package; empty for none (GRAPH.37). */
    std::string next;
    /** Reached only by promotion (GRAPH.38). */
    bool promotionOnly = false;
    /** Holistic mode may be switched on (GRAPH.40). */
    bool holisticAllowed = true;
    /** The practice-test mark, for a course with practice tests (QUIZ.47). */
    std::optional<PracticeMark> practice;
};

/**
 * The practice-test mark of a course entry of `course.yaml` or of the pack, its `practiceTest`
 * field (QUIZ.47): nothing without one. Throws std::invalid_argument naming what is wrong when it
 * is not `{questions, minutes, scores}` with a whole number of questions of 1 or more, minutes
 * above 0, and one score for each number right from 0 to `questions`.
 */
std::optional<PracticeMark> readPracticeMark(const nlohmann::json &course);

/** A pack ready for the models. */
struct LoadedCourse
{
    nlohmann::json pack;
    Graph graph;
    /** The package's first course, where a new learner starts: `courses[0]`. */
    CourseDef course;
    /** Every course of the package over its one graph, the first one first (GRAPH.2, GRAPH.37). */
    std::vector<CourseDef> courses;
    /** The pack's topic objects, by graph index. */
    std::vector<nlohmann::json> topics;
    /**
     * Load warnings: the rules of `validateCourse` that a format-1 pack breaks (CONT.36), and in
     * format 2 a course that is all core or all supplemental (GRAPH.41). They change nothing in
     * how it runs; a format-2 pack that breaks a rule of `validateCourse` does not load.
     */
    std::vector<Issue> warnings;
};

/** Appended to a warning that format 2 makes an error. */
constexpr const char *FORMAT_1_NOTE = " (format 1 allows this; format 2 does not)";

/**
 * Throws `CourseError` if the pack is not a built pack of format 1 or 2, or is a format-2
 * pack that breaks a rule of `validateTopics` or `validateCourse`.
 */
LoadedCourse loadPack(const nlohmann::json &pack);

/** The courses of a loaded pack for the models, `courses` in the same order (GRAPH.37). */
std::vector<GraphCourse> graphCourses(const LoadedCourse &course);

/** The lowercase hex SHA-256 of some bytes. */
std::string sha256(std::string_view data);

} // namespace omalearn
