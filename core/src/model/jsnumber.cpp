#include "omalearn/jsnumber.h"

#include <charconv>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <string_view>

namespace omalearn {

std::string jsNumber(double value)
{
    if (std::isnan(value))
        return "NaN";
    if (value == 0)
        return "0";
    if (std::isinf(value))
        return value > 0 ? "Infinity" : "-Infinity";
    if (value < 0)
        return "-" + jsNumber(-value);

    // to_chars gives the shortest digits that round-trip; only the layout differs from
    // JavaScript's, so take the digits and exponent apart and lay them out again by the
    // rules of ECMAScript's Number::toString.
    char buffer[64];
    const auto result = std::to_chars(buffer, buffer + sizeof buffer, value, std::chars_format::scientific);
    const std::string_view scientific(buffer, static_cast<std::size_t>(result.ptr - buffer));
    const std::size_t ePos = scientific.find('e');
    std::string digits;
    for (const char c : scientific.substr(0, ePos))
        if (c != '.')
            digits += c;
    const int k = static_cast<int>(digits.size());
    // The decimal point sits after the first `n` digits.
    const int n = std::atoi(std::string(scientific.substr(ePos + 1)).c_str()) + 1;
    const auto uk = static_cast<std::size_t>(k);
    const auto un = static_cast<std::size_t>(n);

    if (k <= n && n <= 21)
        return digits + std::string(un - uk, '0');
    if (0 < n && n <= 21)
        return digits.substr(0, un) + "." + digits.substr(un);
    if (-6 < n && n <= 0)
        return "0." + std::string(static_cast<std::size_t>(-n), '0') + digits;
    const int e = n - 1;
    std::string out = digits.substr(0, 1);
    if (k > 1)
        out += "." + digits.substr(1);
    out += 'e';
    out += e < 0 ? '-' : '+';
    out += std::to_string(std::abs(e));
    return out;
}

std::uint32_t toUint32(double value)
{
    if (!std::isfinite(value))
        return 0;
    const double two32 = 4294967296.0;
    double m = std::fmod(std::trunc(value), two32);
    if (m < 0)
        m += two32;
    return static_cast<std::uint32_t>(m);
}

double jsRound(double value)
{
    // From 2^52 up every double is an integer already, and adding a half would round.
    if (!std::isfinite(value) || std::fabs(value) >= 4503599627370496.0)
        return value;
    const double down = std::floor(value);
    return value - down >= 0.5 ? down + 1 : down;
}

double jsMax(double a, double b)
{
    if (std::isnan(a) || std::isnan(b))
        return std::numeric_limits<double>::quiet_NaN();
    if (a == b)
        return std::signbit(a) ? b : a;
    return a > b ? a : b;
}

double jsMin(double a, double b)
{
    if (std::isnan(a) || std::isnan(b))
        return std::numeric_limits<double>::quiet_NaN();
    if (a == b)
        return std::signbit(a) ? a : b;
    return a < b ? a : b;
}

} // namespace omalearn
