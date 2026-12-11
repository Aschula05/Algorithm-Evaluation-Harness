#include "algorithms.hpp"
#include "test_framework.hpp"

#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace {

using aeh::IndexPair;
using aeh::two_sum;
constexpr int kIntMin = std::numeric_limits<int>::min();
constexpr int kIntMax = std::numeric_limits<int>::max();
constexpr std::int64_t kI64Min = std::numeric_limits<std::int64_t>::min();
constexpr std::int64_t kI64Max = std::numeric_limits<std::int64_t>::max();

// Independent O(n^2) oracle that states the documented contract literally:
// smallest j, then smallest i, with the sum computed in 64 bits.
std::optional<IndexPair> oracle(const std::vector<int>& values, std::int64_t target) {
    for (std::size_t j = 0; j < values.size(); ++j) {
        for (std::size_t i = 0; i < j; ++i) {
            if (std::int64_t{values[i]} + std::int64_t{values[j]} == target) return IndexPair{i, j};
        }
    }
    return std::nullopt;
}

// Deterministic PRNG (SplitMix64). std::uniform_int_distribution is not
// specified bit-for-bit across standard libraries, so it is avoided.
struct Rng {
    std::uint64_t state;
    std::uint64_t next() {
        std::uint64_t z = (state += 0x9E3779B97F4A7C15ULL);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }
    std::int64_t in_range(std::int64_t lo, std::int64_t hi) {  // inclusive, small spans only
        return lo + static_cast<std::int64_t>(next() % static_cast<std::uint64_t>(hi - lo + 1));
    }
};

}  // namespace

AEH_TEST(basic_pair) { CHECK(two_sum({2, 7, 11, 15}, 9) == IndexPair(0, 1)); }

AEH_TEST(empty_input_has_no_solution) { CHECK(!two_sum({}, 0)); }

AEH_TEST(single_element_cannot_pair_with_itself) {
    CHECK(!two_sum({1}, 2));
    CHECK(!two_sum({0}, 0));
}

AEH_TEST(equal_values_at_distinct_positions_pair) {
    CHECK(two_sum({3, 3}, 6) == IndexPair(0, 1));
    CHECK(two_sum({0, 4, 0}, 0) == IndexPair(0, 2));
}

AEH_TEST(negative_values) {
    CHECK(two_sum({-4, 9, 2, 5}, 1) == IndexPair(0, 3));
    CHECK(two_sum({-1, -2, -3}, -5) == IndexPair(1, 2));
}

AEH_TEST(no_solution) {
    CHECK(!two_sum({1, 2, 4}, 20));
    CHECK(!two_sum({5, 5, 5}, 7));
}

AEH_TEST(answer_is_smallest_right_index_then_smallest_left_index) {
    // Both (0,3) and (1,2) sum to 10; the pair finishing earliest (j = 2) wins.
    CHECK(two_sum({4, 4, 6, 6}, 10) == IndexPair(0, 2));
    // For j = 3 the candidates are i = 0 and i = 2 (both value 5); smallest i wins.
    CHECK(two_sum({5, 1, 5, 5}, 10) == IndexPair(0, 2));
    CHECK(two_sum({7, 3, 3, 7}, 10) == IndexPair(0, 1));
    // Duplicates of the complement: the earliest occurrence is returned.
    CHECK(two_sum({2, 2, 2, 8}, 10) == IndexPair(0, 3));
}

AEH_TEST(no_signed_overflow_at_int_boundaries) {
    // These each overflowed `int` arithmetic in the original implementation
    // (target - value); UBSan flagged the first one.
    CHECK(!two_sum({-1, 5}, kIntMax));
    CHECK(two_sum({kIntMax, -1}, kIntMax - 1) == IndexPair(0, 1));
    CHECK(two_sum({kIntMin, 1}, kIntMin + 1) == IndexPair(0, 1));
    CHECK(!two_sum({1, kIntMin}, kIntMax));
    CHECK(two_sum({kIntMax, kIntMax}, std::int64_t{kIntMax} * 2) == IndexPair(0, 1));
    CHECK(two_sum({kIntMin, kIntMin}, std::int64_t{kIntMin} * 2) == IndexPair(0, 1));
    CHECK(two_sum({kIntMin, kIntMax}, -1) == IndexPair(0, 1));
}

AEH_TEST(sums_outside_int_range_are_handled_with_a_64_bit_target) {
    const std::int64_t beyond = std::int64_t{kIntMax} + 10;  // not representable as int
    CHECK(two_sum({kIntMax, 10, 3}, beyond) == IndexPair(0, 1));
    CHECK(!two_sum({kIntMax, 9, 3}, beyond));
}

AEH_TEST(extreme_64_bit_targets_are_safe_and_unmatchable) {
    const std::vector<int> values{kIntMin, -1, 0, 1, kIntMax};
    CHECK(!two_sum(values, kI64Max));
    CHECK(!two_sum(values, kI64Min));
    CHECK(!two_sum(values, kI64Max - 1));
    CHECK(!two_sum(values, kI64Min + 1));
}

