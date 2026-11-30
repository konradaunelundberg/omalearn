// Private helpers shared by the model sources: small container operations the Qt port
// used from QList, the UTF-16 rules the reference's strings follow, and JSON reads with
// QJsonValue's forgiving defaults.
#pragma once

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
#include <string_view>
#include <vector>

namespace omalearn::detail {

template <typename T, typename U>
bool contains(const std::vector<T> &v, const U &x)
{
    return std::find(v.begin(), v.end(), x) != v.end();
}

template <typename T, typename U>
void removeAll(std::vector<T> &v, const U &x)
{
    v.erase(std::remove(v.begin(), v.end(), x), v.end());
}

template <typename T, typename U>
void removeOne(std::vector<T> &v, const U &x)
{
    const auto it = std::find(v.begin(), v.end(), x);
    if (it != v.end())
        v.erase(it);
}

/** QList::value: the element at `i`, or `fallback` when out of range. */
template <typename T>
T valueAt(const std::vector<T> &v, std::ptrdiff_t i, T fallback = T())
{
    return i >= 0 && i < std::ssize(v) ? v[static_cast<std::size_t>(i)] : fallback;
}

/** UTF-8 to UTF-16 code units; a malformed byte becomes U+FFFD, as QString does. */
std::u16string toUtf16(std::string_view text);

/** Whether `a` sorts before `b` by UTF-16 code unit, which is how the reference compares ids. */
bool utf16Less(const std::string &a, const std::string &b);

// --- JSON reads with QJsonValue's defaults ---------------------------------------------

using json = nlohmann::json;

inline const json &field(const json &object, const char *key)
{
    static const json null;
    if (!object.is_object())
        return null;
    const auto it = object.find(key);
    return it == object.end() ? null : *it;
}

inline double toDouble(const json &v, double fallback = 0)
{
    return v.is_number() ? v.get<double>() : fallback;
}

/** QJsonValue::toInt: a number that is an integer in int range, else `fallback`. */
inline int toInt(const json &v, int fallback = 0)
{
    if (v.is_number_integer()) {
        const auto x = v.get<std::int64_t>();
        return x >= std::numeric_limits<int>::min() && x <= std::numeric_limits<int>::max() ? int(x) : fallback;
    }
    if (v.is_number_unsigned()) {
        const auto x = v.get<std::uint64_t>();
        return x <= std::uint64_t(std::numeric_limits<int>::max()) ? int(x) : fallback;
    }
    if (v.is_number_float()) {
        const double d = v.get<double>();
        if (d == std::trunc(d) && d >= std::numeric_limits<int>::min() && d <= std::numeric_limits<int>::max())
            return int(d);
    }
    return fallback;
}

inline bool toBool(const json &v, bool fallback = false)
{
    return v.is_boolean() ? v.get<bool>() : fallback;
}

inline std::string toString(const json &v)
{
    return v.is_string() ? v.get<std::string>() : std::string();
}

inline json intsToJson(const std::vector<int> &values)
{
    json out = json::array();
    for (const int v : values)
        out.push_back(v);
    return out;
}

inline std::vector<int> intsFromJson(const json &v)
{
    std::vector<int> out;
    if (v.is_array())
        for (const json &x : v)
            out.push_back(toInt(x));
    return out;
}

} // namespace omalearn::detail
