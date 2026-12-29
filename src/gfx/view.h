// The layouts the emulator can show, in the window and in PNG frames alike.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#pragma once

#include <string_view>

#include "core/chip8.h"
#include "gfx/image.h"

namespace gfx {

enum class View {
    Screen,  // the 64x32 display on its own
    Debug,   // the debugger: registers, code, memory, sprite, stack and keypad around the display
};

// "screen" or "debug". Returns false for any other name.
bool parseView(std::string_view name, View& view);
constexpr std::string_view kViewNames = "screen, debug";

// `previous` is the machine as shown in the previous picture, if there was
// one; the debugger highlights the values that differ from it.
Image renderView(View view, const chip8::Chip8& machine, int scale, const chip8::Chip8* previous = nullptr);

}  // namespace gfx
