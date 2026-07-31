# Architecture & Diagrams — ZipX File Compressor

## Layered Architecture Overview

ZipX follows a clean **layered architecture** with strict dependency direction: higher layers depend on lower layers, never the reverse.

```
┌─────────────────────────────────────────────────────────────┐
│  PRESENTATION LAYER                                          │
│  ┌──────────────┐  ┌──────────────────┐                    │
│  │   CLI (flags)│  │   TUI (menu)     │                    │
│  └──────┬───────┘  └────────┬─────────┘                    │
├─────────┼────────────────────┼─────────────────────────────┤
│  APPLICATION LAYER           │                              │
│  ┌───────────────────────────▼──────────────────────┐      │
│  │            Application (DI root)                 │      │
│  └───────────────────────────┬──────────────────────┘      │
├───────────────────────────────┼─────────────────────────────┤
│  DOMAIN / ALGORITHM LAYER     │                             │
│  ┌──────────────┐  ┌──────────▼──────────┐                 │
│  │  Compressor  │  │    Decompressor     │                 │
│  └──────┬───────┘  └──────────┬──────────┘                 │
│         │                     │                             │
│  ┌──────▼───────────────────────────────────────────┐      │
│  │  HuffmanTree  ←  PriorityQueueManager            │      │
│  └──────────────────────────────────────────────────┘      │
├────────────────────────────────────────────────────────────┤
│  SERVICE LAYER                                              │
│  ┌──────────────┐ ┌──────────────┐ ┌──────────────┐        │
│  │  Logger      │ │ FreqAnalyzer │ │ HashVerifier │        │
│  └──────────────┘ └──────────────┘ └──────────────┘        │
│  ┌──────────────┐ ┌──────────────┐                         │
│  │ StatsMgr     │ │  Visualizer  │                         │
│  └──────────────┘ └──────────────┘                         │
├────────────────────────────────────────────────────────────┤
│  INFRASTRUCTURE LAYER                                       │
│  ┌──────────────┐ ┌──────────────┐ ┌──────────────┐        │
│  │  FileManager │ │  BitWriter   │ │  BitReader   │        │
│  └──────────────┘ └──────────────┘ └──────────────┘        │
│  ┌──────────────┐                                          │
│  │  SHA256      │                                          │
│  └──────────────┘                                          │
└────────────────────────────────────────────────────────────┘
```

---

## Class Diagram

