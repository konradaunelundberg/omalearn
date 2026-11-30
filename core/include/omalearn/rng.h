// Seeded pseudo-random numbers.
//
// The engine never reads a global random source: every result must be reproducible from
// its inputs, so anything random takes an `Rng` as an argument.
#pragma once

#include <cstdint>
#include <string_view>

namespace omalearn {

/**
 * A generator (xoshiro128**) seeded from 32 bits. It is a small value: copying it copies
 * the stream's position, so a copy continues independently from the same point.
 */
class Rng
{
public:
    explicit Rng(std::uint32_t seed);

    /** Uniform in [0, 1), with 32 bits of resolution. */
    double next();

    /**
     * Uniform integer in [0, n). `n` must be a positive integer no larger than 2^32;
     * otherwise std::range_error is thrown.
     */
    std::int64_t intBelow(std::int64_t n);

    /**
     * An independent stream identified by `key`.
     *
     * The stream depends only on this generator's seed and the key, not on how many
     * numbers have been drawn so far. The key's bytes are hashed.
     */
    Rng fork(std::string_view key) const;
    /** The same, keyed by an integer: it is the stream keyed by the integer's decimal text. */
    Rng fork(std::int64_t key) const;

private:
    std::uint32_t nextU32();

    std::uint32_t m_id;
    std::uint32_t m_s0, m_s1, m_s2, m_s3;
};

/**
 * A number (a seed or a hash input, as JSON gives it) cut to 32 bits: truncated, then
 * taken modulo 2^32. Not a finite number: 0.
 */
std::uint32_t toUint32(double value);

/** Creates a generator from a 32-bit seed. */
Rng createRng(std::uint32_t seed);

} // namespace omalearn
