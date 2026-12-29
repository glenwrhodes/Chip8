// Scripted keypad input, so recorded runs can be steered without a window.
// Copyright (c) 2026 Tiny Moosh Games Inc.
//
// One command per line; '#' starts a comment. Frames count from 0, the same
// numbers as frame_00000.png, and a command takes effect before that frame runs.
//
//   frame 120: press 6          key 6 down for 8 frames, then up
//   frame 200: press 2 for 30   key 2 down for 30 frames
//   frame 300: hold A           key A down until released
//   frame 360: release A
//   frame 900: end              run at least until this frame (headless runs
//                               last until the script's last frame)
//
// Keys are the hex keypad digits 0-9, A-F.
#pragma once

#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

#include "core/chip8.h"

namespace chip8 {

constexpr int kDefaultPressFrames = 8;

struct KeyEvent {
    int frame;
    int key;
    bool down;
};

struct InputScript {
    std::vector<KeyEvent> events;  // sorted by frame, in file order within a frame
    int endFrame = -1;             // from "frame N: end", or -1

    // Last frame any event (or the end marker) happens on, or -1 if there are none.
    int lastFrame() const { return std::max(events.empty() ? -1 : events.back().frame, endFrame); }
};

// Parses a script. On failure returns false and sets `error` to a message
// that names the line.
bool parseInputScript(std::string_view text, InputScript& script, std::string& error);

// Applies a script's events to a machine, frame by frame.
class InputPlayer {
public:
    explicit InputPlayer(const InputScript& script) : script_(script) {}

    // Call once before running each frame, with frames counting up from 0.
    void apply(int frame, Chip8& machine);

private:
    const InputScript& script_;
    std::size_t next_ = 0;
};

}  // namespace chip8
