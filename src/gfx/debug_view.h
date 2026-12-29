// The debugger view: the display with the machine's registers and a
// disassembly of the code around PC beside it, and below them the memory
// around I, the sprite at I, the call stack and the keypad. Values that
// changed since the previous picture are highlighted. Everything is drawn
// into one Image, so the window and the PNG frames show the same thing.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#pragma once

#include <string>
#include <vector>

#include "core/chip8.h"
#include "core/debugger.h"
#include "gfx/image.h"

namespace gfx {

constexpr std::uint32_t kPanelBackground = 0x0C140E;
constexpr std::uint32_t kPanelDivider = 0x2A4A31;
constexpr std::uint32_t kPanelHeading = 0xE8B04A;     // amber
constexpr std::uint32_t kPanelLabel = 0x5E8F66;       // dim green
constexpr std::uint32_t kPanelValue = 0x9BE36B;       // the display's green
constexpr std::uint32_t kPanelHighlight = 0xE8B04A;   // bar behind the instruction at PC, box on the byte at I
constexpr std::uint32_t kPanelChangedBox = 0x2F6B3A;  // box behind a value that just changed
constexpr std::uint32_t kPanelChangedText = 0xFFFFFF;
constexpr std::uint32_t kPanelBreak = 0xE0533D;  // breakpoint marker, and the status at a breakpoint

constexpr int kCodeLines = 12;      // instructions in the code listing
constexpr int kCodeFirstLine = 2;   // the listings start on a section's third line, level with V0
constexpr int kMemoryRows = 8;      // memory dump: 8 rows of 8 bytes
constexpr int kMemoryRowBytes = 8;
constexpr int kSpriteRows = 15;     // the tallest sprite DXYN can draw
constexpr int kStackSlots = 8;      // stack entries shown (the deepest 8 if there are more)

// One "LABEL VALUE" pair in the register panel. The value starts three
// characters after the label. `changed`: different from the previous picture.
struct RegisterField {
    int line;
    int column;
    std::string label;
    std::string value;
    bool changed = false;
};
// V0-VF, I, SP, DT and ST are marked changed when they differ from
// `previous`; PC and the opcode change nearly every frame and are never marked.
// With no previous state nothing is marked.
std::vector<RegisterField> registerFields(const chip8::Chip8& machine, const chip8::Chip8* previous = nullptr);

// The register panel's text, one string per line ("" is a blank line), as
// drawn: the heading, then V0-VF in two columns, then PC, I, the opcode, SP
// and the timers. All values are hex.
std::vector<std::string> registerLines(const chip8::Chip8& machine);

// The code around PC, one instruction (two bytes) per line, as
// "2A4 D015  DRW V0, V1, 5". lines[current] is the instruction at PC, the
// next one to run. The listing moves in pages, so that stepping through the
// code moves the bar down a line at a time: the bar is on lines 2-9 (unless
// PC is near either end of memory) and the listing moves on 8 lines at once.
struct CodeListing {
    int start = 0;  // address of the first line; line k is at start + 2k
    std::vector<std::string> lines;
    int current = 0;
};
CodeListing codeListing(const chip8::Chip8& machine);

// The memory around I: kMemoryRows rows of kMemoryRowBytes bytes, starting
// two rows before the row holding I (kept inside memory). Lines look like
// "2A8  F0 90 90 F0 10 10 F0 00".
struct MemoryDump {
    int start = 0;  // address of the first byte
    std::vector<std::string> lines;
};
MemoryDump memoryDump(const chip8::Chip8& machine);

// The keypad as laid out on the COSMAC VIP: rows 1 2 3 C / 4 5 6 D / 7 8 9 E / A 0 B F.
constexpr int kKeypadLayout[4][4] = {{0x1, 0x2, 0x3, 0xC}, {0x4, 0x5, 0x6, 0xD}, {0x7, 0x8, 0x9, 0xE}, {0xA, 0x0, 0xB, 0xF}};

// Where things go in the debugger view for a given display scale. The second
// form is for a different picture in the display's place: the panels go to
// its right and below it, or with `beside` all in the column to its right
// (for the handheld shell, which has its own keypad, so no keypad panel).
struct DebugLayout {
    bool beside;     // everything in the right-hand column; keypadX is -1
    int fontScale;   // font pixels are fontScale x fontScale blocks
    int panelX;      // left edge of the side panel (the divider line)
    int textX;       // left edge of the register column
    int codeX;       // left edge of the code column
    int textY;       // top of the side panel's first line of text
    int lineHeight;  // distance from one line of text to the next
    int bottomY;     // top of the lower sections' first line (their headings)
    int memoryX;     // left edges of the lower sections
    int spriteX;
    int stackX;
    int keypadX;
    int spriteCell;  // size of one sprite pixel in the preview
    int keySize;     // size of one keypad key, and the gap between keys
    int keyGap;
    int width;       // whole view
    int height;
};
DebugLayout debugLayout(int scale);
DebugLayout debugLayout(int scale, int displayWidth, int displayHeight, bool beside = false);

// The word shown next to the CODE heading: RUNNING, PAUSED or BREAK
// (paused at a breakpoint); empty without a debugger.
std::string debugStatus(const chip8::Debugger* debugger);

// `previous`, if given, is the machine as it was before the instructions last
// run; values that differ from it are highlighted. `debugger`, if given, adds
// the run's status and a marker beside each line of code with a breakpoint.
// `screen`, if given, is drawn in place of the display (the cartridge picker,
// or the whole handheld shell); the panels are laid out around its size, all
// beside it if `beside` is set.
Image renderDebugView(const chip8::Chip8& machine, int scale, const chip8::Chip8* previous = nullptr,
                      const chip8::Debugger* debugger = nullptr, const Image* screen = nullptr,
                      bool beside = false);

}  // namespace gfx
