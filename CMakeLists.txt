cmake_minimum_required(VERSION 3.20)
project(algorithm_evaluation_harness VERSION 1.1.0 LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(AEH_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" ON)
option(AEH_SANITIZE "Build with AddressSanitizer + UndefinedBehaviorSanitizer (GCC/Clang)" OFF)

# One place for warning/sanitizer flags; every target links this interface.
add_library(aeh_options INTERFACE)
if(MSVC)
  target_compile_options(aeh_options INTERFACE /W4 /permissive-)
  if(AEH_WARNINGS_AS_ERRORS)
    target_compile_options(aeh_options INTERFACE /WX)
  endif()
  if(AEH_SANITIZE)
    message(WARNING "AEH_SANITIZE is not wired up for MSVC; ignoring.")
  endif()
else()
  target_compile_options(aeh_options INTERFACE -Wall -Wextra -Wpedantic -Wshadow -Wconversion)
  if(AEH_WARNINGS_AS_ERRORS)
    target_compile_options(aeh_options INTERFACE -Werror)
  endif()
  if(AEH_SANITIZE)
    target_compile_options(aeh_options INTERFACE
      -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(aeh_options INTERFACE -fsanitize=address,undefined)
  endif()
endif()

# Library: CLI logic (testable without spawning a process).
add_library(aeh_core STATIC src/cli.cpp)
target_include_directories(aeh_core PUBLIC include)
target_link_libraries(aeh_core PUBLIC aeh_options)

# Command-line program.
add_executable(aeh src/main.cpp)
target_link_libraries(aeh PRIVATE aeh_core)
install(TARGETS aeh RUNTIME DESTINATION bin)

# Tests.
enable_testing()
add_executable(aeh_tests tests/test_main.cpp tests/test_two_sum.cpp tests/test_cli.cpp)
target_link_libraries(aeh_tests PRIVATE aeh_core)
add_test(NAME unit_tests COMMAND aeh_tests)

# Black-box tests of the real executable (stdin -> stdout/stderr/exit code).
function(aeh_cli_test name fixture rc)
  cmake_parse_arguments(ARG "" "OUT;ERR_REGEX" "" ${ARGN})
  set(args -DAEH_BIN=$<TARGET_FILE:aeh> -DINPUT=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/${fixture} -DEXPECT_RC=${rc})
  if(DEFINED ARG_OUT)
    list(APPEND args "-DEXPECT_OUT=${ARG_OUT}")
  endif()
  if(DEFINED ARG_ERR_REGEX)
    list(APPEND args "-DEXPECT_ERR_REGEX=${ARG_ERR_REGEX}")
  endif()
  add_test(NAME cli_${name}
           COMMAND ${CMAKE_COMMAND} ${args} -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_smoke.cmake)
endfunction()

aeh_cli_test(basic basic.in 0 OUT "0 1\n")
aeh_cli_test(no_solution no_solution.in 0 OUT "NO_SOLUTION\n")
aeh_cli_test(wide_target wide_target.in 0 OUT "0 1\n")
aeh_cli_test(empty_input empty.in 2 ERR_REGEX "missing count")
aeh_cli_test(decimal_token decimal_token.in 2 ERR_REGEX "not a valid integer")
aeh_cli_test(extra_tokens extra_tokens.in 2 ERR_REGEX "unexpected extra input")
