#pragma once
// Minimal dependency-free test framework: self-registering cases, CHECK macros,
// and a runner (see test_main.cpp). Deliberately tiny so the build has no
// third-party dependencies.

#include <iostream>
#include <string>
#include <vector>

namespace aeh_test {

struct Case {
    const char* name;
    void (*run)();
};

inline std::vector<Case>& registry() {
    static std::vector<Case> cases;  // function-local: safe static-init order
    return cases;
}

struct Registrar {
    Registrar(const char* name, void (*run)()) { registry().push_back({name, run}); }
};

inline int& failed_checks() {
    static int count = 0;
    return count;
}
inline int& passed_checks() {
    static int count = 0;
    return count;
}

inline void record(bool ok, const char* file, int line, const std::string& what) {
    if (ok) {
        ++passed_checks();
        return;
    }
    ++failed_checks();
    std::cerr << "  CHECK FAILED " << file << ':' << line << ": " << what << '\n';
}

}  // namespace aeh_test

#define AEH_TEST(name)                                                  \
    static void name();                                                 \
    static const ::aeh_test::Registrar registrar_##name(#name, &name);  \
    static void name()

#define CHECK(condition) ::aeh_test::record(static_cast<bool>(condition), __FILE__, __LINE__, #condition)
#define CHECK_MSG(condition, message) \
    ::aeh_test::record(static_cast<bool>(condition), __FILE__, __LINE__, std::string(#condition) + " -- " + (message))
