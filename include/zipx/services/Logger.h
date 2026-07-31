#pragma once

#include <chrono>
#include <filesystem>
#include <fstream>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>

namespace zipx::services {

enum class LogLevel {
    Debug,
    Info,
    Warning,
    Error
};

/**
 * @brief Thread-safe structured logger that writes to stdout AND a log file.
 *
 * Every message is prefixed with an ISO-8601 UTC timestamp:
 *   [2025-08-01T10:34:56Z] [INFO]  Initiating compression pipeline...
 *
 * The log file is opened (append mode) at construction and closed at
 * destruction.  All public methods are safe to call from multiple threads.
 *
 * Specialised helpers are provided for the events the user cares about:
 *   logCompressionStart / logCompressionEnd
 *   logDecompressionStart / logDecompressionEnd
 *   logFilePaths
 *   logExecutionTime
 */
class Logger {
public:
    /**
     * @brief Default constructor — logs to stdout only; no file output.
     */
    Logger() = default;

    /**
     * @brief Construct with a minimum log level (stdout only).
     * @param minLevel Minimum severity to emit.
     */
    explicit Logger(LogLevel minLevel);

    /**
     * @brief Construct with a minimum level AND a log file path.
     *
     * The file is created if it does not exist, and opened in append mode
     * so that successive runs accumulate in the same file.
     *
     * @param minLevel   Minimum severity to emit.
     * @param logFile    Path to the output log file (e.g. "logs/logs.txt").
     */
    Logger(LogLevel minLevel, const std::filesystem::path& logFile);

    /// Flushes and closes the log file.
    ~Logger();

    // Non-copyable (owns an ofstream); movable
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    Logger(Logger&&) noexcept = default;
    Logger& operator=(Logger&&) noexcept = default;

    // -----------------------------------------------------------------------
    // Configuration
    // -----------------------------------------------------------------------

    void setLogLevel(LogLevel level);

    // -----------------------------------------------------------------------
    // Core logging API  (unchanged — all callers stay compatible)
    // -----------------------------------------------------------------------

    void log(LogLevel level, std::string_view message);
    void debug  (std::string_view message);
    void info   (std::string_view message);
    void warning(std::string_view message);
    void error  (std::string_view message);

    // -----------------------------------------------------------------------
    // Specialised structured-event helpers
    // -----------------------------------------------------------------------

    /**
     * @brief Logs the start of a compression run with both file paths.
     * @param inputPath  Source file being compressed.
     * @param outputPath Destination archive path.
     */
    void logCompressionStart(const std::filesystem::path& inputPath,
                             const std::filesystem::path& outputPath);

    /**
     * @brief Logs the successful end of a compression run.
     * @param durationMs Wall-clock duration in milliseconds.
     */
    void logCompressionEnd(long long durationMs);

    /**
     * @brief Logs the start of a decompression run with both file paths.
     * @param inputPath  Compressed archive being opened.
     * @param outputPath Destination file path.
     */
    void logDecompressionStart(const std::filesystem::path& inputPath,
                               const std::filesystem::path& outputPath);

    /**
     * @brief Logs the successful end of a decompression run.
     * @param durationMs Wall-clock duration in milliseconds.
     */
    void logDecompressionEnd(long long durationMs);

    /**
     * @brief Logs a pair of file paths at Info level.
     * @param label      Human-readable label (e.g. "Input", "Output").
     * @param path       The file system path.
     */
    void logFilePath(std::string_view label, const std::filesystem::path& path);

    /**
     * @brief Logs execution time at Info level.
     * @param operationLabel  e.g. "Compression", "Decompression".
     * @param durationMs      Elapsed milliseconds.
     */
    void logExecutionTime(std::string_view operationLabel, long long durationMs);

    /// Flushes all pending writes to the log file immediately.
    void flush();

private:
    LogLevel          m_minLevel{LogLevel::Info};
    mutable std::mutex m_mutex;
    std::ofstream     m_file;          ///< Optional file sink

    // -----------------------------------------------------------------------
    // Internal helpers
    // -----------------------------------------------------------------------

    /**
     * @brief Returns the current UTC time as "[YYYY-MM-DDTHH:MM:SSZ]".
     */
    [[nodiscard]] static std::string currentTimestamp();

    /**
     * @brief Maps a LogLevel to its display string.
     */
    [[nodiscard]] static std::string logLevelToString(LogLevel level);

    /**
     * @brief Core write — emits to stdout and (if open) to m_file.
     *        MUST be called with m_mutex already held.
     */
    void writeLine(LogLevel level, std::string_view message);
};

} // namespace zipx::services
