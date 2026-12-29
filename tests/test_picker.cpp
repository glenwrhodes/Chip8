// The cartridge picker, and the session that starts, resets and picks games.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "app/catalog.h"
#include "app/rom_file.h"
#include "app/session.h"
#include "gfx/debug_view.h"
#include "gfx/picker_view.h"
#include "gfx/view.h"

namespace fs = std::filesystem;

namespace {

const fs::path kRoms = fs::path(CHIP8_SOURCE_DIR) / "roms";

void writeFile(const fs::path& path, const std::string& text) {
    std::ofstream file(path, std::ios::binary);
    file << text;
}

// A press of `key` lasting `frames` ticks, then `gap` ticks with nothing down.
void press(frontend::Session& session, int key, int frames = 4, int gap = 4) {
    for (int t = 0; t < frames + gap; ++t) {
        session.machine().setKey(key, t < frames);
        session.tick();
    }
}

}  // namespace

TEST_CASE("roms/ lists the six games in catalogue order, with their authors and years") {
    std::vector<frontend::CatalogEntry> entries;
    std::string error;
    REQUIRE(frontend::scanRomFolder(kRoms, entries, error));
    REQUIRE(entries.size() == 6);
    CHECK(entries[0].title == "Outlaw");
    CHECK(entries[5].title == "Knumber Knower");
    CHECK(entries[5].year == "2023");
    CHECK(entries[1].title == "Slippery Slope");
    CHECK(entries[1].year == "2018");
    CHECK(entries[2].title == "Cave Explorer");
    CHECK(entries[2].author == "John Earnest");
    CHECK(entries[2].file.filename() == "caveexplorer.ch8");
}

TEST_CASE("ROMs the catalogue doesn't name come after the others, alphabetically; bad folders are refused") {
    const fs::path dir = fs::temp_directory_path() / "chip8_test_picker";
    fs::remove_all(dir);
    fs::create_directories(dir);
    writeFile(dir / "zeta.ch8", "\x12\x00");
    writeFile(dir / "alpha.c8", "\x12\x00");
    writeFile(dir / "named.ch8", "\x12\x00");
    writeFile(dir / "notes.txt", "not a ROM");
    writeFile(dir / "catalog.txt", "# file | title | author | year\nnamed.ch8 | Named Game\nmissing.ch8 | Gone | X | 1999\n");
    std::vector<frontend::CatalogEntry> entries;
    std::string error;
    REQUIRE(frontend::scanRomFolder(dir, entries, error));
    REQUIRE(entries.size() == 3);
    CHECK(entries[0].title == "Named Game");
    CHECK(entries[1].title == "alpha");
    CHECK(entries[2].title == "zeta");

    writeFile(dir / "catalog.txt", "named.ch8\n");  // no title
    CHECK_FALSE(frontend::scanRomFolder(dir, entries, error));
    CHECK(error.find("line 1") != std::string::npos);

    fs::remove_all(dir);
    fs::create_directories(dir);
    CHECK_FALSE(frontend::scanRomFolder(dir, entries, error));  // no ROMs
    fs::remove_all(dir);
}

TEST_CASE("the picker moves on key presses (not while a key is held), wraps round, and 6 chooses") {
    frontend::Picker picker({{"a.ch8", "A"}, {"b.ch8", "B"}, {"c.ch8", "C"}});
    chip8::Chip8 m;
    auto frame = [&](int key, bool down) {
        m.setKey(key, down);
        return picker.update(m);
    };
    frame(8, true);
    CHECK(picker.selected() == 1);
    frame(8, true);  // still held: no repeat
    CHECK(picker.selected() == 1);
    frame(8, false);
    frame(5, true);
    frame(5, false);
    frame(5, true);  // up from the first wraps to the last
    CHECK(picker.selected() == 2);
    frame(5, false);
    CHECK(frame(6, true) == 2);
    CHECK_FALSE(frame(6, true).has_value());

    const auto screen = picker.screen();
    CHECK(screen.items.size() == 3);
    CHECK(screen.selected == 2);
}

TEST_CASE("the session picks Slippery Slope with the keypad and starts it with its settings; reset starts it again") {
    frontend::Session session({}, chip8::kDefaultSeed);
    std::string error;
    REQUIRE(session.openPicker(kRoms, error));
    CHECK(session.inPicker());
    CHECK(session.name() == "cartridges");

    press(session, 8);  // down to Slippery Slope
    CHECK(session.inPicker());
    session.machine().setKey(6, true);  // start
    const auto result = session.tick();
    CHECK(result.started);
    CHECK_FALSE(session.inPicker());
    CHECK(session.name() == "slipperyslope.ch8");
    CHECK(session.machine().instructionsPerFrame == 30);  // from slipperyslope.cfg
    CHECK_FALSE(session.machine().quirks.clipSprites);   // quirks octo

    std::vector<std::uint8_t> rom;
    REQUIRE(frontend::loadRomFile(kRoms / "slipperyslope.ch8", rom, error));
    CHECK(std::equal(rom.begin(), rom.end(), session.machine().memory.begin() + 0x200));
    CHECK(session.machine().pc == 0x200);

    const auto started = session.machine();
    for (int t = 0; t < 30; ++t) session.tick();
    CHECK(session.debugger().executed() == 30 * 30);
    session.reset();
    CHECK(session.machine().pc == 0x200);
    CHECK(session.machine().memory == started.memory);
    CHECK(session.machine().display == started.display);

    CHECK_FALSE(session.startRom(kRoms / "missing.ch8", error));  // nothing changes
    CHECK(session.name() == "slipperyslope.ch8");
    CHECK(session.reopenPicker());
    CHECK(session.inPicker());
}

TEST_CASE("the picker is drawn at the display's size, in place of the display in both views") {
    frontend::Picker picker({{"a.ch8", "Alpha", "Someone", "2001"}, {"b.ch8", "Beta"}});
    const auto screen = picker.screen();
    const auto image = gfx::renderPicker(screen, 10);
    CHECK(image.width == 640);
    CHECK(image.height == 320);
    picker.move(1);
    CHECK(gfx::renderPicker(picker.screen(), 10).pixels != image.pixels);  // the bar moved

    chip8::Chip8 m;
    CHECK(gfx::renderView(gfx::View::Screen, m, 10, nullptr, nullptr, &screen).pixels == image.pixels);
    const auto debug = gfx::renderView(gfx::View::Debug, m, 10, nullptr, nullptr, &screen);
    bool same = true;
    for (int y = 0; y < image.height; ++y) {
        for (int x = 0; x < image.width; ++x) same = same && debug.at(x, y) == image.at(x, y);
    }
    CHECK(same);
}
