/**
 * @file test_FrequencyAnalyzer.cpp
 * @brief Unit tests for zipx::services::FrequencyAnalyzer
 *
 * Covers:
 *  - Empty string input          (edge case)
 *  - Single character            (edge case)
 *  - All identical characters    (edge case)
 *  - Alphanumeric text           (normal case)
 *  - Text with special chars     (control characters, spaces, newlines)
 *  - Large repeated pattern      (stress / performance)
 *  - Frequency counts are exact  (correctness)
 *  - Total count invariant       (sum of freqs == string length)
 */
#include "../tests/TestFramework.h"
#include "zipx/services/FrequencyAnalyzer.h"

#include <numeric>
#include <string>
#include <unordered_map>

using namespace zipx::tests;
using namespace zipx::services;

// Helper: returns the FrequencyAnalyzer with no external dependencies (unit-test-friendly)
static FrequencyAnalyzer makeAnalyzer() {
    return FrequencyAnalyzer(nullptr, nullptr);
}

// ─── Test: empty string ───────────────────────────────────────────────────────

TEST(FrequencyAnalyzer, EmptyStringReturnsEmptyMap) {
    auto fa = makeAnalyzer();
    auto freq = fa.analyzeText("");
    EXPECT_TRUE(freq.empty());
}

// ─── Test: single character ───────────────────────────────────────────────────

TEST(FrequencyAnalyzer, SingleCharFrequencyIsOne) {
    auto fa = makeAnalyzer();
    auto freq = fa.analyzeText("A");
    EXPECT_EQ(static_cast<int>(freq.size()), 1);
    EXPECT_EQ(freq.at('A'), 1);
}

// ─── Test: all identical characters ──────────────────────────────────────────

TEST(FrequencyAnalyzer, AllIdenticalCharsOneEntry) {
    auto fa = makeAnalyzer();
    std::string input(50, 'z');
    auto freq = fa.analyzeText(input);
    EXPECT_EQ(static_cast<int>(freq.size()), 1);
    EXPECT_EQ(freq.at('z'), 50);
}

// ─── Test: two distinct characters ───────────────────────────────────────────

TEST(FrequencyAnalyzer, TwoDistinctChars) {
    auto fa = makeAnalyzer();
    auto freq = fa.analyzeText("aaabbb");
    EXPECT_EQ(static_cast<int>(freq.size()), 2);
    EXPECT_EQ(freq.at('a'), 3);
    EXPECT_EQ(freq.at('b'), 3);
}

// ─── Test: normal alphanumeric text ──────────────────────────────────────────

TEST(FrequencyAnalyzer, AlphanumericTextCountsCorrectly) {
    auto fa = makeAnalyzer();
    // "hello" → h:1, e:1, l:2, o:1
    auto freq = fa.analyzeText("hello");
    EXPECT_EQ(freq.at('h'), 1);
    EXPECT_EQ(freq.at('e'), 1);
    EXPECT_EQ(freq.at('l'), 2);
    EXPECT_EQ(freq.at('o'), 1);
    EXPECT_EQ(static_cast<int>(freq.size()), 4);
}

// ─── Test: total count invariant ─────────────────────────────────────────────

TEST(FrequencyAnalyzer, SumOfFreqsEqualsInputLength) {
    auto fa = makeAnalyzer();
    std::string text = "The quick brown fox jumps over the lazy dog";
    auto freq = fa.analyzeText(text);
    int total = 0;
    for (auto& [_, f] : freq) total += f;
    EXPECT_EQ(total, static_cast<int>(text.size()));
}

// ─── Test: whitespace / control characters ────────────────────────────────────

TEST(FrequencyAnalyzer, WhitespaceAndNewlinesCounted) {
    auto fa = makeAnalyzer();
    std::string text = "ab\ncd\t ef";
    auto freq = fa.analyzeText(text);
    EXPECT_TRUE(freq.count('\n') == 1);
    EXPECT_TRUE(freq.count('\t') == 1);
    EXPECT_TRUE(freq.count(' ') == 1);
}

// ─── Test: binary / non-printable bytes ──────────────────────────────────────

TEST(FrequencyAnalyzer, BinaryBytesHandled) {
    auto fa = makeAnalyzer();
    // Null bytes and high bytes
    std::string text;
    text += '\x00'; text += '\x01'; text += '\xFF'; text += '\x00';
    auto freq = fa.analyzeText(text);
    EXPECT_EQ(freq.at('\x00'), 2);
    EXPECT_EQ(freq.at('\x01'), 1);
    EXPECT_EQ(freq.at('\xFF'), 1);
}

// ─── Test: large input ───────────────────────────────────────────────────────

TEST(FrequencyAnalyzer, LargeInputStressTest) {
    auto fa = makeAnalyzer();
    // Build 100000-char string cycling through 'a'-'z'
    std::string large;
    large.reserve(100'000);
    for (int i = 0; i < 100'000; ++i)
        large += static_cast<char>('a' + (i % 26));
    auto freq = fa.analyzeText(large);
    EXPECT_EQ(static_cast<int>(freq.size()), 26);
    // Each char appears exactly 100000/26 full times, remainder distributed
    int sum = 0;
    for (auto& [_, f] : freq) sum += f;
    EXPECT_EQ(sum, 100'000);
}

// ─── Test: key not present for unseen char ────────────────────────────────────

TEST(FrequencyAnalyzer, UnseenCharNotInMap) {
    auto fa = makeAnalyzer();
    auto freq = fa.analyzeText("abc");
    EXPECT_TRUE(freq.count('z') == 0);
}
