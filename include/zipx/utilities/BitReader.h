#pragma once

#include <cstdint>
#include <cstddef>
#include <fstream>
#include <filesystem>

namespace zipx::utilities {

/**
 * @brief Efficient bit-level reader for unpacking compressed binary archives.
 * 
 * Reads binary files one byte at a time into an internal 8-bit buffer, then
 * dispenses individual bits MSB-first. Mirrors the exact packing order used by
 * BitWriter so that every bit encoded during compression is retrieved in the
 * correct sequence during decompression.
 *
 * Buffering Strategy
 * ==================
 * Rather than issuing a system-call for every bit, the reader fetches a full
 * byte from the stream in one call and stores it in `m_buffer`.  `m_bitCount`
 * tracks how many of the 8 bits in that byte have NOT yet been consumed.  The
 * next bit to be returned is always the one at index (m_bitCount - 1), i.e.
 * the highest unread position, preserving MSB-first ordering.
 *
 *   m_buffer (after loading byte 0b10110100, m_bitCount = 8):
 *   ┌───────┬───────┬───────┬───────┬───────┬───────┬───────┬───────┐
 *   │ Bit 7 │ Bit 6 │ Bit 5 │ Bit 4 │ Bit 3 │ Bit 2 │ Bit 1 │ Bit 0 │
 *   │   1   │   0   │   1   │   1   │   0   │   1   │   0   │   0   │
 *   └───────┴───────┴───────┴───────┴───────┴───────┴───────┴───────┘
 *      ▲ first bit returned (m_bitCount = 8 → index 7)
 */
class BitReader {
public:
    /**
     * @brief Default constructor. Call open() before reading.
     */
    BitReader() = default;

    /**
     * @brief Constructs a BitReader and immediately opens the given binary file.
     * @param inputPath Path to the ZipX compressed binary file.
     */
    explicit BitReader(const std::filesystem::path& inputPath);

    /**
     * @brief Destructor. Closes the underlying file stream if still open.
     */
    ~BitReader();

    // Non-copyable (unique stream ownership), moveable
    BitReader(const BitReader&) = delete;
    BitReader& operator=(const BitReader&) = delete;
    BitReader(BitReader&&) noexcept = default;
    BitReader& operator=(BitReader&&) noexcept = default;

    /**
     * @brief Opens a binary file for bit-level reading.
     *
     * Resets all internal buffer state so the object can be reused without
     * leaking bits from a previous session.
     *
     * @param inputPath Path to the input binary file.
     * @return true  if the file was opened successfully.
     * @return false if the path is invalid or the file cannot be accessed.
     */
    bool open(const std::filesystem::path& inputPath);

    /**
     * @brief Reads a single bit from the stream (MSB-first).
     *
     * When the internal buffer is exhausted (m_bitCount == 0), a fresh byte is
     * fetched from the file stream and m_bitCount is reset to 8.  The MSB of
     * the newly loaded byte is returned first.
     *
     * @param outBit Set to true if the next bit is 1, false if it is 0.
     * @return true  if a bit was successfully read.
     * @return false if the end-of-file has been reached or a read error occurred.
     */
    bool readBit(bool& outBit);

    /**
     * @brief Reads up to `numBits` bits and assembles them into a single integer.
     *
     * Bits are accumulated MSB-first: the first bit read occupies the highest
     * requested bit position in `outValue`.
     *
     * @param outValue  Receives the reconstructed integer value (cleared to 0 first).
     * @param numBits   Number of bits to read (1 – 64).
     * @return          Actual number of bits read (may be less than numBits at EOF).
     */
    size_t readBits(uint64_t& outValue, size_t numBits);

    /**
     * @brief Reads a single raw byte from the buffer-aligned stream.
     *
     * Requires that the bit position is currently byte-aligned (m_bitCount == 0
     * or m_bitCount == 8).  Useful for reading fixed-width header fields quickly.
     *
     * @param outByte Receives the raw byte value.
     * @return true  if a byte was read successfully.
     * @return false on EOF or a stream error.
     */
    bool readByte(uint8_t& outByte);

    /**
     * @brief Closes the underlying file stream and resets internal state.
     */
    void close();

    /**
     * @brief Checks whether the file stream is currently open and healthy.
     * @return true if open, false otherwise.
     */
    [[nodiscard]] bool isOpen() const;

    /**
     * @brief Checks whether all bits in the file have been consumed.
     *
     * Returns true only when both the stream has hit EOF AND the internal buffer
     * has been fully drained (m_bitCount == 0), so no partially-consumed byte is
     * silently ignored.
     *
     * @return true if the reader is at the logical end of the bit-stream.
     */
    [[nodiscard]] bool eof() const;

    /**
     * @brief Returns the total number of complete bytes loaded from the file so far.
     * @return uint64_t Byte fetch count.
     */
    [[nodiscard]] uint64_t getBytesRead() const;

    /**
     * @brief Returns the total number of individual bits dispensed to callers.
     * @return uint64_t Bit consumption count.
     */
    [[nodiscard]] uint64_t getBitsRead() const;

private:
    std::ifstream m_stream;                ///< Underlying binary file input stream
    uint8_t       m_buffer{0};            ///< 8-bit byte buffer fetched from stream
    uint8_t       m_bitCount{0};          ///< Remaining unread bits in m_buffer (0–8)
    uint64_t      m_bytesRead{0};         ///< Total bytes fetched from file stream
    uint64_t      m_totalBitsRead{0};     ///< Total bits dispensed to callers

    /**
     * @brief Fetches the next byte from the underlying stream into m_buffer.
     *
     * This is the single point where actual I/O occurs.  All higher-level read
     * methods ultimately delegate here when the buffer is empty.
     *
     * @return true  if a byte was successfully loaded.
     * @return false on EOF or stream error.
     */
    bool fetchNextByte();
};

} // namespace zipx::utilities
