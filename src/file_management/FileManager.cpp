#include "zipx/file_management/FileManager.h"
#include <fstream>
#include <sstream>
#include <iostream>

namespace zipx::file_management {

FileManager::FileManager(std::shared_ptr<services::Logger> logger)
    : m_logger(std::move(logger)) {}

/**
 * Opens and reads an entire text file into a string object.
 */
std::optional<std::string> FileManager::openTextFile(const std::filesystem::path& path) const {
    try {
        if (!validateFilePath(path, true)) {
            if (m_logger) {
                m_logger->error("openTextFile failed: Path validation failed for '" + path.string() + "'");
            }
            return std::nullopt;
        }

        std::ifstream file(path, std::ios::in);
        if (!file.is_open()) {
            if (m_logger) {
                m_logger->error("openTextFile failed: Unable to open input stream for '" + path.string() + "'");
            }
            return std::nullopt;
        }

        std::stringstream buffer;
        buffer << file.rdbuf();

        if (file.bad()) {
            if (m_logger) {
                m_logger->error("openTextFile failed: I/O error while reading stream for '" + path.string() + "'");
            }
            return std::nullopt;
        }

        return buffer.str();
    } catch (const std::filesystem::filesystem_error& ex) {
        if (m_logger) {
            m_logger->error("openTextFile filesystem exception for '" + path.string() + "': " + ex.what());
        }
        return std::nullopt;
    } catch (const std::exception& ex) {
        if (m_logger) {
            m_logger->error("openTextFile exception for '" + path.string() + "': " + ex.what());
        }
        return std::nullopt;
    } catch (...) {
        if (m_logger) {
            m_logger->error("openTextFile unknown exception encountered for '" + path.string() + "'");
        }
        return std::nullopt;
    }
}

/**
 * Reads complete binary file content into a byte vector buffer.
 */
std::vector<uint8_t> FileManager::readCompleteFile(const std::filesystem::path& path) const {
    try {
        if (!validateFilePath(path, true)) {
            if (m_logger) {
                m_logger->error("readCompleteFile failed: Invalid file path '" + path.string() + "'");
            }
            return {};
        }

        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file.is_open()) {
            if (m_logger) {
                m_logger->error("readCompleteFile failed: Unable to open binary stream for '" + path.string() + "'");
            }
            return {};
        }

        const auto fileSize = file.tellg();
        if (fileSize < 0) {
            if (m_logger) {
                m_logger->error("readCompleteFile failed: Invalid file size reported for '" + path.string() + "'");
            }
            return {};
        }

        file.seekg(0, std::ios::beg);

        std::vector<uint8_t> buffer;
        buffer.resize(static_cast<size_t>(fileSize));

        if (fileSize > 0) {
            file.read(reinterpret_cast<char*>(buffer.data()), fileSize);
            if (!file.good() && !file.eof()) {
                if (m_logger) {
                    m_logger->error("readCompleteFile failed: Failed to read complete payload from '" + path.string() + "'");
                }
                return {};
            }
        }

        return buffer;
    } catch (const std::bad_alloc& ex) {
        if (m_logger) {
            m_logger->error("readCompleteFile memory allocation exception for '" + path.string() + "': " + ex.what());
        }
        return {};
    } catch (const std::filesystem::filesystem_error& ex) {
        if (m_logger) {
            m_logger->error("readCompleteFile filesystem exception for '" + path.string() + "': " + ex.what());
        }
        return {};
    } catch (const std::exception& ex) {
        if (m_logger) {
            m_logger->error("readCompleteFile exception for '" + path.string() + "': " + ex.what());
        }
        return {};
    } catch (...) {
        if (m_logger) {
            m_logger->error("readCompleteFile unknown exception for '" + path.string() + "'");
        }
        return {};
    }
}

/**
 * Writes compressed binary payload to target output path.
 */
bool FileManager::writeCompressedFile(const std::filesystem::path& outputPath, std::span<const uint8_t> compressedData) const {
    try {
        if (!validateFilePath(outputPath, false)) {
            if (m_logger) {
                m_logger->error("writeCompressedFile failed: Invalid output path '" + outputPath.string() + "'");
            }
            return false;
        }

        if (outputPath.has_parent_path()) {
            if (!createDirectories(outputPath.parent_path())) {
                if (m_logger) {
                    m_logger->error("writeCompressedFile failed: Could not create parent directories for '" + outputPath.string() + "'");
                }
                return false;
            }
        }

        std::ofstream file(outputPath, std::ios::binary | std::ios::trunc);
        if (!file.is_open()) {
            if (m_logger) {
                m_logger->error("writeCompressedFile failed: Could not open stream for writing '" + outputPath.string() + "'");
            }
            return false;
        }

        if (!compressedData.empty()) {
            file.write(reinterpret_cast<const char*>(compressedData.data()), static_cast<std::streamsize>(compressedData.size()));
        }

        file.flush();
        if (!file.good()) {
            if (m_logger) {
                m_logger->error("writeCompressedFile failed: Stream error occurred while writing to '" + outputPath.string() + "'");
            }
            return false;
        }

        if (m_logger) {
            m_logger->info("Successfully wrote compressed archive: " + outputPath.string() + " (" + std::to_string(compressedData.size()) + " bytes)");
        }
        return true;
    } catch (const std::filesystem::filesystem_error& ex) {
        if (m_logger) {
            m_logger->error("writeCompressedFile filesystem exception for '" + outputPath.string() + "': " + ex.what());
        }
        return false;
    } catch (const std::exception& ex) {
        if (m_logger) {
            m_logger->error("writeCompressedFile exception for '" + outputPath.string() + "': " + ex.what());
        }
        return false;
    } catch (...) {
        if (m_logger) {
            m_logger->error("writeCompressedFile unknown exception for '" + outputPath.string() + "'");
        }
        return false;
    }
}

