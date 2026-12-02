// Conformance tests for the seeded random numbers every random draw of the method takes: the
// session seed makes each draw reproducible (CONT.12, QUIZ.37), and a fork keyed by a question's
// identity gives it a draw of its own (CONT.25). Property tests loop over inputs drawn from the
// generator itself, so a failure can be reproduced.
#include "support.h"

#include <omalearn/rng.h>

#include <cmath>
#include <cstdint>
#include <limits>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

using namespace omalearn;
using namespace testing;

namespace {

/** How many random cases each property is tried on. */
const int RUNS = 100;

std::vector<double> draws(Rng &rng, int count)
{
    std::vector<double> out;
    for (int i = 0; i < count; i++)
        out.push_back(rng.next());
    return out;
}

int below(Rng &rng, int n) { return int(rng.intBelow(n)); }

std::uint32_t anySeed(Rng &seeds) { return std::uint32_t(seeds.intBelow(4294967296LL)); }

} // namespace

TEST_CASE("CONT.12 the same seed gives the same draws, different seeds differ")
{
    Rng seeds = createRng(1);
    for (int run = 0; run < RUNS; run++) {
        const std::uint32_t seed = anySeed(seeds);
        Rng a = createRng(seed);
        Rng b = createRng(seed);
        COMPARE(draws(a, 20), draws(b, 20));
    }
    Rng pairs = createRng(2);
    for (int run = 0; run < RUNS; run++) {
        const std::uint32_t one = anySeed(pairs);
        const std::uint32_t two = anySeed(pairs);
        if (one == two)
            continue;
        Rng a = createRng(one);
        Rng b = createRng(two);
        VERIFY(draws(a, 8) != draws(b, 8));
    }
}

TEST_CASE("CONT.12 draws are uniform on [0, 1)")
{
    Rng seeds = createRng(3);
    for (int run = 0; run < RUNS; run++) {
        Rng rng = createRng(anySeed(seeds));
        for (int i = 0; i < 200; i++) {
            const double x = rng.next();
            VERIFY(x >= 0 && x < 1);
        }
    }

    Rng rng = createRng(12345);
    const int n = 100000;
    std::vector<int> buckets(10, 0);
    double sum = 0;
    for (int i = 0; i < n; i++) {
        const double x = rng.next();
        sum += x;
        buckets[size_t(std::floor(x * 10))]++;
    }
    VERIFY(std::abs(sum / n - 0.5) < 0.005);
    for (int count : buckets)
        VERIFY(count > 9500 && count < 10500);
}

TEST_CASE("CONT.12 QUIZ.37 a draw below n covers 0 to n - 1, and an empty or too wide range is refused")
{
    for (int n = 1; n <= 50; n++) {
        Rng rng = createRng(std::uint32_t(1000 + n));
        std::set<std::int64_t> seen;
        for (int i = 0; i < n * 60; i++) {
            const std::int64_t value = rng.intBelow(n);
            VERIFY(value >= 0 && value < n);
            seen.insert(value);
        }
        COMPARE(int(seen.size()), n);
    }
    Rng rng = createRng(1);
    REQUIRE_THROWS_AS(rng.intBelow(0), std::range_error);
    REQUIRE_THROWS_AS(rng.intBelow(-1), std::range_error);
    REQUIRE_THROWS_AS(rng.intBelow(4294967297LL), std::range_error);
    // The largest allowed bound still works.
    VERIFY(rng.intBelow(4294967296LL) >= 0);
}

TEST_CASE("CONT.25 CONT.12 a fork depends only on the seed and its key")
{
    // A fork is independent of how much the parent has drawn.
    Rng inputs = createRng(4);
    for (int run = 0; run < RUNS; run++) {
        const std::uint32_t seed = anySeed(inputs);
        const int drawn = below(inputs, 51);
        std::string key;
        const int length = below(inputs, 12);
        for (int i = 0; i < length; i++)
            appendUtf16Unit(key, unsigned(32 + below(inputs, 2000)));
        Rng fresh = createRng(seed);
        Rng used = createRng(seed);
        draws(used, drawn);
        Rng a = fresh.fork(key);
        Rng b = used.fork(key);
        COMPARE(draws(a, 8), draws(b, 8));
    }

    // Forking does not advance the parent.
    Rng plain = createRng(7);
    Rng forked = createRng(7);
    forked.fork("learner-1").next();
    COMPARE(draws(forked, 8), draws(plain, 8));

    // Different keys give different streams, and none is the parent's.
    const Rng root = createRng(99);
    Rng one = root.fork("one");
    Rng two = root.fork("two");
    Rng numeric = root.fork(1);
    Rng parent = root;
    const std::vector<std::vector<double>> streams = {draws(one, 8), draws(two, 8), draws(numeric, 8), draws(parent, 8)};
    for (size_t i = 0; i < streams.size(); i++) {
        for (size_t j = i + 1; j < streams.size(); j++)
            VERIFY(streams[i] != streams[j]);
    }
    // A number forks as its decimal text does.
    Rng text = root.fork("1");
    Rng number = root.fork(1);
    COMPARE(draws(number, 4), draws(text, 4));
}

TEST_CASE("CONT.12 a seed is cut to 32 bits")
{
    COMPARE(toUint32(-1), std::uint32_t(4294967295u));
    COMPARE(toUint32(4294967296.0 + 5), std::uint32_t(5));
    COMPARE(toUint32(7.9), std::uint32_t(7));
    COMPARE(toUint32(std::numeric_limits<double>::quiet_NaN()), std::uint32_t(0));
}
