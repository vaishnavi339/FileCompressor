#pragma once

#include <cstdint>
#include <memory>

namespace zipx::models {

/**
 * @brief Node model for building and traversing the Huffman Tree.
 * 
 * Represents both leaf nodes (holding actual character byte data)
 * and internal branch nodes (combining frequency weights).
 */
class HuffmanNode {
public:
    char character{'\0'};                           ///< Character byte payload (used for leaf nodes)
    char minChar{'\0'};                             ///< Minimum symbol character in subtree (for deterministic tie-breaking)
    uint64_t frequency{0};                          ///< Weight/frequency count of character or subtree
    std::shared_ptr<HuffmanNode> left{nullptr};     ///< Pointer to left child ('0' bit branch)
    std::shared_ptr<HuffmanNode> right{nullptr};    ///< Pointer to right child ('1' bit branch)

    /**
     * @brief Default constructor initializing empty node.
     */
    HuffmanNode() = default;

    /**
     * @brief Leaf node constructor for a specific character and its frequency.
     * @param ch Character symbol.
     * @param freq Occurrences count of the character.
     */
    HuffmanNode(char ch, uint64_t freq);

    /**
     * @brief Internal parent node constructor combining two subtrees.
     * @param freq Sum of frequencies of left and right child nodes.
     * @param l Shared pointer to left child node.
     * @param r Shared pointer to right child node.
     */
    HuffmanNode(uint64_t freq, std::shared_ptr<HuffmanNode> l, std::shared_ptr<HuffmanNode> r);

    /**
     * @brief Destructor.
     */
    ~HuffmanNode() = default;

    /**
     * @brief Checks if this node is a leaf (has no left or right children).
     * @return true if both left and right pointers are nullptr, false otherwise.
     */
    [[nodiscard]] bool isLeaf() const;

    /**
     * @brief Comparator functor for min-heap priority queue ordering.
     * 
     * Higher frequency nodes are ordered lower so that nodes with smaller frequencies
     * are popped first (top of min-heap).
     */
    struct Compare {
        bool operator()(const std::shared_ptr<HuffmanNode>& lhs, const std::shared_ptr<HuffmanNode>& rhs) const;
    };
};

} // namespace zipx::models
