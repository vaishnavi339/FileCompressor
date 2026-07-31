# ZipX — Huffman File Compressor

<div align="center">

```
╔══════════════════════════════════════════════╗
║   ███████╗██╗██████╗ ██╗  ██╗               ║
║   ╚══███╔╝██║██╔══██╗╚██╗██╔╝               ║
║     ███╔╝ ██║██████╔╝ ╚███╔╝                ║
║    ███╔╝  ██║██╔═══╝  ██╔██╗                ║
║   ███████╗██║██║     ██╔╝ ██╗               ║
║   ╚══════╝╚═╝╚═╝     ╚═╝  ╚═╝               ║
║         File Compressor  v1.0.0             ║
╚══════════════════════════════════════════════╝
```

**A professional C++20 lossless file compressor using Huffman Coding**

![C++](https://img.shields.io/badge/C%2B%2B-20-blue?style=for-the-badge&logo=cplusplus)
![CMake](https://img.shields.io/badge/CMake-3.20%2B-red?style=for-the-badge&logo=cmake)
![License](https://img.shields.io/badge/License-MIT-green?style=for-the-badge)
![Tests](https://img.shields.io/badge/Tests-69%20Passing-brightgreen?style=for-the-badge)
![Platform](https://img.shields.io/badge/Platform-Windows%20%7C%20Linux%20%7C%20macOS-lightgrey?style=for-the-badge)

</div>

---

## 📋 Table of Contents

- [Overview](#-overview)
- [Features](#-features)
- [Quick Start](#-quick-start)
- [Installation](#-installation)
- [Usage](#-usage)
- [Project Architecture](#-project-architecture)
- [Algorithm Explanation](#-algorithm-explanation)
- [Performance Analysis](#-performance-analysis)
- [Test Suite](#-test-suite)
- [File Format Specification](#-file-format-specification)
- [Future Improvements](#-future-improvements)

---

## 🔍 Overview

**ZipX** is a fully-featured, production-quality lossless file compression tool implemented in **C++20**. It implements the classic **Huffman Coding** algorithm — the same entropy-coding method used inside ZIP, gzip, PNG, and JPEG — from scratch, with no external library dependencies.

ZipX features:
- A **dual interface**: interactive full-colour terminal UI (TUI) _or_ command-line flags (CLI)
- A **step-by-step visualiser** showing Huffman tree construction with ASCII art
- **SHA-256 hash verification** to guarantee decompression integrity
- **Timestamped structured logging** to `logs.txt`
- **69 unit tests** exercising every module

---

## ✨ Features

| Feature | Description |
|---------|-------------|
| 🗜️ **Lossless Compression** | Huffman coding — perfect bit-for-bit recovery |
| 🎨 **Colour TUI** | Interactive menu with progress bars and formatted tables |
| 💻 **CLI Mode** | Scriptable via flags (`-c`, `-d`, `--stats`, `--verify`) |
| 📊 **Visualiser** | 4-stage ASCII art walkthrough of the compression process |
| 🔒 **SHA-256 Integrity** | Custom SHA-256 implementation verifies every decompression |
| 📝 **Structured Logger** | UTC-timestamped logs written to `logs.txt` |
| 📈 **Statistics** | Original size, compressed size, ratio, time, memory estimate |
| 🧪 **Unit Tests** | 69 tests across 9 suites — 100% pass rate |
| ⚡ **C++20** | `std::span`, `std::optional`, structured bindings, ranges |

---

## 🚀 Quick Start

```powershell
# 1. Clone
git clone https://github.com/yourusername/ZipX.git
cd ZipX

# 2. Build (Windows with WinLibs GCC)
$bin = "C:\...\mingw64\bin"
$env:PATH = "$bin;$env:PATH"
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER="$bin\g++.exe"
cmake --build build --parallel

# 3. Compress a file
.\build\zipx.exe -c document.txt document.zipx

# 4. Decompress
.\build\zipx.exe -d document.zipx recovered.txt

# 5. Or launch the interactive TUI
.\build\zipx.exe
```

---

## 🛠️ Installation

See the full [Installation Guide](docs/INSTALL.md) for detailed platform-specific instructions.

**Prerequisites:**
- C++20 compiler: GCC 12+, Clang 15+, or MSVC 2022+
- CMake 3.20+

**Build targets:**
```powershell
cmake --build build --target zipx        # Main application
cmake --build build --target zipx_tests  # Unit test suite
ctest --test-dir build                   # Run via CTest
```

---

## 💡 Usage

### Interactive TUI (no arguments)
```powershell
.\build\zipx.exe
```
```
=========================
  ZipX File Compressor
=========================
  1. Compress File
  2. Decompress File
  3. View Statistics
  4. View Logs
  5. Exit
```

### CLI Flags

```powershell
# Compress
zipx.exe -c <input> <output.zipx>

# Decompress
zipx.exe -d <input.zipx> <output>

# With statistics report
zipx.exe -c input.txt output.zipx --stats

# With SHA-256 integrity verification
zipx.exe -d archive.zipx recovered.txt --verify

# Step-by-step visualisation
zipx.exe --visualize "HELLO WORLD"

# Help
zipx.exe --help
```

---

## 🏗️ Project Architecture

```
FileCompressor/
├── include/zipx/              # Public headers (interface)
│   ├── algorithms/
│   │   ├── Compressor.h       # Compression pipeline
│   │   ├── Decompressor.h     # Decompression pipeline
│   │   ├── HuffmanTree.h      # Tree construction + DFS
│   │   └── PriorityQueueManager.h
│   ├── app/
│   │   └── Application.h      # Dependency injection root
│   ├── cli/
│   │   └── CLI.h              # Argument parser
│   ├── file_management/
│   │   └── FileManager.h      # File I/O abstraction
│   ├── models/
│   │   ├── HuffmanNode.h      # Tree node model
│   │   └── CompressionStats.h # Statistics model
│   ├── services/
│   │   ├── FrequencyAnalyzer.h
│   │   ├── HashVerifier.h
│   │   ├── Logger.h
│   │   ├── StatisticsManager.h
│   │   └── Visualizer.h
│   ├── tui/
│   │   └── Terminal.h         # ANSI colour helpers + TUI widgets
│   └── utilities/
│       ├── BitReader.h        # MSB-first bit-level file reader
│       ├── BitWriter.h        # MSB-first bit-level file writer
│       └── SHA256.h           # Custom SHA-256 implementation
├── src/                       # Implementations
├── tests/                     # 69 unit tests
│   ├── TestFramework.h        # Lightweight single-header framework
│   ├── test_FrequencyAnalyzer.cpp
│   ├── test_HuffmanTree.cpp
│   ├── test_BitWriterReader.cpp
│   ├── test_HashVerifier.cpp
│   └── test_CompressorDecompressor.cpp
├── CMakeLists.txt
└── logs.txt                   # Runtime log output
```

---

## 🧮 Algorithm Explanation

See the full [Algorithm Guide](docs/ALGORITHM.md) for detailed mathematical treatment.

### Huffman Coding in 4 Steps

**Step 1 — Frequency Analysis**
```
Input: "aabbbcccc"
Frequencies: { a:2, b:3, c:4 }
```

**Step 2 — Min-Heap Priority Queue**
```
Min-Heap (lowest frequency at top):
  [a:2]  [b:3]  [c:4]
```

**Step 3 — Tree Construction**
```
Round 1: Pop a:2, b:3 → parent [ab:5]
         Heap: [c:4] [ab:5]

Round 2: Pop c:4, ab:5 → root [abc:9]
         Heap: [root:9]

Final Huffman Tree:
        [root:9]
       /        \
    [c:4]     [ab:5]
              /     \
           [a:2]   [b:3]
```

**Step 4 — Code Assignment (DFS)**
```
c → 0          (1 bit  — most frequent)
a → 10         (2 bits)
b → 11         (2 bits)

Original: 9 chars × 8 bits = 72 bits
Encoded:  4×1 + 2×2 + 3×2 = 14 bits
Savings:  80.6%
```

---

## ⚡ Performance Analysis

### Time Complexity

| Operation | Complexity | Notes |
|-----------|-----------|-------|
| Frequency analysis | **O(N)** | Single linear scan |
| Insert N symbols into min-heap | **O(N log N)** | N push operations |
| Build Huffman Tree | **O(N log N)** | N−1 merge operations |
| Generate codes (DFS) | **O(K)** | K = unique symbols ≤ 256 |
| Encode payload | **O(N)** | One lookup + write per character |
| Decode payload | **O(N)** | One bit read per tree traversal step |
| **Total Compression** | **O(N log N)** | Dominated by heap construction |
| **Total Decompression** | **O(N · L)** | L = average code length ≤ log₂K |

Where:
- **N** = number of characters in the input file
- **K** = number of unique characters (≤ 256 for byte alphabet)
- **L** = average Huffman code length ≈ entropy of the source

### Space Complexity

| Data Structure | Space | Notes |
|---------------|-------|-------|
| File content buffer | **O(N)** | Full file read into memory |
| Frequency table | **O(K)** | At most 256 entries |
| Huffman Tree nodes | **O(K)** | 2K−1 nodes maximum |
| Code map | **O(K · L)** | K entries, each at most L bits |
| Encoded bitstream | **O(N · L)** | Output buffer |
| **Total** | **O(N)** | Dominated by file content |

### Compression Ratio

Huffman coding achieves near-optimal compression for a given symbol frequency distribution. The theoretical optimum is the **Shannon Entropy**:

```
H(X) = -Σ p(xᵢ) · log₂ p(xᵢ)   bits per symbol
```

Huffman encoding achieves within 1 bit per symbol of the entropy lower bound.

**Typical ratios observed:**
| Input Type | Typical Savings |
|-----------|-----------------|
| Natural language text | 40–55% |
| Source code | 35–50% |
| Repetitive data | 60–80% |
| Random/encrypted data | 0–5% (entropy near maximum) |

---

## 🧪 Test Suite

```
69 tests across 9 suites — 100% pass rate
```

| Suite | Tests | What's Covered |
|-------|-------|---------------|
| `FrequencyAnalyzer` | 10 | Empty input, binary bytes, large stress (100K chars) |
| `HuffmanTree` | 12 | Prefix-free property, 26-symbol alphabet, clear/reset |
| `BitWriter` | 5 | Open/close, counters, full byte flush |
| `BitReader` | 5 | EOF detection, counter accuracy |
| `BitWriterReader` | 9 | Round-trip for bits, integers, strings, MSB ordering |
| `HashVerifier` | 13 | Known SHA-256, determinism, file/string matching |
| `Compressor` | 5 | Missing file, magic header, output validation |
| `Decompressor` | 3 | Invalid magic, empty file, missing input |
| `CompressorDecompressor` | 7 | Full round-trips: text, single char, 64 KiB, all ASCII |

```powershell
.\build\zipx_tests.exe
```

---

## 📦 File Format Specification

Every `.zipx` archive has the following binary layout:

```
┌──────────────────────────────────────────────────────────┐
│  ZIPX ARCHIVE FORMAT                                      │
├──────────────┬───────────────────────────────────────────┤
│ Offset (bits)│ Field                                      │
├──────────────┼───────────────────────────────────────────┤
│  0 –  31    │ Magic Signature: 'Z' 'P' 'X' '1' (4 bytes)│
│ 32 –  95    │ Original File Size (uint64, 8 bytes)        │
│ 96 – 111    │ Unique Symbol Count K (uint16, 2 bytes)     │
│ 112 – ...   │ Symbol Table: K × (8-bit char + 64-bit freq)│
│ ...  – end  │ Compressed Bitstream (Huffman-encoded payload)│
└──────────────┴───────────────────────────────────────────┘
```

**Magic bytes:** `0x5A 0x50 0x58 0x31` (`ZPX1`)  
**Endianness:** MSB-first (big-endian bit packing via BitWriter/BitReader)  
**Padding:** Final byte zero-padded; decompressor stops at exact character count

---

## 🔮 Future Improvements

| Priority | Enhancement | Impact |
|----------|-------------|--------|
| 🔴 High | **Adaptive / Streaming Mode** — process files larger than RAM | Removes memory limit |
| 🔴 High | **LZ77 + Huffman** — add a sliding-window dictionary stage (like DEFLATE) | 2–5× better ratio on text |
| 🟡 Medium | **Multi-file archive** — compress multiple files into one `.zipx` | ZIP-like functionality |
| 🟡 Medium | **Parallel encoding** — split large files into chunks, encode in parallel | Linear speedup |
| 🟡 Medium | **Canonical Huffman codes** — reduces header size from O(K·72) to O(K·16) | Smaller archives |
| 🟢 Low | **Progress callback API** — real-time progress for GUI frontends | UX |
| 🟢 Low | **Binary file support** — byte-level (not char-level) alphabet | Full binary coverage |
| 🟢 Low | **Encryption layer** — AES-256 post-compression | Security |
| 🟢 Low | **Python/C bindings** — expose as library | Interoperability |

---

## 📄 License

MIT License — see [LICENSE](LICENSE) for details.

---

<div align="center">

**Built with C++20 · Huffman Coding · Zero Dependencies**

</div>
