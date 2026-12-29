// Copyright (c) 2026 Tiny Moosh Games Inc.
#include <doctest/doctest.h>

#include <vector>

#include "core/chip8.h"
#include "core/demo_program.h"

using chip8::Chip8;
using chip8::StepResult;

namespace {

// Loads the given opcodes at 0x200.
Chip8 machineWith(std::initializer_list<std::uint16_t> opcodes) {
    std::vector<std::uint8_t> bytes;
    for (auto op : opcodes) {
        bytes.push_back(static_cast<std::uint8_t>(op >> 8));
        bytes.push_back(static_cast<std::uint8_t>(op & 0xFF));
    }
    Chip8 m;
    REQUIRE(m.loadProgram(bytes));
    return m;
}

int litPixels(const Chip8& m) {
    int count = 0;
    for (auto p : m.display) count += p;
    return count;
}

}  // namespace

TEST_CASE("reset puts PC at 0x200 and loads the font at 0x050") {
    Chip8 m;
    CHECK(m.pc == 0x200);
    CHECK(m.memory[0x050] == 0xF0);  // top row of "0"
    CHECK(m.memory[0x050 + 5] == 0x20);  // top row of "1"
    CHECK(m.memory[0x050 + 79] == 0x80);  // last row of "F"
}

TEST_CASE("loadProgram copies to 0x200 and rejects programs that don't fit") {
    Chip8 m;
    const std::vector<std::uint8_t> small = {0xAB, 0xCD};
    CHECK(m.loadProgram(small));
    CHECK(m.memory[0x200] == 0xAB);
    CHECK(m.memory[0x201] == 0xCD);

    const std::vector<std::uint8_t> tooBig(4096 - 0x200 + 1, 0);
    CHECK_FALSE(m.loadProgram(tooBig));
}

TEST_CASE("6XNN sets a register") {
    auto m = machineWith({0x6A42});
    CHECK(m.step() == StepResult::Ok);
    CHECK(m.v[0xA] == 0x42);
    CHECK(m.pc == 0x202);
}

TEST_CASE("1NNN jumps") {
    auto m = machineWith({0x1345});
    m.step();
    CHECK(m.pc == 0x345);
}

TEST_CASE("FX29 points I at the glyph for the low nibble of VX") {
    auto m = machineWith({0x630B, 0xF329, 0x6C1A, 0xFC29});
    m.step();
    m.step();
    CHECK(m.i == 0x050 + 0xB * 5);
    m.step();
    m.step();
    CHECK(m.i == 0x050 + 0xA * 5);  // 0x1A uses only the low nibble
}

TEST_CASE("DXYN draws a sprite, and drawing it again erases it and sets VF") {
    // V0 = 0 (glyph "0"), V1 = 10, V2 = 4; I = glyph; draw twice.
    auto m = machineWith({0x6000, 0x610A, 0x6204, 0xF029, 0xD125, 0xD125});
    for (int n = 0; n < 5; ++n) m.step();
    CHECK(m.v[0xF] == 0);
    CHECK(litPixels(m) == 14);  // "0" has 4+2+2+2+4 lit pixels
    CHECK(m.pixel(10, 4));
    CHECK(m.pixel(13, 4));
    CHECK_FALSE(m.pixel(11, 5));  // the hole in the middle of the 0

    m.step();
    CHECK(m.v[0xF] == 1);
    CHECK(litPixels(m) == 0);
}

TEST_CASE("DXYN clips at the right edge and wraps the start position") {
    // Glyph "0" at x = 62: only its two left columns fit.
    auto clip = machineWith({0x6000, 0x613E, 0x6200, 0xF029, 0xD125});
    for (int n = 0; n < 5; ++n) clip.step();
    CHECK(litPixels(clip) == 7);  // 2 + 1 + 1 + 1 + 2
    CHECK_FALSE(clip.pixel(0, 0));  // clipped, not wrapped

    // x = 64 + 3 wraps to 3.
    auto wrap = machineWith({0x6000, 0x6143, 0x6200, 0xF029, 0xD125});
    for (int n = 0; n < 5; ++n) wrap.step();
    CHECK(wrap.pixel(3, 0));
    CHECK(litPixels(wrap) == 14);
}

TEST_CASE("00E0 clears the screen") {
    auto m = machineWith({0x6000, 0xF029, 0xD005, 0x00E0});
    for (int n = 0; n < 3; ++n) m.step();
    REQUIRE(litPixels(m) > 0);
    CHECK(m.step() == StepResult::Ok);
    CHECK(litPixels(m) == 0);
}

TEST_CASE("an unimplemented opcode is reported") {
    auto m = machineWith({0xE09E});
    CHECK(m.step() == StepResult::UnknownOpcode);
    CHECK(m.lastOpcode == 0xE09E);
}

TEST_CASE("the demo program draws 1 2 3 and then loops in place") {
    Chip8 m;
    REQUIRE(m.loadProgram(chip8::kDemoProgram));
    for (int n = 0; n < 100; ++n) REQUIRE(m.step() == StepResult::Ok);
    CHECK(m.pc == 0x21C);
    // Each digit matches its font glyph at (24|30|36, 13).
    for (int digit = 1; digit <= 3; ++digit) {
        const int x0 = 24 + (digit - 1) * 6;
        for (int row = 0; row < 5; ++row) {
            const std::uint8_t bits = m.memory[0x050 + digit * 5 + row];
            for (int col = 0; col < 4; ++col) {
                CHECK(m.pixel(x0 + col, 13 + row) == ((bits & (0x80 >> col)) != 0));
            }
        }
    }
}
