#pragma once

#include <cstdint>
#include <chrono>
#include <string>

namespace zipx::models {

/// Which pipeline produced this report.
enum class OperationMode { Compress, Decompress };

/**
 * @brief Immutable snapshot of a single compression or decompression run.
 *
 * All derived metrics (ratio, savings %, speed, memory) are computed lazily
 * via const accessors so the struct stays a plain data holder.
 */
struct CompressionStats {
    // -----------------------------------------------------------------------
    // Raw measurements
    // -----------------------------------------------------------------------
    uint64_t                  originalSizeBytes{0};   ///< Uncompressed byte count
    uint64_t                  compressedSizeBytes{0}; ///< Compressed byte count
    std::chrono::milliseconds durationMs{0};          ///< Wall-clock duration
    OperationMode             mode{OperationMode::Compress};

    /// Peak heap bytes estimated by the caller (Huffman tree + code table).
    uint64_t memoryEstimateBytes{0};

    // -----------------------------------------------------------------------
    // Constructors
    // -----------------------------------------------------------------------
    CompressionStats() = default;

    CompressionStats(uint64_t origSize,
                     uint64_t compSize,
                     std::chrono::milliseconds duration,
                     OperationMode opMode            = OperationMode::Compress,
                     uint64_t      memEstimateBytes  = 0)
        : originalSizeBytes(origSize),
          compressedSizeBytes(compSize),
          durationMs(duration),
          mode(opMode),
          memoryEstimateBytes(memEstimateBytes) {}

    ~CompressionStats() = default;

    // -----------------------------------------------------------------------
    // Derived metrics
    // -----------------------------------------------------------------------

    /**
     * @brief Compression ratio = original / compressed.
     *
     * A ratio > 1 means the file shrank (good compression).
     * Returns 0.0 if compressedSizeBytes == 0 to avoid division by zero.
     */
    [[nodiscard]] double getRatio() const noexcept {
        if (compressedSizeBytes == 0) return 0.0;
        return static_cast<double>(originalSizeBytes)
             / static_cast<double>(compressedSizeBytes);
    }

    /**
     * @brief Space saved = (1 - compressed/original) × 100 %.
     *
     * Positive → file shrank; negative → file grew (e.g. already-compressed input).
     * Returns 0.0 if originalSizeBytes == 0.
     */
    [[nodiscard]] double getSavingsPercentage() const noexcept {
        if (originalSizeBytes == 0) return 0.0;
        return (1.0 - static_cast<double>(compressedSizeBytes)
                    / static_cast<double>(originalSizeBytes)) * 100.0;
    }

    /**
     * @brief Compression throughput in MB/s (original bytes / elapsed time).
     *
     * Returns 0.0 if elapsed time is zero (prevents division by zero).
     */
    [[nodiscard]] double getCompressionSpeedMBps() const noexcept {
        if (mode != OperationMode::Compress) return 0.0;
        double secs = static_cast<double>(durationMs.count()) / 1000.0;
        if (secs <= 0.0) return 0.0;
        return (static_cast<double>(originalSizeBytes) / (1024.0 * 1024.0)) / secs;
    }

    /**
     * @brief Decompression throughput in MB/s (original bytes output / elapsed time).
     *
     * Returns 0.0 if elapsed time is zero.
     */
    [[nodiscard]] double getDecompressionSpeedMBps() const noexcept {
        if (mode != OperationMode::Decompress) return 0.0;
        double secs = static_cast<double>(durationMs.count()) / 1000.0;
        if (secs <= 0.0) return 0.0;
        return (static_cast<double>(originalSizeBytes) / (1024.0 * 1024.0)) / secs;
    }

    /// Human-readable operation label.
    [[nodiscard]] std::string modeLabel() const {
        return (mode == OperationMode::Compress) ? "Compression" : "Decompression";
    }
};

} // namespace zipx::models
