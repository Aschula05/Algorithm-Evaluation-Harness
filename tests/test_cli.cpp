#include "cli.hpp"
#include "test_framework.hpp"

#include <sstream>
#include <string>

namespace {

struct Outcome {
    int rc;
    std::string out;
    std::string err;
};

Outcome run(const std::string& input) {
    std::istringstream in(input);
    std::ostringstream out;
    std::ostringstream err;
    const int rc = aeh::run_cli(in, out, err);
    return {rc, out.str(), err.str()};
}

bool contains(const std::string& haystack, const std::string& needle) {
    return haystack.find(needle) != std::string::npos;
}

}  // namespace

AEH_TEST(cli_documented_example) {
    const auto result = run("4 9\n2 7 11 15\n");
    CHECK(result.rc == 0);
    CHECK(result.out == "0 1\n");
    CHECK(result.err.empty());
}

AEH_TEST(cli_no_solution_is_success) {
    const auto result = run("3 100\n1 2 3\n");
    CHECK(result.rc == 0);
    CHECK(result.out == "NO_SOLUTION\n");
}

AEH_TEST(cli_zero_values_is_valid) {
    const auto result = run("0 0\n");
    CHECK(result.rc == 0);
    CHECK(result.out == "NO_SOLUTION\n");
}

AEH_TEST(cli_accepts_any_whitespace_layout_and_negative_numbers) {
    const auto result = run("  3\t-5\r\n-1   -4\n\n 7  \n");
    CHECK(result.rc == 0);
    CHECK(result.out == "0 1\n");
}

AEH_TEST(cli_accepts_64_bit_target_and_does_not_overflow) {
    const auto result = run("2 2147483648\n2147483647 1\n");
    CHECK(result.rc == 0);
    CHECK(result.out == "0 1\n");
    const auto extreme = run("2 9223372036854775807\n2147483647 -1\n");
    CHECK(extreme.rc == 0);
    CHECK(extreme.out == "NO_SOLUTION\n");
}

AEH_TEST(cli_rejects_empty_and_truncated_input) {
    for (const char* input : {"", "   \n", "3", "3 9", "3 9\n1 2\n"}) {
        const auto result = run(input);
        CHECK_MSG(result.rc == 2, std::string("input: '") + input + "'");
        CHECK(result.out.empty());
        CHECK(contains(result.err, "error:"));
    }
}

AEH_TEST(cli_rejects_negative_or_oversized_count) {
    CHECK(run("-1 5\n").rc == 2);
    const auto over = run("1000001 0\n");
    CHECK(over.rc == 2);
    CHECK(contains(over.err, "exceeds the supported limit"));
    const auto huge = run("99999999999999999999 0\n");
    CHECK(huge.rc == 2);
    CHECK(contains(huge.err, "out of range"));
}

AEH_TEST(cli_rejects_non_integer_tokens_instead_of_truncating) {
    // The original parser accepted "3.5" as 3 and left ".5" unread.
    for (const char* input : {"3 5\n1 2 3.5\n", "3 5\n1 2 abc\n", "3 5\n1 2 1e1\n", "2 5\n1 +2\n",
                              "2 5\n1 0x2\n", "2 5.0\n1 2\n", "2.5 5\n1 2\n", "2 5\n1 -\n"}) {
        const auto result = run(input);
        CHECK_MSG(result.rc == 2, std::string("input: '") + input + "'");
        CHECK(result.out.empty());
    }
}

AEH_TEST(cli_rejects_values_outside_32_bit_range) {
    const auto result = run("2 0\n1 2147483648\n");
    CHECK(result.rc == 2);
    CHECK(contains(result.err, "value #2"));
    CHECK(contains(result.err, "out of range"));
    CHECK(run("2 0\n-2147483649 1\n").rc == 2);
    CHECK(run("2 0\n-2147483648 2147483647\n").rc == 0);
}

AEH_TEST(cli_rejects_extra_input_after_the_declared_values) {
    // The original silently ignored trailing tokens, hiding count mismatches.
    const auto result = run("2 9\n2 7 11 15\n");
    CHECK(result.rc == 2);
    CHECK(result.out.empty());
    CHECK(contains(result.err, "unexpected extra input"));
}

AEH_TEST(cli_rejects_overlong_tokens_without_unbounded_allocation) {
    const auto result = run("1 0\n" + std::string(1000, '9') + "\n");
    CHECK(result.rc == 2);
    CHECK(contains(result.err, "too long"));
}

AEH_TEST(cli_accepts_the_maximum_supported_size) {
    // 1,000,000 values: 999,998 zeros followed by a pair summing to the target.
    std::string input = "1000000 3\n";
    input.reserve(2'000'100);
    for (int i = 0; i < 999998; ++i) input += "0 ";
    input += "1 2\n";
    const auto result = run(input);
    CHECK(result.rc == 0);
    CHECK(result.out == "999998 999999\n");
}
