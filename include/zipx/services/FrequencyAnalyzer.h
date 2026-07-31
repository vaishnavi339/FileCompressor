#pragma once

#include "zipx/file_management/FileManager.h"
#include "zipx/services/Logger.h"
#include <unordered_map>
#include <string>
#include <filesystem>
#include <memory>

namespace zipx::services {

/**
 * @brief Service responsible for analyzing character frequency distributions in text files and strings.
 * 
 * Computes frequency counts using std::unordered_map<char, int> and provides formatted output options.
 */
class FrequencyAnalyzer {
public:
    /**
     * @brief Constructs a FrequencyAnalyzer with optional FileManager and Logger dependencies.
     * 
     * @param fileManager Shared pointer to the FileManager service.
     * @param logger Shared pointer to the Logger service.
     */
    explicit FrequencyAnalyzer(std::shared_ptr<file_management::FileManager> fileManager = nullptr,
                              std::shared_ptr<Logger> logger = nullptr);

    /**
     * @brief Default destructor.
     */
    ~FrequencyAnalyzer() = default;

    // Enable move operations, disable copy
    FrequencyAnalyzer(const FrequencyAnalyzer&) = delete;
    FrequencyAnalyzer& operator=(const FrequencyAnalyzer&) = delete;
    FrequencyAnalyzer(FrequencyAnalyzer&&) noexcept = default;
    FrequencyAnalyzer& operator=(FrequencyAnalyzer&&) noexcept = default;

    /**
     * @brief Computes frequency of every character in a text string.
     * 
     * @param content Input text content to analyze.
     * @return std::unordered_map<char, int> Frequency map associating each character with its count.
     */
    [[nodiscard]] std::unordered_map<char, int> analyzeText(const std::string& content) const;

    /**
     * @brief Reads a text file from disk and computes its character frequency map.
     * 
     * @param filePath Path to the text file to be analyzed.
     * @return std::unordered_map<char, int> Frequency map of characters found in the file.
     */
    [[nodiscard]] std::unordered_map<char, int> analyzeFile(const std::filesystem::path& filePath) const;

    /**
     * @brief Displays the frequency table in a clean, formatted table.
     * 
     * Safely escapes non-printable control characters (such as '\\n', '\\t', '\\r', space).
     * 
     * @param frequencyMap The character frequency map to render.
     */
    void displayFrequencyTable(const std::unordered_map<char, int>& frequencyMap) const;

private:
    std::shared_ptr<file_management::FileManager> m_fileManager;
    std::shared_ptr<Logger> m_logger;

    /**
     * @brief Formats raw character bytes into human-readable representations for display.
     * 
     * @param ch Character byte.
     * @return std::string Formatted character string.
     */
    [[nodiscard]] static std::string formatCharacter(char ch);
};

} // namespace zipx::services
