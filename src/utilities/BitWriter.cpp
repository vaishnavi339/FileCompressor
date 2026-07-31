#include "zipx/utilities/BitWriter.h"
#include <stdexcept>

namespace zipx::utilities {

BitWriter::BitWriter(const std::filesystem::path& outputPath) {
    open(outputPath);
}

BitWriter::~BitWriter() {
    close();
}

bool BitWriter::open(const std::filesystem::path& outputPath) {
    if (m_stream.is_open()) {
        close();
    }

    m_stream.open(outputPath, std::ios::binary | std::ios::trunc);
    m_buffer = 0;
    m_bitCount = 0;
    m_bytesWritten = 0;
    m_totalBitsWritten = 0;

    return m_stream.is_open();
}

/**
 * BIT PACKING MECHANISM:
 * 
 * An 8-bit accumulator byte `m_buffer` stores bits as they arrive.
 * Bits are written Most-Significant-Bit (MSB) first:
 * - 1st bit (m_bitCount = 0) -> Placed at bit index 7: (bit << 7)
 * - 2nd bit (m_bitCount = 1) -> Placed at bit index 6: (bit << 6)
 * - ...
 * - 8th bit (m_bitCount = 7) -> Placed at bit index 0: (bit << 0)
 * 
 * Once 8 bits are buffered (m_bitCount == 8), m_buffer is flushed to disk via m_stream.put(),
 * m_buffer is reset to 0, and m_bitCount is reset to 0.
 */
void BitWriter::writeBit(bool bit) {
    if (!m_stream.is_open()) {
        throw std::runtime_error("BitWriter error: Attempted to write to uninitialized or closed stream.");
    }

    // Shift bit into appropriate MSB-aligned position
    if (bit) {
        m_buffer |= (1 << (7 - m_bitCount));
    }

    ++m_bitCount;
    ++m_totalBitsWritten;

    // When byte is fully packed with 8 bits, flush byte to output file
    if (m_bitCount == 8) {
        m_stream.put(static_cast<char>(m_buffer));
        ++m_bytesWritten;
        m_buffer = 0;
        m_bitCount = 0;
    }
}

/**
 * Writes multiple bits from a uint64_t value.
 * Bits are extracted from the most significant requested bit position down to LSB.
 */
void BitWriter::writeBits(uint64_t value, size_t numBits) {
    if (numBits == 0 || numBits > 64) {
        return;
    }

    for (size_t i = 0; i < numBits; ++i) {
        // Extract bit at index (numBits - 1 - i)
        bool bit = (value >> (numBits - 1 - i)) & 1;
        writeBit(bit);
    }
}

/**
 * Writes a string sequence of binary character digits ('0' and '1').
 */
void BitWriter::writeBitString(std::string_view bitString) {
    for (char ch : bitString) {
        if (ch == '1') {
            writeBit(true);
        } else if (ch == '0') {
            writeBit(false);
        }
    }
}

/**
 * FLUSHING & ZERO-PADDING MECHANISM:
 * 
 * If m_bitCount > 0 when flush() is invoked:
 * The bits already inserted into m_buffer occupy positions 7 down to (8 - m_bitCount).
 * The remaining lower bits (from (7 - m_bitCount) down to 0) are naturally 0 because m_buffer
 * was initialized to 0 and only bit 1 flags were OR'd into higher bit positions.
 * 
 * Thus, writing m_buffer to disk automatically pads the trailing unwritten bits with 0s,
 * completing the final byte without wasting storage or corrupting existing bit alignments.
 */
void BitWriter::flush() {
    if (m_bitCount > 0 && m_stream.is_open()) {
        m_stream.put(static_cast<char>(m_buffer));
        m_stream.flush();
        ++m_bytesWritten;
        m_buffer = 0;
        m_bitCount = 0;
    }
}

void BitWriter::close() {
    if (m_stream.is_open()) {
        flush();
        m_stream.close();
    }
}

bool BitWriter::isOpen() const {
    return m_stream.is_open();
}

uint64_t BitWriter::getBytesWritten() const {
    return m_bytesWritten;
}

uint64_t BitWriter::getBitsWritten() const {
    return m_totalBitsWritten;
}

} // namespace zipx::utilities
