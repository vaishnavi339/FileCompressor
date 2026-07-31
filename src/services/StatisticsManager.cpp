#include "zipx/services/StatisticsManager.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <cmath>

namespace zipx::services {

// ---------------------------------------------------------------------------
// Construction
// ---------------------------------------------------------------------------

StatisticsManager::StatisticsManager(std::shared_ptr<Logger> logger)
    : m_logger(std::move(logger)) {}

// ---------------------------------------------------------------------------
// Pipeline hooks
// ---------------------------------------------------------------------------

void StatisticsManager::setMode(models::OperationMode mode) {
    m_mode = mode;
}

void StatisticsManager::startTimer() {
    m_startTime = std::chrono::steady_clock::now();
}

void StatisticsManager::stopTimer() {
    auto endTime = std::chrono::steady_clock::now();
    m_elapsedTime = std::chrono::duration_cast<std::chrono::milliseconds>(
        endTime - m_startTime);
}

// ---------------------------------------------------------------------------
// Metric setters
// ---------------------------------------------------------------------------

void StatisticsManager::setOriginalSize(uint64_t bytes) {
    m_originalSize = bytes;
}

void StatisticsManager::setCompressedSize(uint64_t bytes) {
    m_compressedSize = bytes;
}

void StatisticsManager::setMemoryEstimate(uint64_t bytes) {
    m_memoryEstimate = bytes;
}

// ---------------------------------------------------------------------------
// Snapshot
// ---------------------------------------------------------------------------

models::CompressionStats StatisticsManager::getStats() const {
    return models::CompressionStats(
        m_originalSize,
        m_compressedSize,
        m_elapsedTime,
        m_mode,
        m_memoryEstimate);
}

// ---------------------------------------------------------------------------
// Formatting helpers
// ---------------------------------------------------------------------------

/**
 * Converts a raw byte count into the most readable unit.
 *
 * Thresholds:
 *   < 1 KB  → "N B"
 *   < 1 MB  → "X.XX KB"
 *   < 1 GB  → "X.XX MB"
 *   ≥ 1 GB  → "X.XX GB"
 */
std::string StatisticsManager::formatBytes(uint64_t bytes) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);

    constexpr double KB = 1024.0;
    constexpr double MB = 1024.0 * 1024.0;
    constexpr double GB = 1024.0 * 1024.0 * 1024.0;

    double d = static_cast<double>(bytes);
    if (d >= GB)       oss << (d / GB) << " GB";
    else if (d >= MB)  oss << (d / MB) << " MB";
    else if (d >= KB)  oss << (d / KB) << " KB";
    else               oss << bytes    << " B";

    return oss.str();
}

std::string StatisticsManager::formatPercentage(double pct) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << pct << " %";
    return oss.str();
}

std::string StatisticsManager::formatRatio(double ratio) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << ratio << " : 1";
    return oss.str();
}

std::string StatisticsManager::formatSpeed(double speedMBps) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    if (speedMBps > 0.0) oss << speedMBps << " MB/s";
    else oss << "< 1 ms (instant)";
    return oss.str();
}

void StatisticsManager::printBorder(int width) {
    std::cout << '+' << std::string(static_cast<size_t>(width - 2), '-') << "+\n";
}

// ---------------------------------------------------------------------------
// Report rendering
// ---------------------------------------------------------------------------

/**
 * Renders a two-section formatted table to stdout.
 *
 * ┌────────────────────────────────────────────────┐
 * │       ZipX — Compression Report                │
 * ├────────────────────────────────────────────────┤
 * │  FILE SIZE METRICS                              │
 * ├──────────────────────┬─────────────────────────┤
 * │  Original Size       │  1.23 MB  (1,290,342 B) │
 * │  Compressed Size     │  456.78 KB (467,743 B)  │
 * │  Space Saved         │  63.76 %  (-822,599 B)  │
 * │  Compression Ratio   │  2.76 : 1               │
 * ├────────────────────────────────────────────────┤
 * │  PERFORMANCE METRICS                           │
 * ├──────────────────────┬─────────────────────────┤
 * │  Duration            │  142 ms                 │
 * │  Compression Speed   │  8.45 MB/s              │
 * │  Memory Estimate     │  2.50 KB                │
 * └────────────────────────────────────────────────┘
 */