```
┌─────────────────────────────────────────────────────────────────────┐
│                          Application                                │
│  ─────────────────────────────────────────────────────────────────  │
│  - m_logger       : shared_ptr<Logger>                              │
│  - m_statsManager : shared_ptr<StatisticsManager>                   │
│  - m_cli          : unique_ptr<CLI>                                 │
│  - m_fileManager  : unique_ptr<FileManager>                         │
│  - m_compressor   : unique_ptr<Compressor>                          │
│  - m_decompressor : unique_ptr<Decompressor>                        │
│  - m_hashVerifier : unique_ptr<HashVerifier>                        │
│  ─────────────────────────────────────────────────────────────────  │
│  + run(argc, argv) : int                                            │
└───────────────────────────┬─────────────────────────────────────────┘
                            │ owns
           ┌────────────────┼───────────────────┐
           ▼                ▼                   ▼
┌──────────────────┐ ┌──────────────────┐ ┌──────────────────┐
│   Compressor     │ │  Decompressor    │ │   CLI            │
│ ──────────────── │ │ ──────────────── │ │ ──────────────── │
│ -m_logger        │ │ -m_logger        │ │ +parse()         │
│ -m_statsManager  │ │ -m_statsManager  │ │ +printHelp()     │
│ -m_fileManager   │ │ -m_fileManager   │ └──────────────────┘
│ -m_freqAnalyzer  │ │ -m_huffmanTree   │
│ -m_huffmanTree   │ │ ──────────────── │
│ ──────────────── │ │ +decompress()    │
│ +compress()      │ │ -verifyMagic()   │
└────────┬─────────┘ │ -readHeader()    │
         │ uses      │ -decodePayload() │
         │           └────────┬─────────┘
         ▼                   │ uses
┌──────────────────┐         │
│  HuffmanTree     │◄────────┘
│ ──────────────── │
│ -m_root          │
│ ──────────────── │
│ +buildFromFreq() │
│ +generateCodes() │       ┌─────────────────────┐
│ +setRoot()       │       │    HuffmanNode       │
│ +getRoot()       │──────►│ ─────────────────── │
│ +clear()         │ owns  │ + character : char   │
└────────┬─────────┘       │ + minChar   : char   │
         │ uses            │ + frequency : uint64 │
         ▼                 │ + left      : shared │
┌──────────────────┐       │ + right     : shared │
│PriorityQueueMgr  │       │ ─────────────────── │
│ ──────────────── │       │ + isLeaf() : bool    │
│ -m_heap          │       └─────────────────────┘
│ ──────────────── │
│ +push()          │
│ +pop()           │
│ +size()          │
└──────────────────┘

┌──────────────────┐        ┌──────────────────┐
│   FreqAnalyzer   │        │    Logger        │
│ ──────────────── │        │ ──────────────── │
│ +analyzeText()   │        │ +info()          │
│ +analyzeFile()   │        │ +warning()       │
└──────────────────┘        │ +error()         │
                            │ +logCompStart()  │
┌──────────────────┐        │ +logCompEnd()    │
│  HashVerifier    │        │ +logDecompStart()│
│ ──────────────── │        │ +logDecompEnd()  │
│ +hashFile()      │        │ +logFilePath()   │
│ +hashString()    │        │ +logExecTime()   │
│ +verify()        │        └──────────────────┘
│ +compareFiles()  │
└──────────────────┘        ┌──────────────────┐
                            │ StatisticsManager│
┌──────────────────┐        │ ──────────────── │
│    BitWriter     │        │ +startTimer()    │
│ ──────────────── │        │ +stopTimer()     │
│ +writeBit()      │        │ +setOriginalSize │
│ +writeBits()     │        │ +setCompressedSz │
│ +writeBitString()│        │ +printReport()   │
│ +flush()         │        └──────────────────┘
│ +getBitsWritten()│
└──────────────────┘        ┌──────────────────┐
                            │    Visualizer    │
┌──────────────────┐        │ ──────────────── │
│    BitReader     │        │ +displayFreqs()  │
│ ──────────────── │        │ +displayTree()   │
│ +readBit()       │        │ +displayCodes()  │
│ +readBits()      │        │ +visualizeStep() │
│ +readByte()      │        └──────────────────┘
│ +eof()           │
│ +getBitsRead()   │
└──────────────────┘
```

---

## Compression Flowchart

```
                    ┌─────────────────┐
                    │   START         │
                    │  compress(in,out)│
                    └────────┬────────┘
                             │
                    ┌────────▼────────┐
                    │ logCompressStart│
                    │ startTimer()   │
                    └────────┬────────┘
                             │
                    ┌────────▼────────┐       ┌──────────────────┐
                    │ validateFilePath │──NO──►│ log error        │
                    │ (inputPath)     │       │ return false     │
                    └────────┬────────┘       └──────────────────┘
                             │ YES
                    ┌────────▼────────┐       ┌──────────────────┐
                    │  openTextFile() │──FAIL─►│ log error        │
                    │  read content  │        │ return false     │
                    └────────┬────────┘        └──────────────────┘
                             │ OK
                    ┌────────▼────────┐
                    │  open BitWriter │
                    │  (outputPath)  │
                    └────────┬────────┘
                             │
                    ┌────────▼────────┐
                    │ content.empty()? │
                    └───┬─────────┬───┘
                     YES│         │NO
              ┌─────────▼──┐  ┌───▼──────────────┐
              │Write empty │  │ analyzeText()    │
              │ZipX header │  │ → freqTable      │
              │(magic+0+0) │  └───────┬──────────┘
              └─────────┬──┘          │
                        │  ┌──────────▼──────────┐
                        │  │ buildFromFreqs()     │
                        │  │ (Min-Heap + Huffman) │
                        │  └──────────┬──────────┘
                        │             │
                        │  ┌──────────▼──────────┐
                        │  │ generateBinaryCodes()│
                        │  │ (DFS traversal)      │
                        │  └──────────┬──────────┘
                        │             │
                        │  ┌──────────▼──────────┐
                        │  │ Write ZipX Header:  │
                        │  │  magic (4B)         │
                        │  │  origSize (8B)      │
                        │  │  symbolCount (2B)   │
                        │  │  freqTable (K×9B)   │
                        │  └──────────┬──────────┘
                        │             │
                        │  ┌──────────▼──────────┐
                        │  │ Encode payload:     │
                        │  │ for each char:      │
                        │  │  writeBitString(    │
                        │  │    codeMap[ch])     │
                        │  └──────────┬──────────┘
                        │             │
                        │  ┌──────────▼──────────┐
                        │  │ flush() + close()   │
                        │  └──────────┬──────────┘
                        │             │
                        └─────────────┤
                                      │
                    ┌─────────────────▼───────────┐
                    │ stopTimer()                 │
                    │ setOriginalSize()           │
                    │ setCompressedSize()         │
                    │ printReport()               │
                    │ logCompressionEnd()         │
                    └─────────────────┬───────────┘
                                      │
                    ┌─────────────────▼───────────┐
                    │        return true           │
                    └─────────────────────────────┘
```

