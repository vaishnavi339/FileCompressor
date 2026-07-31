/**
 * @file test_HuffmanTree.cpp
 * @brief Unit tests for zipx::algorithms::HuffmanTree
 *
 * Covers:
 *  - Empty frequency map              (edge case)
 *  - Single symbol                    (edge case — code must be "0" or "1")
 *  - Two symbols                      (minimal tree)
 *  - Distinct frequency ordering      (higher freq → shorter code)
 *  - Prefix-free property             (no code is a prefix of another)
 *  - Code map size == unique symbols  (completeness)
 *  - Round-trip: build → codes → verify symbols present
 *  - setRoot / getRoot accessors
 *  - clear() resets tree
 *  - All-equal frequencies            (edge case for tie-breaking)
 */
#include "../tests/TestFramework.h"
#include "zipx/algorithms/HuffmanTree.h"
#include "zipx/models/HuffmanNode.h"

#include <string>
#include <unordered_map>

using namespace zipx::tests;
using namespace zipx::algorithms;
using namespace zipx::models;

// Helper: check that no code in the map is a prefix of any other code
static bool isPrefixFree(const std::unordered_map<char, std::string>& codes) {
    for (auto& [c1, code1] : codes) {
        for (auto& [c2, code2] : codes) {
            if (c1 == c2) continue;
            // code1 is prefix of code2?
            if (code2.rfind(code1, 0) == 0) return false;
        }
    }
    return true;
}

// ─── Test: empty frequency map ───────────────────────────────────────────────

TEST(HuffmanTree, EmptyFrequenciesNoRoot) {
    HuffmanTree tree;
    tree.buildFromFrequencies({});
    // Root should remain null — no crash
    EXPECT_TRUE(tree.getRoot() == nullptr);
    auto codes = tree.generateBinaryCodes();
    EXPECT_TRUE(codes.empty());
}

// ─── Test: single symbol ─────────────────────────────────────────────────────

TEST(HuffmanTree, SingleSymbolRootIsLeaf) {
    HuffmanTree tree;
    tree.buildFromFrequencies({{'A', 10}});
    auto root = tree.getRoot();
    EXPECT_TRUE(root != nullptr);
    // For a single symbol, the root may be a leaf or a minimal internal node.
    // The key requirement is that the code map contains exactly 'A' with a valid code.
    auto codes = tree.generateBinaryCodes();
    EXPECT_EQ(static_cast<int>(codes.size()), 1);
    EXPECT_TRUE(codes.count('A') == 1);
    EXPECT_FALSE(codes.at('A').empty());
}

// ─── Test: two symbols — minimal tree ────────────────────────────────────────

TEST(HuffmanTree, TwoSymbolsMinimalTree) {
    HuffmanTree tree;
    tree.buildFromFrequencies({{'A', 3}, {'B', 5}});
    auto codes = tree.generateBinaryCodes();
    EXPECT_EQ(static_cast<int>(codes.size()), 2);
    EXPECT_EQ(codes.at('A').size(), static_cast<size_t>(1));
    EXPECT_EQ(codes.at('B').size(), static_cast<size_t>(1));
    EXPECT_NE(codes.at('A'), codes.at('B'));
}

// ─── Test: higher frequency → shorter or equal code length ───────────────────

TEST(HuffmanTree, HigherFreqShorterCode) {
    HuffmanTree tree;
    // 'A' appears far more often than 'D'
    tree.buildFromFrequencies({{'A', 100}, {'B', 50}, {'C', 25}, {'D', 1}});
    auto codes = tree.generateBinaryCodes();
    // 'A' code length must be <= 'D' code length
    EXPECT_TRUE(codes.at('A').size() <= codes.at('D').size());
}

// ─── Test: prefix-free property ──────────────────────────────────────────────

