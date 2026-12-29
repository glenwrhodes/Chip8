// Copyright (c) 2026 Tiny Moosh Games Inc.
#include <doctest/doctest.h>

#include <set>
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

TEST_CASE("encodings that aren't CHIP-8 instructions are reported") {
    for (std::uint16_t op : std::initializer_list<std::uint16_t>{0xE0FF, 0xF0FF, 0x5121, 0x9121, 0x8128}) {
        CAPTURE(op);
        auto m = machineWith({op});
        CHECK(m.step() == StepResult::UnknownOpcode);
        CHECK(m.lastOpcode == op);
    }
}

TEST_CASE("0NNN (machine-code call) is ignored") {
    auto m = machineWith({0x0123});
    CHECK(m.step() == StepResult::Ok);
    CHECK(m.pc == 0x202);
}

TEST_CASE("5XY0 skips when VX == VY, 9XY0 when VX != VY") {
    // V1 = V2 = 7, V3 = 8
    auto m = machineWith({0x6107, 0x6207, 0x6308, 0x5120, 0x0000, 0x5130, 0x9120, 0x9130});
    for (int n = 0; n < 4; ++n) m.step();
    CHECK(m.pc == 0x20A);  // 5120: equal, skipped
    m.step();
    CHECK(m.pc == 0x20C);  // 5130: not equal, no skip
    m.step();
    CHECK(m.pc == 0x20E);  // 9120: equal, no skip
    m.step();
    CHECK(m.pc == 0x212);  // 9130: not equal, skipped
}

TEST_CASE("BNNN jumps to NNN + V0") {
    auto m = machineWith({0x6004, 0xB300});
    m.step();
    m.step();
    CHECK(m.pc == 0x304);
}

TEST_CASE("CXNN masks a random byte, and the same seed gives the same numbers") {
    auto run = [](std::uint32_t seed) {
        Chip8 m;
        m.seedRandom(seed);
        std::vector<std::uint8_t> program;
        for (int n = 0; n < 32; ++n) {
            program.push_back(0xC0);
            program.push_back(0xFF);
        }
        REQUIRE(m.loadProgram(program));
        std::vector<std::uint8_t> values;
        for (int n = 0; n < 32; ++n) {
            m.step();
            values.push_back(m.v[0]);
        }
        return values;
    };
    const auto a = run(1234);
    CHECK(a == run(1234));
    CHECK(a != run(99));
    CHECK(std::set<std::uint8_t>(a.begin(), a.end()).size() > 20);  // not stuck on a few values

    auto masked = machineWith({0xC50F});
    masked.step();
    CHECK(masked.v[5] <= 0x0F);
}

TEST_CASE("EX9E skips if key VX is down, EXA1 if it is up") {
    auto m = machineWith({0x6A0C, 0xEA9E, 0x0000, 0xEAA1, 0x0000});
    m.setKey(0xC, true);
    m.step();
    m.step();
    CHECK(m.pc == 0x206);  // C down: EX9E skips
    m.step();
    CHECK(m.pc == 0x208);  // C down: EXA1 doesn't skip

    auto up = machineWith({0x6A0C, 0xEA9E, 0xEAA1});
    up.step();
    up.step();
    CHECK(up.pc == 0x204);  // C up: EX9E doesn't skip
    up.step();
    CHECK(up.pc == 0x208);  // C up: EXA1 skips
}

TEST_CASE("FX0A waits for a key to go down and up, timers keep running") {
    auto m = machineWith({0x6005, 0xF015, 0xF30A, 0x6401});
    m.step();
    m.step();
    REQUIRE(m.runFrame(12) == StepResult::Ok);  // no key: stuck on FX0A
    CHECK(m.pc == 0x204);
    CHECK(m.delayTimer == 4);  // but the timer still ticked

    m.setKey(0x9, true);
    m.runFrame(12);
    CHECK(m.pc == 0x204);  // down isn't enough, it waits for the release

    m.setKey(0x9, false);
    m.step();
    CHECK(m.v[3] == 0x9);
    CHECK(m.pc == 0x206);
    m.step();
    CHECK(m.v[4] == 1);
}

