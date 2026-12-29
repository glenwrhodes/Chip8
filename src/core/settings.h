// Per-game settings: quirks and speed, from a ROM's .cfg file or the command line.
// Copyright (c) 2026 Tiny Moosh Games Inc.
//
// A settings file has one setting per line; '#' starts a comment:
//
//   quirks octo          start from a preset: vip (the default) or octo
//   speed 15             instructions per frame (default 12; 60 frames a second)
//   clip off             then single quirks, on or off:
//                          logic-vf      8XY1/2/3 reset VF
//                          shift-vy      8XY6/8XYE shift VY (off: shift VX)
//                          loadstore-i   FX55/FX65 move I on
//                          clip          sprites cut off at the edges (off: wrap)
//                          jump-vx       BNNN adds VX (off: V0)
//                          display-wait  a sprite draw waits for the next frame
#pragma once

#include <string>
#include <string_view>

#include "core/chip8.h"

namespace chip8 {

constexpr int kMaxSpeed = 10000;

struct Settings {
    Quirks quirks;
    int speed = kInstructionsPerFrame;

    void applyTo(Chip8& machine) const {
        machine.quirks = quirks;
        machine.instructionsPerFrame = speed;
    }
};

// Applies one setting, e.g. ("quirks", "octo") or ("clip", "off").
bool applySetting(std::string_view name, std::string_view value, Settings& settings, std::string& error);

// Applies every line of a settings file. Errors name the line.
bool parseSettings(std::string_view text, Settings& settings, std::string& error);

// One line describing the settings, e.g. "speed 15, quirks: octo".
std::string describe(const Settings& settings);

}  // namespace chip8
