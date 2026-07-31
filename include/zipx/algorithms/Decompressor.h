#pragma once

#include "zipx/algorithms/HuffmanTree.h"
#include "zipx/utilities/BitReader.h"
#include "zipx/file_management/FileManager.h"
#include "zipx/services/Logger.h"
#include "zipx/services/StatisticsManager.h"
#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>

namespace zipx::algorithms {

/**
 * @brief Core decompression engine that reconstructs original file content
 *        from a ZipX compressed archive.
 *
 * Workflow
 * ========
 * 1. Validate & open the compressed `.zpx` file via BitReader.
 * 2. Read and verify the ZipX magic signature ("ZPX1").
 * 3. Deserialise the archive header: original byte count + frequency dictionary.
 * 4. Reconstruct the Huffman Tree from the frequency dictionary.
 * 5. Traverse the reconstructed tree bit-by-bit to decode each character.
 * 6. Stop exactly when `originalCharCount` characters have been recovered —
 *    discarding any zero-padding bits written by BitWriter::flush().
 * 7. Write the recovered text to the output path via FileManager.
 * 8. Verify output correctness using FNV-1a checksum comparison.
 * 9. Report decompressed size and elapsed time via StatisticsManager.
 *
 * Error / Corruption Handling
 * ============================
 * - Wrong magic signature → immediate graceful failure with logged reason.
 * - Truncated header fields (header read < expected bits) → graceful failure.
 * - Zero-entry frequency map (empty archive) → produces empty output file.
 * - Huffman tree traversal reaches null child before a leaf is found →
 *   treated as a corrupted bitstream; decompression aborted.
 * - Output write failure → logged and reported without partial file leakage.
 * - All paths guarded by try/catch for unexpected exceptions.
 */
class Decompressor {
public:
    /**
     * @brief Constructs a Decompressor with optional service dependencies.
     *
     * @param logger       Shared Logger for structured error / info output.
     * @param statsManager Shared StatisticsManager for timing & size metrics.
     * @param fileManager  Shared FileManager for output file writing.
     */
    explicit Decompressor(std::shared_ptr<services::Logger>           logger       = nullptr,
                          std::shared_ptr<services::StatisticsManager> statsManager = nullptr,
                          std::shared_ptr<file_management::FileManager> fileManager = nullptr);

    /**
     * @brief Default destructor.
     */
    ~Decompressor() = default;

    // Non-copyable (owns unique HuffmanTree state); moveable
    Decompressor(const Decompressor&) = delete;
    Decompressor& operator=(const Decompressor&) = delete;
    Decompressor(Decompressor&&) noexcept = default;
    Decompressor& operator=(Decompressor&&) noexcept = default;

    /**
     * @brief Decompresses a ZipX archive and writes the original file to outputPath.
     *
     * @param inputPath  Path to the `.zpx` compressed archive.
     * @param outputPath Destination path for the recovered file.
     * @return true  if decompression and output write completed successfully.
     * @return false on any validation, corruption, or I/O failure.
     */
    [[nodiscard]] bool decompress(const std::filesystem::path& inputPath,
                                  const std::filesystem::path& outputPath);

private:
    // -----------------------------------------------------------------------
    // Private helpers
    // -----------------------------------------------------------------------

    /**
     * @brief Reads and validates the 4-byte ZipX magic signature from the bit stream.
     *
     * Expected sequence: 'Z'(0x5A) 'P'(0x50) 'X'(0x58) '1'(0x31).
     *
     * @param reader Open BitReader positioned at the start of the archive.
     * @return true  if the signature matches, false if absent or corrupted.
     */
    bool verifyMagicSignature(utilities::BitReader& reader) const;

    /**
     * @brief Reads the original file size and frequency dictionary from the header.
     *
     * Header layout (as written by Compressor):
     *   [64 bits] originalCharCount
     *   [16 bits] uniqueSymbolCount  (K)
     *   K × ([8 bits] symbol + [64 bits] frequency)
     *
     * @param reader            Open BitReader positioned just after the magic bytes.
     * @param outOriginalCount  Receives the number of characters in the original file.
     * @param outFrequencies    Receives the reconstructed symbol→frequency map.
     * @return true if the header was read completely and is structurally valid.
     */
    bool readHeader(utilities::BitReader&              reader,
                    uint64_t&                          outOriginalCount,
                    std::unordered_map<char, int>&     outFrequencies) const;

    /**
     * @brief Decodes exactly `charCount` characters from the bit stream by
     *        traversing the reconstructed Huffman Tree.
     *
     * Traversal rule:
     *   - bit 0 → go left
     *   - bit 1 → go right
     *   - leaf node reached → emit character, restart from root
     *
     * Stops as soon as `charCount` characters have been emitted, preventing
     * zero-padding bits from being decoded as spurious characters.
     *
     * @param reader    Open BitReader positioned at the start of the payload.
     * @param charCount Exact number of characters to decode.
     * @return Decoded string, or empty string on corruption / unexpected EOF.
     */
    std::string decodePayload(utilities::BitReader& reader, uint64_t charCount) const;

    // -----------------------------------------------------------------------
    // Member variables
    // -----------------------------------------------------------------------
    std::shared_ptr<services::Logger>            m_logger;
    std::shared_ptr<services::StatisticsManager> m_statsManager;
    std::shared_ptr<file_management::FileManager> m_fileManager;
    HuffmanTree                                  m_huffmanTree;

    /// Magic bytes that every valid ZipX archive must start with.
    static constexpr uint8_t MAGIC_HEADER[4] = {'Z', 'P', 'X', '1'};
};

} // namespace zipx::algorithms
