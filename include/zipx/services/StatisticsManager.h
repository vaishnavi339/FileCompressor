#pragma once

#include "zipx/models/CompressionStats.h"
#include "zipx/services/Logger.h"
#include <memory>
#include <chrono>

namespace zipx::services {

/**
 * @brief Records, aggregates, and displays compression/decompression statistics.
 *
 * Lifecycle per pipeline run:
 *   1. setMode()          — declare Compress or Decompress before starting
 *   2. startTimer()       — called at pipeline entry
 *   3. setOriginalSize()  — bytes in the uncompressed file
 *   4. setCompressedSize()— bytes in the compressed archive
 *   5. setMemoryEstimate()— caller-supplied peak heap usage (optional)
 *   6. stopTimer()        — called after all I/O is complete
 *   7. printReport()      — renders the formatted table to stdout
 */
class StatisticsManager {
public:
    explicit StatisticsManager(std::shared_ptr<Logger> logger = nullptr);
    ~StatisticsManager() = default;

    // -----------------------------------------------------------------------
    // Pipeline hooks
    // -----------------------------------------------------------------------

    /// Set the operation mode BEFORE startTimer() so the report label is correct.
    void setMode(models::OperationMode mode);

    /// Record the start of the pipeline wall clock.
    void startTimer();

    /// Record the end of the pipeline wall clock.
    void stopTimer();

    // -----------------------------------------------------------------------
    // Metric setters
    // -----------------------------------------------------------------------

    /// Uncompressed file size in bytes.
    void setOriginalSize(uint64_t bytes);

    /// Compressed archive size in bytes.
    void setCompressedSize(uint64_t bytes);

    /**
     * @brief Provide a peak memory estimate for the current run.
     *
     * Callers should sum: Huffman tree node heap, code-map strings,
     * frequency table, and I/O buffers.
     *
     * @param bytes Estimated peak heap bytes.
     */
    void setMemoryEstimate(uint64_t bytes);

    // -----------------------------------------------------------------------
    // Query & display
    // -----------------------------------------------------------------------

    /// Returns a snapshot of all current statistics.
    [[nodiscard]] models::CompressionStats getStats() const;

    /**
     * @brief Prints a formatted two-section table to stdout.
     *
     * Section 1 — File Sizes:
     *   Original Size | Compressed Size | Space Saved | Ratio
     *
     * Section 2 — Performance:
     *   Duration | Speed | Memory Estimate
     */
    void printReport() const;

    // -----------------------------------------------------------------------
    // Static formatting helpers
    // -----------------------------------------------------------------------

    /// Formats byte count as "X.XX KB / MB / GB" with the most appropriate unit.
    [[nodiscard]] static std::string formatBytes(uint64_t bytes);

    /// Formats percentage value as "XX.XX %"
    [[nodiscard]] static std::string formatPercentage(double pct);

    /// Formats ratio as "X.XX : 1"
    [[nodiscard]] static std::string formatRatio(double ratio);

    /// Formats speed as "X.XX MB/s"
    [[nodiscard]] static std::string formatSpeed(double speedMBps);

private:
    std::shared_ptr<Logger>                  m_logger;
    models::OperationMode                    m_mode{models::OperationMode::Compress};
    uint64_t                                 m_originalSize{0};
    uint64_t                                 m_compressedSize{0};
    uint64_t                                 m_memoryEstimate{0};
    std::chrono::steady_clock::time_point    m_startTime{};
    std::chrono::milliseconds                m_elapsedTime{0};

    /// Prints a horizontal table border of the given width.
    static void printBorder(int width);
};

} // namespace zipx::services
