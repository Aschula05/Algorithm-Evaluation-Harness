// Test runner. Usage: aeh_tests [--list] [substring-filter]
#include "test_framework.hpp"

#include <cstdlib>
#include <cstring>
#include <exception>
#include <iostream>

int main(int argc, char** argv) {
    const char* filter = nullptr;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--list") == 0) {
            for (const auto& test_case : aeh_test::registry()) std::cout << test_case.name << '\n';
            return EXIT_SUCCESS;
        }
        filter = argv[i];
    }

    int run = 0;
    int failed_cases = 0;
    for (const auto& test_case : aeh_test::registry()) {
        if (filter && !std::strstr(test_case.name, filter)) continue;
        ++run;
        const int before = aeh_test::failed_checks();
        try {
            test_case.run();
        } catch (const std::exception& error) {
            ++aeh_test::failed_checks();
            std::cerr << "  UNCAUGHT EXCEPTION: " << error.what() << '\n';
        } catch (...) {
            ++aeh_test::failed_checks();
            std::cerr << "  UNCAUGHT NON-STANDARD EXCEPTION\n";
        }
        const bool ok = aeh_test::failed_checks() == before;
        if (!ok) ++failed_cases;
        std::cout << (ok ? "PASS " : "FAIL ") << test_case.name << '\n';
    }

    if (run == 0) {
        std::cerr << "No test cases matched.\n";
        return EXIT_FAILURE;
    }
    std::cout << (run - failed_cases) << '/' << run << " test cases passed ("
              << aeh_test::passed_checks() << " checks passed, " << aeh_test::failed_checks()
              << " failed).\n";
    return failed_cases == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
