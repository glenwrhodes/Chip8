// Front-end pieces that don't need a window: keyboard map, ROM files, beep.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <set>
#include <vector>

#include "app/keymap.h"
#include "app/rom_file.h"
#include "app/tone.h"

using frontend::keypadKeyFor;

TEST_CASE("the keyboard maps onto the keypad in the usual 4x4 layout") {
    // Row by row: keyboard keys, then the keypad keys they stand for.
    const SDL_Scancode rows[4][4] = {
        {SDL_SCANCODE_1, SDL_SCANCODE_2, SDL_SCANCODE_3, SDL_SCANCODE_4},
        {SDL_SCANCODE_Q, SDL_SCANCODE_W, SDL_SCANCODE_E, SDL_SCANCODE_R},
        {SDL_SCANCODE_A, SDL_SCANCODE_S, SDL_SCANCODE_D, SDL_SCANCODE_F},
        {SDL_SCANCODE_Z, SDL_SCANCODE_X, SDL_SCANCODE_C, SDL_SCANCODE_V},
    };
    const int keypad[4][4] = {{0x1, 0x2, 0x3, 0xC}, {0x4, 0x5, 0x6, 0xD}, {0x7, 0x8, 0x9, 0xE}, {0xA, 0x0, 0xB, 0xF}};
    std::set<int> seen;
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            CAPTURE(r);
            CAPTURE(c);
            CHECK(keypadKeyFor(rows[r][c]) == keypad[r][c]);
            seen.insert(keypadKeyFor(rows[r][c]));
        }
    }
    CHECK(seen.size() == 16);  // every keypad key is reachable
    CHECK(keypadKeyFor(SDL_SCANCODE_SPACE) == -1);
    CHECK(keypadKeyFor(SDL_SCANCODE_ESCAPE) == -1);
    CHECK(keypadKeyFor(SDL_SCANCODE_5) == -1);
}

TEST_CASE("ROM files load whole, and empty, missing or oversized files are refused") {
    const auto dir = std::filesystem::temp_directory_path() / "chip8_rom_test";
    std::filesystem::create_directories(dir);
    auto write = [&](const char* name, std::size_t size) {
        const auto path = dir / name;
        std::ofstream file(path, std::ios::binary);
        for (std::size_t n = 0; n < size; ++n) file.put(static_cast<char>(n * 7));
        return path;
    };

    std::vector<std::uint8_t> bytes;
    std::string error;
    REQUIRE(frontend::loadRomFile(write("ok.ch8", 300), bytes, error));
    CHECK(bytes.size() == 300);
    CHECK(bytes[1] == 7);
    CHECK(bytes[299] == static_cast<std::uint8_t>(299 * 7));

    CHECK(frontend::loadRomFile(write("full.ch8", frontend::kMaxRomSize), bytes, error));
    CHECK_FALSE(frontend::loadRomFile(write("big.ch8", frontend::kMaxRomSize + 1), bytes, error));
    CHECK(error.find("at most 3584") != std::string::npos);
    CHECK_FALSE(frontend::loadRomFile(write("empty.ch8", 0), bytes, error));
    CHECK(error.find("empty") != std::string::npos);
    CHECK_FALSE(frontend::loadRomFile(dir / "missing.ch8", bytes, error));
    CHECK(error.find("no ROM file") != std::string::npos);

    std::filesystem::remove_all(dir);
}

TEST_CASE("the beep is a 440 Hz square wave, silent when off, with no gap between buffers") {
    frontend::SquareWave wave(44000, 440, 1000);  // 100 samples per cycle
    std::vector<std::int16_t> a(150), b(150);
    wave.fill(a.data(), 150, true);
    wave.fill(b.data(), 150, true);
    std::vector<std::int16_t> all(a);
    all.insert(all.end(), b.begin(), b.end());
    for (int n = 0; n < 300; ++n) {
        CAPTURE(n);
        CHECK(all[n] == ((n % 100) < 50 ? 1000 : -1000));  // 50 high, 50 low, carrying on across calls
    }

    std::vector<std::int16_t> off(64, 123);
    wave.fill(off.data(), 64, false);
    for (auto s : off) CHECK(s == 0);
}
