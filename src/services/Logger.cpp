#include "zipx/services/Logger.h"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace zipx::services {

// ---------------------------------------------------------------------------
// Construction / Destruction
// ---------------------------------------------------------------------------

Logger::Logger(LogLevel minLevel)
    : m_minLevel(minLevel) {}

/**
 * Opens `logFile` in append mode so successive runs accumulate.
 * Creates parent directories if they do not exist.
 */
Logger::Logger(LogLevel minLevel, const std::filesystem::path& logFile)
    : m_minLevel(minLevel) {
    // Ensure the parent directory exists
    if (logFile.has_parent_path()) {
        std::filesystem::create_directories(logFile.parent_path());
    }

    m_file.open(logFile, std::ios::app);
    if (!m_file.is_open()) {
        std::cerr << "[Logger] WARNING: could not open log file '"
                  << logFile.string() << "'. File logging disabled.\n";
    } else {
        // Write a session separator so each run is clearly delimited
        m_file << "\n"
               << "================================================================================\n"
               << " ZipX Session started: " << currentTimestamp() << "\n"
               << "================================================================================\n";
        m_file.flush();
    }
}

Logger::~Logger() {
    if (m_file.is_open()) {
        m_file << "--------------------------------------------------------------------------------\n"
               << " ZipX Session ended:   " << currentTimestamp() << "\n"
               << "--------------------------------------------------------------------------------\n";
        m_file.flush();
        m_file.close();
    }
}

// ---------------------------------------------------------------------------
// Configuration
// ---------------------------------------------------------------------------

void Logger::setLogLevel(LogLevel level) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_minLevel = level;
}

// ---------------------------------------------------------------------------
// Internal write primitive
// ---------------------------------------------------------------------------

/**
 * Formats and emits one log line.
 *
 * Output format (to both stdout and file):
 *   [2025-08-01T10:34:56Z] [INFO]    message text
 *
 * MUST be called with m_mutex already held.
 */
void Logger::writeLine(LogLevel level, std::string_view message) {
    const std::string ts    = currentTimestamp();
    const std::string label = logLevelToString(level);

    std::ostringstream line;
    line << ts << " [" << std::left << std::setw(5) << label << "] " << message << "\n";

    const std::string lineStr = line.str();

    // stdout
    std::cout << lineStr;

    // file sink
    if (m_file.is_open()) {
        m_file << lineStr;
        m_file.flush(); // flush every line so the file is readable mid-run
    }
}

// ---------------------------------------------------------------------------
// Core logging API
// ---------------------------------------------------------------------------

void Logger::log(LogLevel level, std::string_view message) {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (level < m_minLevel) return;
    writeLine(level, message);
}

void Logger::debug  (std::string_view message) { log(LogLevel::Debug,   message); }
void Logger::info   (std::string_view message) { log(LogLevel::Info,    message); }
void Logger::warning(std::string_view message) { log(LogLevel::Warning, message); }
void Logger::error  (std::string_view message) { log(LogLevel::Error,   message); }

// ---------------------------------------------------------------------------
// Structured-event helpers
// ---------------------------------------------------------------------------

/**
 * Emits a clearly marked block header for a compression run so the log file
 * is easy to scan visually:
 *
 *   [2025-08-01T10:34:56Z] [INFO ] ──────────────────────────────────
 *   [2025-08-01T10:34:56Z] [INFO ]  COMPRESSION STARTED
 *   [2025-08-01T10:34:56Z] [INFO ]  Input  : /path/to/file.txt
 *   [2025-08-01T10:34:56Z] [INFO ]  Output : /path/to/file.zipx
 *   [2025-08-01T10:34:56Z] [INFO ] ──────────────────────────────────
 */
void Logger::logCompressionStart(const std::filesystem::path& inputPath,
                                  const std::filesystem::path& outputPath) {
    std::lock_guard<std::mutex> lock(m_mutex);
    writeLine(LogLevel::Info, "──────────────────────────────────────────────────");
    writeLine(LogLevel::Info, " COMPRESSION STARTED");
    writeLine(LogLevel::Info, "  Input  : " + inputPath.string());
    writeLine(LogLevel::Info, "  Output : " + outputPath.string());
    writeLine(LogLevel::Info, "──────────────────────────────────────────────────");
}

void Logger::logCompressionEnd(long long durationMs) {
    std::lock_guard<std::mutex> lock(m_mutex);
    writeLine(LogLevel::Info, "──────────────────────────────────────────────────");
    writeLine(LogLevel::Info, " COMPRESSION COMPLETE");
    writeLine(LogLevel::Info, "  Execution time : " + std::to_string(durationMs) + " ms");
    writeLine(LogLevel::Info, "──────────────────────────────────────────────────");
}

void Logger::logDecompressionStart(const std::filesystem::path& inputPath,
                                    const std::filesystem::path& outputPath) {
    std::lock_guard<std::mutex> lock(m_mutex);
    writeLine(LogLevel::Info, "──────────────────────────────────────────────────");
    writeLine(LogLevel::Info, " DECOMPRESSION STARTED");
    writeLine(LogLevel::Info, "  Input  : " + inputPath.string());
    writeLine(LogLevel::Info, "  Output : " + outputPath.string());
    writeLine(LogLevel::Info, "──────────────────────────────────────────────────");
}

void Logger::logDecompressionEnd(long long durationMs) {
    std::lock_guard<std::mutex> lock(m_mutex);
    writeLine(LogLevel::Info, "──────────────────────────────────────────────────");
    writeLine(LogLevel::Info, " DECOMPRESSION COMPLETE");
    writeLine(LogLevel::Info, "  Execution time : " + std::to_string(durationMs) + " ms");
    writeLine(LogLevel::Info, "──────────────────────────────────────────────────");
}

void Logger::logFilePath(std::string_view label, const std::filesystem::path& path) {
    log(LogLevel::Info, std::string(label) + " : " + path.string());
}

void Logger::logExecutionTime(std::string_view operationLabel, long long durationMs) {
    std::string msg = std::string(operationLabel) + " execution time: "
                    + std::to_string(durationMs) + " ms";
    log(LogLevel::Info, msg);
}

void Logger::flush() {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::cout.flush();
    if (m_file.is_open()) m_file.flush();
}

// ---------------------------------------------------------------------------
// Static helpers
// ---------------------------------------------------------------------------

/**
 * Returns the current UTC wall-clock time as "[YYYY-MM-DDTHH:MM:SSZ]".
 *
 * Uses std::gmtime for portability.  The result is intentionally in UTC so
 * log entries from different time zones can be compared directly.
 */
std::string Logger::currentTimestamp() {
    using namespace std::chrono;
    auto now    = system_clock::now();
    auto now_t  = system_clock::to_time_t(now);
    std::tm utc{};
#if defined(_WIN32) || defined(_WIN64)
    gmtime_s(&utc, &now_t);
#else
    gmtime_r(&now_t, &utc);
#endif
    std::ostringstream oss;
    oss << '['
        << std::put_time(&utc, "%Y-%m-%dT%H:%M:%SZ")
        << ']';
    return oss.str();
}

std::string Logger::logLevelToString(LogLevel level) {
    switch (level) {
        case LogLevel::Debug:   return "DEBUG";
        case LogLevel::Info:    return "INFO";
        case LogLevel::Warning: return "WARN";
        case LogLevel::Error:   return "ERROR";
    }
    return "UNKNOWN";
}

} // namespace zipx::services