---

## Decompression Flowchart

```
             ┌──────────────────────┐
             │  decompress(in, out) │
             └──────────┬───────────┘
                        │
             ┌──────────▼───────────┐     ┌─────────────┐
             │ exists(inputPath)?   │──NO─►│ log + false │
             └──────────┬───────────┘     └─────────────┘
                        │YES
             ┌──────────▼───────────┐     ┌─────────────┐
             │ BitReader.open()     │─FAIL►│ log + false │
             └──────────┬───────────┘     └─────────────┘
                        │OK
             ┌──────────▼───────────┐     ┌─────────────┐
             │verifyMagicSignature()│──NO─►│ log + false │
             │ "ZPX1" check        │      └─────────────┘
             └──────────┬───────────┘
                        │YES
             ┌──────────▼───────────┐     ┌─────────────┐
             │ readHeader()         │──NO─►│ log + false │
             │ origCount, freqMap  │      └─────────────┘
             └──────────┬───────────┘
                        │OK
             ┌──────────▼───────────┐
             │ origCount == 0?      │
             └────┬────────────┬────┘
               YES│            │NO
          ┌───────▼──┐  ┌──────▼──────────────┐
          │writeEmpty│  │buildFromFrequencies()│
          │ output   │  │ (reconstruct tree)   │
          └───────┬──┘  └──────────┬──────────┘
                  │                │
                  │     ┌──────────▼──────────┐     ┌─────────┐
                  │     │ decodePayload()     │─FAIL►│log+false│
                  │     │ bit-by-bit tree     │     └─────────┘
                  │     │ traversal           │
                  │     └──────────┬──────────┘
                  │                │
                  │     ┌──────────▼──────────┐     ┌─────────┐
                  │     │size == origCount?    │──NO─►│log+false│
                  │     └──────────┬──────────┘     └─────────┘
                  │                │YES
                  │     ┌──────────▼──────────┐
                  │     │writeDecompressedFile│
                  │     └──────────┬──────────┘
                  │                │
                  │     ┌──────────▼──────────┐
                  │     │size verification    │
                  │     └──────────┬──────────┘
                  └────────────────┤
                  ┌────────────────▼──────────┐
                  │ printReport() + logEnd()  │
                  │ return true               │
                  └───────────────────────────┘
```

---

## Sequence Diagram — Compression

