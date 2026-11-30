// Helpers for the core tests: Qt Test's comparison rules on doctest, small container
// operations, and forgiving JSON reads (a missing key reads as null, as with QJsonValue).
#pragma once

#include "doctest.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <vector>

namespace testing {

using json = nlohmann::json;

/** Qt Test's QCOMPARE rule for doubles: equal to 12 significant digits, zero within 1e-12. */
inline bool sameNumber(double actual, double expected)
{
    if (std::isinf(expected))
        return actual == expected;
    if (std::isnan(expected))
        return std::isnan(actual);
    if (std::abs(expected) > 1e-12)
        return std::abs(actual - expected) * 1e12 <= std::min(std::abs(actual), std::abs(expected));
    return std::abs(actual) <= 1e-12;
}

template <typename A, typename B>
bool same(const A &a, const B &b)
{
    if constexpr (std::is_floating_point_v<A> || std::is_floating_point_v<B>)
        return sameNumber(double(a), double(b));
    else if constexpr (std::is_integral_v<A> && std::is_integral_v<B>)
        return std::int64_t(a) == std::int64_t(b);
    else
        return a == b;
}

template <typename T>
std::string show(const T &value)
{
    if constexpr (requires(std::ostream &os) { os << value; }) {
        std::ostringstream os;
        os.precision(17);
        os << value;
        return os.str();
    } else {
        return "?";
    }
}

template <typename T, typename U>
bool contains(const std::vector<T> &v, const U &x)
{
    return std::find(v.begin(), v.end(), x) != v.end();
}
template <typename T, typename U>
bool contains(const std::set<T> &s, const U &x)
{
    return s.count(x) > 0;
}
template <typename K, typename V, typename U>
bool contains(const std::map<K, V> &m, const U &x)
{
    return m.count(x) > 0;
}
template <typename K, typename V, typename U>
bool contains(const std::unordered_map<K, V> &m, const U &x)
{
    return m.count(x) > 0;
}
inline bool contains(const json &object, const std::string &key)
{
    return object.is_object() && object.contains(key);
}
inline bool contains(const std::string &s, const std::string &x)
{
    return s.find(x) != std::string::npos;
}

template <typename T>
T valueAt(const std::vector<T> &v, std::ptrdiff_t i, T fallback = T())
{
    return i >= 0 && i < std::ssize(v) ? v[std::size_t(i)] : fallback;
}

/** QList's + and +=: the items of both, in order. */
template <typename T>
std::vector<T> operator+(std::vector<T> a, const std::vector<T> &b)
{
    a.insert(a.end(), b.begin(), b.end());
    return a;
}
template <typename T>
std::vector<T> &operator+=(std::vector<T> &a, const std::vector<T> &b)
{
    a.insert(a.end(), b.begin(), b.end());
    return a;
}

/** The strings that start with `prefix`, as QStringList::filter(QRegularExpression("^...")). */
inline std::vector<std::string> withPrefix(const std::vector<std::string> &list, const std::string &prefix)
{
    std::vector<std::string> out;
    for (const std::string &s : list) {
        if (s.rfind(prefix, 0) == 0)
            out.push_back(s);
    }
    return out;
}

template <typename T, typename U>
std::ptrdiff_t countOf(const std::vector<T> &v, const U &x)
{
    return std::count(v.begin(), v.end(), x);
}

inline bool startsWith(const std::string &s, const std::string &prefix)
{
    return s.rfind(prefix, 0) == 0;
}

/** Appends one UTF-16 code unit (not a surrogate) to a UTF-8 string. */
inline void appendUtf16Unit(std::string &s, unsigned unit)
{
    if (unit < 0x80) {
        s += char(unit);
    } else if (unit < 0x800) {
        s += char(0xC0 | (unit >> 6));
        s += char(0x80 | (unit & 0x3F));
    } else {
        s += char(0xE0 | (unit >> 12));
        s += char(0x80 | ((unit >> 6) & 0x3F));
        s += char(0x80 | (unit & 0x3F));
    }
}

inline const json &jget(const json &object, const std::string &key)
{
    static const json null;
    if (!object.is_object())
        return null;
    const auto it = object.find(key);
    return it == object.end() ? null : *it;
}
inline const json &jget(const json &array, std::size_t i)
{
    static const json null;
    return array.is_array() && i < array.size() ? array[i] : null;
}
inline double jnum(const json &v, double fallback = 0)
{
    return v.is_number() ? v.get<double>() : fallback;
}
inline int jint(const json &v, int fallback = 0)
{
    if (!v.is_number())
        return fallback;
    const double d = v.get<double>();
    return d == std::trunc(d) ? int(d) : fallback;
}
inline bool jbool(const json &v)
{
    return v.is_boolean() && v.get<bool>();
}
inline std::string jstr(const json &v)
{
    return v.is_string() ? v.get<std::string>() : std::string();
}

} // namespace testing

/** QCOMPARE: stops the test case on a mismatch, with Qt Test's rule for doubles. */
#define COMPARE(actual, expected)                                                                                     \
    do {                                                                                                              \
        const auto compare_a_ = (actual);                                                                            \
        const auto compare_e_ = (expected);                                                                          \
        REQUIRE_MESSAGE(::testing::same(compare_a_, compare_e_), #actual " == " #expected ": got "                   \
                                                                     << ::testing::show(compare_a_) << ", expected " \
                                                                     << ::testing::show(compare_e_));                \
    } while (false)

/** QVERIFY: stops the test case unless the condition holds. */
#define VERIFY(...) REQUIRE_MESSAGE(static_cast<bool>(__VA_ARGS__), #__VA_ARGS__)
