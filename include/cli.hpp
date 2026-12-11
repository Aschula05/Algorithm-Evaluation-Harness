#pragma once
#include <cstddef>
#include <iosfwd>

namespace aeh {

// Largest accepted element count. Checked before any allocation.
inline constexpr std::size_t kMaxValues = 1'000'000;

// Command-line contract (stdin -> stdout/stderr):
//
//   input : whitespace-separated decimal integers: `n target v_1 ... v_n`
//           n       0 <= n <= kMaxValues (negative counts are rejected)
//           target  signed 64-bit integer
//           v_i     signed 32-bit integers
//           Exactly n values must follow; anything after them is an error.
//   output: "i j\n" (zero-based, i < j) or "NO_SOLUTION\n"
//   exit  : 0 success (including NO_SOLUTION), 2 invalid input
//
// Tokens are parsed strictly: no '+' sign, no decimals, no exponents, no
// trailing garbage, no out-of-range values (nothing is silently truncated).
int run_cli(std::istream& in, std::ostream& out, std::ostream& err);

}  // namespace aeh
