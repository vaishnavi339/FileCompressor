#pragma once

#include "zipx/services/Logger.h"
#include <filesystem>
#include <vector>
#include <string>
#include <cstdint>
#include <span>
#include <memory>
#include <optional>

namespace zipx::file_management {

/**
 * @brief Service responsible for file I/O operations, text/binary processing, and filesystem validation.
 * 
 * Provides robust exception-safe file handling for reading text/binary files, writing compressed
 * and decompressed data, path validation, and filesystem inspection using modern C++20 features.
 */
class FileManager {
public:
    /**
     * @brief Constructs a FileManager instance.
     * @param logger Shared pointer to the Logger service for structured logging.
     */
    explicit FileManager(std::shared_ptr<services::Logger> logger = nullptr);

    /**
     * @brief Default destructor.
     */
    ~FileManager() = default;

    // Disable copy operations to enforce controlled service usage, allow move semantics
    FileManager(const FileManager&) = delete;
    FileManager& operator=(const FileManager&) = delete;
    FileManager(FileManager&&) noexcept = default;
    FileManager& operator=(FileManager&&) noexcept = default;

    /**
     * @brief Opens and reads the complete contents of a text file into a string.
     * 
     * @param path The path to the text file to read.
     * @return std::optional<std::string> Containing the text file contents, or std::nullopt if reading fails.
     */
    [[nodiscard]] std::optional<std::string> openTextFile(const std::filesystem::path& path) const;

    /**
     * @brief Reads the complete binary content of a file into a byte vector.
     * 
     * @param path The filesystem path of the input file.
     * @return std::vector<uint8_t> Vector containing raw bytes, or empty vector if an error occurs.
     */
    [[nodiscard]] std::vector<uint8_t> readCompleteFile(const std::filesystem::path& path) const;

    /**
     * @brief Writes compressed binary data payload to a specified file path.
     * 
     * Automatically creates missing parent directories if necessary.
     * 
     * @param outputPath Target path for the compressed archive.
     * @param compressedData View over the contiguous memory buffer to write.
     * @return true if the compressed data was successfully written, false otherwise.
     */
    bool writeCompressedFile(const std::filesystem::path& outputPath, std::span<const uint8_t> compressedData) const;

    /**
     * @brief Writes decompressed binary or text payload to a specified file path.
     * 
     * Automatically creates missing parent directories if necessary.
     * 
     * @param outputPath Target path for the decompressed output file.
     * @param decompressedData View over the contiguous memory buffer to write.
     * @return true if the decompressed data was successfully written, false otherwise.
     */
    bool writeDecompressedFile(const std::filesystem::path& outputPath, std::span<const uint8_t> decompressedData) const;

    /**
     * @brief Checks whether a file or directory exists on the filesystem.
     * 
     * @param path Path to check.
     * @return true if path exists, false otherwise.
     */
    [[nodiscard]] bool exists(const std::filesystem::path& path) const;

    /**
     * @brief Retrieves the size of a specified file in bytes.
     * 
     * @param path Path to the target file.
     * @return uint64_t Size in bytes, or 0 if file doesn't exist or is inaccessible.
     */
    [[nodiscard]] uint64_t getFileSize(const std::filesystem::path& path) const;

    /**
     * @brief Validates a file path for read or write operations.
     * 
     * Verifies path string validity, existence (if required), and regular file status.
     * 
     * @param path The path to validate.
     * @param mustExist If true, requires that the path exists and is a regular file.
     * @return true if path is valid, false otherwise.
     */
    [[nodiscard]] bool validateFilePath(const std::filesystem::path& path, bool mustExist = true) const;

    /**
     * @brief Creates parent directory hierarchy for a given directory path.
     * 
     * @param directoryPath Path to create on disk.
     * @return true if directories exist or were created successfully, false on error.
     */
    bool createDirectories(const std::filesystem::path& directoryPath) const;

private:
    std::shared_ptr<services::Logger> m_logger;
};

} // namespace zipx::file_management
