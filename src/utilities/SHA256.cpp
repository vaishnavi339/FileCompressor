#include "zipx/utilities/SHA256.h"
#include <cstring>
#include <iomanip>
#include <sstream>

namespace zipx::utilities {

// ---------------------------------------------------------------------------
// Construction / Reset
// ---------------------------------------------------------------------------

SHA256::SHA256() {
    reset();
}

/**
 * Restores the eight initial hash words defined in FIPS 180-4 §5.3.3 and
 * clears all bookkeeping counters.  The round-constant array K[] and the
 * initial state array are constexpr class members, so reset is O(1).
 */
void SHA256::reset() {
    m_state    = INITIAL_STATE;
    m_bufLen   = 0;
    m_totalBytes = 0;
    m_blockBuf.fill(0);
}

// ---------------------------------------------------------------------------
// Incremental Feed
// ---------------------------------------------------------------------------

/**
 * Buffers incoming bytes into m_blockBuf.  As soon as a full 64-byte block
 * is available it is immediately compressed via processBlock() so that
 * arbitrarily large files can be hashed without holding the entire file in
 * memory.
 *
 * Design invariant maintained after every update() call:
 *   0 <= m_bufLen < 64
 */
void SHA256::update(std::span<const uint8_t> data) {
    const uint8_t* src   = data.data();
    size_t         remaining = data.size();
    m_totalBytes += remaining;

    // If we have a partial block already buffered, try to complete it first
    if (m_bufLen > 0) {
        size_t needed = 64 - m_bufLen;
        size_t take   = std::min(needed, remaining);
        std::memcpy(m_blockBuf.data() + m_bufLen, src, take);
        m_bufLen  += take;
        src       += take;
        remaining -= take;

        if (m_bufLen == 64) {
            processBlock(m_blockBuf.data());
            m_bufLen = 0;
        }
    }

    // Process all complete 64-byte blocks directly from the source buffer
    while (remaining >= 64) {
        processBlock(src);
        src       += 64;
        remaining -= 64;
    }

    // Buffer any leftover bytes for the next update() or digest() call
    if (remaining > 0) {
        std::memcpy(m_blockBuf.data(), src, remaining);
        m_bufLen = remaining;
    }
}

void SHA256::update(std::string_view text) {
    update(std::span<const uint8_t>(
        reinterpret_cast<const uint8_t*>(text.data()), text.size()));
}

// ---------------------------------------------------------------------------
// Block Compression
// ---------------------------------------------------------------------------

/**
 * Compresses one 512-bit message block into the running hash state.
 *
 * STEP A — Message Schedule Expansion (FIPS 180-4 §6.2.2, step 1):
 *   The 16 big-endian 32-bit words parsed from the 64-byte block are
 *   expanded into a 64-word schedule W[] using:
 *     W[t] = sigma1(W[t-2]) + W[t-7] + sigma0(W[t-15]) + W[t-16]   for t = 16..63
 *
 * STEP B — Working Variable Initialisation (step 2):
 *   a..h are loaded from the current hash state H0..H7.
 *
 * STEP C — 64 Rounds of Compression (step 3):
 *   Each round mixes a..h using T1 (Ch + Sigma1 + W[t] + K[t]) and
 *   T2 (Maj + Sigma0), matching FIPS 180-4 exactly.
 *
 * STEP D — Add Compressed Values Back to State (step 4):
 *   H0..H7 += a..h (mod 2³²).
 */
void SHA256::processBlock(const uint8_t* block) {
    // Expand 64 bytes → 16 big-endian 32-bit words
    uint32_t W[64];
    for (int i = 0; i < 16; ++i) {
        W[i] = (static_cast<uint32_t>(block[i * 4 + 0]) << 24)
             | (static_cast<uint32_t>(block[i * 4 + 1]) << 16)
             | (static_cast<uint32_t>(block[i * 4 + 2]) <<  8)
             | (static_cast<uint32_t>(block[i * 4 + 3])      );
    }

    // Extend the first 16 words into the remaining 48 words of the schedule
    for (int t = 16; t < 64; ++t) {
        W[t] = sigma1(W[t - 2]) + W[t - 7] + sigma0(W[t - 15]) + W[t - 16];
    }

    // Initialise working variables from current hash state
    uint32_t a = m_state[0], b = m_state[1], c = m_state[2], d = m_state[3];
    uint32_t e = m_state[4], f = m_state[5], g = m_state[6], h = m_state[7];

    // 64 rounds
    for (int t = 0; t < 64; ++t) {
        uint32_t T1 = h + Sigma1(e) + Ch(e, f, g)  + K[t] + W[t];
        uint32_t T2 =     Sigma0(a) + Maj(a, b, c);
        h = g;
        g = f;
        f = e;
        e = d + T1;
        d = c;
        c = b;
        b = a;
        a = T1 + T2;
    }

    // Add compressed chunk to current hash state (mod 2³²)
    m_state[0] += a;  m_state[1] += b;  m_state[2] += c;  m_state[3] += d;
    m_state[4] += e;  m_state[5] += f;  m_state[6] += g;  m_state[7] += h;
}

// ---------------------------------------------------------------------------
// Finalisation
// ---------------------------------------------------------------------------

/**
 * Produces the final 32-byte digest WITHOUT permanently mutating internal
 * state, allowing the SHA256 object to be continued with more update() calls.
 *
 * PADDING (FIPS 180-4 §5.1.1):
 *   1. Append byte 0x80 (the '1' bit followed by seven '0' bits).
 *   2. Append 0x00 bytes until the message length ≡ 56 (mod 64).
 *      (If ≥ 56 bytes already in the final partial block, an extra 64-byte
 *      padding block is added first.)
 *   3. Append the original message length in bits as a 64-bit big-endian integer.
 *
 * The copy-then-finalise pattern guarantees snapshot safety.
 */
SHA256::Digest SHA256::digest() const {
    // Work on a copy so this object's state is preserved
    SHA256 snapshot = *this;

    // Build the padding block(s) in a local buffer
    uint8_t padBuf[128] = {};
    size_t  padLen       = 0;

    // Step 1: 0x80 terminator
    padBuf[padLen++] = 0x80;

    // Step 2: zero bytes until length ≡ 56 (mod 64)
    size_t currentLen = (snapshot.m_bufLen + 1) % 64; // +1 for the 0x80 byte
    size_t zeroBytes  = (currentLen <= 56) ? (56 - currentLen) : (120 - currentLen);
    padLen += zeroBytes; // padBuf is already zeroed

    // Step 3: 64-bit big-endian bit length
    uint64_t bitLen = snapshot.m_totalBytes * 8;
    for (int i = 7; i >= 0; --i) {
        padBuf[padLen++] = static_cast<uint8_t>(bitLen >> (i * 8));
    }

    // Feed the padding through update()
    snapshot.update(std::span<const uint8_t>(padBuf, padLen));

    // Serialise H0–H7 as big-endian bytes
    Digest out{};
    for (int i = 0; i < 8; ++i) {
        out[i * 4 + 0] = static_cast<uint8_t>(snapshot.m_state[i] >> 24);
        out[i * 4 + 1] = static_cast<uint8_t>(snapshot.m_state[i] >> 16);
        out[i * 4 + 2] = static_cast<uint8_t>(snapshot.m_state[i] >>  8);
        out[i * 4 + 3] = static_cast<uint8_t>(snapshot.m_state[i]      );
    }
    return out;
}

std::string SHA256::hexDigest() const {
    return toHex(digest());
}

// ---------------------------------------------------------------------------
// Static Helpers
// ---------------------------------------------------------------------------

std::string SHA256::hash(std::span<const uint8_t> data) {
    SHA256 h;
    h.update(data);
    return h.hexDigest();
}

std::string SHA256::hashString(std::string_view text) {
    SHA256 h;
    h.update(text);
    return h.hexDigest();
}

std::string SHA256::toHex(const Digest& d) {
    std::ostringstream ss;
    ss << std::hex << std::setfill('0');
    for (uint8_t byte : d) {
        ss << std::setw(2) << static_cast<unsigned>(byte);
    }
    return ss.str();
}

} // namespace zipx::utilities
