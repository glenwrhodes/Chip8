// The cartridge picker: the ROMs in a folder, and choosing one with the keypad.
// Copyright (c) 2026 Tiny Moosh Games Inc.
//
// A folder can hold a catalog.txt naming its games, in the order to list them:
//
//   # file | title | author | year
//   outlaw.ch8 | Outlaw | John Earnest | 2014
//
// ROMs (.ch8 or .c8) the catalogue doesn't name are listed after the others,
// in alphabetical order, by file name.
#pragma once

#include <array>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "core/chip8.h"
#include "gfx/picker_view.h"

namespace frontend {

struct CatalogEntry {
    std::filesystem::path file;
    std::string title;
    std::string author;  // may be empty
    std::string year;    // may be empty
};

// Lists the ROMs in `folder`. Fails (with `error` set) if the folder can't be
// read, the catalogue has a bad line, or there are no ROMs at all.
bool scanRomFolder(const std::filesystem::path& folder, std::vector<CatalogEntry>& entries, std::string& error);

// Keypad keys the picker reads (the games' W, S and E on a PC keyboard).
constexpr int kPickerUp = 0x5;
constexpr int kPickerDown = 0x8;
constexpr int kPickerStart = 0x6;

class Picker {
public:
    explicit Picker(std::vector<CatalogEntry> entries) : entries_(std::move(entries)) {}

    const std::vector<CatalogEntry>& entries() const { return entries_; }
    int selected() const { return selected_; }

    // Moves the selection, wrapping round at either end.
    void move(int delta);

    // Reads the keypad once a frame: a press (key going down) of 5 moves up,
    // 8 moves down and 6 chooses. Returns the index chosen, if one was.
    std::optional<int> update(const chip8::Chip8& machine);

    // What to draw.
    gfx::PickerScreen screen() const;

private:
    std::vector<CatalogEntry> entries_;
    int selected_ = 0;
    std::array<bool, chip8::kKeyCount> wasDown_{};
};

}  // namespace frontend
