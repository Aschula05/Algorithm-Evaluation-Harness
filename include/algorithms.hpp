#pragma once
// Reference algorithms for the evaluation harness.
//
// Everything in this header is deterministic: for a given input the result
// never depends on hash seeds, iteration order, or platform word size.

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <unordered_map>
#include <utility>
#include <vector>

namespace aeh {

// A pair of distinct positions (first < second) into the input vector.
using IndexPair = std::pair<std::size_t, std::size_t>;

// Integer mixer (the SplitMix64 finalizer) used for the lookup table in
// two_sum().
//
// libstdc++ and libc++ hash integers with the identity function, so a set of
// values that are all congruent modulo the table's bucket count lands in one
// bucket and degrades two_sum() from O(n) to O(n^2). Measured on the original
// implementation: 40,000 such values took ~2.3 s versus ~1.4 ms for
// sequential values. Mixing the bits removes that trivially constructible
// worst case. The mixer uses a fixed constant, not a random seed, so results
// and performance are reproducible; a determined adversary who knows the
// constants could still craft collisions.
struct MixHash {
    std::size_t operator()(int value) const noexcept {
        std::uint64_t x = static_cast<std::uint64_t>(static_cast<std::uint32_t>(value));
        x += 0x9E3779B97F4A7C15ULL;
        x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
        x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
        x ^= x >> 31;
        return static_cast<std::size_t>(x);
    }
};

// Returns `target - value` when that difference is itself representable as an
// `int`, and std::nullopt otherwise. No intermediate computation can overflow:
// the bounds are 32-bit quantities widened to 64 bits, and the subtraction is
// only performed once `target` is known to lie inside them.
inline std::optional<int> complement_in_int_range(std::int64_t target, int value) noexcept {
    const std::int64_t wide = value;
    const std::int64_t lowest = std::int64_t{std::numeric_limits<int>::min()} + wide;
    const std::int64_t highest = std::int64_t{std::numeric_limits<int>::max()} + wide;
    if (target < lowest || target > highest) return std::nullopt;
    return static_cast<int>(target - wide);
}

// Contract
// --------
// Returns indices {i, j} with i < j and values[i] + values[j] == target, or
// std::nullopt when no such pair exists. An element is never paired with
// itself (two equal values at different positions are fine).
//
// The sum is mathematical: it is never computed in `int`, so there is no
// overflow for any `int` inputs or any 64-bit `target`.
//
// When several pairs qualify the answer is unique: the pair with the smallest
// `j`, and for that `j` the smallest `i`. (Equivalently: scan left to right
// and stop at the first element that completes a pair with an earlier one.)
//
// Complexity: expected O(n) time, O(n) auxiliary space.
inline std::optional<IndexPair> two_sum(const std::vector<int>& values, std::int64_t target) {
    std::unordered_map<int, std::size_t, MixHash> first_index;
    first_index.reserve(values.size());

    for (std::size_t right = 0; right < values.size(); ++right) {
        if (const auto complement = complement_in_int_range(target, values[right])) {
            const auto match = first_index.find(*complement);
            if (match != first_index.end()) {
                return IndexPair{match->second, right};
            }
        }
        first_index.try_emplace(values[right], right);  // keeps the earliest index
    }
    return std::nullopt;
}

}  // namespace aeh
