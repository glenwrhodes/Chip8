// Copyright (c) 2026 Tiny Moosh Games Inc.
#include "gfx/view.h"

#include "gfx/debug_view.h"
#include "gfx/screen.h"

namespace gfx {

bool parseView(std::string_view name, View& view) {
    if (name == "screen") {
        view = View::Screen;
    } else if (name == "debug") {
        view = View::Debug;
    } else {
        return false;
    }
    return true;
}

Image renderView(View view, const chip8::Chip8& machine, int scale, const chip8::Chip8* previous,
                 const chip8::Debugger* debugger) {
    switch (view) {
        case View::Debug: return renderDebugView(machine, scale, previous, debugger);
        case View::Screen: break;
    }
    return renderDisplay(machine, scale);
}

}  // namespace gfx
