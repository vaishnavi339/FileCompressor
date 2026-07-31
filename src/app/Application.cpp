#include "zipx/app/Application.h"
#include "zipx/services/Visualizer.h"
#include <iostream>

namespace zipx::app {

Application::Application() {
    m_logger = std::make_shared<services::Logger>(services::LogLevel::Info, "logs.txt");
    m_statsManager = std::make_shared<services::StatisticsManager>(m_logger);

    m_cli = std::make_unique<cli::CLI>(m_logger);
    m_fileManager = std::make_unique<file_management::FileManager>(m_logger);
    m_compressor = std::make_unique<algorithms::Compressor>(m_logger, m_statsManager);
    m_decompressor = std::make_unique<algorithms::Decompressor>(m_logger, m_statsManager);
    m_hashVerifier = std::make_unique<services::HashVerifier>();
}

int Application::run(int argc, char** argv) {
    // If no arguments provided, launch the interactive TUI menu
    if (argc < 2) {
        tui::TUI tuiApp;
        tuiApp.run();
        return 0;
    }

    auto options = m_cli->parse(argc, argv);

    if (options.mode == cli::Mode::Help) {
        m_cli->printHelp();
        return 0;
    }

    if (options.mode == cli::Mode::Invalid) {
        std::cerr << "Error: " << options.errorMessage << "\n\n";
        m_cli->printHelp();
        return 1;
    }

    if (options.mode == cli::Mode::Compress) {
        if (!m_compressor->compress(options.inputPath, options.outputPath)) {
            m_logger->error("Compression failed.");
            return 1;
        }
    } else if (options.mode == cli::Mode::Decompress) {
        if (!m_decompressor->decompress(options.inputPath, options.outputPath)) {
            m_logger->error("Decompression failed.");
            return 1;
        }
    } else if (options.mode == cli::Mode::Visualize) {
        std::string sample = options.inputPath.empty()
            ? "BEEP BOOP ZIPX HUFFMAN COMPRESSOR"
            : options.inputPath.string();
        services::Visualizer::visualizeStepByStep(sample);
        return 0;
    }

    if (options.showStats && m_statsManager) {
        m_statsManager->printReport();
    }

    if (options.verifyHash && m_hashVerifier) {
        if (options.mode == cli::Mode::Decompress) {
            // Core requirement: compare original file vs decompressed output
            m_hashVerifier->compareFiles(options.inputPath, options.outputPath);
        } else {
            // For compression: display the SHA-256 of the compressed archive
            m_hashVerifier->displayHash(options.outputPath);
        }
    }

    return 0;
}

} // namespace zipx::app
