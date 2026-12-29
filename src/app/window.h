// The SDL2 window: shows the display at 60 frames a second, reads the
// keyboard into the keypad and beeps while the sound timer runs.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#pragma once

#include <string>

#include "core/chip8.h"
#include "core/input_script.h"
#include "gfx/view.h"

namespace frontend {

struct WindowOptions {
    std::string title = "Chip8";
    int scale = 10;          // window pixels per CHIP-8 pixel
    int frameLimit = 0;      // quit after this many frames (0: run until closed)
    std::string screenshot;  // with frameLimit: save the window's last picture here as PNG
    bool mute = false;       // don't open an audio device at all
    gfx::View view = gfx::View::Screen;
};

// Runs until the window is closed, Esc is pressed or frameLimit is reached.
// Returns the process exit code.
int runWindow(chip8::Chip8& machine, chip8::InputPlayer& input, const WindowOptions& options);

}  // namespace frontend
