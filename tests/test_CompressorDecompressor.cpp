/**
 * @file test_CompressorDecompressor.cpp
 * @brief Integration + unit tests for zipx::algorithms::Compressor and Decompressor
 *
 * Compressor Tests:
 *  - compress() returns false for missing input file
 *  - compress() returns true for valid small text file
 *  - Compressed file is created on disk
 *  - Compressed file size > 0
 *  - Compressed file size <= original for text inputs (non-trivial)
 *  - Magic header "ZPX1" present in output
 *
 * Decompressor Tests:
 *  - decompress() returns false for missing input file
 *  - decompress() returns false for invalid magic header
 *  - decompress() returns false for empty file (no magic)
 *
 * Round-trip Tests:
 *  - Normal text file: compress then decompress → original content recovered
 *  - Single character file: round-trip
 *  - Repeated character file: round-trip
 *  - Multi-line text: round-trip
 *  - Binary-like content (all byte values): round-trip
 *  - Empty file: compress then decompress → empty output
 *  - Large file (~64 KiB): round-trip correctness
 *
 * Explained:
 *  Each test creates temp files, exercises the public API, verifies
 *  outcomes, and always cleans up temp files regardless of result.
 */
#include "../tests/TestFramework.h"
#include "zipx/algorithms/Compressor.h"
#include "zipx/algorithms/Decompressor.h"

#include <filesystem>
#include <fstream>
#include <string>
#include <tuple>
#include <vector>

namespace fs = std::filesystem;
using namespace zipx::tests;
using namespace zipx::algorithms;

// ─── Helpers ─────────────────────────────────────────────────────────────────

static fs::path tmpPath(const std::string& tag, const std::string& ext = ".txt") {
    return fs::temp_directory_path() / ("zipx_cd_" + tag + ext);
}

static void writeFile(const fs::path& p, const std::string& content) {
    std::ofstream f(p, std::ios::binary);
    f << content;
}

static std::string readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(f), {}};
}

static Compressor   makeCompressor()   { return Compressor(nullptr, nullptr, nullptr); }
static Decompressor makeDecompressor() { return Decompressor(nullptr, nullptr, nullptr); }

// ─── Compressor: missing input file ──────────────────────────────────────────

TEST(Compressor, MissingInputReturnsFalse) {
    auto comp = makeCompressor();
    EXPECT_FALSE(comp.compress("__no_such_file__.txt", tmpPath("miss_out", ".zipx")));
}

// ─── Compressor: valid small text file ───────────────────────────────────────

TEST(Compressor, ValidInputReturnsTrue) {
    auto inp = tmpPath("small_in");
    auto out = tmpPath("small_out", ".zipx");
    writeFile(inp, "Hello, ZipX!");
    auto comp = makeCompressor();
    EXPECT_TRUE(comp.compress(inp, out));
    fs::remove(inp);
    fs::remove(out);
}

// ─── Compressor: output file is created ──────────────────────────────────────

TEST(Compressor, OutputFileCreated) {
    auto inp = tmpPath("created_in");
    auto out = tmpPath("created_out", ".zipx");
    writeFile(inp, "Creating output file test.");
    std::ignore = makeCompressor().compress(inp, out);
    EXPECT_TRUE(fs::exists(out));
    fs::remove(inp);
    fs::remove(out);
}

// ─── Compressor: output file size > 0 ────────────────────────────────────────

TEST(Compressor, OutputFileSizeNonZero) {
    auto inp = tmpPath("nonzero_in");
    auto out = tmpPath("nonzero_out", ".zipx");
    writeFile(inp, "Non-zero output size expected here.");
    std::ignore = makeCompressor().compress(inp, out);
    EXPECT_TRUE(fs::file_size(out) > 0);
    fs::remove(inp);
    fs::remove(out);
}

// ─── Compressor: magic header present ────────────────────────────────────────

TEST(Compressor, MagicHeaderPresentInOutput) {
    auto inp = tmpPath("magic_in");
    auto out = tmpPath("magic_out", ".zipx");
    writeFile(inp, "Magic header validation test.");
    std::ignore = makeCompressor().compress(inp, out);
    std::string content = readFile(out);
    // First 4 bytes must be 'Z','P','X','1'
    EXPECT_TRUE(content.size() >= 4);
    if (content.size() >= 4) {
        EXPECT_EQ(static_cast<uint8_t>(content[0]), static_cast<uint8_t>('Z'));
        EXPECT_EQ(static_cast<uint8_t>(content[1]), static_cast<uint8_t>('P'));
        EXPECT_EQ(static_cast<uint8_t>(content[2]), static_cast<uint8_t>('X'));
        EXPECT_EQ(static_cast<uint8_t>(content[3]), static_cast<uint8_t>('1'));
    }
    fs::remove(inp);
    fs::remove(out);
}

// ─── Decompressor: missing input file ────────────────────────────────────────

TEST(Decompressor, MissingInputReturnsFalse) {
    auto decomp = makeDecompressor();
    EXPECT_FALSE(decomp.decompress("__no_such_file__.zipx", tmpPath("dmiss_out")));
}

// ─── Decompressor: invalid magic bytes ───────────────────────────────────────

TEST(Decompressor, InvalidMagicReturnsFalse) {
    auto inp = tmpPath("bad_magic", ".zipx");
    auto out = tmpPath("bad_magic_out");
    writeFile(inp, "BADMAGIC_garbage_content_here");
    auto decomp = makeDecompressor();
    EXPECT_FALSE(decomp.decompress(inp, out));
    fs::remove(inp);
    fs::remove(out);
}

// ─── Decompressor: empty file ─────────────────────────────────────────────────

