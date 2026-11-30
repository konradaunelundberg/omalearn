#include "omalearn/memory.h"

#include "util.h"

namespace omalearn {

using detail::field;

json LadderState::toJson() const
{
    json out{{"rung", rung}, {"last", last}};
    if (lapses)
        out["lapses"] = *lapses;
    return out;
}

LadderState LadderState::fromJson(const json &in)
{
    LadderState state;
    state.rung = detail::toDouble(field(in, "rung"));
    state.last = detail::toDouble(field(in, "last"));
    if (field(in, "lapses").is_number())
        state.lapses = detail::toInt(field(in, "lapses"));
    return state;
}

json FsrsState::toJson() const
{
    json out{{"model", "fsrs"}, {"stability", stability}, {"difficulty", difficulty}, {"last", last}};
    if (lapses)
        out["lapses"] = *lapses;
    return out;
}

FsrsState FsrsState::fromJson(const json &in)
{
    FsrsState state;
    state.stability = detail::toDouble(field(in, "stability"));
    state.difficulty = detail::toDouble(field(in, "difficulty"));
    state.last = detail::toDouble(field(in, "last"));
    if (field(in, "lapses").is_number())
        state.lapses = detail::toInt(field(in, "lapses"));
    return state;
}

json memoryStateToJson(const MemoryState &state)
{
    return std::visit([](const auto &s) { return s.toJson(); }, state);
}

MemoryState memoryStateFromJson(const json &in)
{
    if (detail::toString(field(in, "model")) == "fsrs")
        return FsrsState::fromJson(in);
    return LadderState::fromJson(in);
}

} // namespace omalearn
