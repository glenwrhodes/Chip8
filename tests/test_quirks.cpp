// Copyright (c) 2026 Tiny Moosh Games Inc.
#include <doctest/doctest.h>

#include <vector>

#include "asm/assembler.h"
#include "core/chip8.h"
#include "core/demo_programs.h"
#include "core/input_script.h"
#include "core/settings.h"

using chip8::Chip8;
using chip8::Quirks;
using chip8::Settings;

namespace {

Chip8 machineWith(std::initializer_list<std::uint16_t> opcodes, const Quirks& quirks) {
    std::vector<std::uint8_t> bytes;
    for (auto op : opcodes) {
        bytes.push_back(static_cast<std::uint8_t>(op >> 8));
        bytes.push_back(static_cast<std::uint8_t>(op & 0xFF));
    }
    Chip8 m;
    m.quirks = quirks;
    REQUIRE(m.loadProgram(bytes));
    return m;
}

void steps(Chip8& m, int n) {
    for (int k = 0; k < n; ++k) REQUIRE(m.step() == chip8::StepResult::Ok);
}

}  // namespace

TEST_CASE("the default quirks are the COSMAC VIP's") {
    CHECK(Chip8().quirks == Quirks::vip());
    CHECK(Quirks::vip().logicResetsVF);
    CHECK(Quirks::vip().clipSprites);
}

TEST_CASE("logic-vf off: OR keeps VF") {
    Quirks q;
    q.logicResetsVF = false;
    auto m = machineWith({0x6F07, 0x6101, 0x6202, 0x8121}, q);
    steps(m, 4);
    CHECK(m.v[1] == 3);
    CHECK(m.v[0xF] == 7);
}

TEST_CASE("shift-vy off: 8XY6 and 8XYE shift VX in place") {
    Quirks q;
    q.shiftUsesVY = false;
    auto m = machineWith({0x6105, 0x62F0, 0x8126, 0x6381, 0x832E}, q);
    steps(m, 3);
    CHECK(m.v[1] == 2);  // 5 >> 1, VY ignored
    CHECK(m.v[0xF] == 1);
    steps(m, 2);
    CHECK(m.v[3] == 2);  // 0x81 << 1
    CHECK(m.v[0xF] == 1);
}

TEST_CASE("loadstore-i off: FX55 and FX65 leave I alone") {
    Quirks q;
    q.loadStoreMovesI = false;
    auto m = machineWith({0xA300, 0xF255, 0xF365}, q);
    steps(m, 2);
    CHECK(m.i == 0x300);
    steps(m, 1);
    CHECK(m.i == 0x300);
}

TEST_CASE("clip off: a sprite past the right or bottom edge wraps round") {
    Quirks q;
    q.clipSprites = false;
    // "0" glyph (4 wide, 5 tall) at (62, 30): wraps to x 0-1 and y 0-2.
    auto m = machineWith({0x6000, 0xF029, 0x613E, 0x621E, 0xD125}, q);
    steps(m, 5);
    CHECK(m.pixel(62, 30));
    CHECK(m.pixel(1, 30));   // top row wrapped across x
    CHECK(m.pixel(62, 2));   // bottom row wrapped to y = 2
    CHECK(m.pixel(1, 2));
}

TEST_CASE("jump-vx on: BXNN adds VX instead of V0") {
    Quirks q;
    q.jumpUsesVX = true;
    auto m = machineWith({0x6004, 0x6310, 0xB300}, q);
    steps(m, 3);
    CHECK(m.pc == 0x310);
}

TEST_CASE("display-wait on: a sprite draw ends the frame") {
    Quirks q;
    q.displayWait = true;
    // Draw, then 6 loads. Without the wait a 12-instruction frame would run them all.
    auto m = machineWith({0x6000, 0xF029, 0xD005, 0x6101, 0x6201, 0x6301}, q);
    REQUIRE(m.runFrame(12) == chip8::StepResult::Ok);
    CHECK(m.pc == 0x206);  // stopped right after the draw
    CHECK(m.v[1] == 0);
    REQUIRE(m.runFrame(3) == chip8::StepResult::Ok);
    CHECK(m.v[3] == 1);
}

TEST_CASE("settings: presets, speed and single quirks, with errors naming the line") {
    Settings s;
    std::string error;
    REQUIRE(chip8::parseSettings("# made in Octo\nquirks octo\nspeed 15   # faster\n\ndisplay-wait on\n", s, error));
    Quirks expected = Quirks::octo();
    expected.displayWait = true;
    CHECK(s.quirks == expected);
    CHECK(s.speed == 15);

    Settings plain;
    REQUIRE(chip8::parseSettings("quirks octo\nspeed 30\n", plain, error));
    CHECK(chip8::describe(plain) == "speed 30, quirks: octo");

    CHECK_FALSE(chip8::parseSettings("speed 15\nquirks nes\n", s, error));
    CHECK(error == "line 2: unknown quirks preset 'nes' (use vip or octo)");
    CHECK_FALSE(chip8::parseSettings("clip maybe\n", s, error));
    CHECK(error == "line 1: clip must be on or off");
    CHECK_FALSE(chip8::parseSettings("speed 0\n", s, error));
    CHECK_FALSE(chip8::parseSettings("colour green\n", s, error));
    CHECK(error == "line 1: unknown setting 'colour'");
}

TEST_CASE("the self-test under octo quirks fails exactly the VIP-only behaviours") {
    chip8asm::Assembly a;
    std::string error;
    REQUIRE(chip8asm::assemble(chip8::programs::selftestSource, a, error));
    chip8::InputScript script;
    REQUIRE(chip8::parseInputScript(chip8::kSelfTestInput, script, error));
    chip8::InputPlayer input(script);
    Chip8 m;
    m.quirks = Quirks::octo();
    REQUIRE(m.loadProgram(a.bytes));
    for (int f = 0; f < chip8::kSelfTestFrames; ++f) {
        input.apply(f, m);
        REQUIRE(m.runFrame() == chip8::StepResult::Ok);
    }
    std::vector<int> failed;
    for (int k = 0; k < 35; ++k) {
        if (m.memory[a.symbols.at("results") + k] != 1) failed.push_back(k);
    }
    // 8XY1, 8XY2, 8XY3 (VF kept) and DXYN (wraps instead of clipping).
    CHECK(failed == std::vector<int>{11, 12, 13, 23});
}
