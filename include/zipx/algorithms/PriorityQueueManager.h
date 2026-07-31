#pragma once

#include "zipx/models/HuffmanNode.h"
#include <queue>
#include <vector>
#include <memory>

namespace zipx::algorithms {

/**
 * @brief Encapsulates min-heap priority queue logic for building Huffman Trees.
 */
class PriorityQueueManager {
public:
    PriorityQueueManager() = default;
    ~PriorityQueueManager() = default;

    void push(std::shared_ptr<models::HuffmanNode> node);
    [[nodiscard]] std::shared_ptr<models::HuffmanNode> pop();
    [[nodiscard]] std::shared_ptr<models::HuffmanNode> top() const;
    [[nodiscard]] size_t size() const;
    [[nodiscard]] bool empty() const;
    void clear();

private:
    std::priority_queue<
        std::shared_ptr<models::HuffmanNode>,
        std::vector<std::shared_ptr<models::HuffmanNode>>,
        models::HuffmanNode::Compare
    > m_pq;
};

} // namespace zipx::algorithms
