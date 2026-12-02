// The golden snapshots in tests/golden/engine.json, shared by every test file that keeps one,
// so that one run of bin/golden writes them all into one file.
#include "golden.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>

namespace testing {

namespace {

/**
 * Compares a snapshot with what the engine produced. Numbers that are equal pass;
 * otherwise they must agree to 1e-12 relative, which leaves room for the last bit of
 * exp, log and pow (C libraries round them differently) and nothing else. On a mismatch
 * `why` says where.
 */
bool sameJson(const json &expected, const json &actual, const std::string &path, std::string *why)
{
    const auto fail = [&](const std::string &what) {
        *why = path + ": " + what;
        return false;
    };
    if (expected.is_number() && actual.is_number()) {
        const double e = expected.get<double>();
        const double a = actual.get<double>();
        if (e == a)
            return true;
        if (std::abs(e - a) <= 1e-12 * std::max(std::abs(e), std::abs(a)))
            return true;
        return fail("expected " + json(e).dump() + ", got " + json(a).dump());
    }
    // JSON has no way to write a number that is not finite; it is written as null.
    if (expected.is_null() && actual.is_number() && !std::isfinite(actual.get<double>()))
        return true;
    if (expected.type() != actual.type())
        return fail(std::string("expected type ") + expected.type_name() + ", got type " + actual.type_name());
    if (expected.is_array()) {
        if (expected.size() != actual.size())
            return fail("expected " + std::to_string(expected.size()) + " items, got " + std::to_string(actual.size()));
        for (std::size_t i = 0; i < expected.size(); i++) {
            if (!sameJson(expected[i], actual[i], path + "[" + std::to_string(i) + "]", why))
                return false;
        }
        return true;
    }
    if (expected.is_object()) {
        // nlohmann's objects keep their keys sorted, as QJsonObject::keys() returns them.
        std::string ek, ak;
        for (const auto &[key, value] : expected.items())
            ek += (ek.empty() ? "" : ",") + key;
        for (const auto &[key, value] : actual.items())
            ak += (ak.empty() ? "" : ",") + key;
        if (ek != ak)
            return fail("expected keys {" + ek + "}, got {" + ak + "}");
        for (const auto &[key, value] : expected.items()) {
            if (!sameJson(value, actual.at(key), path + "." + key, why))
                return false;
        }
        return true;
    }
    if (expected != actual)
        return fail("expected " + expected.dump() + ", got " + actual.dump());
    return true;
}

} // namespace

/**
 * Compares `actual` with the snapshot called `name` in tests/golden/engine.json, reporting
 * where the first difference is. With OMALEARN_GOLDEN=update (bin/golden) it writes
 * `actual` as the new snapshot instead.
 */
void golden(const std::string &name, const json &actual)
{
    static json snapshots = [] {
        std::ifstream file(GOLDEN_DIR "/engine.json");
        return file ? json::parse(file) : json::object();
    }();
    const char *mode = std::getenv("OMALEARN_GOLDEN");
    if (mode && std::string(mode) == "update") {
        snapshots[name] = actual;
        std::ofstream(GOLDEN_DIR "/engine.json") << snapshots.dump(1) << '\n';
        return;
    }
    REQUIRE_MESSAGE(snapshots.contains(name), (name + " has no snapshot: run bin/golden"));
    std::string why;
    const bool same = sameJson(snapshots[name], actual, name, &why);
    REQUIRE_MESSAGE(same, why);
}

} // namespace testing