void StatisticsManager::printReport() const {
    const auto stats = getStats();

    // ------------------------------------------------------------------
    // Layout constants
    // ------------------------------------------------------------------
    constexpr int TOTAL_W  = 58;   // total table width including borders
    constexpr int LABEL_W  = 22;   // left column
    constexpr int VALUE_W  = TOTAL_W - LABEL_W - 3; // right column (borders + separator)

    auto row = [&](const std::string& label, const std::string& value) {
        std::cout << "| "
                  << std::left  << std::setw(LABEL_W) << label << "| "
                  << std::left  << std::setw(VALUE_W)  << value << "|\n";
    };

    auto header = [&](const std::string& title) {
        // Centre the title inside the border
        int pad  = (TOTAL_W - 2 - static_cast<int>(title.size())) / 2;
        int rpad = TOTAL_W - 2 - pad - static_cast<int>(title.size());
        std::cout << '|'
                  << std::string(static_cast<size_t>(pad), ' ')
                  << title
                  << std::string(static_cast<size_t>(rpad), ' ')
                  << "|\n";
    };

    // ------------------------------------------------------------------
    // Pre-compute derived values
    // ------------------------------------------------------------------
    const double ratio    = stats.getRatio();
    const double savings  = stats.getSavingsPercentage();
    const int64_t savedB  = static_cast<int64_t>(stats.originalSizeBytes)
                          - static_cast<int64_t>(stats.compressedSizeBytes);
    const long long ms    = stats.durationMs.count();

    // Speed label and value
    std::string speedLabel, speedValue;
    if (stats.mode == models::OperationMode::Compress) {
        speedLabel = "Compression Speed";
        double spd = stats.getCompressionSpeedMBps();
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2);
        if (spd > 0.0) oss << spd << " MB/s";
        else            oss << "< 1 ms (instant)";
        speedValue = oss.str();
    } else {
        speedLabel = "Decompression Speed";
        double spd = stats.getDecompressionSpeedMBps();
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2);
        if (spd > 0.0) oss << spd << " MB/s";
        else            oss << "< 1 ms (instant)";
        speedValue = oss.str();
    }

    // Format savings with sign and raw byte delta
    std::ostringstream savOss;
    savOss << std::fixed << std::setprecision(2)
           << savings << " %  ("
           << (savedB >= 0 ? "-" : "+")
           << formatBytes(static_cast<uint64_t>(std::abs(savedB))) << ")";

    // Format ratio
    std::ostringstream ratOss;
    ratOss << std::fixed << std::setprecision(2) << ratio << " : 1";

    // Format duration
    std::ostringstream durOss;
    if (ms < 1000)       durOss << ms << " ms";
    else if (ms < 60000) durOss << std::fixed << std::setprecision(2)
                                << (ms / 1000.0) << " s";
    else                 durOss << (ms / 60000) << " min "
                                << ((ms % 60000) / 1000) << " s";

    // Format memory
    std::string memValue = (stats.memoryEstimateBytes > 0)
                         ? formatBytes(stats.memoryEstimateBytes)
                         : "N/A";

    // ------------------------------------------------------------------
    // Render
    // ------------------------------------------------------------------
    std::cout << '\n';
    printBorder(TOTAL_W);
    header("ZipX \u2014 " + stats.modeLabel() + " Report");
    printBorder(TOTAL_W);

    // FILE SIZE METRICS
    header("FILE SIZE METRICS");
    printBorder(TOTAL_W);
    row("Original Size",
        formatBytes(stats.originalSizeBytes)
        + "  (" + std::to_string(stats.originalSizeBytes) + " B)");
    row("Compressed Size",
        formatBytes(stats.compressedSizeBytes)
        + "  (" + std::to_string(stats.compressedSizeBytes) + " B)");
    row("Space Saved", savOss.str());
    row("Compression Ratio", ratOss.str());
    printBorder(TOTAL_W);

    // PERFORMANCE METRICS
    header("PERFORMANCE METRICS");
    printBorder(TOTAL_W);
    row("Duration", durOss.str());
    row(speedLabel, speedValue);
    row("Memory Estimate", memValue);
    printBorder(TOTAL_W);

    std::cout << '\n';

    if (m_logger) {
        m_logger->info(stats.modeLabel() + " report displayed.");
    }
}

} // namespace zipx::services
