// CHIP-8 machine state and interpreter core. No SDL or I/O in here.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace chip8 {

constexpr int kDisplayWidth = 64;
constexpr int kDisplayHeight = 32;
constexpr std::size_t kMemorySize = 4096;
constexpr std::uint16_t kProgramStart = 0x200;
constexpr std::uint16_t kFontStart = 0x050;
constexpr int kFontGlyphBytes = 5;  // each hex digit is 4x5 pixels, one byte per row

enum class StepResult { Ok, UnknownOpcode };

class Chip8 {
public:
    Chip8();

    // Clears everything, reloads the built-in font and puts PC at 0x200.
    void reset();

    // Copies a program to 0x200. Returns false if it doesn't fit.
    bool loadProgram(std::span<const std::uint8_t> program);

    // Fetches, decodes and executes one instruction.
    StepResult step();

    bool pixel(int x, int y) const { return display[y * kDisplayWidth + x] != 0; }

    // Machine state is public so the debugger and tests can read it directly.
    std::array<std::uint8_t, kMemorySize> memory{};
    std::array<std::uint8_t, 16> v{};  // V0..VF
    std::uint16_t i = 0;
    std::uint16_t pc = kProgramStart;
    std::array<std::uint16_t, 16> stack{};
    std::uint8_t sp = 0;
    std::uint8_t delayTimer = 0;
    std::uint8_t soundTimer = 0;
    std::array<std::uint8_t, kDisplayWidth * kDisplayHeight> display{};  // 0 or 1 per pixel
    std::uint16_t lastOpcode = 0;

private:
    void drawSprite(int vx, int vy, int rows);
};

}  // namespace chip8
