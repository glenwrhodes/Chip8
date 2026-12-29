// What the emulator is running: a program (a ROM file or a built-in demo) on
// the machine with its debugger, or the cartridge picker. ROMs can be started
// at any time (from the picker, by dropping a file on the window) and the
// program can be reset. No SDL: the window, --frames and --check share it.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "app/catalog.h"
#include "core/chip8.h"
#include "core/debugger.h"
#include "core/settings.h"

namespace frontend {

// Settings for a ROM: the defaults, then its .cfg file if it has one, then
// `overrides` (from the command line), in order.
using SettingOverrides = std::vector<std::pair<std::string, std::string>>;
bool settingsForRom(const std::filesystem::path& rom, const SettingOverrides& overrides, chip8::Settings& settings,
                    std::string& error);

struct TickResult {
    chip8::StepResult step = chip8::StepResult::Ok;
    bool started = false;  // the picker started a game this tick
    std::string error;     // the game chosen couldn't be started (the picker stays up)
};

class Session {
public:
    // `seed` is used for every program started (reset restarts from it too).
    Session(SettingOverrides overrides, std::uint32_t seed);
    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;

    chip8::Chip8& machine() { return machine_; }
    const chip8::Chip8& machine() const { return machine_; }
    chip8::Debugger& debugger() { return debugger_; }
    const chip8::Debugger& debugger() const { return debugger_; }
    const chip8::Settings& settings() const { return settings_; }

    // Starts a ROM file with its settings. On failure nothing changes.
    bool startRom(const std::filesystem::path& rom, std::string& error);
    // Starts a program that is already in memory (a built-in demo).
    bool startProgram(std::vector<std::uint8_t> bytes, const std::string& name, std::string& error);
    // Starts the current program again from the beginning.
    void reset();
    // Shows the picker for the ROMs in `folder`. On failure nothing changes.
    bool openPicker(const std::filesystem::path& folder, std::string& error);
    // Back to the picker for the folder last opened, if there was one.
    bool reopenPicker();

    bool inPicker() const { return picker_.has_value(); }
    Picker* picker() { return picker_ ? &*picker_ : nullptr; }
    const Picker* picker() const { return picker_ ? &*picker_ : nullptr; }
    // Starts the game selected in the picker.
    TickResult chooseSelected();

    // The program's file name ("outlaw.ch8"), the demo's name, or "cartridges".
    const std::string& name() const { return name_; }

    // One 60th of a second, after the caller has applied this frame's input:
    // the picker reads the keypad, or the debugger runs the program.
    TickResult tick();

private:
    bool load(std::vector<std::uint8_t> bytes, const chip8::Settings& settings, const std::string& name,
              std::string& error);

    SettingOverrides overrides_;
    chip8::Chip8 machine_;
    chip8::Debugger debugger_{machine_};
    chip8::Settings settings_;
    std::vector<std::uint8_t> program_;
    std::string name_;
    std::optional<Picker> picker_;
    std::filesystem::path pickerFolder_;
};

}  // namespace frontend
