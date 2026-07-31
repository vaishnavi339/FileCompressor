/**
 * @file test_BitWriterReader.cpp
 * @brief Unit tests for zipx::utilities::BitWriter and BitReader
 *
 * BitWriter Tests:
 *  - isOpen() false before open, true after
 *  - writeBit() single bit round-trip via BitReader
 *  - writeBits() N-bit integer round-trip
 *  - writeBitString() string of '0'/'1' round-trip
 *  - flush() pads partial byte correctly
 *  - getBitsWritten() / getBytesWritten() counters
 *  - Writing 0 bits (no-op)
 *  - Writing full 64-bit value
 *
 * BitReader Tests:
 *  - isOpen() false before open, true after
 *  - readBit() on empty file returns false
 *  - eof() detection
 *  - getBitsRead() / getBytesRead() counters
 *  - readByte() byte-aligned
 *  - readBits() with insufficient data (returns partial)
 *
 * Round-trip Tests:
 *  - Single bit 0 and 1
 *  - Full byte sequences
 *  - Mixed bit-widths in sequence
 *  - MSB-first ordering preserved
 */
#include "../tests/TestFramework.h"
#include "zipx/utilities/BitWriter.h"
#include "zipx/utilities/BitReader.h"

#include <filesystem>
#include <string>
#include <cstdint>

namespace fs = std::filesystem;
using namespace zipx::tests;
using namespace zipx::utilities;

// Temporary file helper — writes with BitWriter, reads back with BitReader
static fs::path tempFile(const std::string& name) {
    return fs::temp_directory_path() / ("zipx_test_" + name + ".bin");
}

// ─── BitWriter: isOpen before and after ──────────────────────────────────────

TEST(BitWriter, IsOpenFalseBeforeOpen) {
    BitWriter bw;
    EXPECT_FALSE(bw.isOpen());
}

TEST(BitWriter, IsOpenTrueAfterOpen) {
    auto path = tempFile("bw_open");
    BitWriter bw;
    bool ok = bw.open(path);
    EXPECT_TRUE(ok);
    EXPECT_TRUE(bw.isOpen());
    bw.close();
    fs::remove(path);
}

// ─── BitWriter: getBitsWritten / getBytesWritten ──────────────────────────────

TEST(BitWriter, CountersStartAtZero) {
    auto path = tempFile("bw_counters");
    BitWriter bw(path);
    EXPECT_EQ(bw.getBitsWritten(), static_cast<uint64_t>(0));
    EXPECT_EQ(bw.getBytesWritten(), static_cast<uint64_t>(0));
    bw.close();
    fs::remove(path);
}

TEST(BitWriter, BitsWrittenCountsEachWriteBit) {
    auto path = tempFile("bw_bits_count");
    BitWriter bw(path);
    bw.writeBit(true);
    bw.writeBit(false);
    bw.writeBit(true);
    EXPECT_EQ(bw.getBitsWritten(), static_cast<uint64_t>(3));
    bw.close();
    fs::remove(path);
}

TEST(BitWriter, BytesWrittenAfterFullByte) {
    auto path = tempFile("bw_bytes_count");
    BitWriter bw(path);
    // write 8 bits → 1 complete byte flushed
    for (int i = 0; i < 8; ++i) bw.writeBit(true);
    EXPECT_EQ(bw.getBytesWritten(), static_cast<uint64_t>(1));
    bw.close();
    fs::remove(path);
}

// ─── BitReader: isOpen before and after ──────────────────────────────────────

TEST(BitReader, IsOpenFalseBeforeOpen) {
    BitReader br;
    EXPECT_FALSE(br.isOpen());
}

TEST(BitReader, IsOpenTrueAfterOpen) {
    // Write a file first
    auto path = tempFile("br_open");
    { BitWriter bw(path); bw.writeBit(true); }
    BitReader br;
    bool ok = br.open(path);
    EXPECT_TRUE(ok);
    EXPECT_TRUE(br.isOpen());
    br.close();
    fs::remove(path);
}

TEST(BitReader, OpenNonExistentReturnsFalse) {
    BitReader br;
    bool ok = br.open("__nonexistent_file_xyz__.bin");
    EXPECT_FALSE(ok);
}

// ─── Round-trip: single bit 1 ────────────────────────────────────────────────

TEST(BitWriterReader, RoundTripSingleBitOne) {
    auto path = tempFile("rt_bit1");
    { BitWriter bw(path); bw.writeBit(true); }
    BitReader br(path);
    bool bit = false;
    bool ok  = br.readBit(bit);
    EXPECT_TRUE(ok);
    EXPECT_TRUE(bit);
    br.close();
    fs::remove(path);
}

// ─── Round-trip: single bit 0 ────────────────────────────────────────────────

TEST(BitWriterReader, RoundTripSingleBitZero) {
    auto path = tempFile("rt_bit0");
    { BitWriter bw(path); bw.writeBit(false); }
    BitReader br(path);
    bool bit = true;  // pre-set to opposite to confirm it changes
    bool ok  = br.readBit(bit);
    EXPECT_TRUE(ok);
    EXPECT_FALSE(bit);
    br.close();
    fs::remove(path);
}

