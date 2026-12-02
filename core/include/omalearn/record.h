// The record read into the learner reducer (profile.h): version 2 event by event, and version 1
// mapped onto it as spec/record-format.md says. Pure: JSON in, the learner's state out.
//
// The runtime replays every record through this reader and writes version 2.
#pragma once

#include "omalearn/profile.h"

#include <nlohmann/json.hpp>

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace omalearn {

/** The newest record version this reader reads. */
constexpr int RECORD_FORMAT_VERSION = 2;

/** A question's identity in the one question history (LES.26): `<topic id>/<item id>`. */
QuestionId questionId(const std::string &topic, const std::string &item);

/** Reads one learner's record, line by line, into the reducer. */
class RecordReader
{
public:
    /** A reader for a record of the course `courseId`, whose topics are `course`'s graph topics. */
    RecordReader(std::shared_ptr<const ProfileCourse> course, std::string courseId);

    /**
     * Reads one line of the record: blank, the header, or an event. Throws std::runtime_error,
     * naming the line, for a record without a header, of another version than 1 or 2, for
     * another course, with an event before `enrolled`, naming a topic or course the graph does not have,
     * or with an event the reducer refuses.
     */
    void read(const std::string &line);

    /**
     * Applies an event that is not in this record: the learner's other graphs as they stand, or a
     * review begun from this graph's menu in another graph (REP.7). The other graphs are kept
     * across `enrolled`.
     */
    void applyOutside(const ProfileEvent &e) { apply(e); }

    /** The learner as read so far; a new learner until `enrolled`. */
    const Profile &profile() const { return state; }

    /** The record's version, or 0 before its header. */
    int version() const { return format; }

private:
    /** One version-1 `answered` waiting for its task's `finished`. */
    struct V1Answer
    {
        std::string task;
        int topic = 0;
        TaskAnswer answer;
        Day at = 0;
    };

    std::shared_ptr<const ProfileCourse> course;
    std::string courseId;
    Profile state;
    int format = 0;
    int lines = 0;
    bool enrolled = false;
    std::vector<V1Answer> v1Answers;
    bool v1Finished = false;
    /** The diagnostic question last shown (`asked`), which its `placement-answered` does not add to the history again. */
    std::optional<QuestionId> diagnosticShown;

    void event(const nlohmann::json &e);
    void eventV1(const std::string &type, const nlohmann::json &e, Day at);
    void eventV2(const std::string &type, const nlohmann::json &e, Day at);
    int topic(const nlohmann::json &id) const;
    /** The index of a course of the graph by its id (GRAPH.37). */
    int courseIndex(const nlohmann::json &id) const;
    std::vector<TaskAnswer> takeV1Answers(const std::string &task, int topic);
    void apply(const ProfileEvent &e) { state = omalearn::apply(std::move(state), e); }
};

/** The learner after the whole record (`RecordReader::read` on each line). */
Profile replayRecord(std::shared_ptr<const ProfileCourse> course, const std::string &courseId,
                     const std::vector<std::string> &lines);

} // namespace omalearn
