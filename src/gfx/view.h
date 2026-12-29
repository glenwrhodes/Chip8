// The layouts the emulator can show, in the window and in PNG frames alike.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#pragma once

#include <string_view>

#include "core/chip8.h"
#include "gfx/image.h"

namespace gfx {

enum class View {
    Screen,  // the 64x32 display on its own
    Debug,   // the display with the register panel beside it
};

// "screen" or "debug". Returns false for any other name.
bool parseView(std::string_view name, View& view);
constexpr std::string_view kViewNames = "screen, debug";

Image renderView(View view, const chip8::Chip8& machine, int scale);

}  // namespace gfx
