// Minimal dependency-free test harness (docs/decisions.md D-004).
//
//   LLD_TEST(name) { ... }            defines and registers a test case
//   LLD_CHECK(expr)                   records a failure if expr is false
//   LLD_CHECK_EQ(actual, expected)    compares with ==; both must be printable
//   LLD_CHECK_THROWS(expr, Exception) expects expr to throw Exception
//
// Link with lld_test_main, which runs every registered test and returns a
// non-zero exit code if any check failed. Not thread-safe: checks must run
// on the main thread.
#pragma once

#include <functional>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace lld::test {

struct TestCase {
    std::string name;
    std::function<void()> body;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

inline int& failure_count() {
    static int failures = 0;
    return failures;
}

inline void report_failure(const char* file, int line, const std::string& message) {
    ++failure_count();
    std::cerr << file << ':' << line << ": check failed: " << message << '\n';
}

struct Registrar {
    Registrar(std::string name, std::function<void()> body) {
        registry().push_back({std::move(name), std::move(body)});
    }
};

}  // namespace lld::test

#define LLD_TEST_CONCAT_INNER(a, b) a##b
#define LLD_TEST_CONCAT(a, b) LLD_TEST_CONCAT_INNER(a, b)

#define LLD_TEST(name)                                                        \
    static void name();                                                       \
    static const ::lld::test::Registrar LLD_TEST_CONCAT(lld_registrar_, name){ \
        #name, &name};                                                        \
    static void name()

#define LLD_CHECK(expr)                                                    \
    do {                                                                   \
        if (!(expr)) ::lld::test::report_failure(__FILE__, __LINE__, #expr); \
    } while (false)

#define LLD_CHECK_EQ(actual, expected)                                           \
    do {                                                                         \
        const auto& lld_actual = (actual);                                       \
        const auto& lld_expected = (expected);                                   \
        if (!(lld_actual == lld_expected)) {                                     \
            std::cerr << "  actual:   " << lld_actual << "\n  expected: "        \
                      << lld_expected << '\n';                                   \
            ::lld::test::report_failure(__FILE__, __LINE__,                      \
                                        #actual " == " #expected);               \
        }                                                                        \
    } while (false)

#define LLD_CHECK_THROWS(expr, exception_type)                                   \
    do {                                                                         \
        bool lld_threw = false;                                                  \
        try {                                                                    \
            static_cast<void>(expr);                                             \
        } catch (const exception_type&) {                                        \
            lld_threw = true;                                                    \
        }                                                                        \
        if (!lld_threw)                                                          \
            ::lld::test::report_failure(__FILE__, __LINE__,                      \
                                        #expr " throws " #exception_type);       \
    } while (false)
