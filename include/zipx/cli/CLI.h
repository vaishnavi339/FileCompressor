#pragma once

#include "zipx/services/Logger.h"
#include <string>
#include <filesystem>
#include <memory>

namespace zipx::cli {

enum class Mode {
    Compress,
    Decompress,
    Visualize,
    Help,
    Invalid
};

struct CLIParseResult {
    Mode mode{Mode::Invalid};
    std::filesystem::path inputPath;
    std::filesystem::path outputPath;
    bool showStats{false};
    bool verifyHash{false};
    std::string errorMessage;
};

/**
 * @brief Parses and validates command-line interface options and arguments.
 */
class CLI {
public:
    explicit CLI(std::shared_ptr<services::Logger> logger = nullptr);
    ~CLI() = default;

    [[nodiscard]] CLIParseResult parse(int argc, char** argv) const;
    void printHelp() const;

private:
    std::shared_ptr<services::Logger> m_logger;
};

} // namespace zipx::cli
