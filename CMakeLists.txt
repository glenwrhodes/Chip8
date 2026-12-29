# Chip8 - a CHIP-8 emulator. Copyright (c) 2026 Tiny Moosh Games Inc.
cmake_minimum_required(VERSION 3.24)
project(Chip8 VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /permissive- /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Emulator core: no SDL, no I/O.
add_library(chip8_core STATIC src/core/chip8.cpp src/core/input_script.cpp)
target_include_directories(chip8_core PUBLIC src)

# Drawing and PNG output: plain pixel buffers, no SDL.
add_library(chip8_gfx STATIC src/gfx/png.cpp src/gfx/screen.cpp)
target_link_libraries(chip8_gfx PUBLIC chip8_core)

add_executable(chip8 src/app/main.cpp)
target_link_libraries(chip8 PRIVATE chip8_gfx)

option(CHIP8_BUILD_TESTS "Build the unit tests" ON)
if(CHIP8_BUILD_TESTS)
    include(FetchContent)
    # Header only: SOURCE_SUBDIR points at a folder with no CMakeLists, so
    # doctest is downloaded into build/ but its own build files aren't used.
    FetchContent_Declare(doctest
        URL https://github.com/doctest/doctest/archive/refs/tags/v2.4.11.tar.gz
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        SOURCE_SUBDIR header-only)
    FetchContent_MakeAvailable(doctest)

    enable_testing()
    add_executable(chip8_tests tests/test_main.cpp tests/test_core.cpp tests/test_demos.cpp tests/test_input.cpp tests/test_png.cpp)
    target_include_directories(chip8_tests PRIVATE ${doctest_SOURCE_DIR})
    target_link_libraries(chip8_tests PRIVATE chip8_gfx)
    add_test(NAME chip8_tests COMMAND chip8_tests)
endif()