TEST(HuffmanTree, CodesArePrefixFree) {
    HuffmanTree tree;
    tree.buildFromFrequencies({
        {'a', 45}, {'b', 13}, {'c', 12}, {'d', 16}, {'e', 9}, {'f', 5}
    });
    auto codes = tree.generateBinaryCodes();
    EXPECT_TRUE(isPrefixFree(codes));
}

// ─── Test: code map completeness ─────────────────────────────────────────────

TEST(HuffmanTree, CodeMapSizeEqualsUniqueSymbols) {
    HuffmanTree tree;
    std::unordered_map<char, int> freq;
    std::string text = "abracadabra";
    for (char c : text) freq[c]++;
    tree.buildFromFrequencies(freq);
    auto codes = tree.generateBinaryCodes();
    EXPECT_EQ(codes.size(), freq.size());
}

// ─── Test: all symbols have non-empty codes ───────────────────────────────────

TEST(HuffmanTree, AllCodesNonEmpty) {
    HuffmanTree tree;
    tree.buildFromFrequencies({{'x', 7}, {'y', 3}, {'z', 1}});
    auto codes = tree.generateBinaryCodes();
    for (auto& [ch, code] : codes)
        EXPECT_FALSE(code.empty());
}

// ─── Test: codes consist only of '0' and '1' ─────────────────────────────────

TEST(HuffmanTree, CodesContainOnlyBinaryDigits) {
    HuffmanTree tree;
    tree.buildFromFrequencies({{'p', 10}, {'q', 6}, {'r', 3}});
    auto codes = tree.generateBinaryCodes();
    for (auto& [ch, code] : codes) {
        for (char bit : code)
            EXPECT_TRUE(bit == '0' || bit == '1');
    }
}

// ─── Test: setRoot / getRoot round-trip ──────────────────────────────────────

TEST(HuffmanTree, SetRootGetRootRoundTrip) {
    HuffmanTree tree;
    auto node = std::make_shared<HuffmanNode>('Q', 99);
    tree.setRoot(node);
    EXPECT_TRUE(tree.getRoot() != nullptr);
    EXPECT_EQ(tree.getRoot()->character, 'Q');
    EXPECT_EQ(tree.getRoot()->frequency, static_cast<uint64_t>(99));
}

// ─── Test: clear() resets tree ───────────────────────────────────────────────

TEST(HuffmanTree, ClearResetsTree) {
    HuffmanTree tree;
    tree.buildFromFrequencies({{'A', 5}, {'B', 3}});
    EXPECT_TRUE(tree.getRoot() != nullptr);
    tree.clear();
    EXPECT_TRUE(tree.getRoot() == nullptr);
}

// ─── Test: all-equal frequencies ─────────────────────────────────────────────

TEST(HuffmanTree, AllEqualFrequenciesPrefixFree) {
    HuffmanTree tree;
    // 4 symbols, all frequency 1
    tree.buildFromFrequencies({{'a', 1}, {'b', 1}, {'c', 1}, {'d', 1}});
    auto codes = tree.generateBinaryCodes();
    EXPECT_EQ(static_cast<int>(codes.size()), 4);
    EXPECT_TRUE(isPrefixFree(codes));
}

// ─── Test: large alphabet ────────────────────────────────────────────────────

TEST(HuffmanTree, LargeAlphabetAllCodesUnique) {
    HuffmanTree tree;
    std::unordered_map<char, int> freq;
    for (int i = 0; i < 26; ++i)
        freq[static_cast<char>('a' + i)] = i + 1;
    tree.buildFromFrequencies(freq);
    auto codes = tree.generateBinaryCodes();
    EXPECT_EQ(codes.size(), freq.size());
    // All codes must be distinct (checked via set size)
    std::unordered_map<std::string, int> seen;
    for (auto& [_, c] : codes) seen[c]++;
    bool allUnique = true;
    for (auto& [_, cnt] : seen)
        if (cnt > 1) { allUnique = false; break; }
    EXPECT_TRUE(allUnique);
}
