// Plays the real games in roms/ with their settings and input scripts, and
// checks that they got where the scripts steer them.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "app/rom_file.h"
#include "core/chip8.h"
#include "core/input_script.h"
#include "core/settings.h"

using chip8::Chip8;

namespace {

const std::filesystem::path kRoot = CHIP8_SOURCE_DIR;

std::string readText(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    REQUIRE(file);
    std::stringstream text;
    text << file.rdbuf();
    return text.str();
}

// Loads roms/<game>.ch8 with roms/<game>.cfg and scripts/<game>.txt, then
// calls onFrame(machine, frame) after every frame until the script's end.
template <typename OnFrame>
void play(const std::string& game, OnFrame onFrame) {
    std::vector<std::uint8_t> rom;
    std::string error;
    REQUIRE(frontend::loadRomFile(kRoot / "roms" / (game + ".ch8"), rom, error));
    chip8::Settings settings;
    REQUIRE(chip8::parseSettings(readText(kRoot / "roms" / (game + ".cfg")), settings, error));
    chip8::InputScript script;
    REQUIRE(chip8::parseInputScript(readText(kRoot / "scripts" / (game + ".txt")), script, error));

    Chip8 m;
    settings.applyTo(m);
    REQUIRE(m.loadProgram(rom));
    chip8::InputPlayer input(script);
    for (int f = 0; f <= script.lastFrame(); ++f) {
        input.apply(f, m);
        REQUIRE(m.runFrame() == chip8::StepResult::Ok);
        onFrame(m, f);
    }
}

int litIn(const Chip8& m, int x0, int x1, int y0, int y1) {
    int n = 0;
    for (int y = y0; y < y1; ++y)
        for (int x = x0; x < x1; ++x) n += m.pixel(x, y) ? 1 : 0;
    return n;
}

}  // namespace

TEST_CASE("Slippery Slope: the script solves levels 1 to 3") {
    int level = -1;
    play("slipperyslope", [&](const Chip8& m, int) { level = m.v[6]; });  // v6 is the game's level number
    CHECK(level == 4);
}

TEST_CASE("Cave Explorer: the script walks from the start screen to screen 10") {
    std::vector<int> screens;
    play("caveexplorer", [&](const Chip8& m, int) {
        const int board = m.v[0xD];  // vd is the game's screen number
        if (screens.empty() || screens.back() != board) screens.push_back(board);
    });
    CHECK(screens == std::vector<int>{0, 3, 10});
}

TEST_CASE("Outlaw: the player shoots the outlaw twice and is never shot") {
    // A gunman who is shot disappears for about half a second before the next round.
    int outlawGone = 0, playerGone = 0, outlawHits = 0, playerHits = 0;
    play("outlaw", [&](const Chip8& m, int) {
        const bool outlawSeen = litIn(m, 37, 64, 1, 30) > 2;
        const bool playerSeen = litIn(m, 0, 28, 1, 30) > 2;
        outlawGone = outlawSeen ? 0 : outlawGone + 1;
        playerGone = playerSeen ? 0 : playerGone + 1;
        if (outlawGone == 15) ++outlawHits;
        if (playerGone == 15) ++playerHits;
    });
    CHECK(outlawHits == 2);
    CHECK(playerHits == 0);
}

TEST_CASE("ChipWar: the script's attack wins a territory") {
    // Territories are 8x8 tiles from (8, 4); the AI's are solid, so the pixel
    // just inside a tile's corner is lit for the AI and dark for the player.
    auto playerTerritories = [](const Chip8& m) {
        int n = 0;
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 6; ++c) n += m.pixel(9 + 8 * c, 5 + 8 * r) ? 0 : 1;
        return n;
    };
    int before = 0, after = 0;
    bool won = false;
    play("chipwar", [&](const Chip8& m, int f) {
        if (f == 300) before = playerTerritories(m);
        if (f == 690) {
            after = playerTerritories(m);
            won = !m.pixel(9 + 8 * 4, 5);  // top row, fifth territory: was the AI's
        }
    });
    CHECK(before == 10);
    CHECK(after == 11);
    CHECK(won);
}

TEST_CASE("Knumber Knower: the script answers four questions right") {
    int score = -1;
    play("knumberknower", [&](const Chip8& m, int) {
        // The game keeps its score as decimal digits at 0xCE8-0xCEE, ones last.
        score = m.memory[0xCED] * 10 + m.memory[0xCEE];
    });
    CHECK(score == 4);
}

TEST_CASE("Fuse: the fuse burns 16 steps before it goes out, and E brings up the score") {
    int score = -1;
    play("fuse", [&](const Chip8& m, int) { score = m.v[7]; });  // v7: the score's low digits
    CHECK(score == 16);
}
