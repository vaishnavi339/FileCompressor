#include "zipx/services/HashVerifier.h"
#include <fstream>
#include <iostream>
#include <algorithm>

namespace zipx::services {

// ---------------------------------------------------------------------------
// Construction
// ---------------------------------------------------------------------------

HashVerifier::HashVerifier(std::shared_ptr<Logger> logger)
    : m_logger(std::move(logger)) {}

// ---------------------------------------------------------------------------
// Core Hashing
// ---------------------------------------------------------------------------

/**
 * Streams a file through SHA256 in CHUNK_SIZE (64 KiB) increments.
 *
 * STREAMING RATIONALE:
 *   Loading an entire file into memory before hashing is wasteful for large
 *   archives.  By feeding the SHA256 hasher chunk-by-chunk we bound memory
 *   usage to O(CHUNK_SIZE) regardless of file size, while SHA256's incremental
 *   update() API accumulates partial blocks internally.
 *
 * @return 64-char lowercase hex string, or "" on any I/O failure.
 */
std::string HashVerifier::hashFile(const std::filesystem::path& filePath) const {
    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open()) {
        if (m_logger) {
            m_logger->error("HashVerifier: cannot open '" + filePath.string()
                            + "' for hashing.");
        }
        return {};
    }

    utilities::SHA256 hasher;
    std::vector<uint8_t> buffer(CHUNK_SIZE);

    while (file.good()) {
        file.read(reinterpret_cast<char*>(buffer.data()),
                  static_cast<std::streamsize>(CHUNK_SIZE));
        std::streamsize bytesRead = file.gcount();
        if (bytesRead > 0) {
            hasher.update(std::span<const uint8_t>(buffer.data(),
                          static_cast<size_t>(bytesRead)));
        }
    }

    if (file.bad()) {
        if (m_logger) {
            m_logger->error("HashVerifier: I/O error while reading '"
                            + filePath.string() + "'.");
        }
        return {};
    }

    return hasher.hexDigest();
}

/**
 * Hashes an in-memory string — useful before a decompressed result is written
 * to disk so callers can capture the expected hash for later compareFiles().
 */
std::string HashVerifier::hashString(std::string_view content) const {
    return utilities::SHA256::hashString(content);
}

// ---------------------------------------------------------------------------
// Verification API
// ---------------------------------------------------------------------------

/**
 * Computes SHA-256 of both files, compares the digests, and displays a
 * coloured result to stdout.
 *
 * COMPARISON LOGIC:
 *   The 64-character hex strings are compared with std::string::operator==.
 *   No timing-safe comparison is needed here — we are detecting accidental
 *   corruption, not defending against adversarial timing attacks.
 *
 * OUTPUT FORMAT:
 *   ✔ Integrity Verified — SHA-256 hashes match.
 *       SHA-256 [original]:     <hex>
 *       SHA-256 [decompressed]: <hex>
 *
 *   ✘ File Corrupted — SHA-256 hashes do NOT match.
 *       SHA-256 [original]:     <hex>
 *       SHA-256 [decompressed]: <hex>
 */
bool HashVerifier::compareFiles(const std::filesystem::path& originalPath,
                                 const std::filesystem::path& decompressedPath) const {
    if (m_logger) {
        m_logger->info("Running SHA-256 integrity check...");
    }

    const std::string origHash = hashFile(originalPath);
    const std::string decompHash = hashFile(decompressedPath);

    if (origHash.empty()) {
        if (m_logger) {
            m_logger->error("HashVerifier: could not hash original file '"
                            + originalPath.string() + "'.");
        }
        return false;
    }

    if (decompHash.empty()) {
        if (m_logger) {
            m_logger->error("HashVerifier: could not hash decompressed file '"
                            + decompressedPath.string() + "'.");
        }
        return false;
    }

    const bool match = (origHash == decompHash);

    // Print formatted result
    if (match) {
        std::cout << "\n  \u2714 Integrity Verified \u2014 SHA-256 hashes match.\n";
    } else {
        std::cout << "\n  \u2718 File Corrupted \u2014 SHA-256 hashes do NOT match.\n";
    }

    std::cout << "      SHA-256 [original]:     " << origHash   << "\n"
              << "      SHA-256 [decompressed]: " << decompHash << "\n\n";

    if (m_logger) {
        m_logger->info(match
                       ? "Integrity check PASSED."
                       : "Integrity check FAILED — output differs from original.");
    }

    return match;
}

/**
 * Hashes `filePath` and compares the result to `expectedHash`.
 * Returns true only on an exact match (case-sensitive hex comparison).
 */
bool HashVerifier::verify(const std::filesystem::path& filePath,
                          std::string_view expectedHash) const {
    const std::string computed = hashFile(filePath);
    if (computed.empty()) {
        return false;
    }

    bool match = (computed == std::string(expectedHash));

    if (match) {
        std::cout << "  \u2714 Integrity Verified \u2014 SHA-256 matches expected hash.\n";
    } else {
        std::cout << "  \u2718 File Corrupted \u2014 SHA-256 does NOT match expected hash.\n";
        std::cout << "      Expected: " << expectedHash << "\n"
                  << "      Computed: " << computed      << "\n";
    }

    if (m_logger) {
        m_logger->info(match ? "Hash verification PASSED." : "Hash verification FAILED.");
    }

    return match;
}

/**
 * Computes and prints the SHA-256 hash of a file to stdout.
 *
 * Output format:
 *   SHA-256 [filename]: <64-char hex>
 */
void HashVerifier::displayHash(const std::filesystem::path& filePath) const {
    const std::string hex = hashFile(filePath);
    if (hex.empty()) {
        std::cout << "  SHA-256 [" << filePath.filename().string()
                  << "]: (error reading file)\n";
    } else {
        std::cout << "  SHA-256 [" << filePath.filename().string() << "]: " << hex << "\n";
    }
}

// Backward compatibility alias used by Application.cpp
std::string HashVerifier::calculateHash(const std::filesystem::path& filePath) const {
    return hashFile(filePath);
}

} // namespace zipx::services
