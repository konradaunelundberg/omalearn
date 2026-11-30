// Number semantics the engine inherits from its TypeScript reference.
//
// The engine was first written in TypeScript, and a few of its results depend on how
// JavaScript treats numbers: how a number is printed (in messages), how a double is cut
// down to 32 bits (hashes and seeds), and how Math.round, Math.min and Math.max treat
// halves, NaN and signed zeros. These helpers reproduce those rules so that the same
// inputs give the same outputs as the reference.
#pragma once

#include <cstdint>
#include <string>

namespace omalearn {

/** The text JavaScript's `String(value)` gives: the shortest digits that read back exactly. */
std::string jsNumber(double value);

/** JavaScript's `value >>> 0`. */
std::uint32_t toUint32(double value);

/** `Math.round`: to the nearest integer, halves towards plus infinity. */
double jsRound(double value);
/** `Math.max` of two numbers: NaN if either is NaN, and +0 is greater than -0. */
double jsMax(double a, double b);
/** `Math.min` of two numbers: NaN if either is NaN, and -0 is less than +0. */
double jsMin(double a, double b);

} // namespace omalearn
