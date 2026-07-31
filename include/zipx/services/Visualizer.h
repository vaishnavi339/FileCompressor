#pragma once

#include "zipx/models/HuffmanNode.h"
#include "zipx/algorithms/HuffmanTree.h"
#include "zipx/tui/Terminal.h"
#include <unordered_map>
#include <string>
#include <string_view>
#include <vector>
#include <memory>

namespace zipx::services {

/**
 * @brief Visualization module for step-by-step Huffman coding analysis.
 *
 * Provides ASCII art rendering for:
 *   1. Character Frequency Histograms & Tables
 *   2. ASCII Tree visualization of the Huffman Tree
 *   3. Binary Codes & Bit Savings Comparison Table
 *   4. Step-by-Step Compression Process Walkthrough
 */
class Visualizer {
public:
    Visualizer() = default;
    ~Visualizer() = default;

    /**
     * @brief Visualizes character frequency table and ASCII bar histogram.
     * @param frequencies Frequency map of characters to occurrence counts.
     */
    static void displayFrequencies(const std::unordered_map<char, int>& frequencies);

    /**
     * @brief Renders the Huffman Tree as a graphical ASCII tree.
     * @param root Pointer to root node of the Huffman Tree.
     */
    static void displayTree(const std::shared_ptr<models::HuffmanNode>& root);

    /**
     * @brief Displays generated binary codes, code lengths, and bit savings.
     * @param frequencies Map of character to occurrence counts.
     * @param codeMap Map of character to binary code string ('0'/'1').
     */
    static void displayBinaryCodes(const std::unordered_map<char, int>& frequencies,
                                   const std::unordered_map<char, std::string>& codeMap);

    /**
     * @brief Explains each phase of the Huffman compression algorithm visually step-by-step.
     * @param sampleText Sample string input to visualize.
     */
    static void visualizeStepByStep(std::string_view sampleText);

private:
    /**
     * @brief Helper to format non-printable characters for display (e.g. '\n' -> "\\n", ' ' -> "' '").
     */
    [[nodiscard]] static std::string formatSymbol(char ch);

    /**
     * @brief Recursive helper to print ASCII tree structure.
     */
    static void printTreeRecursive(const std::shared_ptr<models::HuffmanNode>& node,
                                   const std::string& prefix,
                                   bool isLeft,
                                   bool isRoot);
};

} // namespace zipx::services
