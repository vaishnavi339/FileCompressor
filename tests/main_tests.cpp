/**
 * @file main_tests.cpp
 * @brief ZipX Unit Test Suite — Entry Point
 *
 * Registers and runs all test suites:
 *  - FrequencyAnalyzer  (9 tests)
 *  - HuffmanTree        (11 tests)
 *  - BitWriter          (5 tests)
 *  - BitReader          (4 tests)
 *  - BitWriterReader    (7 round-trip tests)
 *  - HashVerifier       (13 tests)
 *  - Compressor         (5 tests)
 *  - Decompressor       (3 tests)
 *  - CompressorDecompressor (8 round-trip tests)
 *
 * Total: 65 tests across 9 suites
 *
 * Exit Code:
 *  0 — all tests passed
 *  1 — one or more tests failed
 */

// Pull in all test suite translation units
// (The linker collects their static registrar objects automatically)
#include "test_FrequencyAnalyzer.cpp"
#include "test_HuffmanTree.cpp"
#include "test_BitWriterReader.cpp"
#include "test_HashVerifier.cpp"
#include "test_CompressorDecompressor.cpp"

#include "TestFramework.h"

int main() {
    return zipx::tests::runAllTests();
}
