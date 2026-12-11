# Algorithm Evaluation Harness (C++20)

A compact, deterministic harness for checking algorithmic correctness, edge cases, input contracts, and build reproducibility. It implements a `two_sum` reference solution, a strict stdin CLI, and a dependency-free test executable.

## Contract of `aeh::two_sum(values, target)`
- Returns `{i, j}` with `i < j` and `values[i] + values[j] == target`, or `std::nullopt`. An element is never paired with itself.
- The sum is mathematical: `target` is `std::int64_t` and complement bounds checks prevent signed integer overflow for any `int` inputs.
- **Unique answer:** the pair with the smallest `j`, then the smallest `i`.
- Expected O(n) time and O(n) space. The lookup table uses `aeh::MixHash` (a SplitMix64 finalizer) instead of the identity `std::hash<int>`; this prevents hash-bucket collision degradation on adversarial inputs (40,000 colliding values run in ~1.4 ms instead of ~2.3 s). The mixer uses a fixed constant, so a determined adversary who knows it could still craft collisions.

## CLI
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
printf '4 9\n2 7 11 15\n' | ./build/aeh      # -> 0 1
```
Input: `n target v_1 … v_n`, whitespace-separated decimal integers. `0 ≤ n ≤ 1,000,000`; `target` is a signed 64-bit integer; values are signed 32-bit integers. Output: `i j` (zero-based) or `NO_SOLUTION`. Exit `0` on success (including `NO_SOLUTION`), `2` on invalid input with an `error: …` message on stderr.

Parsing is strict (`std::from_chars`): no `+`, decimals, exponents, hex, out-of-range values, tokens over 24 characters, or **extra tokens after the declared `n` values**—malformed tokens like `3.5` and trailing data are rejected rather than truncated.

## Build options
`-DAEH_SANITIZE=ON` (ASan + UBSan, GCC/Clang), `-DAEH_WARNINGS_AS_ERRORS=OFF` (default ON; warnings: `-Wall -Wextra -Wpedantic -Wshadow -Wconversion`, `/W4 /permissive-` on MSVC). Requires CMake ≥ 3.20 and a C++20 compiler.

## Tests
`aeh_tests` (self-registering cases; `--list`, optional name filter) plus black-box CTest cases that run the real `aeh` binary (`tests/cli_smoke.cmake`). Coverage: contract/tie-breaking, `int`/`int64` boundary values, three deterministic differential tests against an O(n²) oracle (fixed-seed PRNG), hash-chain-length check on an adversarial set, input immutability, and the CLI error paths. See TESTING.md for what was actually run.

## Limitations
Single problem; not a general judge. No fuzzing, benchmarks, or property-testing framework. Windows/macOS CI jobs are defined but unverified.