```
User      Application   Compressor  FreqAnalyzer  HuffmanTree  BitWriter  Logger
 │             │             │            │             │           │         │
 │──compress──►│             │            │             │           │         │
 │             │──compress──►│            │             │           │         │
 │             │             │──logStart─────────────────────────────────────►│
 │             │             │──startTimer│             │           │         │
 │             │             │            │             │           │         │
 │             │             │──analyzeText────────────►│           │         │
 │             │             │◄──freqTable─────────────┘           │         │
 │             │             │            │             │           │         │
 │             │             │──buildFromFrequencies───►│           │         │
 │             │             │──generateBinaryCodes────►│           │         │
 │             │             │◄──codeMap───────────────┘           │         │
 │             │             │            │             │           │         │
 │             │             │──open(outputPath)──────────────────►│         │
 │             │             │──writeHeader(magic+size+freqMap)───►│         │
 │             │             │──for each char:                     │         │
 │             │             │   writeBitString(codeMap[ch])──────►│         │
 │             │             │──flush()───────────────────────────►│         │
 │             │             │──close()───────────────────────────►│         │
 │             │             │            │             │           │         │
 │             │             │──stopTimer │             │           │         │
 │             │             │──printReport            │           │         │
 │             │             │──logEnd────────────────────────────────────────►│
 │             │◄──true──────┘            │             │           │         │
 │◄──done──────│             │            │             │           │         │
```

---

## Sequence Diagram — Decompression

```
User     Application  Decompressor  BitReader  HuffmanTree  FileManager  Logger
 │            │             │           │            │            │          │
 │─decompress►│             │           │            │            │          │
 │            │─decompress─►│           │            │            │          │
 │            │             │──logStart──────────────────────────────────────►│
 │            │             │──open(inputPath)────────────────────────────────►│
 │            │             │──open(path)──────►│   │            │          │
 │            │             │──readBits(32)────►│   │            │          │
 │            │             │  verifyMagic      │   │            │          │
 │            │             │──readBits(80+K×72)►│  │            │          │
 │            │             │  readHeader       │   │            │          │
 │            │             │──buildFromFreqs───────►│           │          │
 │            │             │──decodePayload:   │   │            │          │
 │            │             │   loop readBit───►│   │            │          │
 │            │             │   traverse tree───────►│           │          │
 │            │             │   emit characters │   │            │          │
 │            │             │──close reader──────►  │            │          │
 │            │             │──writeDecompressedFile─────────────►│         │
 │            │             │──verifySize       │   │            │          │
 │            │             │──printReport      │   │            │          │
 │            │             │──logEnd────────────────────────────────────────►│
 │            │◄──true──────┘           │   │            │          │
 │◄──done─────│             │           │   │            │          │
```

---

## Module Dependency Graph

```
          main.cpp
              │
          Application
         /    │    \    \
        /     │     \    \
      CLI    TUI  Compressor  Decompressor
               │    /     \     /     \
               │FreqAn  HuffTree  HuffTree  BitReader
               │           │
               │   PriorityQueueManager
               │
          StatisticsManager ──── Logger ──── (logs.txt)
                                  │
          HashVerifier ─── SHA256 │
                                  │
          FileManager ────────────┘
          BitWriter
          BitReader
```

---

## Deployment Guide

### Binary Distribution (Windows)

```powershell
# Build release binary
cmake -S . -B build-release -G "MinGW Makefiles" `
      -DCMAKE_BUILD_TYPE=Release `
      -DCMAKE_CXX_COMPILER="...\g++.exe"
cmake --build build-release --parallel

# The standalone executable
.\build-release\zipx.exe
```

The `zipx.exe` binary is **self-contained** — it has no runtime DLL dependencies beyond the C++ standard library (which is statically linked with `-static` if needed).

### Adding to PATH (permanent)

```powershell
# Permanent PATH addition (run as Administrator)
[System.Environment]::SetEnvironmentVariable(
    "PATH",
    "$env:PATH;C:\Users\gupta\FileCompressor\build",
    [System.EnvironmentVariableTarget]::Machine
)

# Now usable from anywhere:
zipx -c myfile.txt myfile.zipx
```

### Docker Container

```dockerfile
FROM gcc:12 AS builder
WORKDIR /build
COPY . .
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && \
    cmake --build build --parallel

FROM debian:bookworm-slim
COPY --from=builder /build/build/zipx /usr/local/bin/zipx
ENTRYPOINT ["zipx"]
```

```bash
docker build -t zipx .
docker run --rm -v $(pwd):/data zipx -c /data/input.txt /data/output.zipx
```

### Linux System Install

```bash
# Build
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel

# Install to /usr/local/bin
sudo cmake --install build --prefix /usr/local

# Verify
zipx --help
```
