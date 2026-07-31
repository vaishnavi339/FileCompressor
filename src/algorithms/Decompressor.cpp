#include "zipx/algorithms/Decompressor.h"
#include "zipx/services/HashVerifier.h"
#include <iostream>
#include <exception>

namespace zipx::algorithms {

// ---------------------------------------------------------------------------
// Construction
// ---------------------------------------------------------------------------

Decompressor::Decompressor(std::shared_ptr<services::Logger>            logger,
                            std::shared_ptr<services::StatisticsManager> statsManager,
                            std::shared_ptr<file_management::FileManager> fileManager)
    : m_logger(std::move(logger)),
      m_statsManager(std::move(statsManager)),
      m_fileManager(std::move(fileManager)) {
    if (!m_fileManager) {
        m_fileManager = std::make_shared<file_management::FileManager>(m_logger);
    }
}

// ---------------------------------------------------------------------------
// Public Entry Point
// ---------------------------------------------------------------------------

/**
 * Full decompression pipeline.  Each numbered comment corresponds to a step
 * documented in the class-level Doxygen block.
 */
bool Decompressor::decompress(const std::filesystem::path& inputPath,
                               const std::filesystem::path& outputPath) {
    try {
        if (m_logger) {
            m_logger->logDecompressionStart(inputPath, outputPath);
        }

        if (m_statsManager) {
            m_statsManager->setMode(models::OperationMode::Decompress);
            m_statsManager->startTimer();
        }

        // ----------------------------------------------------------------
        // STEP 1 — Validate & open the compressed archive
        // ----------------------------------------------------------------
        if (!m_fileManager->exists(inputPath)) {
            if (m_logger) {
                m_logger->error("Decompression aborted: archive not found at '"
                                + inputPath.string() + "'");
            }
            return false;
        }

        utilities::BitReader reader(inputPath);
        if (!reader.isOpen()) {
            if (m_logger) {
                m_logger->error("Decompression aborted: cannot open archive '"
                                + inputPath.string() + "'");
            }
            return false;
        }

        // ----------------------------------------------------------------
        // STEP 2 — Verify magic signature "ZPX1"
        // ----------------------------------------------------------------
        if (!verifyMagicSignature(reader)) {
            if (m_logger) {
                m_logger->error("Decompression aborted: invalid or corrupted magic "
                                "signature in '" + inputPath.string() + "'. "
                                "File is not a valid ZipX archive.");
            }
            return false;
        }

        // ----------------------------------------------------------------
        // STEP 3 — Deserialise header (original size + frequency dictionary)
        // ----------------------------------------------------------------
        uint64_t originalCharCount = 0;
        std::unordered_map<char, int> frequencies;

        if (!readHeader(reader, originalCharCount, frequencies)) {
            if (m_logger) {
                m_logger->error("Decompression aborted: archive header is truncated "
                                "or corrupted in '" + inputPath.string() + "'");
            }
            return false;
        }

        // ----------------------------------------------------------------
        // EDGE CASE — Empty archive (originalCharCount == 0)
        // ----------------------------------------------------------------
        if (originalCharCount == 0) {
            if (m_logger) {
                m_logger->info("Archive encodes an empty file. Writing empty output.");
            }
            std::span<const uint8_t> empty{};
            m_fileManager->writeDecompressedFile(outputPath, empty);

            if (m_statsManager) {
                m_statsManager->stopTimer();
                // Decompress: original (output) = 0 bytes, compressed (input archive) = its size
                m_statsManager->setOriginalSize(0);
                m_statsManager->setCompressedSize(m_fileManager->getFileSize(inputPath));
                m_statsManager->setMemoryEstimate(0);
                m_statsManager->printReport();
            }
            return true;
        }

        // ----------------------------------------------------------------
        // STEP 4 — Reconstruct the Huffman Tree from frequency dictionary
        // ----------------------------------------------------------------
        m_huffmanTree.buildFromFrequencies(frequencies);

        if (!m_huffmanTree.getRoot()) {
            if (m_logger) {
                m_logger->error("Decompression aborted: failed to reconstruct "
                                "Huffman Tree from frequency dictionary.");
            }
            return false;
        }

        // ----------------------------------------------------------------
        // STEP 5 — Decode the compressed bitstream back into original text
        // ----------------------------------------------------------------
        std::string recoveredContent = decodePayload(reader, originalCharCount);

        // Guard: decoder must produce exactly originalCharCount characters;
        // fewer means the bitstream was truncated / corrupted.
        if (recoveredContent.size() != static_cast<size_t>(originalCharCount)) {
            if (m_logger) {
                m_logger->error("Decompression aborted: decoded " 
                                + std::to_string(recoveredContent.size())
                                + " characters but expected "
                                + std::to_string(originalCharCount)
                                + ". Archive may be corrupted.");
            }
            return false;
        }

        reader.close();

        // ----------------------------------------------------------------
        // STEP 7 — Write recovered text to output file
        // ----------------------------------------------------------------
        std::span<const uint8_t> outputSpan(
            reinterpret_cast<const uint8_t*>(recoveredContent.data()),
            recoveredContent.size());

        if (!m_fileManager->writeDecompressedFile(outputPath, outputSpan)) {
            if (m_logger) {
                m_logger->error("Decompression aborted: failed to write output file '"
                                + outputPath.string() + "'");
            }
            return false;
        }

        // ----------------------------------------------------------------
        // STEP 8 — Verify output correctness (size sanity check)
        // ----------------------------------------------------------------
        uint64_t writtenSize = m_fileManager->getFileSize(outputPath);
        if (writtenSize != originalCharCount) {
            if (m_logger) {
                m_logger->error("Output verification failed: expected "
                                + std::to_string(originalCharCount) + " bytes on disk, "
                                "found " + std::to_string(writtenSize) + ".");
            }
            return false;
        }

        if (m_logger) {
            m_logger->info("Output verification passed: "
                           + std::to_string(writtenSize) + " bytes written correctly.");
        }

        // ----------------------------------------------------------------
        // STEP 9 — Report statistics
        // ----------------------------------------------------------------
        if (m_statsManager) {
            // Decompress semantics:
            //   originalSize   = recovered uncompressed bytes (writtenSize)
            //   compressedSize = the on-disk archive size
            // Memory estimate: K Huffman nodes (~64 B each) + frequency table entries
            const uint64_t uniqueSymbols = static_cast<uint64_t>(frequencies.size());
            const uint64_t memEst = (uniqueSymbols * 104ULL); // node + freq table

            m_statsManager->stopTimer();
            m_statsManager->setOriginalSize(writtenSize);                          // recovered
            m_statsManager->setCompressedSize(m_fileManager->getFileSize(inputPath)); // archive
            m_statsManager->setMemoryEstimate(memEst);
            m_statsManager->printReport();
        }

        if (m_logger) {
            const long long ms = m_statsManager
                ? m_statsManager->getStats().durationMs.count() : 0LL;
            m_logger->logDecompressionEnd(ms);
        }
        return true;

    } catch (const std::exception& ex) {
        if (m_logger) {
            m_logger->error("Decompression failed with exception: "
                            + std::string(ex.what()));
        }
        return false;
    } catch (...) {
        if (m_logger) {
            m_logger->error("Decompression failed with unknown exception.");
        }
        return false;
    }
}

// ---------------------------------------------------------------------------
// Private Helper — Magic Signature Verification
// ---------------------------------------------------------------------------

/**
 * Reads 4 bytes (32 bits) from the front of the bit stream and compares them
 * to the expected ZipX magic sequence: 'Z'(0x5A), 'P'(0x50), 'X'(0x58), '1'(0x31).
 *
 * A partial read (fewer than 8 bits per byte) is treated as corruption.
 */
bool Decompressor::verifyMagicSignature(utilities::BitReader& reader) const {
    for (uint8_t expected : MAGIC_HEADER) {
        uint64_t readValue = 0;
        size_t bitsRead = reader.readBits(readValue, 8);

        if (bitsRead != 8) {
            // Stream ended before the 4-byte signature was fully read
            return false;
        }

        if (static_cast<uint8_t>(readValue) != expected) {
            // Byte value does not match — wrong format or corrupted header
            return false;
        }
    }
    return true;
}

// ---------------------------------------------------------------------------
// Private Helper — Header Deserialisation
// ---------------------------------------------------------------------------

/**
 * Reads the fixed portion of the ZipX header written by Compressor::compress():
 *
 *   [64 bits] original character count
 *   [16 bits] number of unique symbols  (K)
 *   K × ([8 bits] symbol + [64 bits] frequency)
 *
 * Every field is validated for a complete read; any truncation returns false.
 */
bool Decompressor::readHeader(utilities::BitReader&          reader,
                               uint64_t&                     outOriginalCount,
                               std::unordered_map<char, int>& outFrequencies) const {
    // Read 64-bit original character count
    uint64_t origCount = 0;
    if (reader.readBits(origCount, 64) != 64) {
        return false; // Truncated header — original size field missing
    }
    outOriginalCount = origCount;

    // Read 16-bit unique symbol count
    uint64_t uniqueCountRaw = 0;
    if (reader.readBits(uniqueCountRaw, 16) != 16) {
        return false; // Truncated header — symbol count field missing
    }
    uint16_t uniqueCount = static_cast<uint16_t>(uniqueCountRaw);

    // Read each symbol→frequency pair
    for (uint16_t i = 0; i < uniqueCount; ++i) {
        // Symbol byte (8 bits)
        uint64_t symbolRaw = 0;
        if (reader.readBits(symbolRaw, 8) != 8) {
            return false; // Truncated dictionary entry — symbol byte
        }

        // Frequency (64 bits)
        uint64_t frequency = 0;
        if (reader.readBits(frequency, 64) != 64) {
            return false; // Truncated dictionary entry — frequency field
        }

        char symbol = static_cast<char>(static_cast<uint8_t>(symbolRaw));
        outFrequencies[symbol] = static_cast<int>(frequency);
    }

    return true;
}

// ---------------------------------------------------------------------------
// Private Helper — Bitstream Decoding
// ---------------------------------------------------------------------------

/**
 * Decodes exactly `charCount` characters from the compressed bit payload by
 * traversing the reconstructed Huffman Tree.
 *
 * TRAVERSAL ALGORITHM (per character):
 *   Start at m_root.
 *   - Read one bit:
 *       0 → move to node->left
 *       1 → move to node->right
 *   - If current node is a leaf → emit node->character, reset to m_root.
 *   - Repeat until `charCount` characters have been emitted.
 *
 * ZERO-PADDING IMMUNITY:
 *   BitWriter::flush() zero-pads the last byte.  By stopping exactly at
 *   `charCount`, those trailing zero bits are never fed into the tree and
 *   never produce spurious characters.
 *
 * SINGLE-CHARACTER FILE EDGE CASE:
 *   When the tree has only a root with a left child (and no right child),
 *   every bit read is 0, which correctly leads to the one leaf node.
 *
 * CORRUPTION DETECTION:
 *   If a traversal step reaches a nullptr child before a leaf is found,
 *   the bitstream is structurally corrupt.  The function logs the position
 *   and returns whatever was decoded so far; the caller detects the shortfall.
 */
std::string Decompressor::decodePayload(utilities::BitReader& reader,
                                         uint64_t charCount) const {
    std::string result;
    result.reserve(static_cast<size_t>(charCount));

    auto root = m_huffmanTree.getRoot();
    if (!root) {
        return result; // No tree — nothing to decode
    }

    auto current = root;
    uint64_t decoded = 0;

    while (decoded < charCount) {
        bool bit = false;
        if (!reader.readBit(bit)) {
            // Unexpected EOF before all characters were recovered
            if (m_logger) {
                m_logger->error("Bitstream ended prematurely at character "
                                + std::to_string(decoded) + " of "
                                + std::to_string(charCount) + ".");
            }
            break;
        }

        // Traverse: 0 → left branch, 1 → right branch
        current = bit ? current->right : current->left;

        if (!current) {
            // Null child encountered mid-traversal → corrupted bitstream
            if (m_logger) {
                m_logger->error("Corrupt bitstream: null tree node reached while "
                                "decoding character " + std::to_string(decoded) + ".");
            }
            break;
        }

        // Leaf node reached → character fully decoded
        if (current->isLeaf()) {
            result.push_back(current->character);
            ++decoded;
            current = root; // reset traversal cursor for next character
        }
    }

    return result;
}

} // namespace zipx::algorithms
