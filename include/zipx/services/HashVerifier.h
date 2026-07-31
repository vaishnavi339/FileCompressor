#pragma once

#include "zipx/utilities/SHA256.h"
#include "zipx/services/Logger.h"
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>

namespace zipx::services {

/**
 * @brief Integrity verification service using SHA-256 cryptographic hashing.
 *
 * Provides three levels of API:
 *
 * 1. **Single-file hashing** (`hashFile`) — computes the SHA-256 of any file.
 * 2. **Two-file comparison** (`compareFiles`) — hashes both paths and compares
 *    digests, printing "✔ Integrity Verified" or "✘ File Corrupted".
 * 3. **Hash-against-known** (`verify`) — compares a file against a previously
 *    stored hex digest string.
 *
 * All methods stream the file in 64-KiB chunks so arbitrarily large files are
 * handled without loading them fully into memory.
 */
class HashVerifier {
public:
    /**
     * @brief Constructs a HashVerifier with an optional Logger.
     * @param logger Shared Logger for structured output.
     */
    explicit HashVerifier(std::shared_ptr<Logger> logger = nullptr);

    /**
     * @brief Default destructor.
     */
    ~HashVerifier() = default;

    // Copyable — no exclusive resources
    HashVerifier(const HashVerifier&) = default;
    HashVerifier& operator=(const HashVerifier&) = default;

    // -----------------------------------------------------------------------
    // Core hashing API
    // -----------------------------------------------------------------------

    /**
     * @brief Computes the SHA-256 digest of a file by streaming it in chunks.
     *
     * @param filePath Path to the file to hash.
     * @return 64-character lowercase hex digest, or empty string on failure.
     */
    [[nodiscard]] std::string hashFile(const std::filesystem::path& filePath) const;

    /**
     * @brief Computes the SHA-256 digest of a raw in-memory string.
     *
     * Useful for hashing content before it is written to disk.
     *
     * @param content String content to hash.
     * @return 64-character lowercase hex digest.
     */
    [[nodiscard]] std::string hashString(std::string_view content) const;

    // -----------------------------------------------------------------------
    // Verification API
    // -----------------------------------------------------------------------

    /**
     * @brief Compares two files' SHA-256 digests and prints the integrity result.
     *
     * Prints to stdout:
     *   "✔ Integrity Verified — SHA-256 hashes match."
     * or:
     *   "✘ File Corrupted — SHA-256 hashes do NOT match."
     *
     * @param originalPath    Path to the original (pre-compression) file.
     * @param decompressedPath Path to the decompressed output file.
     * @return true  if both hashes are identical.
     * @return false if hashes differ or either file cannot be read.
     */
    bool compareFiles(const std::filesystem::path& originalPath,
                      const std::filesystem::path& decompressedPath) const;

    /**
     * @brief Verifies a file against a previously recorded hex digest string.
     *
     * @param filePath     Path to the file to check.
     * @param expectedHash 64-character SHA-256 hex string to compare against.
     * @return true  if the computed digest matches expectedHash.
     * @return false on mismatch or read failure.
     */
    [[nodiscard]] bool verify(const std::filesystem::path& filePath,
                              std::string_view expectedHash) const;

    /**
     * @brief Computes and displays the SHA-256 hash of a file.
     *
     * Prints:
     *   "SHA-256 [filename]: <64-char hex>"
     *
     * @param filePath Path to the target file.
     */
    void displayHash(const std::filesystem::path& filePath) const;

    // Kept for backward compatibility with Application.cpp
    [[nodiscard]] std::string calculateHash(const std::filesystem::path& filePath) const;

private:
    std::shared_ptr<Logger> m_logger;

    /// Streaming chunk size: 64 KiB balances I/O throughput and memory usage.
    static constexpr size_t CHUNK_SIZE = 65536;
};

} // namespace zipx::services
