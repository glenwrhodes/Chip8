// The layouts the emulator can show, in the window and in PNG frames alike.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#pragma once

#include <string_view>

#include "core/chip8.h"
#include "core/debugger.h"
#include "gfx/image.h"
#include "gfx/picker_view.h"

namespace gfx {

enum class View {
    Screen,  // the 64x32 display on its own
    Debug,   // the debugger: registers, code, memory, sprite, stack and keypad around the display
    Shell,   // the display set in a retro handheld, with its hex keypad
};

// "screen", "debug" or "shell". Returns false for any other name.
bool parseView(std::string_view name, View& view);
constexpr std::string_view kViewNames = "screen, debug, shell";

// `previous` is the machine as it was before the instructions last run, if
// any; the debugger view highlights the values that differ from it. With a
// `debugger` it also shows whether the run is paused and where the breakpoints are.
// With a `picker`, the cartridge picker is drawn where the display would be.
Image renderView(View view, const chip8::Chip8& machine, int scale, const chip8::Chip8* previous = nullptr,
                 const chip8::Debugger* debugger = nullptr, const PickerScreen* picker = nullptr);

}  // namespace gfx
