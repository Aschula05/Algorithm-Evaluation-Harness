# Testing and Verification Guide

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --parallel
ctest --test-dir build --output-on-failure
printf '4 9\n2 7 11 15\n' | ./build/aeh

# Sanitizers (GCC/Clang)
cmake -S . -B build-san -DAEH_SANITIZE=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-san --parallel && ctest --test-dir build-san --output-on-failure
```

`./build/aeh_tests --list` shows case names; `./build/aeh_tests overflow` runs a subset.

## Verification Status
- **Verified:** GCC 13.3 / Linux x86-64, CMake 4.5.1.
- **Unverified environments:** Clang, MSVC, macOS, 32-bit targets, and GitHub Actions CI execution (workflow linted with `actionlint`).
- **Coverage:** No coverage instrumentation is configured for this target.
