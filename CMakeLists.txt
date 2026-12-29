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

# CHIP-8 programs written in assembly (programs/*.asm) are built into the app
# as text: each becomes a generated header with the source as a char array.
set(CHIP8_GENERATED ${CMAKE_CURRENT_BINARY_DIR}/generated)
function(embed_program name file)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${file})
    file(READ ${file} hex HEX)
    string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," PROGRAM_BYTES "${hex}")
    set(PROGRAM_NAME ${name})
    configure_file(${CMAKE_CURRENT_SOURCE_DIR}/src/core/program_source.h.in
                   ${CHIP8_GENERATED}/programs/${name}_source.h @ONLY)
endfunction()
embed_program(selftest ${CMAKE_CURRENT_SOURCE_DIR}/programs/selftest.asm)

# Emulator core: no SDL, no I/O.
add_library(chip8_core STATIC src/core/chip8.cpp src/core/input_script.cpp)
target_include_directories(chip8_core PUBLIC src ${CHIP8_GENERATED})

# Assembler for CHIP-8 programs.
add_library(chip8_asm STATIC src/asm/assembler.cpp)
target_include_directories(chip8_asm PUBLIC src)

# Drawing and PNG output: plain pixel buffers, no SDL.
add_library(chip8_gfx STATIC src/gfx/png.cpp src/gfx/screen.cpp)
target_link_libraries(chip8_gfx PUBLIC chip8_core)

add_executable(chip8 src/app/main.cpp)
target_link_libraries(chip8 PRIVATE chip8_gfx chip8_asm)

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
    add_executable(chip8_tests tests/test_main.cpp tests/test_core.cpp tests/test_demos.cpp tests/test_input.cpp
                               tests/test_png.cpp tests/test_assembler.cpp tests/test_selftest.cpp)
    target_include_directories(chip8_tests PRIVATE ${doctest_SOURCE_DIR})
    target_link_libraries(chip8_tests PRIVATE chip8_gfx chip8_asm)
    add_test(NAME chip8_tests COMMAND chip8_tests)
endif()
