// Copyright (c) 2026 Tiny Moosh Games Inc.
#include "gfx/view.h"

#include "gfx/debug_view.h"
#include "gfx/screen.h"
#include "gfx/shell_view.h"

namespace gfx {

bool parseView(std::string_view name, View& view) {
    if (name == "screen") {
        view = View::Screen;
    } else if (name == "debug") {
        view = View::Debug;
    } else if (name == "shell") {
        view = View::Shell;
    } else if (name == "shell+debug") {
        view = View::ShellDebug;
    } else {
        return false;
    }
    return true;
}

Image renderView(View view, const chip8::Chip8& machine, int scale, const chip8::Chip8* previous,
                 const chip8::Debugger* debugger, const PickerScreen* picker) {
    Image screen = picker ? renderPicker(*picker, scale) : renderDisplay(machine, scale);
    switch (view) {
        // Nothing runs behind the picker, so no RUNNING/PAUSED status then.
        case View::Debug: return renderDebugView(machine, scale, previous, picker ? nullptr : debugger, &screen);
        case View::Shell: return renderShellView(machine, scale, screen);
        case View::ShellDebug: {
            const Image shell = renderShellView(machine, scale, screen);
            return renderDebugView(machine, scale, previous, picker ? nullptr : debugger, &shell, true);
        }
        case View::Screen: break;
    }
    return screen;
}

}  // namespace gfx
