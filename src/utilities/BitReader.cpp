#include "zipx/utilities/BitReader.h"
#include <stdexcept>

namespace zipx::utilities {

// ---------------------------------------------------------------------------
// Construction / Destruction
// ---------------------------------------------------------------------------

BitReader::BitReader(const std::filesystem::path& inputPath) {
    open(inputPath);
}

BitReader::~BitReader() {
    close();
}

// ---------------------------------------------------------------------------
// Stream Management
// ---------------------------------------------------------------------------

/**
 * Opens the binary file and resets all buffer state.
 *
 * `m_bitCount` is intentionally set to 0 here — it means "the buffer is empty
 * and the next readBit() call must fetch a fresh byte before serving any bit".
 */
bool BitReader::open(const std::filesystem::path& inputPath) {
    if (m_stream.is_open()) {
        close();
    }

    m_stream.open(inputPath, std::ios::binary);

    // Reset all state so this object can be safely re-used
    m_buffer        = 0;
    m_bitCount      = 0;
    m_bytesRead     = 0;
    m_totalBitsRead = 0;

    return m_stream.is_open();
}

void BitReader::close() {
    if (m_stream.is_open()) {
        m_stream.close();
    }
    // Reset buffer to avoid leaking stale bits if the object is reused
    m_buffer   = 0;
    m_bitCount = 0;
}

// ---------------------------------------------------------------------------
// Low-Level I/O Primitive
// ---------------------------------------------------------------------------

/**
 * BUFFERING MECHANISM — the sole place where the file stream is read:
 *
 * Each call to fetchNextByte() issues one m_stream.get() which fetches a
 * single 8-bit byte from the OS page cache / disk.  The byte is stored in
 * m_buffer and m_bitCount is set to 8, signalling that all 8 bits are fresh
 * and available for consumption.
 *
 * This amortises I/O cost: subsequent readBit() calls just shift and mask
 * m_buffer without touching the file system until all 8 bits are consumed.
 *
 *   Cost per bit:  O(1) amortised  (one syscall per 8 bits)
 *   Memory usage:  O(1)            (single byte buffer)
 */
bool BitReader::fetchNextByte() {
    char ch;
    if (!m_stream.get(ch)) {
        // EOF or stream error — leave m_bitCount at 0 so eof() returns true
        return false;
    }
    m_buffer = static_cast<uint8_t>(ch);
    m_bitCount = 8;
    ++m_bytesRead;
    return true;
}

// ---------------------------------------------------------------------------
// Bit-Level Reading
// ---------------------------------------------------------------------------

/**
 * HOW BITS ARE READ BACK (MSB-FIRST):
 *
 * BitWriter packed bits from MSB down to LSB.  BitReader mirrors this exactly:
 * the first bit served from any byte is always the MSB (bit index 7).
 *
 * After loading a byte (m_bitCount = 8):
 *   - 1st readBit(): m_bitCount → 7, returns bit at index 7  (MSB)
 *   - 2nd readBit(): m_bitCount → 6, returns bit at index 6
 *   - …
 *   - 8th readBit(): m_bitCount → 0, returns bit at index 0  (LSB)
 *
 * Extraction formula:
 *   outBit = (m_buffer >> (m_bitCount - 1)) & 1
 *
 * Once m_bitCount reaches 0, fetchNextByte() is called on the next invocation.
 *
 * EOF HANDLING:
 * If fetchNextByte() fails (stream EOF or error), readBit() returns false without
 * modifying outBit.  Callers must check the return value and stop consuming bits.
 * This prevents reading zero-padded flush bits from the last byte as meaningful data;
 * the Decompressor is responsible for stopping at the correct original character count.
 */
bool BitReader::readBit(bool& outBit) {
    if (!m_stream.is_open()) {
        throw std::runtime_error("BitReader: readBit() called on a closed stream.");
    }

    // Buffer is drained — fetch a fresh byte from the file
    if (m_bitCount == 0) {
        if (!fetchNextByte()) {
            return false;   // EOF or I/O error
        }
    }

    // Decrement BEFORE extracting so the formula (m_bitCount - 1) becomes
    // the current bit index (0-based, MSB = 7 on first access).
    --m_bitCount;
    outBit = static_cast<bool>((m_buffer >> m_bitCount) & 1);
    ++m_totalBitsRead;

    return true;
}

/**
 * Reads `numBits` consecutive bits and reconstructs them as a big-endian integer.
 *
 * The first bit read occupies the most significant position in `outValue`:
 *   bit₀ (first)  → position (numBits - 1)
 *   bit₁          → position (numBits - 2)
 *   …
 *   bitₙ (last)   → position 0
 *
 * This mirrors writeBits() in BitWriter which wrote from MSB to LSB.
 *
 * EOF HANDLING:
 * If the stream ends before all `numBits` are read, the function stops early and
 * returns the count of bits actually read.  `outValue` contains a partially
 * assembled result; callers should compare the return value to `numBits`.
 */
size_t BitReader::readBits(uint64_t& outValue, size_t numBits) {
    outValue = 0;
    size_t bitsRead = 0;

    for (size_t i = 0; i < numBits; ++i) {
        bool bit = false;
        if (!readBit(bit)) {
            break;  // EOF — return however many bits were collected
        }
        // Shift accumulated value left and place the new bit in the LSB
        outValue = (outValue << 1) | (bit ? 1ULL : 0ULL);
        ++bitsRead;
    }

    return bitsRead;
}

/**
 * Reads a single raw byte without going through the bit-level buffer.
 *
 * Requires that the reader is currently byte-aligned (m_bitCount == 0),
 * i.e. no partial byte is pending.  This fast path is useful when
 * reading fixed-width header fields (magic bytes, size fields) where
 * individual bit access is unnecessary.
 *
 * If the reader is not byte-aligned, a std::runtime_error is thrown to
 * catch misuse during development.
 */
bool BitReader::readByte(uint8_t& outByte) {
    if (!m_stream.is_open()) {
        throw std::runtime_error("BitReader: readByte() called on a closed stream.");
    }

    if (m_bitCount != 0 && m_bitCount != 8) {
        throw std::runtime_error(
            "BitReader: readByte() called on a non-byte-aligned stream "
            "(" + std::to_string(m_bitCount) + " bits remain in buffer).");
    }

    // If a fully buffered byte is sitting in m_buffer, serve it directly
    if (m_bitCount == 8) {
        outByte = m_buffer;
        m_bitCount = 0;
        ++m_totalBitsRead; // account for the 8 bits
        m_totalBitsRead += 7; // total 8
        return true;
    }

    // Buffer is empty — go straight to the stream
    if (!fetchNextByte()) {
        return false;
    }
    outByte    = m_buffer;
    m_bitCount = 0;        // mark the buffered byte as fully consumed
    m_totalBitsRead += 8;
    return true;
}

// ---------------------------------------------------------------------------
// Status Queries
// ---------------------------------------------------------------------------

bool BitReader::isOpen() const {
    return m_stream.is_open();
}

/**
 * EOF DETECTION:
 *
 * The reader is considered at logical EOF only when BOTH conditions hold:
 *   1. The underlying file stream has signalled EOF (m_stream.eof() == true).
 *   2. The internal byte buffer is fully drained (m_bitCount == 0).
 *
 * This two-part check is essential: after reading the last byte from the stream
 * the EOF flag is set, but m_bitCount may still be 1–7, meaning there are valid
 * bits left in m_buffer that have not yet been returned to the caller.  Returning
 * true from eof() at that point would silently drop those bits.
 */
bool BitReader::eof() const {
    return m_stream.eof() && m_bitCount == 0;
}

uint64_t BitReader::getBytesRead() const {
    return m_bytesRead;
}

uint64_t BitReader::getBitsRead() const {
    return m_totalBitsRead;
}

} // namespace zipx::utilities
