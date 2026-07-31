#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace zipx::utilities {

/**
 * @brief Pure C++20 implementation of the SHA-256 cryptographic hash function.
 *
 * Conforms to NIST FIPS 180-4.  No third-party libraries are required.
 *
 * Usage
 * -----
 *   SHA256 hasher;
 *   hasher.update(dataSpan);      // feed data in one or more chunks
 *   auto digest = hasher.digest(); // 32-byte raw digest
 *   auto hex    = hasher.hexDigest(); // 64-char lowercase hex string
 *
 *   // Or use the one-shot helpers:
 *   std::string hex = SHA256::hash(dataSpan);
 *   std::string hex = SHA256::hashString("hello");
 *
 * Algorithm Overview
 * ------------------
 * 1. Initialise eight 32-bit working variables (H0–H7) from the first 32 bits
 *    of the fractional parts of the square roots of the first 8 primes.
 * 2. Process the message in 512-bit (64-byte) blocks:
 *    a. Expand the 16 message words into a 64-word schedule.
 *    b. Run 64 rounds of mixing using the schedule and 64 round constants K[].
 * 3. Append the compressed values to the running hash.
 * 4. After all input is processed, apply PKCS-style padding and encode the
 *    original message bit-length in the final block.
 */
class SHA256 {
public:
    /// Size of a SHA-256 digest in bytes.
    static constexpr size_t DIGEST_SIZE = 32;

    /// Raw digest type: 32 bytes.
    using Digest = std::array<uint8_t, DIGEST_SIZE>;

    SHA256();
    ~SHA256() = default;

    // Allow copy (state can be snapshotted)
    SHA256(const SHA256&) = default;
    SHA256& operator=(const SHA256&) = default;

    /**
     * @brief Feeds a chunk of bytes into the running hash state.
     *
     * May be called multiple times to hash a large input incrementally
     * without loading it all into memory at once.
     *
     * @param data View over contiguous bytes to process.
     */
    void update(std::span<const uint8_t> data);

    /**
     * @brief Convenience overload accepting a string view.
     * @param text String view over the bytes to process.
     */
    void update(std::string_view text);

    /**
     * @brief Finalises the hash and returns the 32-byte raw digest.
     *
     * Applies FIPS 180-4 padding (0x80 byte + zero bytes + 64-bit big-endian
     * bit length) to the final block(s), then returns the concatenated H values.
     *
     * Calling digest() does NOT mutate internal state — the SHA256 object can
     * still accept more update() calls afterwards (for computing a running hash).
     *
     * @return Digest 32-byte array containing the raw SHA-256 hash.
     */
    [[nodiscard]] Digest digest() const;

    /**
     * @brief Finalises the hash and returns a 64-character lowercase hex string.
     * @return std::string Hex-encoded SHA-256 digest.
     */
    [[nodiscard]] std::string hexDigest() const;

    /**
     * @brief Resets the hasher to its initial state so it can be reused.
     */
    void reset();

    // ------------------------------------------------------------------
    // One-shot static convenience helpers
    // ------------------------------------------------------------------

    /**
     * @brief Computes SHA-256 of a raw byte span in one call.
     * @param data Input bytes.
     * @return 64-character lowercase hex string.
     */
    [[nodiscard]] static std::string hash(std::span<const uint8_t> data);

    /**
     * @brief Computes SHA-256 of a string view in one call.
     * @param text Input text.
     * @return 64-character lowercase hex string.
     */
    [[nodiscard]] static std::string hashString(std::string_view text);

    /**
     * @brief Converts a raw 32-byte digest to a 64-char hex string.
     * @param digest Raw digest bytes.
     * @return Hex string.
     */
    [[nodiscard]] static std::string toHex(const Digest& digest);

private:
    // ------------------------------------------------------------------
    // Internal helpers
    // ------------------------------------------------------------------

    /**
     * @brief Processes exactly one 64-byte (512-bit) message block.
     * @param block Pointer to 64 bytes of message data.
     */
    void processBlock(const uint8_t* block);

    // FIPS 180-4 §4.1.2: SHA-256 functions
    static constexpr uint32_t Ch (uint32_t e, uint32_t f, uint32_t g) {
        return (e & f) ^ (~e & g);
    }
    static constexpr uint32_t Maj(uint32_t a, uint32_t b, uint32_t c) {
        return (a & b) ^ (a & c) ^ (b & c);
    }
    static constexpr uint32_t rotr(uint32_t x, uint32_t n) {
        return (x >> n) | (x << (32 - n));
    }
    static constexpr uint32_t Sigma0(uint32_t x) {
        return rotr(x, 2)  ^ rotr(x, 13) ^ rotr(x, 22);
    }
    static constexpr uint32_t Sigma1(uint32_t x) {
        return rotr(x, 6)  ^ rotr(x, 11) ^ rotr(x, 25);
    }
    static constexpr uint32_t sigma0(uint32_t x) {
        return rotr(x, 7)  ^ rotr(x, 18) ^ (x >> 3);
    }
    static constexpr uint32_t sigma1(uint32_t x) {
        return rotr(x, 17) ^ rotr(x, 19) ^ (x >> 10);
    }

    // ------------------------------------------------------------------
    // State
    // ------------------------------------------------------------------

    /// Running hash state H0–H7 (FIPS 180-4 §5.3.3 initial values).
    std::array<uint32_t, 8> m_state{};

    /// Partial block buffer (up to 63 pending bytes).
    std::array<uint8_t, 64> m_blockBuf{};

    /// Number of bytes currently buffered in m_blockBuf.
    size_t m_bufLen{0};

    /// Total number of bytes fed via update() calls.
    uint64_t m_totalBytes{0};

    // ------------------------------------------------------------------
    // FIPS 180-4 §4.2.2 — 64 round constants (first 32 bits of the
    // fractional parts of the cube roots of the first 64 prime numbers).
    // ------------------------------------------------------------------
    static constexpr std::array<uint32_t, 64> K = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5,
        0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
        0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3,
        0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
        0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc,
        0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
        0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7,
        0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
        0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
        0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
        0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3,
        0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5,
        0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
        0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
    };

    /// FIPS 180-4 §5.3.3 — Initial hash values (H0–H7).
    static constexpr std::array<uint32_t, 8> INITIAL_STATE = {
        0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
        0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
    };
};

} // namespace zipx::utilities
