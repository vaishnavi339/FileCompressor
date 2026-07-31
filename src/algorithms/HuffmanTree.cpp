#include "zipx/algorithms/HuffmanTree.h"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <vector>

namespace zipx::algorithms {

/**
 * Builds the Huffman Tree using a Min-Heap Priority Queue.
 * 
 * STEP 1: Wrap each character & frequency into a leaf HuffmanNode.
 * STEP 2: Insert all leaf nodes into the PriorityQueueManager min-heap.
 * STEP 3: Pop two smallest nodes, combine their frequencies into a parent node, and re-insert into min-heap.
 * STEP 4: Repeat until only one root node remains in the priority queue.
 */
void HuffmanTree::buildFromFrequencies(const std::unordered_map<char, int>& frequencies) {
    clear();

    if (frequencies.empty()) {
        return;
    }

    // Sort frequency entries deterministically by character byte
    std::vector<std::pair<char, int>> sortedFreqs(frequencies.begin(), frequencies.end());
    std::sort(sortedFreqs.begin(), sortedFreqs.end(), [](const auto& a, const auto& b) {
        return static_cast<unsigned char>(a.first) < static_cast<unsigned char>(b.first);
    });

    PriorityQueueManager pqManager;
    for (const auto& [character, count] : sortedFreqs) {
        if (count > 0) {
            auto leafNode = std::make_shared<models::HuffmanNode>(character, static_cast<uint64_t>(count));
            pqManager.push(leafNode);
        }
    }

    // Edge case: handle single unique character
    if (pqManager.size() == 1) {
        auto singleLeaf = pqManager.pop();
        // Create dummy parent root with both left and right pointing to singleLeaf
        m_root = std::make_shared<models::HuffmanNode>(singleLeaf->frequency, singleLeaf, singleLeaf);
        return;
    }

    // Step 3: Iteratively extract the two nodes with the lowest frequencies
    while (pqManager.size() > 1) {
        // Extract node with smallest frequency
        auto leftNode = pqManager.pop();
        
        // Extract node with second smallest frequency
        auto rightNode = pqManager.pop();

        // Calculate combined frequency sum for parent node
        uint64_t combinedFrequency = leftNode->frequency + rightNode->frequency;

        // Create internal parent node (with null character payload)
        auto parentNode = std::make_shared<models::HuffmanNode>(combinedFrequency, leftNode, rightNode);

        // Push parent node back into min-heap
        pqManager.push(parentNode);
    }

    // Step 4: The single remaining node in the priority queue is the root of the Huffman Tree
    m_root = pqManager.pop();
}

/**
 * Step 5: Generates binary prefix code strings for all characters using recursive DFS.
 */
std::unordered_map<char, std::string> HuffmanTree::generateBinaryCodes() const {
    std::unordered_map<char, std::string> codeMap;
    std::string currentCodePath = "";

    // Initiate recursive Depth-First Search from root node
    generateCodesDFS(m_root, currentCodePath, codeMap);

    return codeMap;
}

/**
 * Recursive Depth-First Search (DFS) implementation for prefix code generation.
 * 
 * - Traverses left branch adding '0' bit
 * - Traverses right branch adding '1' bit
 * - At leaf nodes, records accumulated code string into output code map
 */
void HuffmanTree::generateCodesDFS(const std::shared_ptr<models::HuffmanNode>& node,
                                    std::string currentCode,
                                    std::unordered_map<char, std::string>& codeMap) const {
    // Base Case: null node check
    if (!node) {
        return;
    }

    // Leaf Node Check: if node is a leaf, record character and its binary bit sequence
    if (node->isLeaf()) {
        // If file contains only 1 unique character, assign default bit '0'
        codeMap[node->character] = currentCode.empty() ? "0" : currentCode;
        return;
    }

    // Recursive DFS Step: Left branch represents bit '0'
    generateCodesDFS(node->left, currentCode + "0", codeMap);

    // Recursive DFS Step: Right branch represents bit '1'
    generateCodesDFS(node->right, currentCode + "1", codeMap);
}

void HuffmanTree::setRoot(std::shared_ptr<models::HuffmanNode> root) {
    m_root = std::move(root);
}

std::shared_ptr<models::HuffmanNode> HuffmanTree::getRoot() const {
    return m_root;
}

/**
 * Formats and prints generated character code map to stdout.
 */
void HuffmanTree::displayCodes(const std::unordered_map<char, std::string>& codeMap) const {
    if (codeMap.empty()) {
        std::cout << "\n[Huffman Tree] Code map is empty.\n";
        return;
    }

    // Sort entries for tidy tabular display
    std::vector<std::pair<char, std::string>> entries(codeMap.begin(), codeMap.end());
    std::sort(entries.begin(), entries.end(), [](const auto& a, const auto& b) {
        return a.second.length() < b.second.length(); // Shortest bit codes first
    });

    std::cout << "\n+---------------------------------------+\n"
              << "|       Generated Huffman Bit Codes     |\n"
              << "+------------+------------+-------------+\n"
              << "| Character  | ASCII Code | Binary Code |\n"
              << "+------------+------------+-------------+\n";

    for (const auto& [ch, code] : entries) {
        std::string charDisplay;
        switch (ch) {
            case '\n': charDisplay = "'\\n'"; break;
            case '\r': charDisplay = "'\\r'"; break;
            case '\t': charDisplay = "'\\t'"; break;
            case ' ':  charDisplay = "'space'"; break;
            default:   charDisplay = std::string("'") + ch + "'"; break;
        }

        std::cout << "| " << std::left << std::setw(10) << charDisplay
                  << " | " << std::right << std::setw(10) << static_cast<int>(static_cast<unsigned char>(ch))
                  << " | " << std::left << std::setw(11) << code
                  << " |\n";
    }

    std::cout << "+------------+------------+-------------+\n\n";
}

void HuffmanTree::clear() {
    m_root.reset();
}

} // namespace zipx::algorithms
