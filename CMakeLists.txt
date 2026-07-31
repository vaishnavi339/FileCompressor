cmake_minimum_required(VERSION 3.20)
project(ZipX VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Include directory
include_directories(include)

# ─── Gather all non-main source files for reuse in both targets ───────────────
file(GLOB_RECURSE ZIPX_LIB_SOURCES
    "src/algorithms/*.cpp"
    "src/app/*.cpp"
    "src/cli/*.cpp"
    "src/file_management/*.cpp"
    "src/models/*.cpp"
    "src/services/*.cpp"
    "src/tui/*.cpp"
    "src/utilities/*.cpp"
)

# ─── Main executable ──────────────────────────────────────────────────────────
add_executable(zipx
    src/main.cpp
    ${ZIPX_LIB_SOURCES}
)

# ─── Unit test executable ─────────────────────────────────────────────────────
# Uses #include of .cpp test files in main_tests.cpp (unity build pattern)
# so we only need to list the test entry point here.
add_executable(zipx_tests
    tests/main_tests.cpp
    ${ZIPX_LIB_SOURCES}
)

target_include_directories(zipx_tests PRIVATE include tests)

# ─── Compiler warnings ────────────────────────────────────────────────────────
foreach(target zipx zipx_tests)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endforeach()

# ─── Enable CTest integration ─────────────────────────────────────────────────
enable_testing()
add_test(NAME ZipXUnitTests COMMAND zipx_tests)
