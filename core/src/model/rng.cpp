#include "omalearn/rng.h"

#include <cmath>
#include <stdexcept>
#include <string>

namespace omalearn {
namespace {

const double TWO_POW_32 = 4294967296.0;

/** splitmix32: turns one 32-bit seed into a sequence of well-mixed 32-bit values. */
class SplitMix32
{
public:
    explicit SplitMix32(std::uint32_t seed) : a(seed) {}
    std::uint32_t operator()()
    {
        a += 0x9e3779b9u;
        std::uint32_t t = a ^ (a >> 16);
        t *= 0x21f0aaadu;
        t ^= t >> 15;
        t *= 0x735a2d97u;
        t ^= t >> 15;
        return t;
    }

private:
    std::uint32_t a;
};

/** FNV-1a, 32 bit, over the bytes of the text. */
std::uint32_t hashText(std::string_view text)
{
    std::uint32_t h = 0x811c9dc5u;
    for (const char c : text) {
        h ^= static_cast<unsigned char>(c);
        h *= 0x01000193u;
    }
    return h;
}

std::uint32_t rotl(std::uint32_t x, int k)
{
    return (x << k) | (x >> (32 - k));
}

} // namespace

Rng::Rng(std::uint32_t seed) : m_id(seed)
{
    SplitMix32 init(seed);
    m_s0 = init();
    m_s1 = init();
    m_s2 = init();
    m_s3 = init();
    // The all-zero state is the one state xoshiro can never leave.
    if ((m_s0 | m_s1 | m_s2 | m_s3) == 0)
        m_s0 = 1;
}

std::uint32_t Rng::nextU32()
{
    const std::uint32_t result = rotl(m_s1 * 5u, 7) * 9u;
    const std::uint32_t t = m_s1 << 9;
    m_s2 ^= m_s0;
    m_s3 ^= m_s1;
    m_s1 ^= m_s2;
    m_s0 ^= m_s3;
    m_s2 ^= t;
    m_s3 = rotl(m_s3, 11);
    return result;
}

double Rng::next()
{
    return nextU32() / TWO_POW_32;
}

std::int64_t Rng::intBelow(std::int64_t n)
{
    if (n <= 0 || n > INT64_C(4294967296))
        throw std::range_error("int(n) needs a positive integer up to 2^32, got " + std::to_string(n));
    return static_cast<std::int64_t>(std::floor((nextU32() / TWO_POW_32) * static_cast<double>(n)));
}

Rng Rng::fork(std::string_view key) const
{
    return Rng(SplitMix32(m_id ^ (hashText(key) * 0x9e3779b1u))());
}

Rng Rng::fork(std::int64_t key) const
{
    return fork(std::to_string(key));
}

std::uint32_t toUint32(double value)
{
    if (!std::isfinite(value))
        return 0;
    double m = std::fmod(std::trunc(value), TWO_POW_32);
    if (m < 0)
        m += TWO_POW_32;
    return static_cast<std::uint32_t>(m);
}

Rng createRng(std::uint32_t seed)
{
    return Rng(seed);
}

} // namespace omalearn