/**
 * Writes decompressed data payload to target output path.
 */
bool FileManager::writeDecompressedFile(const std::filesystem::path& outputPath, std::span<const uint8_t> decompressedData) const {
    try {
        if (!validateFilePath(outputPath, false)) {
            if (m_logger) {
                m_logger->error("writeDecompressedFile failed: Invalid output path '" + outputPath.string() + "'");
            }
            return false;
        }

        if (outputPath.has_parent_path()) {
            if (!createDirectories(outputPath.parent_path())) {
                if (m_logger) {
                    m_logger->error("writeDecompressedFile failed: Could not create parent directories for '" + outputPath.string() + "'");
                }
                return false;
            }
        }

        std::ofstream file(outputPath, std::ios::binary | std::ios::trunc);
        if (!file.is_open()) {
            if (m_logger) {
                m_logger->error("writeDecompressedFile failed: Could not open stream for writing '" + outputPath.string() + "'");
            }
            return false;
        }

        if (!decompressedData.empty()) {
            file.write(reinterpret_cast<const char*>(decompressedData.data()), static_cast<std::streamsize>(decompressedData.size()));
        }

        file.flush();
        if (!file.good()) {
            if (m_logger) {
                m_logger->error("writeDecompressedFile failed: Stream error occurred while writing to '" + outputPath.string() + "'");
            }
            return false;
        }

        if (m_logger) {
            m_logger->info("Successfully wrote decompressed file: " + outputPath.string() + " (" + std::to_string(decompressedData.size()) + " bytes)");
        }
        return true;
    } catch (const std::filesystem::filesystem_error& ex) {
        if (m_logger) {
            m_logger->error("writeDecompressedFile filesystem exception for '" + outputPath.string() + "': " + ex.what());
        }
        return false;
    } catch (const std::exception& ex) {
        if (m_logger) {
            m_logger->error("writeDecompressedFile exception for '" + outputPath.string() + "': " + ex.what());
        }
        return false;
    } catch (...) {
        if (m_logger) {
            m_logger->error("writeDecompressedFile unknown exception for '" + outputPath.string() + "'");
        }
        return false;
    }
}

/**
 * Checks if a file or directory path exists.
 */
bool FileManager::exists(const std::filesystem::path& path) const {
    try {
        std::error_code ec;
        bool status = std::filesystem::exists(path, ec);
        if (ec && m_logger) {
            m_logger->warning("exists check produced error for '" + path.string() + "': " + ec.message());
        }
        return status;
    } catch (const std::exception& ex) {
        if (m_logger) {
            m_logger->error("exists check exception for '" + path.string() + "': " + ex.what());
        }
        return false;
    }
}

/**
 * Gets file size in bytes.
 */
uint64_t FileManager::getFileSize(const std::filesystem::path& path) const {
    try {
        if (!exists(path)) {
            if (m_logger) {
                m_logger->error("getFileSize failed: File does not exist '" + path.string() + "'");
            }
            return 0;
        }

        std::error_code ec;
        uint64_t size = std::filesystem::file_size(path, ec);
        if (ec) {
            if (m_logger) {
                m_logger->error("getFileSize error for '" + path.string() + "': " + ec.message());
            }
            return 0;
        }
        return size;
    } catch (const std::exception& ex) {
        if (m_logger) {
            m_logger->error("getFileSize exception for '" + path.string() + "': " + ex.what());
        }
        return 0;
    }
}

/**
 * Validates file path parameters.
 */
bool FileManager::validateFilePath(const std::filesystem::path& path, bool mustExist) const {
    try {
        if (path.empty()) {
            if (m_logger) {
                m_logger->error("validateFilePath failed: Path is empty.");
            }
            return false;
        }

        std::error_code ec;
        if (mustExist) {
            if (!std::filesystem::exists(path, ec) || ec) {
                if (m_logger) {
                    m_logger->error("validateFilePath failed: Path does not exist '" + path.string() + "'");
                }
                return false;
            }

            if (!std::filesystem::is_regular_file(path, ec) || ec) {
                if (m_logger) {
                    m_logger->error("validateFilePath failed: Path is not a regular file '" + path.string() + "'");
                }
                return false;
            }
        } else {
            // Check if path is a directory when outputting
            if (std::filesystem::exists(path, ec) && std::filesystem::is_directory(path, ec)) {
                if (m_logger) {
                    m_logger->error("validateFilePath failed: Output path cannot be a directory '" + path.string() + "'");
                }
                return false;
            }
        }

        return true;
    } catch (const std::exception& ex) {
        if (m_logger) {
            m_logger->error("validateFilePath exception for '" + path.string() + "': " + ex.what());
        }
        return false;
    }
}

/**
 * Creates directory structure recursively.
 */
bool FileManager::createDirectories(const std::filesystem::path& directoryPath) const {
    try {
        if (directoryPath.empty()) {
            return true;
        }

        std::error_code ec;
        bool created = std::filesystem::create_directories(directoryPath, ec);
        if (ec) {
            if (m_logger) {
                m_logger->error("createDirectories failed for '" + directoryPath.string() + "': " + ec.message());
            }
            return false;
        }
        return true;
    } catch (const std::exception& ex) {
        if (m_logger) {
            m_logger->error("createDirectories exception for '" + directoryPath.string() + "': " + ex.what());
        }
        return false;
    }
}

} // namespace zipx::file_management
