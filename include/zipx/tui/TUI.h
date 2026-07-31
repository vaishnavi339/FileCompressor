#pragma once

#include "zipx/tui/Terminal.h"
#include "zipx/services/Logger.h"
#include "zipx/services/StatisticsManager.h"
#include "zipx/services/HashVerifier.h"
#include "zipx/algorithms/Compressor.h"
#include "zipx/algorithms/Decompressor.h"
#include "zipx/file_management/FileManager.h"
#include <filesystem>
#include <memory>

namespace zipx::tui {

/**
 * @brief Interactive terminal UI that orchestrates all ZipX services.
 *
 * Presents a numbered menu, handles input validation, runs the
 * compression / decompression pipelines, and renders results using
 * the Terminal rendering primitives.
 */
class TUI {
public:
    TUI();
    ~TUI() = default;

    // Non-copyable
    TUI(const TUI&) = delete;
    TUI& operator=(const TUI&) = delete;

    /// Enters the main menu loop; returns when the user chooses Exit.
    void run();

private:
    // -----------------------------------------------------------------------
    // Shared services (same instances used across all operations)
    // -----------------------------------------------------------------------
    std::shared_ptr<services::Logger>           m_logger;
    std::shared_ptr<services::StatisticsManager> m_statsManager;
    std::unique_ptr<services::HashVerifier>      m_hashVerifier;
    std::unique_ptr<algorithms::Compressor>      m_compressor;
    std::unique_ptr<algorithms::Decompressor>    m_decompressor;
    std::shared_ptr<file_management::FileManager> m_fileManager;

    // -----------------------------------------------------------------------
    // Menu handlers
    // -----------------------------------------------------------------------
    void handleCompress();
    void handleDecompress();
    void handleViewStatistics();
    void handleViewLogs();
    void handleVisualization();

    // -----------------------------------------------------------------------
    // Helpers
    // -----------------------------------------------------------------------

    /// Renders a simulated progress bar while `work` executes.
    static void runWithProgress(std::string_view label,
                                std::function<bool()> work,
                                bool& outSuccess);

    /// Asks if the user wants to run SHA-256 verification; returns their choice.
    static bool askVerify();

    /// Prints the stats table for the most recent operation.
    void printStatsTable() const;

    /// Prints a table of the last N lines of logs.txt.
    static void printLogsTable(const std::filesystem::path& logFile, int maxLines = 20);
};

} // namespace zipx::tui
