#include "zipx/algorithms/PriorityQueueManager.h"

namespace zipx::algorithms {

void PriorityQueueManager::push(std::shared_ptr<models::HuffmanNode> node) {
    if (node) {
        m_pq.push(std::move(node));
    }
}

std::shared_ptr<models::HuffmanNode> PriorityQueueManager::pop() {
    if (m_pq.empty()) {
        return nullptr;
    }
    auto node = m_pq.top();
    m_pq.pop();
    return node;
}

std::shared_ptr<models::HuffmanNode> PriorityQueueManager::top() const {
    if (m_pq.empty()) {
        return nullptr;
    }
    return m_pq.top();
}

size_t PriorityQueueManager::size() const {
    return m_pq.size();
}

bool PriorityQueueManager::empty() const {
    return m_pq.empty();
}

void PriorityQueueManager::clear() {
    while (!m_pq.empty()) {
        m_pq.pop();
    }
}

} // namespace zipx::algorithms
