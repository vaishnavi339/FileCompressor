# Installation Guide — ZipX File Compressor

## Prerequisites

| Tool | Minimum Version | Purpose |
|------|----------------|---------|
| C++ Compiler | GCC 12 / Clang 15 / MSVC 2022 | C++20 support required |
| CMake | 3.20+ | Build system generator |
| Git | Any | Source control |

---

## Windows Installation

### Option A: WinLibs (Recommended — no admin required)

WinLibs bundles GCC + MinGW + CMake in a single portable package.

**1. Install via winget**
```powershell
winget install BrechtSanders.WinLibs.POSIX.UCRT --accept-source-agreements --accept-package-agreements
winget install Kitware.CMake --accept-source-agreements --accept-package-agreements
```

**2. Locate the installed binaries**
```powershell
$winlibsBase = Get-ChildItem "$env:LOCALAPPDATA\Microsoft\WinGet\Packages" -Directory |
    Where-Object { $_.Name -like "BrechtSanders*" } |
    Select-Object -First 1 -ExpandProperty FullName

$bin = "$winlibsBase\mingw64\bin"
```

**3. Clone and build**
```powershell
git clone https://github.com/yourusername/ZipX.git
cd ZipX

$env:PATH = "$bin;$env:PATH"
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER="$bin\g++.exe"
cmake --build build --parallel
```

**4. Verify**
```powershell
.\build\zipx.exe --help
.\build\zipx_tests.exe
```

---

### Option B: MSYS2

```bash
# In MSYS2 UCRT64 terminal
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake

git clone https://github.com/yourusername/ZipX.git
cd ZipX
cmake -S . -B build -G "MSYS Makefiles"
cmake --build build --parallel
```

---

### Option C: Visual Studio 2022

```powershell
git clone https://github.com/yourusername/ZipX.git
cd ZipX

# Open in Visual Studio — it auto-detects CMakeLists.txt
# OR build from terminal with MSVC:
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

---

## Linux Installation

```bash
# Ubuntu / Debian
sudo apt update
sudo apt install g++-12 cmake git

# Fedora / RHEL
sudo dnf install gcc-c++ cmake git

# Build
git clone https://github.com/yourusername/ZipX.git
cd ZipX
cmake -S . -B build -DCMAKE_CXX_COMPILER=g++-12
cmake --build build --parallel
./build/zipx --help
```

---

## macOS Installation

```bash
# Install Xcode Command Line Tools
xcode-select --install

# Install CMake via Homebrew
brew install cmake

# Build
git clone https://github.com/yourusername/ZipX.git
cd ZipX
cmake -S . -B build
cmake --build build --parallel
./build/zipx --help
```

---

## Build Targets

| Target | Command | Output |
|--------|---------|--------|
| Main app | `cmake --build build --target zipx` | `build/zipx.exe` |
| Unit tests | `cmake --build build --target zipx_tests` | `build/zipx_tests.exe` |
| All | `cmake --build build --parallel` | Both targets |

## Running Tests

```powershell
# Direct execution
.\build\zipx_tests.exe

# Via CTest
ctest --test-dir build --output-on-failure
```

Expected output:
```
╔══════════════════════════════════════════════════════╗
║           ZipX Unit Test Runner  v1.0                ║
╚══════════════════════════════════════════════════════╝
...
  Results: 69 passed / 0 failed / 69 total
```

---

## Troubleshooting

### "cmake not found"
Add CMake's `bin/` directory to your PATH, or use the full path to `cmake.exe`.

### "g++: command not found"
Add the compiler's `bin/` to PATH. For WinLibs:
```powershell
$env:PATH = "C:\...\mingw64\bin;$env:PATH"
```

### Compilation errors mentioning `std::span` or `std::optional`
Ensure you are using C++20. The CMakeLists.txt sets this automatically, but double-check:
```
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
```

### "Integrity check failed" on decompression
The input `.zipx` file may be corrupted or was produced by a different version. Re-compress the original file.
