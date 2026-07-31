/**
 * @file TestFramework.h
 * @brief Lightweight single-header unit test framework for ZipX.
 *
 * Provides:
 *  - TEST(suite, name) macro to register test cases.
 *  - EXPECT_TRUE / EXPECT_FALSE / EXPECT_EQ / EXPECT_NE / EXPECT_THROW macros.
 *  - Coloured terminal output (green pass / red fail).
 *  - runAllTests() function that executes every registered test.
 */
#pragma once

#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace zipx::tests {

// ─── ANSI colour codes ────────────────────────────────────────────────────────
static constexpr const char* CLR_RESET  = "\033[0m";
static constexpr const char* CLR_GREEN  = "\033[32m";
static constexpr const char* CLR_RED    = "\033[31m";
static constexpr const char* CLR_YELLOW = "\033[33m";
static constexpr const char* CLR_CYAN   = "\033[36m";
static constexpr const char* CLR_BOLD   = "\033[1m";
static constexpr const char* CLR_DIM    = "\033[2m";

// ─── Registry ─────────────────────────────────────────────────────────────────
struct TestCase {
    std::string suite;
    std::string name;
    std::function<void()> fn;
};

inline std::vector<TestCase>& testRegistry() {
    static std::vector<TestCase> reg;
    return reg;
}

struct TestRegistrar {
    TestRegistrar(const char* suite, const char* name, std::function<void()> fn) {
        testRegistry().push_back({suite, name, std::move(fn)});
    }
};

// ─── Per-test failure collection ──────────────────────────────────────────────
inline std::vector<std::string>& currentFailures() {
    static std::vector<std::string> f;
    return f;
}

// ─── Assertion macros ─────────────────────────────────────────────────────────
#define EXPECT_TRUE(expr)                                                        \
    do {                                                                         \
        if (!(expr)) {                                                           \
            std::ostringstream _oss;                                             \
            _oss << "  " << __FILE__ << ":" << __LINE__                         \
                 << "  EXPECT_TRUE(" #expr ") FAILED";                          \
            ::zipx::tests::currentFailures().push_back(_oss.str());             \
        }                                                                        \
    } while (false)

#define EXPECT_FALSE(expr)                                                       \
    do {                                                                         \
        if ((expr)) {                                                            \
            std::ostringstream _oss;                                             \
            _oss << "  " << __FILE__ << ":" << __LINE__                         \
                 << "  EXPECT_FALSE(" #expr ") FAILED";                         \
            ::zipx::tests::currentFailures().push_back(_oss.str());             \
        }                                                                        \
    } while (false)

#define EXPECT_EQ(a, b)                                                          \
    do {                                                                         \
        auto _va = (a); auto _vb = (b);                                         \
        if (!(_va == _vb)) {                                                     \
            std::ostringstream _oss;                                             \
            _oss << "  " << __FILE__ << ":" << __LINE__                         \
                 << "  EXPECT_EQ(" #a ", " #b ") FAILED"                        \
                 << "  [got: " << _va << " vs " << _vb << "]";                  \
            ::zipx::tests::currentFailures().push_back(_oss.str());             \
        }                                                                        \
    } while (false)

#define EXPECT_NE(a, b)                                                          \
    do {                                                                         \
        auto _va = (a); auto _vb = (b);                                         \
        if (_va == _vb) {                                                        \
            std::ostringstream _oss;                                             \
            _oss << "  " << __FILE__ << ":" << __LINE__                         \
                 << "  EXPECT_NE(" #a ", " #b ") FAILED"                        \
                 << "  [both == " << _va << "]";                                 \
            ::zipx::tests::currentFailures().push_back(_oss.str());             \
        }                                                                        \
    } while (false)

#define EXPECT_THROW(expr, exc_type)                                             \
    do {                                                                         \
        bool _threw = false;                                                     \
        try { (expr); } catch (const exc_type&) { _threw = true; }              \
        catch (...) {}                                                           \
        if (!_threw) {                                                           \
            std::ostringstream _oss;                                             \
            _oss << "  " << __FILE__ << ":" << __LINE__                         \
                 << "  EXPECT_THROW(" #expr ", " #exc_type ") FAILED"           \
                    " (no exception thrown)";                                    \
            ::zipx::tests::currentFailures().push_back(_oss.str());             \
        }                                                                        \
    } while (false)

#define EXPECT_NO_THROW(expr)                                                    \
    do {                                                                         \
        try { (expr); }                                                          \
        catch (const std::exception& _e) {                                       \
            std::ostringstream _oss;                                             \
            _oss << "  " << __FILE__ << ":" << __LINE__                         \
                 << "  EXPECT_NO_THROW(" #expr ") FAILED: " << _e.what();       \
            ::zipx::tests::currentFailures().push_back(_oss.str());             \
        }                                                                        \
    } while (false)

// ─── TEST macro ──────────────────────────────────────────────────────────────
#define TEST(Suite, Name)                                                        \
    static void Suite##_##Name##_impl();                                         \
    static ::zipx::tests::TestRegistrar Suite##_##Name##_reg(                   \
        #Suite, #Name, Suite##_##Name##_impl);                                   \
    static void Suite##_##Name##_impl()

// ─── Runner ───────────────────────────────────────────────────────────────────
inline int runAllTests() {
    auto& reg = testRegistry();
    int passed = 0, failed = 0;
    std::string lastSuite;

    std::cout << CLR_BOLD << CLR_CYAN
              << "\n╔══════════════════════════════════════════════════════╗\n"
              << "║           ZipX Unit Test Runner  v1.0                ║\n"
              << "╚══════════════════════════════════════════════════════╝\n"
              << CLR_RESET << "\n";

    for (auto& tc : reg) {
        if (tc.suite != lastSuite) {
            std::cout << CLR_BOLD << CLR_YELLOW
                      << "\n  ── " << tc.suite << " ──\n"
                      << CLR_RESET;
            lastSuite = tc.suite;
        }

        currentFailures().clear();
        try {
            tc.fn();
        } catch (const std::exception& ex) {
            currentFailures().push_back(
                std::string("  Unexpected exception: ") + ex.what());
        } catch (...) {
            currentFailures().push_back("  Unexpected unknown exception");
        }

        if (currentFailures().empty()) {
            std::cout << CLR_GREEN << "  [PASS]" << CLR_RESET
                      << "  " << tc.suite << "::" << tc.name << "\n";
            ++passed;
        } else {
            std::cout << CLR_RED << CLR_BOLD << "  [FAIL]" << CLR_RESET
                      << "  " << tc.suite << "::" << tc.name << "\n";
            for (const auto& msg : currentFailures())
                std::cout << CLR_RED << msg << CLR_RESET << "\n";
            ++failed;
        }
    }

    int total = passed + failed;
    std::cout << "\n" << CLR_BOLD
              << "  Results: " << CLR_GREEN << passed << " passed"
              << CLR_RESET << CLR_BOLD << " / "
              << CLR_RED   << failed << " failed"
              << CLR_RESET << CLR_BOLD << " / " << total << " total\n"
              << CLR_RESET << "\n";

    return (failed == 0) ? 0 : 1;
}

} // namespace zipx::tests
