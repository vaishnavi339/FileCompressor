#include "zipx/tui/TUI.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
#include <vector>

#include "zipx/services/Visualizer.h"

namespace zipx::tui {

TUI::TUI() {
    m_logger = std::make_shared<services::Logger>(services::LogLevel::Info, "logs.txt");
    m_statsManager = std::make_shared<services::StatisticsManager>(m_logger);
    m_hashVerifier = std::make_unique<services::HashVerifier>();
    m_fileManager = std::make_shared<file_management::FileManager>(m_logger);
    m_compressor = std::make_unique<algorithms::Compressor>(m_logger, m_statsManager, m_fileManager);
    m_decompressor = std::make_unique<algorithms::Decompressor>(m_logger, m_statsManager, m_fileManager);
}

void TUI::run() {
    bool running = true;
    while (running) {
        Terminal::clearScreen();
        Terminal::printBanner();

        std::vector<std::string> menuItems = {
            "Compress File",
            "Decompress File",
            "View Statistics",
            "View Logs",
            "Visualize Huffman Compression",
            "Exit"
        };

        Terminal::printMenu("Main Menu", menuItems);

        int choice = Terminal::promptChoice("Select an option", 1, 6);

        switch (choice) {
            case 1:
                handleCompress();
                break;
            case 2:
                handleDecompress();
                break;
            case 3:
                handleViewStatistics();
                break;
            case 4:
                handleViewLogs();
                break;
            case 5:
                handleVisualization();
                break;
            case 6:
                running = false;
                Terminal::printInfo("Exiting ZipX File Compressor. Goodbye!");
                break;
            default:
                break;
        }

        if (running) {
            Terminal::pauseForKey();
        }
    }
}

void TUI::runWithProgress(std::string_view label,
                           std::function<bool()> work,
                           bool& outSuccess) {
    Terminal::hideCursor();

    // Start progress animation
    std::atomic<bool> done{false};
    std::atomic<double> progress{0.0};

    std::thread progressThread([label, &done, &progress]() {
        double current = 0.0;
        while (!done) {
            if (current < 0.90) {
                current += 0.05;
            }
            progress.store(current);
            Terminal::printProgressBar(label, current);
            std::this_thread::sleep_for(std::chrono::milliseconds(30));
        }
    });

    outSuccess = work();

    done = true;
    if (progressThread.joinable()) {
        progressThread.join();
    }

    if (outSuccess) {
        Terminal::printProgressDone(label);
    } else {
        Terminal::printProgressBar(label, 1.0);
        std::cout << "\n";
        Terminal::printError(std::string(label) + " failed!");
    }

    Terminal::showCursor();
}

void TUI::handleCompress() {
    Terminal::clearScreen();
    Terminal::printBanner();
    Terminal::printInfo("=== Compress File ===");

    std::string inputPathStr = Terminal::promptString("Enter path to input file");
    std::filesystem::path inputPath(inputPathStr);

    if (!m_fileManager->validateFilePath(inputPath, true)) {
        Terminal::printError("File does not exist or is not a regular file: " + inputPath.string());
        return;
    }

    std::string defaultOut = inputPathStr + ".zipx";
    std::string outputPathStr = Terminal::promptOptional("Enter output archive path", defaultOut);
    std::filesystem::path outputPath(outputPathStr);

    bool verifyHash = askVerify();

    bool success = false;
    runWithProgress("Compressing", [&]() {
        return m_compressor->compress(inputPath, outputPath);
    }, success);

    if (success) {
        Terminal::printSuccess("File compressed successfully to: " + outputPath.string());
        printStatsTable();

        if (verifyHash) {
            Terminal::printInfo("Calculating output file hash...");
            m_hashVerifier->displayHash(outputPath);
        }
    }
}

void TUI::handleDecompress() {
    Terminal::clearScreen();
    Terminal::printBanner();
    Terminal::printInfo("=== Decompress File ===");

    std::string inputPathStr = Terminal::promptString("Enter path to ZipX archive");
    std::filesystem::path inputPath(inputPathStr);

    if (!m_fileManager->validateFilePath(inputPath, true)) {
        Terminal::printError("Archive file does not exist: " + inputPath.string());
        return;
    }

    std::string defaultOut = inputPathStr;
    if (defaultOut.length() > 5 && defaultOut.substr(defaultOut.length() - 5) == ".zipx") {
        defaultOut = defaultOut.substr(0, defaultOut.length() - 5);
        defaultOut += ".decompressed";
    } else {
        defaultOut += ".out";
    }

    std::string outputPathStr = Terminal::promptOptional("Enter output destination path", defaultOut);
    std::filesystem::path outputPath(outputPathStr);

    bool verifyHash = askVerify();

    bool success = false;
    runWithProgress("Decompressing", [&]() {
        return m_decompressor->decompress(inputPath, outputPath);
    }, success);

    if (success) {
        Terminal::printSuccess("File decompressed successfully to: " + outputPath.string());
        printStatsTable();

        if (verifyHash) {
            Terminal::printInfo("Verifying file integrity with SHA-256...");
            m_hashVerifier->compareFiles(inputPath, outputPath);
        }
    }
}

bool TUI::askVerify() {
    std::cout << "\n";
    std::vector<std::string> options = {"Yes", "No"};
    Terminal::printMenu("Verify SHA-256 Hash Integrity?", options);
    int c = Terminal::promptChoice("Select option", 1, 2);
    return (c == 1);
}

void TUI::printStatsTable() const {
    if (!m_statsManager) return;

    auto stats = m_statsManager->getStats();
    if (stats.originalSizeBytes == 0 && stats.compressedSizeBytes == 0) {
        Terminal::printWarning("No statistics available yet.");
        return;
    }

    std::vector<TableRow> rows;

    std::string modeStr = (stats.mode == models::OperationMode::Compress) ? "Compression" : "Decompression";
    rows.push_back({"Operation Mode", modeStr, Color::Cyan});
    rows.push_back({"Original File Size", services::StatisticsManager::formatBytes(stats.originalSizeBytes), Color::BrWhite});
    rows.push_back({"Compressed Size", services::StatisticsManager::formatBytes(stats.compressedSizeBytes), Color::BrWhite});

    if (stats.mode == models::OperationMode::Compress) {
        rows.push_back({"Space Saved", services::StatisticsManager::formatPercentage(stats.getSavingsPercentage()),
                        stats.getSavingsPercentage() >= 0 ? Color::Green : Color::Yellow});
        rows.push_back({"Compression Ratio", services::StatisticsManager::formatRatio(stats.getRatio()), Color::BrWhite});
        rows.push_back({"Compression Speed", services::StatisticsManager::formatSpeed(stats.getCompressionSpeedMBps()), Color::Green});
    } else {
        rows.push_back({"Decompression Speed", services::StatisticsManager::formatSpeed(stats.getDecompressionSpeedMBps()), Color::Green});
    }

    rows.push_back({"Execution Time", std::to_string(stats.durationMs.count()) + " ms", Color::Yellow});
    rows.push_back({"Est. Memory Usage", services::StatisticsManager::formatBytes(stats.memoryEstimateBytes), Color::Cyan});

    Terminal::printTable("Statistics Summary", rows);
}

void TUI::handleViewStatistics() {
    Terminal::clearScreen();
    Terminal::printBanner();
    Terminal::printInfo("=== Last Operation Statistics ===");
    printStatsTable();
}

void TUI::handleViewLogs() {
    Terminal::clearScreen();
    Terminal::printBanner();
    Terminal::printInfo("=== Execution Logs (logs.txt) ===");
    printLogsTable("logs.txt", 15);
}

void TUI::printLogsTable(const std::filesystem::path& logFile, int maxLines) {
    if (!std::filesystem::exists(logFile)) {
        Terminal::printWarning("No logs found at '" + logFile.string() + "'.");
        return;
    }

    std::ifstream file(logFile);
    if (!file.is_open()) {
        Terminal::printError("Unable to open log file '" + logFile.string() + "'.");
        return;
    }

    std::vector<std::string> lines;
    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty()) {
            lines.push_back(line);
        }
    }

    if (lines.empty()) {
        Terminal::printInfo("Log file is empty.");
        return;
    }

    int startIdx = static_cast<int>(lines.size()) - maxLines;
    if (startIdx < 0) startIdx = 0;

    std::vector<TableRow> rows;
    for (size_t i = static_cast<size_t>(startIdx); i < lines.size(); ++i) {
        const auto& l = lines[i];
        const char* col = Color::BrWhite;
        if (l.find("[ERROR]") != std::string::npos) col = Color::Red;
        else if (l.find("[WARN]") != std::string::npos) col = Color::Yellow;
        else if (l.find("[INFO]") != std::string::npos) col = Color::Green;

        std::string num = "#" + std::to_string(i + 1);
        rows.push_back({num, l, col});
    }

    Terminal::printTable("Recent Log Entries", rows, 70);
}

void TUI::handleVisualization() {
    Terminal::clearScreen();
    Terminal::printBanner();
    Terminal::printInfo("=== Huffman Coding Visualization Module ===");

    std::string defaultSample = "BEEP BOOP ZIPX HUFFMAN COMPRESSOR";
    std::string inputStr = Terminal::promptOptional("Enter text to visualize", defaultSample);

    services::Visualizer::visualizeStepByStep(inputStr);
}

} // namespace zipx::tui