TEST_CASE("FX18 sets the sound timer, which counts down with the delay timer") {
    auto m = machineWith({0x6002, 0xF018});
    m.step();
    m.step();
    CHECK(m.soundTimer == 2);
    m.tickTimers();
    m.tickTimers();
    m.tickTimers();
    CHECK(m.soundTimer == 0);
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

namespace {
// Sets V1 = a, V2 = b (and VF = 0x77 to see it change), runs one 8-group opcode.
Chip8 runAlu(std::uint16_t opcode, std::uint8_t a, std::uint8_t b) {
    auto m = machineWith({static_cast<std::uint16_t>(0x6100 | a), static_cast<std::uint16_t>(0x6200 | b), 0x6F77, opcode});
    for (int n = 0; n < 4; ++n) REQUIRE(m.step() == StepResult::Ok);
    return m;
}
}  // namespace

TEST_CASE("8XY1, 8XY2, 8XY3: OR, AND, XOR reset VF to 0 (COSMAC VIP)") {
    auto orM = runAlu(0x8121, 0b1100'0000, 0b1010'0000);
    CHECK(orM.v[1] == 0b1110'0000);
    CHECK(orM.v[0xF] == 0);
    auto andM = runAlu(0x8122, 0b1100'0000, 0b1010'0000);
    CHECK(andM.v[1] == 0b1000'0000);
    CHECK(andM.v[0xF] == 0);
    auto xorM = runAlu(0x8123, 0b1100'0000, 0b1010'0000);
    CHECK(xorM.v[1] == 0b0110'0000);
    CHECK(xorM.v[0xF] == 0);
}

TEST_CASE("8XY4 adds with VF = carry") {
    auto noCarry = runAlu(0x8124, 200, 55);
    CHECK(noCarry.v[1] == 255);
    CHECK(noCarry.v[0xF] == 0);
    auto carry = runAlu(0x8124, 200, 56);
    CHECK(carry.v[1] == 0);
    CHECK(carry.v[0xF] == 1);
}

TEST_CASE("8XY5 subtracts VY from VX with VF = not borrow") {
    auto noBorrow = runAlu(0x8125, 10, 10);
    CHECK(noBorrow.v[1] == 0);
    CHECK(noBorrow.v[0xF] == 1);  // equal counts as no borrow
    auto borrow = runAlu(0x8125, 10, 11);
    CHECK(borrow.v[1] == 255);
    CHECK(borrow.v[0xF] == 0);
}

TEST_CASE("8XY7 sets VX = VY - VX with VF = not borrow") {
    auto noBorrow = runAlu(0x8127, 3, 10);
    CHECK(noBorrow.v[1] == 7);
    CHECK(noBorrow.v[0xF] == 1);
    auto borrow = runAlu(0x8127, 10, 3);
    CHECK(borrow.v[1] == 249);
    CHECK(borrow.v[0xF] == 0);
}

TEST_CASE("8XY6 shifts VY right into VX, VF = bit shifted out (COSMAC VIP)") {
    auto odd = runAlu(0x8126, 0xFF, 0b0000'0101);  // VX's old value is ignored
    CHECK(odd.v[1] == 0b0000'0010);
    CHECK(odd.v[0xF] == 1);
    auto even = runAlu(0x8126, 0, 0b0000'0100);
    CHECK(even.v[1] == 0b0000'0010);
    CHECK(even.v[0xF] == 0);
}

TEST_CASE("8XYE shifts VY left into VX, VF = bit shifted out (COSMAC VIP)") {
    auto high = runAlu(0x812E, 0, 0b1000'0001);
    CHECK(high.v[1] == 0b0000'0010);
    CHECK(high.v[0xF] == 1);
    auto low = runAlu(0x812E, 0xFF, 0b0100'0000);
    CHECK(low.v[1] == 0b1000'0000);
    CHECK(low.v[0xF] == 0);
}

TEST_CASE("with VF as the target, the flag wins over the result") {
    auto add = machineWith({0x6FC8, 0x6264, 0x8F24});  // VF = 200, V2 = 100, VF += V2
    for (int n = 0; n < 3; ++n) add.step();
    CHECK(add.v[0xF] == 1);  // carry, not the sum (44)
    auto sub = machineWith({0x6F05, 0x6203, 0x8F25});  // VF = 5 - 3
    for (int n = 0; n < 3; ++n) sub.step();
    CHECK(sub.v[0xF] == 1);  // no borrow, not the difference (2)
}

TEST_CASE("an unused 8XY_ variant is reported as unknown") {
    auto m = machineWith({0x8128});
    CHECK(m.step() == StepResult::UnknownOpcode);
}

TEST_CASE("FX1E adds VX to I and leaves VF alone") {
    auto m = machineWith({0xA300, 0x6310, 0x6F09, 0xF31E});
    for (int n = 0; n < 4; ++n) m.step();
    CHECK(m.i == 0x310);
    CHECK(m.v[0xF] == 9);
}

TEST_CASE("FX33 stores VX as hundreds, tens, ones at I") {
    auto m = machineWith({0xA300, 0x65FE, 0xF533});  // 254
    for (int n = 0; n < 3; ++n) m.step();
    CHECK(m.memory[0x300] == 2);
    CHECK(m.memory[0x301] == 5);
    CHECK(m.memory[0x302] == 4);
    CHECK(m.i == 0x300);  // I is not moved
}

TEST_CASE("FX55 stores V0..VX and FX65 loads them; both leave I at I + X + 1 (COSMAC VIP)") {
    auto m = machineWith({0x600A, 0x610B, 0x620C, 0x630D, 0xA300, 0xF255});
    for (int n = 0; n < 6; ++n) m.step();
    CHECK(m.memory[0x300] == 0x0A);
    CHECK(m.memory[0x301] == 0x0B);
    CHECK(m.memory[0x302] == 0x0C);
    CHECK(m.memory[0x303] == 0x00);  // V3 not stored
    CHECK(m.i == 0x303);

    auto load = machineWith({0x63EE, 0xA400, 0xF265});
    load.memory[0x400] = 1;
    load.memory[0x401] = 2;
    load.memory[0x402] = 3;
    for (int n = 0; n < 3; ++n) load.step();
    CHECK(load.v[0] == 1);
    CHECK(load.v[1] == 2);
    CHECK(load.v[2] == 3);
    CHECK(load.v[3] == 0xEE);  // V3 not loaded
    CHECK(load.i == 0x403);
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
