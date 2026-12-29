// Tests that run the built-in programs frame by frame, as the app does.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#include <doctest/doctest.h>

#include <algorithm>
#include <cstdlib>
#include <vector>

#include "core/chip8.h"
#include "core/demo_programs.h"

using chip8::Chip8;
using chip8::StepResult;

namespace {

int litPixels(const Chip8& m) {
    int count = 0;
    for (auto p : m.display) count += p;
    return count;
}

struct Box {
    int minX = 999, minY = 999, maxX = -1, maxY = -1;
};

Box litBox(const Chip8& m) {
    Box box;
    for (int y = 0; y < chip8::kDisplayHeight; ++y) {
        for (int x = 0; x < chip8::kDisplayWidth; ++x) {
            if (!m.pixel(x, y)) continue;
            box.minX = std::min(box.minX, x);
            box.maxX = std::max(box.maxX, x);
            box.minY = std::min(box.minY, y);
            box.maxY = std::max(box.maxY, y);
        }
    }
    return box;
}

}  // namespace

TEST_CASE("digits draws 1 2 3 and then loops in place") {
    Chip8 m;
    REQUIRE(m.loadProgram(chip8::kDigitsDemo));
    for (int f = 0; f < 10; ++f) REQUIRE(m.runFrame() == StepResult::Ok);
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

TEST_CASE("bounce: the ball is whole in every frame, moves steadily and bounces off all four edges") {
    Chip8 m;
    REQUIRE(m.loadProgram(chip8::kBounceDemo));

    std::vector<Box> frames;
    for (int f = 0; f < 600; ++f) {  // 10 seconds
        REQUIRE(m.runFrame() == StepResult::Ok);
        // The ball is a 4x4 sprite with 12 lit pixels, never half-drawn or missing.
        REQUIRE(litPixels(m) == 12);
        const Box box = litBox(m);
        REQUIRE(box.maxX - box.minX == 3);
        REQUIRE(box.maxY - box.minY == 3);
        frames.push_back(box);
    }

    // Steady speed: exactly one pixel per axis every 2 frames.
    for (std::size_t f = 2; f < frames.size(); ++f) {
        CHECK(std::abs(frames[f].minX - frames[f - 2].minX) == 1);
        CHECK(std::abs(frames[f].minY - frames[f - 2].minY) == 1);
    }

    // It reaches every edge and stays on screen.
    int minX = 999, maxX = -1, minY = 999, maxY = -1;
    for (const auto& b : frames) {
        minX = std::min(minX, b.minX);
        maxX = std::max(maxX, b.maxX);
        minY = std::min(minY, b.minY);
        maxY = std::max(maxY, b.maxY);
    }
    CHECK(minX == 0);
    CHECK(maxX == chip8::kDisplayWidth - 1);
    CHECK(minY == 0);
    CHECK(maxY == chip8::kDisplayHeight - 1);

    // Shows the ball at (40, 20) for one step (2 frames), then heads right and down.
    CHECK(frames[0].minX == chip8::kBounceStartX);
    CHECK(frames[0].minY == chip8::kBounceStartY);
    CHECK(frames[1].minX == chip8::kBounceStartX);
    CHECK(frames[2].minX == chip8::kBounceStartX + 1);
    CHECK(frames[2].minY == chip8::kBounceStartY + 1);
}
