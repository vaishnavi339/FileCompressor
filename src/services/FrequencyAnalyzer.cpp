#include "zipx/services/FrequencyAnalyzer.h"
#include <iostream>
#include <iomanip>
#include <vector>
#include <algorithm>

namespace zipx::services {

FrequencyAnalyzer::FrequencyAnalyzer(std::shared_ptr<file_management::FileManager> fileManager,
                                       std::shared_ptr<Logger> logger)
    : m_fileManager(std::move(fileManager)), m_logger(std::move(logger)) {
    if (!m_fileManager) {
        m_fileManager = std::make_shared<file_management::FileManager>(m_logger);
    }
}

/**
 * Computes the frequency of each character in a given string.
 * 
 * Time Complexity: O(N) where N is the length of the string.
 * Space Complexity: O(K) where K is the number of distinct characters (K <= 256).
 */
std::unordered_map<char, int> FrequencyAnalyzer::analyzeText(const std::string& content) const {
    std::unordered_map<char, int> frequencyMap;

    for (char ch : content) {
        ++frequencyMap[ch];
    }

    if (m_logger) {
        m_logger->debug("Analyzed string of length " + std::to_string(content.length()) + 
                        " (" + std::to_string(frequencyMap.size()) + " unique characters found).");
    }

    return frequencyMap;
}

/**
 * Reads a text file using FileManager and analyzes character frequencies.
 * 
 * Time Complexity: O(N) where N is the number of characters in the file.
 * Space Complexity: O(N) for file content buffer + O(K) for frequency map (K <= 256).
 */
std::unordered_map<char, int> FrequencyAnalyzer::analyzeFile(const std::filesystem::path& filePath) const {
    if (m_logger) {
        m_logger->info("Starting frequency analysis for file: " + filePath.string());
    }

    auto fileContentOpt = m_fileManager->openTextFile(filePath);
    if (!fileContentOpt.has_value()) {
        if (m_logger) {
            m_logger->error("Frequency analysis failed: Could not read file '" + filePath.string() + "'");
        }
        return {};
    }

    return analyzeText(fileContentOpt.value());
}

/**
 * Renders the frequency map as a cleanly aligned table.
 * 
 * Time Complexity: O(K log K) to sort K distinct entries by frequency for display.
 * Space Complexity: O(K) temporary storage for sorting entries.
 */
void FrequencyAnalyzer::displayFrequencyTable(const std::unordered_map<char, int>& frequencyMap) const {
    if (frequencyMap.empty()) {
        std::cout << "\n[Frequency Analysis] No data / empty frequency table.\n";
        return;
    }

    // Copy map entries to a vector to sort by character / frequency for tidy printing
    std::vector<std::pair<char, int>> entries(frequencyMap.begin(), frequencyMap.end());
    std::sort(entries.begin(), entries.end(), [](const auto& a, const auto& b) {
        if (a.second != b.second) {
            return a.second > b.second; // Sort descending by frequency
        }
        return static_cast<unsigned char>(a.first) < static_cast<unsigned char>(b.first);
    });

    std::cout << "\n+---------------------------------------+\n"
              << "|       Character Frequency Table       |\n"
              << "+------------+------------+-------------+\n"
              << "| Character  | ASCII Code |  Frequency  |\n"
              << "+------------+------------+-------------+\n";

    uint64_t totalCount = 0;
    for (const auto& [ch, count] : entries) {
        totalCount += count;
        std::string charRepr = formatCharacter(ch);
        int asciiVal = static_cast<unsigned char>(ch);

        std::cout << "| " << std::left << std::setw(10) << charRepr
                  << " | " << std::right << std::setw(10) << asciiVal
                  << " | " << std::right << std::setw(11) << count
                  << " |\n";
    }

    std::cout << "+------------+------------+-------------+\n"
              << "| Total      | Unique: " << std::left << std::setw(2) << frequencyMap.size()
              << " | " << std::right << std::setw(11) << totalCount << " |\n"
              << "+---------------------------------------+\n\n";
}

/**
 * Formats non-printable or special whitespace characters cleanly for console output.
 */
std::string FrequencyAnalyzer::formatCharacter(char ch) {
    switch (ch) {
        case '\n': return "'\\n'";
        case '\r': return "'\\r'";
        case '\t': return "'\\t'";
        case ' ':  return "'space'";
        case '\0': return "'\\0'";
        default:
            if (std::isprint(static_cast<unsigned char>(ch))) {
                return std::string("'") + ch + "'";
            } else {
                return "0x" + [] (unsigned char byteVal) {
                    const char hexDigits[] = "0123456789ABCDEF";
                    return std::string{hexDigits[(byteVal >> 4) & 0x0F], hexDigits[byteVal & 0x0F]};
                }(static_cast<unsigned char>(ch));
            }
    }
}

} // namespace zipx::services
