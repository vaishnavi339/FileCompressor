#pragma once

#include <cstdint>
#include <cstddef>
#include <fstream>
#include <filesystem>
#include <string>
#include <string_view>

namespace zipx::utilities {

/**
 * @brief Efficient Bit-Level Writer for packing variable-length binary codes into bytes.
 * 
 * Performs bit-level output stream buffering by packing individual bits MSB-first into a 1-byte accumulator
 * before writing complete bytes to a binary file stream. Avoids storage waste through precise bit alignment.
 */
class BitWriter {
public:
    /**
     * @brief Default constructor. Call open() prior to writing.
     */
    BitWriter() = default;

    /**
     * @brief Construct and open binary file stream at outputPath.
     * @param outputPath Path to output file.
     */
    explicit BitWriter(const std::filesystem::path& outputPath);

    /**
     * @brief Destructor. Flushes remaining buffered bits and closes underlying stream.
     */
    ~BitWriter();

    // Disable copy semantics to prevent duplicate stream ownership, enable move semantics
    BitWriter(const BitWriter&) = delete;
    BitWriter& operator=(const BitWriter&) = delete;
    BitWriter(BitWriter&&) noexcept = default;
    BitWriter& operator=(BitWriter&&) noexcept = default;

    /**
     * @brief Opens a target binary output stream.
     * @param outputPath Path to output destination.
     * @return true if stream opened successfully, false otherwise.
     */
    bool open(const std::filesystem::path& outputPath);

    /**
     * @brief Writes a single bit (true = 1, false = 0) into the byte accumulator.
     * 
     * Bits are packed from MSB (bit position 7) down to LSB (bit position 0).
     * 
     * @param bit Boolean value of the bit to write.
     */
    void writeBit(bool bit);

    /**
     * @brief Writes a sequence of bits from an integer value.
     * @param value Integer containing the bit patterns in its lowest numBits.
     * @param numBits Number of bits to extract and write (1 to 64).
     */
    void writeBits(uint64_t value, size_t numBits);

    /**
     * @brief Writes a sequence of binary character codes ('0' and '1').
     * @param bitString View over a string containing binary digits ('0' or '1').
     */
    void writeBitString(std::string_view bitString);

    /**
     * @brief Flushes buffered bits to disk.
     * 
     * If the accumulator contains unwritten bits (0 < m_bitCount < 8), the partial byte is zero-padded
     * on the right (LSB side) and written to the output file stream.
     */
    void flush();

    /**
     * @brief Flushes remaining bits and closes file stream.
     */
    void close();

    /**
     * @brief Checks if stream is open and valid.
     * @return true if file stream is open, false otherwise.
     */
    [[nodiscard]] bool isOpen() const;

    /**
     * @brief Gets total number of full bytes written to file so far.
     * @return uint64_t Total bytes written.
     */
    [[nodiscard]] uint64_t getBytesWritten() const;

    /**
     * @brief Gets total number of individual bits written so far (including buffered bits).
     * @return uint64_t Total bits written.
     */
    [[nodiscard]] uint64_t getBitsWritten() const;

private:
    std::ofstream m_stream;
    uint8_t m_buffer{0};          ///< 8-bit accumulator byte buffer
    uint8_t m_bitCount{0};        ///< Number of bits currently stored in accumulator (0 to 7)
    uint64_t m_bytesWritten{0};   ///< Total count of complete bytes flushed to disk
    uint64_t m_totalBitsWritten{0};///< Total counter of individual bits processed
};

} // namespace zipx::utilities
