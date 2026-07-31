#include "zipx/algorithms/Compressor.h"
#include <iostream>
#include <exception>

namespace zipx::algorithms {

Compressor::Compressor(std::shared_ptr<services::Logger> logger,
                       std::shared_ptr<services::StatisticsManager> statsManager,
                       std::shared_ptr<file_management::FileManager> fileManager)
    : m_logger(std::move(logger)),
      m_statsManager(std::move(statsManager)),
      m_fileManager(std::move(fileManager)),
      m_frequencyAnalyzer(m_fileManager, m_logger) {
    if (!m_fileManager) {
        m_fileManager = std::make_shared<file_management::FileManager>(m_logger);
    }
}

/**
 * Executes full compression pipeline:
 * 1. Read input file
 * 2. Generate character frequency table
 * 3. Build Huffman Tree with priority queue
 * 4. Generate prefix binary bit codes via DFS
 * 5. Write ZipX binary header (Magic signature, Original file size, Frequency dictionary)
 * 6. Encode file content into bit stream via BitWriter
 * 7. Display Original Size, Compressed Size, Compression Ratio, and Execution Time
 */
bool Compressor::compress(const std::filesystem::path& inputPath,
                          const std::filesystem::path& outputPath) {
    try {
        if (m_logger) {
            m_logger->logCompressionStart(inputPath, outputPath);
        }

        if (m_statsManager) {
            m_statsManager->setMode(models::OperationMode::Compress);
            m_statsManager->startTimer();
        }

        // STEP 1: Validate & Read file
        if (!m_fileManager->validateFilePath(inputPath, true)) {
            if (m_logger) {
                m_logger->error("Compression aborted: Invalid input file path '" + inputPath.string() + "'");
            }
            return false;
        }

        auto fileContentOpt = m_fileManager->openTextFile(inputPath);
        if (!fileContentOpt.has_value()) {
            if (m_logger) {
                m_logger->error("Compression aborted: Failed to read file content from '" + inputPath.string() + "'");
            }
            return false;
        }

        const std::string& content = fileContentOpt.value();
        const uint64_t originalSize = content.length();

        // Initialize BitWriter output target
        utilities::BitWriter bitWriter(outputPath);
        if (!bitWriter.isOpen()) {
            if (m_logger) {
                m_logger->error("Compression aborted: Cannot open output destination '" + outputPath.string() + "'");
            }
            return false;
        }

        // EDGE CASE 1: Empty File (0 Bytes)
        if (content.empty()) {
            if (m_logger) {
                m_logger->info("Input file is empty (0 bytes). Writing empty ZipX binary archive header.");
            }
            // Write magic bytes ('Z', 'P', 'X', '1')
            for (uint8_t magicByte : MAGIC_HEADER) {
                bitWriter.writeBits(magicByte, 8);
            }
            // Write 64-bit zero size
            bitWriter.writeBits(0, 64);
            // Write 16-bit zero frequency count
            bitWriter.writeBits(0, 16);
            bitWriter.flush();
            bitWriter.close();

            uint64_t compressedSize = m_fileManager->getFileSize(outputPath);
            if (m_statsManager) {
                m_statsManager->stopTimer();
                m_statsManager->setOriginalSize(0);
                m_statsManager->setCompressedSize(compressedSize);
                m_statsManager->setMemoryEstimate(0); // empty file — no tree built
                m_statsManager->printReport();
            }
            return true;
        }

        // STEP 2: Generate frequency table
        std::unordered_map<char, int> freqTable = m_frequencyAnalyzer.analyzeText(content);

        // STEP 3: Build Huffman Tree using Min-Heap Priority Queue
        m_huffmanTree.buildFromFrequencies(freqTable);

        // STEP 4: Generate binary prefix codes using recursive DFS
        std::unordered_map<char, std::string> codeMap = m_huffmanTree.generateBinaryCodes();

        // WRITE ZIPX ARCHIVE HEADER:
        // 1. Magic Header Bytes (4 bytes)
        for (uint8_t magicByte : MAGIC_HEADER) {
            bitWriter.writeBits(magicByte, 8);
        }

        // 2. Original Uncompressed Size (uint64_t, 8 bytes)
        bitWriter.writeBits(originalSize, 64);

        // 3. Frequency Map Dictionary Size (uint16_t, 2 bytes)
        uint16_t uniqueCount = static_cast<uint16_t>(freqTable.size());
        bitWriter.writeBits(uniqueCount, 16);

        // 4. Frequency Map Payload (Character Byte + 64-bit Frequency Count for each symbol)
        for (const auto& [character, count] : freqTable) {
            bitWriter.writeBits(static_cast<uint8_t>(character), 8);
            bitWriter.writeBits(static_cast<uint64_t>(count), 64);
        }

        // STEP 5 & 6: Convert file content into binary bitstream and write via BitWriter
        for (char ch : content) {
            const std::string& bitCode = codeMap.at(ch);
            bitWriter.writeBitString(bitCode);
        }

        // Flush remaining buffered bits and finalize file output
        bitWriter.flush();
        bitWriter.close();

        // STEP 7: Calculate and Display Statistics
        uint64_t compressedSize = m_fileManager->getFileSize(outputPath);

        if (m_statsManager) {
            // Memory estimate: freq table (K × ~40 B per entry) +
            //                  code map  (K × ~48 B per entry) +
            //                  file content buffer
            const uint64_t uniqueSymbols = static_cast<uint64_t>(freqTable.size());
            const uint64_t memEst = (uniqueSymbols * 88ULL) + originalSize;

            m_statsManager->stopTimer();
            m_statsManager->setOriginalSize(originalSize);
            m_statsManager->setCompressedSize(compressedSize);
            m_statsManager->setMemoryEstimate(memEst);
            m_statsManager->printReport();
        }

        if (m_logger) {
            const long long ms = m_statsManager
                ? m_statsManager->getStats().durationMs.count() : 0LL;
            m_logger->logCompressionEnd(ms);
        }
        return true;
    } catch (const std::exception& ex) {
        if (m_logger) {
            m_logger->error("Compression failed due to exception: " + std::string(ex.what()));
        }
        return false;
    } catch (...) {
        if (m_logger) {
            m_logger->error("Compression failed due to unknown exception.");
        }
        return false;
    }
}

} // namespace zipx::algorithms
