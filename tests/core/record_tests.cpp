// The record reader's contract (spec/record-format.md, "Header" and "Replay"); what replay
// does to the learner is in method_record_tests.cpp.
#include "doctest.h"
#include "method_support.h"

#include <omalearn/record.h>

#include <string>

using namespace omalearn;
using namespace method;
using nlohmann::json;

namespace {

const char *const V1 = R"({"record":"omalearn","version":1})";
const char *const V2 = R"({"record":"omalearn","version":2})";

std::string line(json e, Day at)
{
    e["at"] = at;
    return e.dump();
}

} // namespace

TEST_CASE("record: versions 1 and 2 are read; anything else is refused")
{
    const auto course = profileCourse(buildGraph({topic("A")}), {0}, {});
    const std::string e = line({{"type", "enrolled"}, {"course", "c"}, {"contentVersion", "x"}, {"seed", 1}}, 0);
    CHECK(replayRecord(course, "c", {V1, e}).diagnosticDue);
    CHECK(replayRecord(course, "c", {"", V2, "  ", e, ""}).diagnosticDue);                // blank lines anywhere
    CHECK_THROWS(replayRecord(course, "c", {e}));                                         // no header
    CHECK_THROWS(replayRecord(course, "c", {R"({"record":"omalearn","version":3})", e})); // too new
    CHECK_THROWS(replayRecord(course, "other", {V2, e}));                                 // another course
    CHECK_THROWS(replayRecord(course, "c", {V2, line({{"type", "menu"}}, 0)}));           // before enrolling
    CHECK_THROWS(replayRecord(course, "c", {V2, e, "not json"}));
    // A topic the course does not have fails the replay.
    CHECK_THROWS(replayRecord(course, "c", {V2, e, line({{"type", "started"}, {"task", "lesson"}, {"topic", "Z"}}, 1)}));
    // Unknown event types and fields are ignored: version 2 grows by optional fields.
    const Profile p = replayRecord(course, "c", {V2, e, line({{"type", "comet"}, {"tail", 3}}, 1)});
    CHECK(p.history.empty());
}