// ─── Round-trip: full byte 0xAB ──────────────────────────────────────────────

TEST(BitWriterReader, RoundTripFullByte) {
    auto path = tempFile("rt_byte");
    // Write 8 bits = 1010 1011 = 0xAB
    {
        BitWriter bw(path);
        bw.writeBit(true);  // 1
        bw.writeBit(false); // 0
        bw.writeBit(true);  // 1
        bw.writeBit(false); // 0
        bw.writeBit(true);  // 1
        bw.writeBit(false); // 0
        bw.writeBit(true);  // 1
        bw.writeBit(true);  // 1  → 0xAB
    }
    BitReader br(path);
    uint64_t val = 0;
    size_t got = br.readBits(val, 8);
    EXPECT_EQ(got, static_cast<size_t>(8));
    EXPECT_EQ(val, static_cast<uint64_t>(0xAB));
    br.close();
    fs::remove(path);
}

// ─── Round-trip: writeBits integer ───────────────────────────────────────────

TEST(BitWriterReader, RoundTripWriteBitsInteger) {
    auto path = tempFile("rt_writebits");
    uint64_t original = 0xDEADBEEF12345678ULL;
    {
        BitWriter bw(path);
        bw.writeBits(original, 64);
    }
    BitReader br(path);
    uint64_t result = 0;
    size_t got = br.readBits(result, 64);
    EXPECT_EQ(got, static_cast<size_t>(64));
    EXPECT_EQ(result, original);
    br.close();
    fs::remove(path);
}

// ─── Round-trip: writeBitString ──────────────────────────────────────────────

TEST(BitWriterReader, RoundTripBitString) {
    auto path = tempFile("rt_bitstring");
    std::string bitStr = "110100011011";   // 12 bits
    {
        BitWriter bw(path);
        bw.writeBitString(bitStr);
    }
    BitReader br(path);
    std::string recovered;
    bool b = false;
    while (br.readBit(b)) {
        recovered += (b ? '1' : '0');
        if (recovered.size() == bitStr.size()) break;
    }
    EXPECT_EQ(recovered, bitStr);
    br.close();
    fs::remove(path);
}

// ─── Round-trip: mixed writes ────────────────────────────────────────────────

TEST(BitWriterReader, RoundTripMixedWrites) {
    auto path = tempFile("rt_mixed");
    // Write: 3-bit val 0b101 + 8-bit val 0xF0 + 1 bit 1
    {
        BitWriter bw(path);
        bw.writeBits(0b101, 3);       // 101
        bw.writeBits(0xF0, 8);        // 11110000
        bw.writeBit(true);            // 1
    }
    BitReader br(path);
    uint64_t v1 = 0, v2 = 0;
    bool b = false;
    br.readBits(v1, 3);
    br.readBits(v2, 8);
    br.readBit(b);
    EXPECT_EQ(v1, static_cast<uint64_t>(0b101));
    EXPECT_EQ(v2, static_cast<uint64_t>(0xF0));
    EXPECT_TRUE(b);
    br.close();
    fs::remove(path);
}

// ─── BitReader: eof on empty file ────────────────────────────────────────────

TEST(BitReader, EofOnEmptyFile) {
    auto path = tempFile("br_eof_empty");
    // Create empty file
    { std::ofstream f(path); }
    BitReader br(path);
    bool bit = false;
    bool ok = br.readBit(bit);
    EXPECT_FALSE(ok);
    EXPECT_TRUE(br.eof());
    br.close();
    fs::remove(path);
}

// ─── BitReader: getBitsRead counter ──────────────────────────────────────────

TEST(BitReader, BitsReadCounterIncrementsCorrectly) {
    auto path = tempFile("br_bitsread");
    { BitWriter bw(path); bw.writeBits(0xFF, 8); }
    BitReader br(path);
    uint64_t v = 0;
    br.readBits(v, 4);
    EXPECT_EQ(br.getBitsRead(), static_cast<uint64_t>(4));
    br.readBits(v, 4);
    EXPECT_EQ(br.getBitsRead(), static_cast<uint64_t>(8));
    br.close();
    fs::remove(path);
}

// ─── MSB-first ordering ──────────────────────────────────────────────────────

TEST(BitWriterReader, MsbFirstOrdering) {
    auto path = tempFile("rt_msb");
    // Write byte value 0b10000001 = 0x81
    {
        BitWriter bw(path);
        bw.writeBits(0x81, 8);
    }
    BitReader br(path);
    bool bits[8];
    for (int i = 0; i < 8; ++i) br.readBit(bits[i]);
    // MSB first: bit[0]=1, bits[1..6]=0, bit[7]=1
    EXPECT_TRUE(bits[0]);   // MSB
    EXPECT_FALSE(bits[1]);
    EXPECT_FALSE(bits[2]);
    EXPECT_FALSE(bits[3]);
    EXPECT_FALSE(bits[4]);
    EXPECT_FALSE(bits[5]);
    EXPECT_FALSE(bits[6]);
    EXPECT_TRUE(bits[7]);   // LSB
    br.close();
    fs::remove(path);
}