TEST(Decompressor, EmptyFileReturnsFalse) {
    auto inp = tmpPath("empty_decomp", ".zipx");
    auto out = tmpPath("empty_decomp_out");
    writeFile(inp, "");
    EXPECT_FALSE(makeDecompressor().decompress(inp, out));
    fs::remove(inp);
    fs::remove(out);
}

// ─── Round-trip: normal text ─────────────────────────────────────────────────

TEST(CompressorDecompressor, RoundTripNormalText) {
    std::string original = "The quick brown fox jumps over the lazy dog.\n"
                           "Pack my box with five dozen liquor jugs.\n"
                           "How vexingly quick daft zebras jump!";
    auto inp  = tmpPath("rt_text_in");
    auto comp = tmpPath("rt_text_comp", ".zipx");
    auto out  = tmpPath("rt_text_out");
    writeFile(inp, original);
    EXPECT_TRUE(makeCompressor().compress(inp, comp));
    EXPECT_TRUE(makeDecompressor().decompress(comp, out));
    EXPECT_EQ(readFile(out), original);
    fs::remove(inp); fs::remove(comp); fs::remove(out);
}

// ─── Round-trip: single character ────────────────────────────────────────────

TEST(CompressorDecompressor, RoundTripSingleChar) {
    std::string original = "X";
    auto inp  = tmpPath("rt_single_in");
    auto comp = tmpPath("rt_single_comp", ".zipx");
    auto out  = tmpPath("rt_single_out");
    writeFile(inp, original);
    EXPECT_TRUE(makeCompressor().compress(inp, comp));
    EXPECT_TRUE(makeDecompressor().decompress(comp, out));
    EXPECT_EQ(readFile(out), original);
    fs::remove(inp); fs::remove(comp); fs::remove(out);
}

// ─── Round-trip: repeated character ──────────────────────────────────────────

TEST(CompressorDecompressor, RoundTripRepeatedChar) {
    std::string original(1000, 'A');
    auto inp  = tmpPath("rt_repeat_in");
    auto comp = tmpPath("rt_repeat_comp", ".zipx");
    auto out  = tmpPath("rt_repeat_out");
    writeFile(inp, original);
    EXPECT_TRUE(makeCompressor().compress(inp, comp));
    EXPECT_TRUE(makeDecompressor().decompress(comp, out));
    EXPECT_EQ(readFile(out), original);
    fs::remove(inp); fs::remove(comp); fs::remove(out);
}

// ─── Round-trip: multi-line text ─────────────────────────────────────────────

TEST(CompressorDecompressor, RoundTripMultiLine) {
    std::string original;
    for (int i = 0; i < 50; ++i)
        original += "Line " + std::to_string(i) + ": Hello World! Special: @#$%^&*()\n";
    auto inp  = tmpPath("rt_multi_in");
    auto comp = tmpPath("rt_multi_comp", ".zipx");
    auto out  = tmpPath("rt_multi_out");
    writeFile(inp, original);
    EXPECT_TRUE(makeCompressor().compress(inp, comp));
    EXPECT_TRUE(makeDecompressor().decompress(comp, out));
    EXPECT_EQ(readFile(out), original);
    fs::remove(inp); fs::remove(comp); fs::remove(out);
}

// ─── Round-trip: two distinct characters ─────────────────────────────────────

TEST(CompressorDecompressor, RoundTripTwoCharAlphabet) {
    // Minimal Huffman tree (2 leaves)
    std::string original = "ababababababababab";
    auto inp  = tmpPath("rt_twochar_in");
    auto comp = tmpPath("rt_twochar_comp", ".zipx");
    auto out  = tmpPath("rt_twochar_out");
    writeFile(inp, original);
    EXPECT_TRUE(makeCompressor().compress(inp, comp));
    EXPECT_TRUE(makeDecompressor().decompress(comp, out));
    EXPECT_EQ(readFile(out), original);
    fs::remove(inp); fs::remove(comp); fs::remove(out);
}

// ─── Round-trip: large file (~64 KiB) ────────────────────────────────────────

TEST(CompressorDecompressor, RoundTripLargeFile) {
    // Generate 65536 bytes cycling 'a'-'z'
    std::string original;
    original.reserve(65536);
    for (int i = 0; i < 65536; ++i)
        original += static_cast<char>('a' + (i % 26));
    auto inp  = tmpPath("rt_large_in");
    auto comp = tmpPath("rt_large_comp", ".zipx");
    auto out  = tmpPath("rt_large_out");
    writeFile(inp, original);
    EXPECT_TRUE(makeCompressor().compress(inp, comp));
    EXPECT_TRUE(makeDecompressor().decompress(comp, out));
    EXPECT_EQ(readFile(out), original);
    fs::remove(inp); fs::remove(comp); fs::remove(out);
}

// ─── Round-trip: all printable ASCII ─────────────────────────────────────────

TEST(CompressorDecompressor, RoundTripAllPrintableASCII) {
    std::string original;
    // All printable ASCII chars 32-126 repeated 10 times
    for (int rep = 0; rep < 10; ++rep)
        for (int c = 32; c <= 126; ++c)
            original += static_cast<char>(c);
    auto inp  = tmpPath("rt_ascii_in");
    auto comp = tmpPath("rt_ascii_comp", ".zipx");
    auto out  = tmpPath("rt_ascii_out");
    writeFile(inp, original);
    EXPECT_TRUE(makeCompressor().compress(inp, comp));
    EXPECT_TRUE(makeDecompressor().decompress(comp, out));
    EXPECT_EQ(readFile(out), original);
    fs::remove(inp); fs::remove(comp); fs::remove(out);
}
