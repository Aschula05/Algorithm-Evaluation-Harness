# Project Overview — C++ Algorithm Evaluation Harness

A compact, deterministic C++20 reference implementation and evaluation harness for `two_sum`, complete with an overflow-safe core library, a strict stdin CLI, and a zero-dependency test suite.

## Design & Architecture
- **`include/algorithms.hpp`:** Implements `aeh::two_sum(values, target)` using `std::int64_t` arithmetic to prevent signed integer overflow, deterministic tie-breaking (smallest `j`, then smallest `i`), and `aeh::MixHash` (SplitMix64 finalizer) to eliminate hash-bucket collision degradation on adversarial inputs.
- **`include/cli.hpp` & `src/cli.cpp`:** Implements `run_cli(istream&, ostream&, ostream&)` with strict `std::from_chars` integer parsing, a 24-character token-length cap, bounds enforcement (`0 <= n <= 1,000,000`), and trailing-token rejection.
- **`src/main.cpp`:** Minimal CLI entrypoint wiring standard streams (`std::cin`, `std::cout`, `std::cerr`) to `aeh::run_cli`.
- **`tests/`:** Custom self-registering test runner (`test_framework.hpp`, `test_main.cpp`), unit and differential oracle tests (`test_two_sum.cpp`), CLI validation tests (`test_cli.cpp`), sample input fixtures (`tests/fixtures/`), and CTest black-box smoke tests (`cli_smoke.cmake`).
- **`CMakeLists.txt` & `.github/workflows/ci.yml`:** CMake 3.20+ build setup with strict compiler warnings (`-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror`), optional ASan/UBSan (`-DAEH_SANITIZE=ON`), and cross-platform CI configuration.
