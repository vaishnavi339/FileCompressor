#pragma once

#include "zipx/cli/CLI.h"
#include "zipx/tui/TUI.h"
#include "zipx/services/Logger.h"
#include "zipx/file_management/FileManager.h"
#include "zipx/algorithms/Compressor.h"
#include "zipx/algorithms/Decompressor.h"
#include "zipx/services/StatisticsManager.h"
#include "zipx/services/HashVerifier.h"
#include <memory>

namespace zipx::app {

/**
 * @brief Top-level Application controller orchestrating component workflows.
 */
class Application {
public:
    Application();
    ~Application() = default;

    // Disable copy, allow move
    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;
    Application(Application&&) noexcept = default;
    Application& operator=(Application&&) noexcept = default;

    [[nodiscard]] int run(int argc, char** argv);

private:
    std::shared_ptr<services::Logger> m_logger;
    std::shared_ptr<services::StatisticsManager> m_statsManager;
    std::unique_ptr<cli::CLI> m_cli;
    std::unique_ptr<file_management::FileManager> m_fileManager;
    std::unique_ptr<algorithms::Compressor> m_compressor;
    std::unique_ptr<algorithms::Decompressor> m_decompressor;
    std::unique_ptr<services::HashVerifier> m_hashVerifier;
};

} // namespace zipx::app
