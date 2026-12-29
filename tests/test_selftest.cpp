// Runs the CHIP-8 self-test program (programs/selftest.asm) and checks both
// its own verdicts and the results grid it draws.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#include <doctest/doctest.h>

#include <array>
#include <string>

#include "asm/assembler.h"
#include "core/chip8.h"
#include "core/demo_programs.h"
#include "core/input_script.h"

using chip8::Chip8;
using chip8::StepResult;

namespace {

constexpr int kCount = 35;
constexpr int kEX9E = 24, kEXA1 = 25, kFX0A = 27, k8XY4 = 14;
constexpr std::array<int, kCount> kCellDigits = {0x0, 0x0, 0x0, 0x1, 0x2, 0x3, 0x4, 0x5, 0x6, 0x7, 0x8, 0x8,
                                                 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x9, 0xA, 0xB, 0xC, 0xD,
                                                 0xE, 0xE, 0xF, 0xF, 0xF, 0xF, 0xF, 0xF, 0xF, 0xF, 0xF};

enum class Cell { Pass, Fail, Pending };

chip8asm::Assembly assembleSelfTest() {
    chip8asm::Assembly a;
    std::string error;
    INFO(error);
    REQUIRE(chip8asm::assemble(chip8::programs::selftestSource, a, error));
    return a;
}

struct Run {
    Chip8 machine;
    bool soundPlayed = false;
};

// Runs the self-test for `frames` frames with the given input script.
void runSelfTest(Run& run, const std::vector<std::uint8_t>& bytes, std::string_view script, int frames) {
    chip8::InputScript input;
    std::string error;
    REQUIRE(chip8::parseInputScript(script, input, error));
    chip8::InputPlayer player(input);
    REQUIRE(run.machine.loadProgram(bytes));
    for (int f = 0; f < frames; ++f) {
        player.apply(f, run.machine);
        REQUIRE(run.machine.runFrame() == StepResult::Ok);
        run.soundPlayed |= run.machine.soundTimer > 0;
    }
}

std::array<int, kCount> results(const Chip8& m, const chip8asm::Assembly& a) {
    std::array<int, kCount> out{};
    for (int k = 0; k < kCount; ++k) out[k] = m.memory[a.symbols.at("results") + k];
    return out;
}

// The screen the self-test should draw for the given cell states.
std::array<std::uint8_t, 64 * 32> expectedGrid(const Chip8& m, const std::array<Cell, kCount>& cells) {
    std::array<std::uint8_t, 64 * 32> screen{};
    auto xorPixel = [&](int x, int y) { screen[y * 64 + x] ^= 1; };
    for (int k = 0; k < kCount; ++k) {
        const int x = 3 + (k % 7) * 9, y = 1 + (k / 7) * 6;
        if (cells[k] == Cell::Pending) {
            const std::array<std::uint8_t, 5> checker = {0xA0, 0x50, 0xA0, 0x50, 0xA0};
            for (int r = 0; r < 5; ++r)
                for (int c = 0; c < 4; ++c)
                    if (checker[r] & (0x80 >> c)) xorPixel(x + c, y + r);
            continue;
        }
        for (int r = 0; r < 5; ++r) {
            const std::uint8_t bits = m.memory[chip8::kFontStart + kCellDigits[k] * 5 + r];
            for (int c = 0; c < 4; ++c)
                if (bits & (0x80 >> c)) xorPixel(x + c, y + r);
        }
        if (cells[k] == Cell::Fail) {  // 6 x 7 block from (x-1, y-1)
            for (int r = 0; r < 7; ++r)
                for (int c = 0; c < 6; ++c) xorPixel(x - 1 + c, y - 1 + r);
        }
    }
    return screen;
}

}  // namespace

TEST_CASE("self-test: all 35 instructions pass, and the grid shows 35 plain digits") {
    const auto a = assembleSelfTest();
    Run run;
    runSelfTest(run, a.bytes, chip8::kSelfTestInput, chip8::kSelfTestFrames);

    const auto r = results(run.machine, a);
    for (int k = 0; k < kCount; ++k) {
        CAPTURE(k);
        CHECK(r[k] == 1);
    }
    std::array<Cell, kCount> cells;
    cells.fill(Cell::Pass);
    CHECK(run.machine.display == expectedGrid(run.machine, cells));
    CHECK(run.machine.pc == a.symbols.at("done"));
    CHECK(run.soundPlayed);  // FX18 can't be checked from inside; it is from here
}

TEST_CASE("self-test: a broken instruction shows as an inverted cell, the rest still pass") {
    auto a = assembleSelfTest();
    // Swap the ADD V1, V2 under test (8124) for OR V1, V2 (8121).
    const int at = a.symbols.at("t_8xy4_op") - chip8asm::kOrigin;
    REQUIRE(a.bytes[at] == 0x81);
    REQUIRE(a.bytes[at + 1] == 0x24);
    a.bytes[at + 1] = 0x21;

    Run run;
    runSelfTest(run, a.bytes, chip8::kSelfTestInput, chip8::kSelfTestFrames);
    const auto r = results(run.machine, a);
    std::array<Cell, kCount> cells;
    cells.fill(Cell::Pass);
    cells[k8XY4] = Cell::Fail;
    for (int k = 0; k < kCount; ++k) {
        CAPTURE(k);
        CHECK(r[k] == (k == k8XY4 ? 0 : 1));
    }
    CHECK(run.machine.display == expectedGrid(run.machine, cells));
}

TEST_CASE("self-test: without a key press the three key cells wait with a checker pattern") {
    const auto a = assembleSelfTest();
    Run run;
    runSelfTest(run, a.bytes, "", chip8::kSelfTestFrames);
    const auto r = results(run.machine, a);
    std::array<Cell, kCount> cells;
    cells.fill(Cell::Pass);
    for (int k : {kEX9E, kEXA1, kFX0A}) {
        cells[k] = Cell::Pending;
        CHECK(r[k] == 0);
    }
    CHECK(run.machine.display == expectedGrid(run.machine, cells));
}
