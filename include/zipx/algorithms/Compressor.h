#pragma once

#include "zipx/algorithms/HuffmanTree.h"
#include "zipx/algorithms/PriorityQueueManager.h"
#include "zipx/file_management/FileManager.h"
#include "zipx/services/FrequencyAnalyzer.h"
#include "zipx/utilities/BitWriter.h"
#include "zipx/services/Logger.h"
#include "zipx/services/StatisticsManager.h"
#include <filesystem>
#include <memory>

namespace zipx::algorithms {

/**
 * @brief Core compression engine orchestrating the complete end-to-end compression pipeline.
 * 
 * Workflow:
 * 1. Read input text/binary file via FileManager.
 * 2. Count character frequencies via FrequencyAnalyzer.
 * 3. Construct Min-Heap Huffman Tree via HuffmanTree & PriorityQueueManager.
 * 4. Generate variable-length binary prefix codes via recursive DFS.
 * 5. Write ZipX binary archive header (magic signature, file size, frequency map).
 * 6. Encode file content into bit stream and write to disk via BitWriter.
 * 7. Record and display performance metrics (Original Size, Compressed Size, Ratio, Time Taken).
 */
class Compressor {
public:
    /**
     * @brief Constructs a Compressor instance with optional service dependencies.
     * 
     * @param logger Shared pointer to Logger service.
     * @param statsManager Shared pointer to StatisticsManager service.
     * @param fileManager Shared pointer to FileManager service.
     */
    explicit Compressor(std::shared_ptr<services::Logger> logger = nullptr,
                        std::shared_ptr<services::StatisticsManager> statsManager = nullptr,
                        std::shared_ptr<file_management::FileManager> fileManager = nullptr);

    /**
     * @brief Default destructor.
     */
    ~Compressor() = default;

    // Disable copy semantics, allow move semantics
    Compressor(const Compressor&) = delete;
    Compressor& operator=(const Compressor&) = delete;
    Compressor(Compressor&&) noexcept = default;
    Compressor& operator=(Compressor&&) noexcept = default;

    /**
     * @brief Compresses an input file and writes the resulting ZipX archive to outputPath.
     * 
     * Handles all edge cases (empty files, single-character inputs, missing files, I/O errors).
     * 
     * @param inputPath Path to source file to compress.
     * @param outputPath Target path for the output ZipX compressed file.
     * @return true if compression completed successfully, false on failure.
     */
    [[nodiscard]] bool compress(const std::filesystem::path& inputPath,
                               const std::filesystem::path& outputPath);

private:
    std::shared_ptr<services::Logger> m_logger;
    std::shared_ptr<services::StatisticsManager> m_statsManager;
    std::shared_ptr<file_management::FileManager> m_fileManager;
    services::FrequencyAnalyzer m_frequencyAnalyzer;
    HuffmanTree m_huffmanTree;

    static constexpr uint8_t MAGIC_HEADER[4] = {'Z', 'P', 'X', '1'};
};

} // namespace zipx::algorithms