AEH_TEST(complement_helper_matches_exact_arithmetic) {
    CHECK(aeh::complement_in_int_range(10, 3) == std::optional<int>(7));
    CHECK(aeh::complement_in_int_range(kI64Max, kIntMin) == std::nullopt);
    CHECK(aeh::complement_in_int_range(kI64Min, kIntMax) == std::nullopt);
    CHECK(aeh::complement_in_int_range(std::int64_t{kIntMax} + 1, 1) == std::optional<int>(kIntMax));
    CHECK(aeh::complement_in_int_range(std::int64_t{kIntMax} + 1, 0) == std::nullopt);
    CHECK(aeh::complement_in_int_range(std::int64_t{kIntMin} - 1, -1) == std::optional<int>(kIntMin));
    CHECK(aeh::complement_in_int_range(std::int64_t{kIntMin} - 1, 0) == std::nullopt);
}

AEH_TEST(differential_small_domain_against_oracle) {
    Rng rng{0xC0FFEEULL};
    for (int round = 0; round < 3000; ++round) {
        std::vector<int> values(static_cast<std::size_t>(rng.in_range(0, 12)));
        for (auto& value : values) value = static_cast<int>(rng.in_range(-6, 6));
        const std::int64_t target = rng.in_range(-14, 14);
        const auto expected = oracle(values, target);
        const auto actual = two_sum(values, target);
        CHECK_MSG(actual == expected, "round " + std::to_string(round));
    }
}

AEH_TEST(differential_extreme_domain_against_oracle) {
    const int pool[] = {kIntMin, kIntMin + 1, -2, -1, 0, 1, 2, kIntMax - 1, kIntMax};
    Rng rng{0xBADF00DULL};
    for (int round = 0; round < 3000; ++round) {
        std::vector<int> values(static_cast<std::size_t>(rng.in_range(0, 8)));
        for (auto& value : values) value = pool[rng.next() % (sizeof(pool) / sizeof(pool[0]))];
        // Targets: sums of two pool elements, plus values near the 64-bit limits.
        std::int64_t target = std::int64_t{pool[rng.next() % 9]} + std::int64_t{pool[rng.next() % 9]};
        if (round % 7 == 0) target = kI64Max - rng.in_range(0, 3);
        if (round % 11 == 0) target = kI64Min + rng.in_range(0, 3);
        CHECK_MSG(two_sum(values, target) == oracle(values, target), "round " + std::to_string(round));
    }
}

AEH_TEST(differential_wide_random_with_planted_pair) {
    Rng rng{12345ULL};
    for (int round = 0; round < 300; ++round) {
        std::vector<int> values(static_cast<std::size_t>(rng.in_range(2, 60)));
        for (auto& value : values) value = static_cast<int>(static_cast<std::int32_t>(rng.next()));
        const auto i = static_cast<std::size_t>(rng.next() % values.size());
        auto j = static_cast<std::size_t>(rng.next() % values.size());
        if (j == i) j = (j + 1) % values.size();
        const std::int64_t target = std::int64_t{values[i]} + std::int64_t{values[j]};
        const auto actual = two_sum(values, target);
        CHECK_MSG(actual.has_value(), "planted pair must be found, round " + std::to_string(round));
        CHECK_MSG(actual == oracle(values, target), "round " + std::to_string(round));
    }
}

AEH_TEST(input_vector_is_not_modified_and_result_is_repeatable) {
    const std::vector<int> values{9, 1, 8, 2, 7, 3};
    const auto copy = values;
    const auto first = two_sum(values, 10);
    const auto second = two_sum(values, 10);
    CHECK(values == copy);
    CHECK(first == second);
    CHECK(first == IndexPair(0, 1));
}

AEH_TEST(mixhash_spreads_values_that_collide_under_identity_hash) {
    // Build values that all fall into a single bucket if the hash is the
    // identity function (as in libstdc++/libc++): multiples of the table's
    // bucket count. Then check that MixHash does not keep them together.
    std::unordered_map<int, std::size_t> probe;
    probe.reserve(40000);
    const auto buckets = static_cast<std::int64_t>(probe.bucket_count());
    std::vector<int> adversarial;
    for (std::int64_t i = 0; i * buckets <= kIntMax && adversarial.size() < 40000; ++i) {
        adversarial.push_back(static_cast<int>(i * buckets));
    }
    CHECK(adversarial.size() >= 1000);

    std::unordered_map<int, std::size_t, aeh::MixHash> table;
    table.reserve(adversarial.size());
    for (std::size_t i = 0; i < adversarial.size(); ++i) table.emplace(adversarial[i], i);

    std::size_t longest_chain = 0;
    for (std::size_t bucket = 0; bucket < table.bucket_count(); ++bucket) {
        if (table.bucket_size(bucket) > longest_chain) longest_chain = table.bucket_size(bucket);
    }
    // A well-mixed table of ~40k keys has chains of length ~10; the failure
    // mode being guarded against is a chain of length ~40,000.
    CHECK_MSG(longest_chain <= 64, "longest chain was " + std::to_string(longest_chain));

    // And the algorithm itself still answers correctly on that input.
    CHECK(!two_sum(adversarial, -7));
    // adversarial[k] == k * buckets, so target 20 * buckets is reached by every
    // index pair summing to 20. The contract returns the pair with the smallest
    // right index: j = 11 (with i = 9), not the pair (3, 17) used to build it.
    CHECK(two_sum(adversarial, std::int64_t{adversarial[3]} + adversarial[17]) == IndexPair(9, 11));
}
