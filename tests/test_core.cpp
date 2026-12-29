// Copyright (c) 2026 Tiny Moosh Games Inc.
#include <doctest/doctest.h>

#include <vector>

#include "core/chip8.h"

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

TEST_CASE("2NNN calls and 00EE returns") {
    // 200: call 300 ... 300: V0 = 7, return
    auto m = machineWith({0x2300});
    m.memory[0x300] = 0x60;
    m.memory[0x301] = 0x07;
    m.memory[0x302] = 0x00;
    m.memory[0x303] = 0xEE;

    m.step();
    CHECK(m.pc == 0x300);
    CHECK(m.sp == 1);
    CHECK(m.stack[0] == 0x202);  // return address is the instruction after the call
    m.step();
    CHECK(m.v[0] == 7);
    m.step();
    CHECK(m.pc == 0x202);
    CHECK(m.sp == 0);
}

TEST_CASE("nested calls are limited to 16 and a stray return is caught") {
    auto deep = machineWith({0x2200});  // calls itself forever
    for (int n = 0; n < chip8::kStackDepth; ++n) REQUIRE(deep.step() == StepResult::Ok);
    CHECK(deep.step() == StepResult::StackOverflow);

    auto stray = machineWith({0x00EE});
    CHECK(stray.step() == StepResult::StackUnderflow);
}

TEST_CASE("3XNN skips when equal, 4XNN skips when not equal") {
    // V1 = 5, then each skip test is followed by a 2-byte instruction to skip over.
    auto m = machineWith({0x6105, 0x3105, 0x0000, 0x3106, 0x4105, 0x4106});
    m.step();
    m.step();
    CHECK(m.pc == 0x206);  // 3105: equal, skipped
    m.step();
    CHECK(m.pc == 0x208);  // 3106: not equal, no skip
    m.step();
    CHECK(m.pc == 0x20A);  // 4105: equal, no skip
    m.step();
    CHECK(m.pc == 0x20E);  // 4106: not equal, skipped
}

TEST_CASE("7XNN adds, wrapping at 256, and leaves VF alone") {
    auto m = machineWith({0x6FAA, 0x60FE, 0x7003, 0x7001});
    for (int n = 0; n < 3; ++n) m.step();
    CHECK(m.v[0] == 0x01);  // 0xFE + 3 wraps
    CHECK(m.v[0xF] == 0xAA);
    m.step();
    CHECK(m.v[0] == 0x02);
}

TEST_CASE("8XY0 copies a register and ANNN sets I") {
    auto m = machineWith({0x6342, 0x8530, 0xA123});
    for (int n = 0; n < 3; ++n) m.step();
    CHECK(m.v[5] == 0x42);
    CHECK(m.v[3] == 0x42);
    CHECK(m.i == 0x123);
}

TEST_CASE("FX15 sets the delay timer, FX07 reads it, and it counts down at each tick") {
    auto m = machineWith({0x6403, 0xF415, 0xF707});
    for (int n = 0; n < 3; ++n) m.step();
    CHECK(m.delayTimer == 3);
    CHECK(m.v[7] == 3);
    m.tickTimers();
    m.tickTimers();
    CHECK(m.delayTimer == 1);
    m.tickTimers();
    m.tickTimers();  // stops at 0, doesn't wrap
    CHECK(m.delayTimer == 0);
}

TEST_CASE("runFrame runs a frame of instructions, then ticks the timers once") {
    auto m = machineWith({0x6005, 0xF015, 0x1204});  // set DT = 5, then loop
    m.runFrame(12);
    CHECK(m.delayTimer == 4);
    m.runFrame(12);
    CHECK(m.delayTimer == 3);
}
