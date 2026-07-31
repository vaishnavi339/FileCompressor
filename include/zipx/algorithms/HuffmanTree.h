#pragma once

#include "zipx/models/HuffmanNode.h"
#include "zipx/algorithms/PriorityQueueManager.h"
#include <unordered_map>
#include <string>
#include <vector>
#include <memory>

namespace zipx::algorithms {

/**
 * @brief Manages construction, recursive DFS traversal, and binary code generation of the Huffman Tree.
 */
class HuffmanTree {
public:
    HuffmanTree() = default;
    ~HuffmanTree() = default;

    // Disable copy, allow move
    HuffmanTree(const HuffmanTree&) = delete;
    HuffmanTree& operator=(const HuffmanTree&) = delete;
    HuffmanTree(HuffmanTree&&) noexcept = default;
    HuffmanTree& operator=(HuffmanTree&&) noexcept = default;

    /**
     * @brief Step 1-4: Builds the Huffman Tree from character frequency map using a Min-Heap Priority Queue.
     * 
     * @param frequencies Map associating each character with its occurrence frequency.
     */
    void buildFromFrequencies(const std::unordered_map<char, int>& frequencies);

    /**
     * @brief Step 5: Generates binary prefix code strings ('0' and '1') for every character using recursive DFS.
     * 
     * @return std::unordered_map<char, std::string> Map mapping each character to its binary bit code string.
     */
    [[nodiscard]] std::unordered_map<char, std::string> generateBinaryCodes() const;

    /**
     * @brief Sets the root node directly (useful for decoding/reconstruction).
     * @param root Pointer to root HuffmanNode.
     */
    void setRoot(std::shared_ptr<models::HuffmanNode> root);

    /**
     * @brief Gets the root node of the Huffman Tree.
     * @return std::shared_ptr<models::HuffmanNode> Root node pointer.
     */
    [[nodiscard]] std::shared_ptr<models::HuffmanNode> getRoot() const;

    /**
     * @brief Prints the generated character code map to stdout.
     * @param codeMap Map of characters to binary code strings.
     */
    void displayCodes(const std::unordered_map<char, std::string>& codeMap) const;

    /**
     * @brief Clears the tree structure.
     */
    void clear();

private:
    /**
     * @brief Recursive Depth-First Search (DFS) helper function to generate binary codes.
     * 
     * Traverses left child with bit '0' and right child with bit '1'.
     * 
     * @param node Current node in DFS traversal.
     * @param currentCode Current accumulated binary code path.
     * @param codeMap Output hash map storing generated binary codes.
     */
    void generateCodesDFS(const std::shared_ptr<models::HuffmanNode>& node,
                          std::string currentCode,
                          std::unordered_map<char, std::string>& codeMap) const;

    std::shared_ptr<models::HuffmanNode> m_root{nullptr};
};

} // namespace zipx::algorithms
