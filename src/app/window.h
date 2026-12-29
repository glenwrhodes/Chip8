// The SDL2 window: shows the display at 60 frames a second, reads the
// keyboard into the keypad and beeps while the sound timer runs. Debugger
// keys: Space or F5 pause/run, N or F10 one instruction, M or F11 to the end
// of the frame, F9 breakpoint at PC on/off. F2 resets the game, F3 goes back to
// the cartridge picker, and dropping a ROM file or a folder on the window loads it.
// In the picker the arrow keys and Enter work as well as the keypad.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#pragma once

#include <string>

#include "app/session.h"
#include "core/input_script.h"
#include "gfx/view.h"

namespace frontend {

struct WindowOptions {
    std::string title = "Chip8";  // followed by " - " and what's running
    int scale = 10;          // window pixels per CHIP-8 pixel
    int frameLimit = 0;      // quit after this many frames (0: run until closed)
    std::string screenshot;  // with frameLimit: save the window's last picture here as PNG
    bool mute = false;       // don't open an audio device at all
    gfx::View view = gfx::View::Screen;
};

// Runs until the window is closed, Esc is pressed or frameLimit is reached.
// Returns the process exit code.
// Runs the session; the input script can drive it as well as the keys.
int runWindow(Session& session, chip8::InputPlayer& input, const WindowOptions& options);

}  // namespace frontend
