// The debugger view: the display with a panel beside it showing the
// machine's registers and a disassembly of the code around PC. Everything
// is drawn into one Image, so the window and the PNG frames show the same thing.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#pragma once

#include <string>
#include <vector>

#include "core/chip8.h"
#include "gfx/image.h"

namespace gfx {

constexpr std::uint32_t kPanelBackground = 0x0C140E;
constexpr std::uint32_t kPanelDivider = 0x2A4A31;
constexpr std::uint32_t kPanelHeading = 0xE8B04A;  // amber
constexpr std::uint32_t kPanelLabel = 0x5E8F66;    // dim green
constexpr std::uint32_t kPanelValue = 0x9BE36B;    // the display's green
constexpr std::uint32_t kPanelHighlight = 0xE8B04A;  // bar behind the instruction at PC

constexpr int kCodeLines = 12;     // instructions in the code listing
constexpr int kCodeFirstLine = 2;  // the listing starts on the panel's third line, level with V0

// The register panel's text, one string per line ("" is a blank line). The
// first line is the heading; in the others, words alternate label, value.
// All values are hex.
std::vector<std::string> registerLines(const chip8::Chip8& machine);

// The code around PC, one instruction (two bytes) per line, as
// "2A4 D015  DRW V0, V1, 5". lines[current] is the instruction at PC, the
// next one to run; a few come before it unless PC is near the start of memory.
struct CodeListing {
    std::vector<std::string> lines;
    int current = 0;
};
CodeListing codeListing(const chip8::Chip8& machine);

// Where things go in the debugger view for a given display scale.
struct DebugLayout {
    int fontScale;   // font pixels are fontScale x fontScale blocks
    int panelX;      // left edge of the panel (the divider line)
    int textX;       // left edge of the panel's text (the register column)
    int codeX;       // left edge of the code column
    int textY;       // top of the first line of text
    int lineHeight;  // distance from one line of text to the next
    int width;       // whole view
    int height;
};
DebugLayout debugLayout(int scale);

Image renderDebugView(const chip8::Chip8& machine, int scale);

}  // namespace gfx
