# Chip8 - a CHIP-8 emulator. Copyright (c) 2026 Tiny Moosh Games Inc.
cmake_minimum_required(VERSION 3.24)
project(Chip8 VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Link the Visual C++ runtime into the program (/MT), so chip8.exe runs on PCs
# that don't have the Visual C++ Redistributable installed. The policy default
# makes SDL's build (which asks for an older CMake) follow the same setting.
set(CMAKE_POLICY_DEFAULT_CMP0091 NEW)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(SDL_FORCE_STATIC_VCRT ON CACHE BOOL "" FORCE)

include(FetchContent)

# SDL2, downloaded into build/ and linked statically (no DLL, nothing installed).
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
set(SDL2_DISABLE_SDL2MAIN ON CACHE BOOL "" FORCE)
set(SDL2_DISABLE_INSTALL ON CACHE BOOL "" FORCE)
set(SDL2_DISABLE_UNINSTALL ON CACHE BOOL "" FORCE)
FetchContent_Declare(SDL2
    URL https://github.com/libsdl-org/SDL/releases/download/release-2.30.10/SDL2-2.30.10.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(SDL2)

# Warnings for our own code only (not SDL's).
if(MSVC)
    set(CHIP8_WARNINGS /W4 /permissive- /utf-8)
else()
    set(CHIP8_WARNINGS -Wall -Wextra -Wpedantic)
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
add_library(chip8_core STATIC src/core/chip8.cpp src/core/debugger.cpp src/core/input_script.cpp src/core/settings.cpp)
target_include_directories(chip8_core PUBLIC src ${CHIP8_GENERATED})
target_compile_options(chip8_core PRIVATE ${CHIP8_WARNINGS})

# Assembler and disassembler for CHIP-8 programs.
add_library(chip8_asm STATIC src/asm/assembler.cpp src/asm/disassembler.cpp)
target_include_directories(chip8_asm PUBLIC src)
target_compile_options(chip8_asm PRIVATE ${CHIP8_WARNINGS})

# Drawing and PNG output: plain pixel buffers, no SDL. The views (screen,
# debugger, handheld shell) and their pixel font live here too.
add_library(chip8_gfx STATIC src/gfx/png.cpp src/gfx/screen.cpp src/gfx/font.cpp src/gfx/debug_view.cpp
                             src/gfx/view.cpp src/gfx/picker_view.cpp src/gfx/shell_view.cpp)
target_link_libraries(chip8_gfx PUBLIC chip8_core chip8_asm)  # the debugger view disassembles
target_compile_options(chip8_gfx PRIVATE ${CHIP8_WARNINGS})

# Front-end pieces that can be tested without opening a window: the keyboard
# map, ROM file loading, the beep's waveform, the cartridge picker and the
# session that starts and resets programs.
add_library(chip8_frontend STATIC src/app/keymap.cpp src/app/rom_file.cpp src/app/tone.cpp src/app/catalog.cpp
                                  src/app/session.cpp)
target_link_libraries(chip8_frontend PUBLIC chip8_gfx SDL2::SDL2-static)  # gfx for the picker's screen
target_compile_options(chip8_frontend PRIVATE ${CHIP8_WARNINGS})

add_executable(chip8 src/app/main.cpp src/app/window.cpp)
target_link_libraries(chip8 PRIVATE chip8_gfx chip8_asm chip8_frontend)
target_compile_options(chip8 PRIVATE ${CHIP8_WARNINGS})

option(CHIP8_BUILD_TESTS "Build the unit tests" ON)
if(CHIP8_BUILD_TESTS)
    # Header only: SOURCE_SUBDIR points at a folder with no CMakeLists, so
    # doctest is downloaded into build/ but its own build files aren't used.
    FetchContent_Declare(doctest
        URL https://github.com/doctest/doctest/archive/refs/tags/v2.4.11.tar.gz
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        SOURCE_SUBDIR header-only)
    FetchContent_MakeAvailable(doctest)

    enable_testing()
    add_executable(chip8_tests tests/test_main.cpp tests/test_core.cpp tests/test_demos.cpp tests/test_input.cpp
                               tests/test_png.cpp tests/test_assembler.cpp tests/test_selftest.cpp
                               tests/test_frontend.cpp tests/test_quirks.cpp tests/test_games.cpp
                               tests/test_debug_view.cpp tests/test_disassembler.cpp
                               tests/test_debugger.cpp tests/test_picker.cpp tests/test_shell_view.cpp)
    target_include_directories(chip8_tests PRIVATE ${doctest_SOURCE_DIR})
    target_link_libraries(chip8_tests PRIVATE chip8_gfx chip8_asm chip8_frontend)
    target_compile_options(chip8_tests PRIVATE ${CHIP8_WARNINGS})
    target_compile_definitions(chip8_tests PRIVATE CHIP8_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME chip8_tests COMMAND chip8_tests)
endif()
