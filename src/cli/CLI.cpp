#include "zipx/cli/CLI.h"
#include <iostream>
#include <vector>

namespace zipx::cli {

CLI::CLI(std::shared_ptr<services::Logger> logger)
    : m_logger(std::move(logger)) {}

CLIParseResult CLI::parse(int argc, char** argv) const {
    CLIParseResult result;
    if (argc < 2) {
        result.mode = Mode::Help;
        return result;
    }

    std::vector<std::string> args(argv + 1, argv + argc);

    for (size_t i = 0; i < args.size(); ++i) {
        const auto& arg = args[i];

        if (arg == "-h" || arg == "--help") {
            result.mode = Mode::Help;
            return result;
        } else if (arg == "-c" || arg == "--compress") {
            result.mode = Mode::Compress;
        } else if (arg == "-d" || arg == "--decompress") {
            result.mode = Mode::Decompress;
        } else if (arg == "--viz" || arg == "--visualize") {
            result.mode = Mode::Visualize;
        } else if (arg == "-i" || arg == "--input") {
            if (i + 1 < args.size()) {
                result.inputPath = args[++i];
            } else {
                result.errorMessage = "Missing argument for " + arg;
                result.mode = Mode::Invalid;
                return result;
            }
        } else if (arg == "-o" || arg == "--output") {
            if (i + 1 < args.size()) {
                result.outputPath = args[++i];
            } else {
                result.errorMessage = "Missing argument for " + arg;
                result.mode = Mode::Invalid;
                return result;
            }
        } else if (arg == "-s" || arg == "--stats") {
            result.showStats = true;
        } else if (arg == "-v" || arg == "--verify") {
            result.verifyHash = true;
        }
    }

    if (result.mode != Mode::Help && result.mode != Mode::Visualize && result.inputPath.empty()) {
        result.errorMessage = "Input file path must be specified.";
        result.mode = Mode::Invalid;
    }

    return result;
}

void CLI::printHelp() const {
    std::cout << "ZipX - High Performance C++20 Compression Utility\n\n"
              << "Usage: zipx [options]\n\n"
              << "Options:\n"
              << "  -c, --compress         Compress target input file\n"
              << "  -d, --decompress       Decompress target input archive\n"
              << "  -i, --input <file>     Path to input file\n"
              << "  -o, --output <file>    Path to output destination\n"
              << "  -s, --stats            Display compression metrics report\n"
              << "  -v, --verify           Perform hash integrity verification\n"
              << "  --viz, --visualize     Display step-by-step Huffman tree visualization\n"
              << "  -h, --help             Display this help message\n";
}

} // namespace zipx::cli
