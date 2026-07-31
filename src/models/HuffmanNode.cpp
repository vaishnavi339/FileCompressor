#include "zipx/models/HuffmanNode.h"
#include <algorithm>

namespace zipx::models {

// Leaf node constructor
HuffmanNode::HuffmanNode(char ch, uint64_t freq)
    : character(ch), minChar(ch), frequency(freq), left(nullptr), right(nullptr) {}

// Internal parent node constructor
HuffmanNode::HuffmanNode(uint64_t freq, std::shared_ptr<HuffmanNode> l, std::shared_ptr<HuffmanNode> r)
    : character('\0'), frequency(freq), left(std::move(l)), right(std::move(r)) {
    // Set minChar to the minimum symbol in the left or right subtrees
    if (left && right) {
        minChar = std::min(static_cast<unsigned char>(left->minChar),
                           static_cast<unsigned char>(right->minChar));
    } else if (left) {
        minChar = left->minChar;
    } else if (right) {
        minChar = right->minChar;
    } else {
        minChar = '\0';
    }
}

// A node is a leaf if it lacks both left and right branches
bool HuffmanNode::isLeaf() const {
    return left == nullptr && right == nullptr;
}

// 100% Deterministic Min-heap ordering operator (zero dependence on heap memory addresses):
// Returns true if lhs should be popped AFTER rhs (i.e. lhs has lower priority).
bool HuffmanNode::Compare::operator()(const std::shared_ptr<HuffmanNode>& lhs,
                                      const std::shared_ptr<HuffmanNode>& rhs) const {
    if (!lhs) return false;
    if (!rhs) return true;

    // Primary key: Frequency (lower frequency popped first)
    if (lhs->frequency != rhs->frequency) {
        return lhs->frequency > rhs->frequency;
    }

    // Secondary tie-breaker: Leaf nodes vs Internal nodes (leaves popped first)
    bool lhsIsLeaf = lhs->isLeaf();
    bool rhsIsLeaf = rhs->isLeaf();

    if (lhsIsLeaf && !rhsIsLeaf) return false; // lhs comes first
    if (!lhsIsLeaf && rhsIsLeaf) return true;  // rhs comes first

    // Tertiary tie-breaker: Compare minimum symbol byte in subtree (deterministic across all runs)
    return static_cast<unsigned char>(lhs->minChar) > static_cast<unsigned char>(rhs->minChar);
}

} // namespace zipx::models
