#include "zipx/services/Visualizer.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <queue>
#include <sstream>
#include <vector>

namespace zipx::services {

using namespace tui;

std::string Visualizer::formatSymbol(char ch) {
    switch (ch) {
        case ' ':  return "' '";
        case '\n': return "\\n";
        case '\t': return "\\t";
        case '\r': return "\\r";
        case '\0': return "\\0";
        default:
            if (std::isprint(static_cast<unsigned char>(ch))) {
                return std::string("'") + ch + "'";
            } else {
                std::ostringstream oss;
                oss << "0x" << std::hex << std::uppercase
                    << (static_cast<int>(ch) & 0xFF);
                return oss.str();
            }
    }
}

void Visualizer::displayFrequencies(const std::unordered_map<char, int>& frequencies) {
    if (frequencies.empty()) {
        Terminal::printWarning("No character frequencies to display.");
        return;
    }

    // Sort entries by frequency descending
    std::vector<std::pair<char, int>> sortedFreq(frequencies.begin(), frequencies.end());
    std::sort(sortedFreq.begin(), sortedFreq.end(), [](const auto& a, const auto& b) {
        return a.second > b.second;
    });

    int maxFreq = sortedFreq.front().second;
    int totalCount = 0;
    for (const auto& [_, f] : sortedFreq) totalCount += f;

    std::vector<TableRow> rows;
    const int BAR_MAX_W = 15;

    for (const auto& [ch, freq] : sortedFreq) {
        double pct = (totalCount > 0) ? (static_cast<double>(freq) / totalCount * 100.0) : 0.0;
        int barLen = (maxFreq > 0) ? static_cast<int>((static_cast<double>(freq) / maxFreq) * BAR_MAX_W) : 0;
        if (barLen < 1 && freq > 0) barLen = 1;

        std::string bar = std::string(static_cast<size_t>(barLen), '#');
        std::ostringstream valOss;
        valOss << std::setw(4) << freq << " ("
               << std::fixed << std::setprecision(1) << pct << "%) ["
               << bar << "]";

        rows.push_back({formatSymbol(ch), valOss.str(), Color::BrWhite});
    }

    Terminal::printTable("Character Frequency Histogram", rows, 60);
}

void Visualizer::displayTree(const std::shared_ptr<models::HuffmanNode>& root) {
    if (!root) {
        Terminal::printWarning("Huffman Tree is empty.");
        return;
    }

    std::cout << "\n  " << Terminal::ansi(Color::Cyan) << Terminal::ansi(Color::Bold)
              << "=== Generated Huffman Tree Structure ==="
              << Terminal::ansi(Color::Reset) << "\n\n";

    printTreeRecursive(root, "  ", false, true);
    std::cout << "\n";
}

void Visualizer::printTreeRecursive(const std::shared_ptr<models::HuffmanNode>& node,
                                    const std::string& prefix,
                                    bool isLeft,
                                    bool isRoot) {
    if (!node) return;

    std::cout << prefix;

    if (!isRoot) {
        std::cout << (isLeft ? "├── (0) " : "└── (1) ");
    }

    if (node->isLeaf()) {
        std::cout << Terminal::ansi(Color::Green) << Terminal::ansi(Color::Bold)
                  << formatSymbol(node->character)
                  << Terminal::ansi(Color::Reset)
                  << Terminal::ansi(Color::Yellow)
                  << " [freq: " << node->frequency << "]"
                  << Terminal::ansi(Color::Reset) << "\n";
    } else {
        std::cout << Terminal::ansi(Color::Cyan) << Terminal::ansi(Color::Bold)
                  << "(Internal Node)"
                  << Terminal::ansi(Color::Reset)
                  << Terminal::ansi(Color::Dim)
                  << " [total weight: " << node->frequency << "]"
                  << Terminal::ansi(Color::Reset) << "\n";
    }

    std::string newPrefix = prefix;
    if (!isRoot) {
        newPrefix += (isLeft ? "│   " : "    ");
    }

    if (node->left || node->right) {
        if (node->left) {
            printTreeRecursive(node->left, newPrefix, true, false);
        }
        if (node->right) {
            printTreeRecursive(node->right, newPrefix, false, false);
        }
    }
}

void Visualizer::displayBinaryCodes(const std::unordered_map<char, int>& frequencies,
                                    const std::unordered_map<char, std::string>& codeMap) {
    if (codeMap.empty()) {
        Terminal::printWarning("No binary codes to display.");
        return;
    }

    std::vector<TableRow> rows;

    uint64_t totalOriginalBits = 0;
    uint64_t totalCompressedBits = 0;

    for (const auto& [ch, code] : codeMap) {
        int freq = 0;
        auto it = frequencies.find(ch);
        if (it != frequencies.end()) freq = it->second;

        uint64_t origBits = static_cast<uint64_t>(freq) * 8ULL;
        uint64_t compBits = static_cast<uint64_t>(freq) * code.length();

        totalOriginalBits += origBits;
        totalCompressedBits += compBits;

        std::ostringstream valOss;
        valOss << std::left << std::setw(10) << code
               << " (8 bits -> " << code.length() << " bits)";

        rows.push_back({formatSymbol(ch), valOss.str(), Color::Green});
    }

    Terminal::printTable("Huffman Prefix Binary Bit Codes", rows, 60);

    double savings = (totalOriginalBits > 0)
        ? (1.0 - (static_cast<double>(totalCompressedBits) / totalOriginalBits)) * 100.0
        : 0.0;

    std::cout << "  " << Terminal::ansi(Color::Bold) << Terminal::ansi(Color::Cyan)
              << "Raw Payload Bits: " << Terminal::ansi(Color::Yellow) << totalOriginalBits << " bits"
              << Terminal::ansi(Color::Cyan) << "  -->  Compressed: "
              << Terminal::ansi(Color::Green) << totalCompressedBits << " bits"
              << Terminal::ansi(Color::Cyan) << " (" << Terminal::ansi(Color::Bold)
              << std::fixed << std::setprecision(1) << savings << "% saved)"
              << Terminal::ansi(Color::Reset) << "\n\n";
}

void Visualizer::visualizeStepByStep(std::string_view sampleText) {
    Terminal::clearScreen();
    Terminal::printBanner();
    Terminal::printInfo("=== Step-by-Step Huffman Compression Visualization ===");

    if (sampleText.empty()) {
        Terminal::printWarning("Sample text is empty.");
        return;
    }

    std::cout << "\n  " << Terminal::ansi(Color::Bold) << Terminal::ansi(Color::Yellow)
              << "Input String: \"" << sampleText << "\""
              << Terminal::ansi(Color::Reset)
              << " (" << sampleText.length() << " bytes / " << (sampleText.length() * 8) << " bits)\n\n";

    // STAGE 1: Frequency Analysis
    Terminal::printDivider(60);
    std::cout << "  " << Terminal::ansi(Color::Bold) << Terminal::ansi(Color::Cyan)
              << "STAGE 1: Frequency Analysis" << Terminal::ansi(Color::Reset)
              << " - Count symbol occurrences\n";
    Terminal::printDivider(60);

    std::unordered_map<char, int> freqMap;
    for (char ch : sampleText) {
        freqMap[ch]++;
    }

    displayFrequencies(freqMap);
    Terminal::pauseForKey();

    // STAGE 2: Building Min-Heap & Huffman Tree
    Terminal::clearScreen();
    Terminal::printBanner();
    Terminal::printDivider(60);
    std::cout << "  " << Terminal::ansi(Color::Bold) << Terminal::ansi(Color::Cyan)
              << "STAGE 2: Min-Heap Priority Queue & Huffman Tree Construction"
              << Terminal::ansi(Color::Reset) << "\n";
    std::cout << "  Combines 2 lowest-frequency nodes iteratively into internal parent nodes.\n";
    Terminal::printDivider(60);

    algorithms::HuffmanTree tree;
    tree.buildFromFrequencies(freqMap);

    displayTree(tree.getRoot());
    Terminal::pauseForKey();

    // STAGE 3: Generating Prefix Binary Codes
    Terminal::clearScreen();
    Terminal::printBanner();
    Terminal::printDivider(60);
    std::cout << "  " << Terminal::ansi(Color::Bold) << Terminal::ansi(Color::Cyan)
              << "STAGE 3: Binary Code Generation (DFS 0/1 Traversal)"
              << Terminal::ansi(Color::Reset) << "\n";
    std::cout << "  Left branch = '0', Right branch = '1'. Frequent symbols get shorter codes.\n";
    Terminal::printDivider(60);

    auto codeMap = tree.generateBinaryCodes();
    displayBinaryCodes(freqMap, codeMap);
    Terminal::pauseForKey();

    // STAGE 4: Bitstream Encoded Result
    Terminal::clearScreen();
    Terminal::printBanner();
    Terminal::printDivider(60);
    std::cout << "  " << Terminal::ansi(Color::Bold) << Terminal::ansi(Color::Cyan)
              << "STAGE 4: Encoded Bitstream Construction"
              << Terminal::ansi(Color::Reset) << "\n";
    Terminal::printDivider(60);

    std::string encodedBitstream;
    for (char ch : sampleText) {
        encodedBitstream += codeMap[ch];
    }

    std::cout << "\n  " << Terminal::ansi(Color::Bold) << "Original ASCII (8 bits per char):" << Terminal::ansi(Color::Reset) << "\n  ";
    for (char ch : sampleText) {
        std::cout << "[" << std::hex << (static_cast<int>(ch) & 0xFF) << "] ";
    }
    std::cout << "\n\n  " << Terminal::ansi(Color::Bold) << Terminal::ansi(Color::Green)
              << "Compressed Bitstream:" << Terminal::ansi(Color::Reset) << "\n  "
              << Terminal::ansi(Color::Yellow) << encodedBitstream << Terminal::ansi(Color::Reset) << "\n\n";

    uint64_t origBits = sampleText.length() * 8;
    uint64_t compBits = encodedBitstream.length();
    double ratio = static_cast<double>(compBits) / origBits;

    std::cout << "  " << Terminal::ansi(Color::Bold) << "Original Bit Size   : " << origBits << " bits\n"
              << "  Compressed Bit Size : " << compBits << " bits\n"
              << "  Compression Ratio   : " << std::fixed << std::setprecision(2) << ratio << " : 1\n"
              << "  Bit Savings         : " << std::fixed << std::setprecision(1)
              << ((1.0 - ratio) * 100.0) << "%\n\n";

    Terminal::printSuccess("Visualization Complete!");
}

} // namespace zipx::services
