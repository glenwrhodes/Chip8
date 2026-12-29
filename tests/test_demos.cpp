// Tests that run the built-in programs frame by frame, as the app does.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#include <doctest/doctest.h>

#include <algorithm>
#include <cstdlib>
#include <vector>

#include "core/chip8.h"
#include "core/demo_programs.h"
#include "core/input_script.h"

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

// Reads the counter's three digit cells by matching them against the font.
// Returns -1 for a blank screen and -2 if the screen isn't exactly a 3-digit
// number (a half-drawn digit, or stray pixels anywhere else).
int readCounter(const Chip8& m) {
    if (litPixels(m) == 0) return -1;
    Chip8 expected;  // draw the candidate number on a clean machine and compare whole screens
    int value = 0;
    for (int d = 0; d < 3; ++d) {
        const int x0 = chip8::kCounterX + d * chip8::kCounterDigitSpacing;
        int digit = -1;
        for (int g = 0; g < 10 && digit < 0; ++g) {
            bool same = true;
            for (int row = 0; row < 5 && same; ++row) {
                const std::uint8_t bits = m.memory[chip8::kFontStart + g * 5 + row];
                for (int col = 0; col < 4 && same; ++col) {
                    same = m.pixel(x0 + col, chip8::kCounterY + row) == ((bits & (0x80 >> col)) != 0);
                }
            }
            if (same) digit = g;
        }
        if (digit < 0) return -2;
        value = value * 10 + digit;
        for (int row = 0; row < 5; ++row) {
            const std::uint8_t bits = m.memory[chip8::kFontStart + digit * 5 + row];
            for (int col = 0; col < 4; ++col) {
                if (bits & (0x80 >> col)) expected.display[(chip8::kCounterY + row) * chip8::kDisplayWidth + x0 + col] = 1;
            }
        }
    }
    return expected.display == m.display ? value : -2;
}

// The ship's four arms are the only lit pixels where x + y is odd (trail dots
// and stars sit where it's even). Finds them and returns the ship's centre,
// or false if they aren't exactly one whole plus shape.
bool findShip(const Chip8& m, int& cx, int& cy) {
    std::vector<std::pair<int, int>> arms;
    for (int y = 0; y < chip8::kDisplayHeight; ++y) {
        for (int x = 0; x < chip8::kDisplayWidth; ++x) {
            if ((x + y) % 2 == 1 && m.pixel(x, y)) arms.emplace_back(x, y);
        }
    }
    if (arms.size() != 4) return false;
    // In scan order: top arm, left arm, right arm, bottom arm.
    cx = arms[0].first;
    cy = arms[0].second + 1;
    return arms[1] == std::pair(cx - 1, cy) && arms[2] == std::pair(cx + 1, cy) && arms[3] == std::pair(cx, cy + 1);
}

int countEvenPixels(const Chip8& m) {
    int count = 0;
    for (int y = 0; y < chip8::kDisplayHeight; ++y) {
        for (int x = 0; x < chip8::kDisplayWidth; ++x) count += ((x + y) % 2 == 0 && m.pixel(x, y)) ? 1 : 0;
    }
    return count;
}

}  // namespace

TEST_CASE("ship: flies where the input script steers it, whole in every frame, leaving a trail") {
    chip8::InputScript script;
    std::string error;
    REQUIRE(chip8::parseInputScript("frame 20: press 8\n"    // down
                                    "frame 44: press 4\n"    // left
                                    "frame 100: press 2\n",  // up
                                    script, error));
    chip8::InputPlayer input(script);
    Chip8 m;
    REQUIRE(m.loadProgram(chip8::kShipDemo));

    // Directions taken, in order, with repeats collapsed: 'R', 'D', 'L', 'U'.
    std::string path;
    int lastX = -1, lastY = -1, lastMoveFrame = -1;
    for (int f = 0; f < 140; ++f) {
        input.apply(f, m);
        REQUIRE(m.runFrame() == StepResult::Ok);
        int cx = 0, cy = 0;
        CAPTURE(f);
        REQUIRE(findShip(m, cx, cy));
        if (lastX >= 0 && (cx != lastX || cy != lastY)) {
            const int dx = cx - lastX, dy = cy - lastY;
            REQUIRE(std::abs(dx) + std::abs(dy) == 2);  // one step, along one axis
            const char dir = dx > 0 ? 'R' : dx < 0 ? 'L' : dy > 0 ? 'D' : 'U';
            if (path.empty() || path.back() != dir) path += dir;
            // Steady speed: exactly one step every 4 frames.
            if (lastMoveFrame >= 0) REQUIRE(f - lastMoveFrame == chip8::kShipFramesPerStep);
            lastMoveFrame = f;
        } else if (lastMoveFrame >= 0) {
            REQUIRE(f - lastMoveFrame < chip8::kShipFramesPerStep);
        }
        lastX = cx;
        lastY = cy;
    }
    CHECK(path == "RDLU");
    // Started at the centre of (30, 14); 140 frames is 35 steps, one per 4 frames.
    // Every step leaves a trail dot, and the star is on screen too.
    CHECK(countEvenPixels(m) >= 30);
}

TEST_CASE("ship: flying into the star collects it and a new one appears at a random spot") {
    Chip8 m;
    REQUIRE(m.loadProgram(chip8::kShipDemo));
    for (int f = 0; f < 8; ++f) REQUIRE(m.runFrame() == StepResult::Ok);
    const int firstStarX = m.v[6], firstStarY = m.v[7];
    // The star's corners are lit.
    CHECK(m.pixel(firstStarX, firstStarY));

    // Autopilot: line up x first, then y, by holding one arrow key at a time.
    int collected = 0;
    int starX = firstStarX, starY = firstStarY;
    for (int f = 0; f < 3000 && collected < 3; ++f) {
        for (int k : {2, 4, 6, 8}) m.setKey(k, false);
        if (m.v[0] != m.v[6]) m.setKey(m.v[0] < m.v[6] ? 6 : 4, true);
        else if (m.v[1] != m.v[7]) m.setKey(m.v[1] < m.v[7] ? 8 : 2, true);
        REQUIRE(m.runFrame() == StepResult::Ok);
        if (m.v[6] != starX || m.v[7] != starY) {
            ++collected;
            starX = m.v[6];
            starY = m.v[7];
            CHECK(m.pixel(starX, starY));  // the new star is drawn
        }
    }
    CHECK(collected == 3);
}

TEST_CASE("counter shows 000, 001, 002 ... one per second, never half-drawn, wrapping after 255") {
    Chip8 m;
    REQUIRE(m.loadProgram(chip8::kCounterDemo));

    int firstShown = -1;
    for (int f = 0; f < 260 * 60; ++f) {  // a bit over 4 minutes, past the wrap at 256
        REQUIRE(m.runFrame() == StepResult::Ok);
        const int shown = readCounter(m);
        REQUIRE(shown != -2);
        if (shown == -1) {
            REQUIRE(firstShown < 0);  // blank only before the first number
            continue;
        }
        if (firstShown < 0) firstShown = f;
        const int expected = ((f - firstShown) / chip8::kCounterFramesPerCount) % 256;
        REQUIRE(shown == expected);
    }
    // The first number appears on the frame the start-up wait ends.
    CHECK(firstShown == chip8::kCounterFirstWait);
}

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
