#include "cli.hpp"

#include "algorithms.hpp"

#include <cctype>
#include <charconv>
#include <cstdint>
#include <istream>
#include <ostream>
#include <string>
#include <system_error>
#include <vector>

namespace aeh {
namespace {

// Longest accepted token. A signed 64-bit integer needs at most 20 characters
// ("-9223372036854775808"); the cap keeps a hostile, whitespace-free input from
// forcing an unbounded allocation.
constexpr std::size_t kMaxTokenLength = 24;

enum class Token { ok, end_of_input, too_long };

Token next_token(std::istream& in, std::string& token) {
    token.clear();
    int ch = in.get();
    while (ch != std::istream::traits_type::eof() && std::isspace(static_cast<unsigned char>(ch))) {
        ch = in.get();
    }
    if (ch == std::istream::traits_type::eof()) return Token::end_of_input;
    while (ch != std::istream::traits_type::eof() && !std::isspace(static_cast<unsigned char>(ch))) {
        if (token.size() >= kMaxTokenLength) return Token::too_long;
        token.push_back(static_cast<char>(ch));
        ch = in.get();
    }
    return Token::ok;
}

enum class Parse { ok, malformed, out_of_range };

template <class Integer>
Parse parse_integer(const std::string& token, Integer& result) {
    const char* const first = token.data();
    const char* const last = first + token.size();
    const auto [end, ec] = std::from_chars(first, last, result);
    if (ec == std::errc::result_out_of_range) return Parse::out_of_range;
    if (ec != std::errc{} || end != last) return Parse::malformed;
    return Parse::ok;
}

int fail(std::ostream& err, const std::string& message) {
    err << "error: " << message << '\n';
    return 2;
}

}  // namespace

int run_cli(std::istream& in, std::ostream& out, std::ostream& err) {
    constexpr const char* kUsage = "input must be: n target v_1 ... v_n (whitespace-separated integers)";
    std::string token;

    auto read = [&](const char* what, auto& destination) -> int {
        switch (next_token(in, token)) {
            case Token::end_of_input:
                return fail(err, std::string("missing ") + what + "; " + kUsage);
            case Token::too_long:
                return fail(err, std::string(what) + " is too long to be a valid integer");
            case Token::ok:
                break;
        }
        switch (parse_integer(token, destination)) {
            case Parse::ok:
                return 0;
            case Parse::out_of_range:
                return fail(err, std::string(what) + " '" + token + "' is out of range");
            case Parse::malformed:
                return fail(err, std::string(what) + " '" + token + "' is not a valid integer");
        }
        return 2;  // unreachable
    };

    std::uint64_t count = 0;
    std::int64_t target = 0;
    if (const int rc = read("count", count)) return rc;
    if (count > kMaxValues) {
        return fail(err, "count " + std::to_string(count) + " exceeds the supported limit (" +
                             std::to_string(kMaxValues) + ")");
    }
    if (const int rc = read("target", target)) return rc;

    std::vector<int> values(static_cast<std::size_t>(count));
    for (std::size_t i = 0; i < values.size(); ++i) {
        const std::string what = "value #" + std::to_string(i + 1);
        if (const int rc = read(what.c_str(), values[i])) return rc;
    }

    switch (next_token(in, token)) {
        case Token::end_of_input:
            break;
        case Token::ok:
        case Token::too_long:
            return fail(err, "unexpected extra input after " + std::to_string(count) +
                                 " values (the count and the number of values disagree)");
    }

    const auto answer = two_sum(values, target);
    if (!answer) {
        out << "NO_SOLUTION\n";
    } else {
        out << answer->first << ' ' << answer->second << '\n';
    }
    return 0;
}

}  // namespace aeh
