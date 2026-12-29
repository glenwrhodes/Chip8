// Copyright (c) 2026 Tiny Moosh Games Inc.
#include "app/catalog.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <set>
#include <sstream>

namespace frontend {

namespace {

std::string trim(const std::string& s) {
    const auto first = s.find_first_not_of(" \t\r");
    if (first == std::string::npos) return "";
    return s.substr(first, s.find_last_not_of(" \t\r") - first + 1);
}

bool isRom(const std::filesystem::path& path) {
    std::string ext = path.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return ext == ".ch8" || ext == ".c8";
}

// Reads catalog.txt if there is one; entries whose file is missing are skipped.
bool readCatalog(const std::filesystem::path& folder, std::vector<CatalogEntry>& entries, std::string& error) {
    std::ifstream file(folder / "catalog.txt");
    if (!file) return true;
    std::string line;
    int lineNumber = 0;
    while (std::getline(file, line)) {
        ++lineNumber;
        if (const auto hash = line.find('#'); hash != std::string::npos) line.resize(hash);
        if (trim(line).empty()) continue;
        std::vector<std::string> fields;
        std::stringstream parts(line);
        for (std::string field; std::getline(parts, field, '|');) fields.push_back(trim(field));
        if (fields.size() < 2 || fields.size() > 4 || fields[0].empty() || fields[1].empty()) {
            error = (folder / "catalog.txt").string() + ": line " + std::to_string(lineNumber) +
                    ": expected 'file | title | author | year'";
            return false;
        }
        fields.resize(4);
        const auto path = folder / fields[0];
        std::error_code ec;
        if (std::filesystem::is_regular_file(path, ec)) entries.push_back({path, fields[1], fields[2], fields[3]});
    }
    return true;
}

std::string upper(std::string s) {
    for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}

}  // namespace

bool scanRomFolder(const std::filesystem::path& folder, std::vector<CatalogEntry>& entries, std::string& error) {
    entries.clear();
    std::error_code ec;
    if (!std::filesystem::is_directory(folder, ec)) {
        error = "no folder at " + folder.string();
        return false;
    }
    if (!readCatalog(folder, entries, error)) return false;

    std::set<std::filesystem::path> named;
    for (const auto& e : entries) named.insert(e.file.filename());
    std::vector<std::filesystem::path> others;
    for (const auto& item : std::filesystem::directory_iterator(folder, ec)) {
        if (item.is_regular_file(ec) && isRom(item.path()) && !named.contains(item.path().filename())) {
            others.push_back(item.path());
        }
    }
    std::sort(others.begin(), others.end());
    for (const auto& path : others) entries.push_back({path, path.stem().string(), "", ""});

    if (entries.empty()) {
        error = "no ROMs (.ch8 or .c8 files) in " + folder.string();
        return false;
    }
    return true;
}

void Picker::move(int delta) {
    const int count = static_cast<int>(entries_.size());
    selected_ = ((selected_ + delta) % count + count) % count;
}

std::optional<int> Picker::update(const chip8::Chip8& machine) {
    std::optional<int> chosen;
    for (int key = 0; key < chip8::kKeyCount; ++key) {
        const bool down = machine.keyDown(key);
        if (down && !wasDown_[key]) {
            if (key == kPickerUp) move(-1);
            if (key == kPickerDown) move(1);
            if (key == kPickerStart) chosen = selected_;
        }
        wasDown_[key] = down;
    }
    return chosen;
}

gfx::PickerScreen Picker::screen() const {
    gfx::PickerScreen screen;
    screen.heading = "CHOOSE A CARTRIDGE";
    screen.footer = "W/S: CHOOSE   E: START";
    screen.selected = selected_;
    for (const auto& e : entries_) {
        std::string detail = e.author;
        if (!e.year.empty()) detail += (detail.empty() ? "" : " ") + e.year;
        screen.items.push_back({upper(e.title), upper(detail)});
    }
    return screen;
}

}  // namespace frontend
