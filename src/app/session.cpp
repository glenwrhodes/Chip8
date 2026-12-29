// Copyright (c) 2026 Tiny Moosh Games Inc.
#include "app/session.h"

#include <fstream>
#include <sstream>

#include "app/rom_file.h"

namespace frontend {

namespace {

bool applyOverrides(const SettingOverrides& overrides, chip8::Settings& settings, std::string& error) {
    for (const auto& [name, value] : overrides) {
        if (!chip8::applySetting(name, value, settings, error)) return false;
    }
    return true;
}

}  // namespace

bool settingsForRom(const std::filesystem::path& rom, const SettingOverrides& overrides, chip8::Settings& settings,
                    std::string& error) {
    settings = {};
    const auto cfg = std::filesystem::path(rom).replace_extension(".cfg");
    std::ifstream file(cfg, std::ios::binary);
    if (file) {
        std::stringstream buffer;
        buffer << file.rdbuf();
        if (!chip8::parseSettings(buffer.str(), settings, error)) {
            error = cfg.string() + ": " + error;
            return false;
        }
    }
    return applyOverrides(overrides, settings, error);
}

Session::Session(SettingOverrides overrides, std::uint32_t seed) : overrides_(std::move(overrides)) {
    machine_.seedRandom(seed);
}

bool Session::startRom(const std::filesystem::path& rom, std::string& error) {
    std::vector<std::uint8_t> bytes;
    chip8::Settings settings;
    if (!loadRomFile(rom, bytes, error) || !settingsForRom(rom, overrides_, settings, error)) return false;
    return load(std::move(bytes), settings, rom.filename().string(), error);
}

bool Session::startProgram(std::vector<std::uint8_t> bytes, const std::string& name, std::string& error) {
    chip8::Settings settings;
    if (!applyOverrides(overrides_, settings, error)) return false;
    return load(std::move(bytes), settings, name, error);
}

bool Session::load(std::vector<std::uint8_t> bytes, const chip8::Settings& settings, const std::string& name,
                   std::string& error) {
    if (bytes.size() > kMaxRomSize) {
        error = "program is too big for memory";
        return false;
    }
    program_ = std::move(bytes);
    settings_ = settings;
    name_ = name;
    picker_.reset();
    reset();
    return true;
}

void Session::reset() {
    if (inPicker()) return;
    machine_.reset();  // the random numbers start again from the seed
    settings_.applyTo(machine_);
    machine_.loadProgram(program_);  // fits: checked in load()
    debugger_.restart();
}

bool Session::openPicker(const std::filesystem::path& folder, std::string& error) {
    std::vector<CatalogEntry> entries;
    if (!scanRomFolder(folder, entries, error)) return false;
    picker_.emplace(std::move(entries));
    pickerFolder_ = folder;
    name_ = "cartridges";
    machine_.reset();  // nothing runs behind the picker
    debugger_.restart();
    return true;
}

bool Session::reopenPicker() {
    std::string error;
    return !pickerFolder_.empty() && openPicker(pickerFolder_, error);
}

TickResult Session::chooseSelected() {
    TickResult result;
    if (!picker_) return result;
    const auto file = picker_->entries()[picker_->selected()].file;  // a copy: starting it closes the picker
    result.started = startRom(file, result.error);
    return result;
}

TickResult Session::tick() {
    if (picker_) {
        if (picker_->update(machine_)) return chooseSelected();
        return {};
    }
    TickResult result;
    result.step = debugger_.tick();
    return result;
}

}  // namespace frontend
