// Copyright (c) 2026 Tiny Moosh Games Inc.
#include "gfx/debug_view.h"

#include <algorithm>
#include <cstdio>

#include "asm/disassembler.h"
#include "gfx/font.h"
#include "gfx/screen.h"

namespace gfx {

namespace {

constexpr int kRegisterLines = 14;  // heading, blank, V0-VF in 8 rows, blank, 3 rows
constexpr int kRegisterChars = 15;  // the longest register line
constexpr int kColumnGap = 3;       // characters between the register and code columns
constexpr int kCodeChars = 24;      // "2A4 D015  DRW VA, VB, 15"
constexpr int kCodeFirstBarLine = 2;  // the bar moves down lines 2-9 of the listing, then it pages on
constexpr int kCodePage = 8;
// Two characters of margin, the two columns, two characters of margin.
constexpr int kPanelChars = 2 + kRegisterChars + kColumnGap + kCodeChars + 2;

constexpr int kMemoryChars = 5 + 3 * kMemoryRowBytes - 1;  // "2A8  F0 90 90 F0 10 10 F0 00"
constexpr int kMemoryBeforeRows = 2;                       // rows shown above the one holding I
constexpr int kStackChars = 8;
constexpr int kSectionGap = 4;      // characters between the lower sections
constexpr int kLowerLines = 2 + 8;  // heading, blank, 8 lines of contents

template <typename... Args>
std::string format(const char* pattern, Args... args) {
    char text[48];
    std::snprintf(text, sizeof text, pattern, args...);
    return text;
}

// A tight box behind `chars` characters of text at (x, y).
void textBox(Image& image, int x, int y, int chars, int f, std::uint32_t colour) {
    fillRect(image, x - f, y - f, chars * kGlyphAdvance * f + f, (kGlyphHeight + 2) * f, colour);
}

// Text in the value colour, or boxed and bright if it changed.
void drawValue(Image& image, int x, int y, std::string_view text, bool changed, int f) {
    if (changed) textBox(image, x, y, static_cast<int>(text.size()), f, kPanelChangedBox);
    drawText(image, x, y, text, changed ? kPanelChangedText : kPanelValue, f);
}

int lineY(const DebugLayout& layout, int top, int line) { return top + line * layout.lineHeight; }

void drawRegisters(Image& image, const DebugLayout& l, const chip8::Chip8& m, const chip8::Chip8* previous) {
    const int f = l.fontScale, advance = kGlyphAdvance * f;
    drawText(image, l.textX, l.textY, "REGISTERS", kPanelHeading, f);
    for (const auto& field : registerFields(m, previous)) {
        const int x = l.textX + field.column * advance;
        const int y = lineY(l, l.textY, field.line);
        drawText(image, x, y, field.label, kPanelLabel, f);
        drawValue(image, x + 3 * advance, y, field.value, field.changed, f);
    }
}

void drawCode(Image& image, const DebugLayout& l, const chip8::Chip8& m, const chip8::Debugger* debugger) {
    const int f = l.fontScale, advance = kGlyphAdvance * f;
    drawText(image, l.codeX, l.textY, "CODE", kPanelHeading, f);

    // The run's status, at the right-hand end of the heading line.
    const std::string status = debugStatus(debugger);
    if (!status.empty()) {
        const int x = l.codeX + (kCodeChars - static_cast<int>(status.size())) * advance;
        if (status == "RUNNING") {
            drawText(image, x, l.textY, status, kPanelLabel, f);
        } else {
            textBox(image, x, l.textY, static_cast<int>(status.size()), f, status == "BREAK" ? kPanelBreak : kPanelChangedBox);
            drawText(image, x, l.textY, status, kPanelChangedText, f);
        }
    }

    const CodeListing listing = codeListing(m);
    for (int k = 0; k < static_cast<int>(listing.lines.size()); ++k) {
        const std::string_view line = listing.lines[k];
        const int y = lineY(l, l.textY, kCodeFirstLine + k);
        if (debugger && debugger->hasBreakpoint(static_cast<std::uint16_t>(listing.start + 2 * k))) {
            // A red square in the gap between the columns.
            fillRect(image, l.codeX - 2 * advance, y + f, 5 * f, 5 * f, kPanelBreak);
        }
        if (k == listing.current) {
            // The instruction at PC: dark text on an amber bar.
            fillRect(image, l.codeX - 3 * f, y - 2 * f, kCodeChars * advance + 4 * f, 11 * f, kPanelHighlight);
            drawText(image, l.codeX, y, line, kPanelBackground, f);
            continue;
        }
        // Address and opcode dim, the instruction bright.
        drawText(image, l.codeX, y, line.substr(0, 8), kPanelLabel, f);
        drawText(image, l.codeX + 10 * advance, y, line.substr(10), kPanelValue, f);
    }
}

void drawMemory(Image& image, const DebugLayout& l, const chip8::Chip8& m, const chip8::Chip8* previous) {
    const int f = l.fontScale, advance = kGlyphAdvance * f;
    drawText(image, l.memoryX, l.bottomY, "MEMORY", kPanelHeading, f);
    const MemoryDump dump = memoryDump(m);
    const int iAddress = m.i & 0xFFF;
    for (int row = 0; row < kMemoryRows; ++row) {
        const std::string_view line = dump.lines[row];
        const int y = lineY(l, l.bottomY, kCodeFirstLine + row);
        drawText(image, l.memoryX, y, line.substr(0, 3), kPanelLabel, f);
        for (int k = 0; k < kMemoryRowBytes; ++k) {
            const int address = dump.start + row * kMemoryRowBytes + k;
            const int x = l.memoryX + (5 + 3 * k) * advance;
            const std::string_view byte = line.substr(5 + 3 * k, 2);
            if (address == iAddress) {
                textBox(image, x, y, 2, f, kPanelHighlight);  // the byte at I: dark on amber
                drawText(image, x, y, byte, kPanelBackground, f);
            } else {
                drawValue(image, x, y, byte, previous && previous->memory[address] != m.memory[address], f);
            }
        }
    }
}

void drawSprite(Image& image, const DebugLayout& l, const chip8::Chip8& m) {
    const int f = l.fontScale, cell = l.spriteCell;
    drawText(image, l.spriteX, l.bottomY, l.beside ? "SPRITE" : "SPRITE AT I", kPanelHeading, f);
    const int top = lineY(l, l.bottomY, kCodeFirstLine);
    fillRect(image, l.spriteX, top, 8 * cell, kSpriteRows * cell, kPixelGap);
    const int inner = cell >= 4 ? cell - 1 : cell;  // a 1px grid between cells, as on the display
    for (int row = 0; row < kSpriteRows; ++row) {
        const std::uint8_t bits = m.memory[(m.i + row) & 0xFFF];
        for (int col = 0; col < 8; ++col) {
            const bool on = bits & (0x80 >> col);
            fillRect(image, l.spriteX + col * cell, top + row * cell, inner, inner, on ? kPixelOn : kPixelOff);
        }
    }
}

void drawStack(Image& image, const DebugLayout& l, const chip8::Chip8& m, const chip8::Chip8* previous) {
    const int f = l.fontScale, advance = kGlyphAdvance * f;
    drawText(image, l.stackX, l.bottomY, "STACK", kPanelHeading, f);
    const int first = std::max(0, m.sp - kStackSlots);  // with more than 8 entries, the deepest 8
    for (int s = 0; s < kStackSlots; ++s) {
        const int index = first + s;
        const int y = lineY(l, l.bottomY, kCodeFirstLine + s);
        if (index >= m.sp) {
            drawText(image, l.stackX, y, format("%X  ---", index), kPanelDivider, f);  // empty slot
            continue;
        }
        const bool changed = previous && (index >= previous->sp || previous->stack[index] != m.stack[index]);
        drawText(image, l.stackX, y, format("%X", index), kPanelLabel, f);
        drawValue(image, l.stackX + 3 * advance, y, format("%03X", m.stack[index]), changed, f);
    }
}

void drawKeypad(Image& image, const DebugLayout& l, const chip8::Chip8& m) {
    const int f = l.fontScale, size = l.keySize;
    drawText(image, l.keypadX, l.bottomY, "KEYPAD", kPanelHeading, f);
    const int top = lineY(l, l.bottomY, kCodeFirstLine);
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            const int key = kKeypadLayout[row][col];
            const int x = l.keypadX + col * (size + l.keyGap);
            const int y = top + row * (size + l.keyGap);
            const bool down = m.keyDown(key);
            if (down) {
                fillRect(image, x, y, size, size, kPanelValue);  // pressed: lit key, dark digit
            } else {
                fillRect(image, x, y, size, size, kPanelDivider);  // outline
                fillRect(image, x + f, y + f, size - 2 * f, size - 2 * f, kPanelBackground);
            }
            const char digit[2] = {"0123456789ABCDEF"[key], 0};
            drawText(image, x + (size - kGlyphWidth * f) / 2, y + (size - kGlyphHeight * f) / 2, digit,
                     down ? kPanelBackground : kPanelLabel, f);
        }
    }
}

}  // namespace

std::vector<RegisterField> registerFields(const chip8::Chip8& m, const chip8::Chip8* previous) {
    // Two columns: labels at characters 0 and 9, values three characters later.
    std::vector<RegisterField> fields;
    for (int r = 0; r < 16; ++r) {
        fields.push_back({2 + r % 8, r < 8 ? 0 : 9, format("V%X", r), format("%02X", m.v[r]),
                          previous && previous->v[r] != m.v[r]});
    }
    fields.push_back({11, 0, "PC", format("%03X", m.pc)});
    fields.push_back({11, 9, "I", format("%03X", m.i), previous && previous->i != m.i});
    fields.push_back({12, 0, "OP", format("%04X", m.lastOpcode)});
    fields.push_back({12, 9, "SP", format("%02X", m.sp), previous && previous->sp != m.sp});
    fields.push_back({13, 0, "DT", format("%02X", m.delayTimer), previous && previous->delayTimer != m.delayTimer});
    fields.push_back({13, 9, "ST", format("%02X", m.soundTimer), previous && previous->soundTimer != m.soundTimer});
    return fields;
}

std::vector<std::string> registerLines(const chip8::Chip8& m) {
    std::vector<std::string> lines(kRegisterLines);
    lines[0] = "REGISTERS";
    for (const auto& field : registerFields(m)) {
        std::string& line = lines[field.line];
        const std::size_t end = static_cast<std::size_t>(field.column) + 3 + field.value.size();
        if (line.size() < end) line.resize(end, ' ');
        line.replace(field.column, field.label.size(), field.label);
        line.replace(field.column + 3, field.value.size(), field.value);
    }
    return lines;
}

CodeListing codeListing(const chip8::Chip8& m) {
    // Two bytes per line, in pages: as PC moves on one instruction the bar
    // moves down a line, and after 8 lines the listing moves on 8, so there
    // are always two lines above the bar and two below. Kept inside memory.
    const int pc = m.pc & 0xFFF;
    const int barLine = kCodeFirstBarLine + (pc >> 1) % kCodePage;
    const int last = static_cast<int>(chip8::kMemorySize) - 2 * kCodeLines;
    const int start = std::clamp(pc - 2 * barLine, 0, last);
    CodeListing listing;
    listing.start = start;
    listing.current = (pc - start) / 2;
    for (int k = 0; k < kCodeLines; ++k) {
        const int address = start + 2 * k;
        const auto opcode = static_cast<std::uint16_t>(m.memory[address] << 8 | m.memory[(address + 1) & 0xFFF]);
        listing.lines.push_back(format("%03X %04X  %s", address, opcode, chip8asm::disassemble(opcode).c_str()));
    }
    return listing;
}

MemoryDump memoryDump(const chip8::Chip8& m) {
    const int rowOfI = (m.i & 0xFFF) / kMemoryRowBytes * kMemoryRowBytes;
    const int last = static_cast<int>(chip8::kMemorySize) - kMemoryRows * kMemoryRowBytes;
    MemoryDump dump;
    dump.start = std::clamp(rowOfI - kMemoryBeforeRows * kMemoryRowBytes, 0, last);
    for (int row = 0; row < kMemoryRows; ++row) {
        const int address = dump.start + row * kMemoryRowBytes;
        std::string line = format("%03X ", address);
        for (int k = 0; k < kMemoryRowBytes; ++k) line += format(" %02X", m.memory[address + k]);
        dump.lines.push_back(line);
    }
    return dump;
}

DebugLayout debugLayout(int scale) {
    return debugLayout(scale, chip8::kDisplayWidth * scale, chip8::kDisplayHeight * scale);
}

DebugLayout debugLayout(int scale, int displayWidth, int displayHeight, bool beside) {
    DebugLayout l{};
    l.beside = beside;
    l.fontScale = std::max(1, scale / 5);
    const int f = l.fontScale, advance = kGlyphAdvance * f;
    l.lineHeight = 10 * f;

    // Top: the display (or the picture in its place), then the side panel with
    // the register and code columns.
    l.panelX = displayWidth;
    l.textX = displayWidth + 2 * advance;
    l.codeX = l.textX + (kRegisterChars + kColumnGap) * advance;
    l.textY = 5 * f;
    const int panelTextHeight = l.textY + kRegisterLines * l.lineHeight + 2 * f;
    l.spriteCell = 5 * f;
    l.keySize = 14 * f;
    l.keyGap = 3 * f;

    if (beside) {
        // Everything in the column to the right of the picture: under the
        // registers and code, memory, the sprite and the stack side by side.
        // No keypad panel: the picture (the handheld) has its own.
        l.bottomY = panelTextHeight + f + 5 * f;
        l.memoryX = l.textX;
        l.spriteX = l.memoryX + (kMemoryChars + 2) * advance;
        l.stackX = l.spriteX + 8 * l.spriteCell + 2 * advance;
        l.keypadX = -1;
        l.width = std::max(displayWidth + kPanelChars * advance, l.stackX + (kStackChars + 1) * advance);
        l.height = std::max(displayHeight, l.bottomY + kLowerLines * l.lineHeight + 3 * f);
        return l;
    }
    const int topHeight = std::max(displayHeight, panelTextHeight);

    // Below a divider: memory and the sprite under the display, the stack
    // under the register column and the keypad under the code column (or
    // further right when the display is too small for them to fit).
    l.bottomY = topHeight + f + 5 * f;
    l.memoryX = 2 * advance;
    l.spriteX = l.memoryX + (kMemoryChars + kSectionGap) * advance;
    const int spriteWidth = std::max(8 * l.spriteCell, textWidth("SPRITE AT I", f));
    l.stackX = std::max(l.textX, l.spriteX + spriteWidth + kSectionGap * advance);
    l.keypadX = std::max(l.codeX, l.stackX + (kStackChars + kSectionGap) * advance);
    const int keypadWidth = 4 * l.keySize + 3 * l.keyGap;

    l.width = std::max(displayWidth + kPanelChars * advance, l.keypadX + keypadWidth + 2 * advance);
    l.height = l.bottomY + kLowerLines * l.lineHeight + 3 * f;
    return l;
}

std::string debugStatus(const chip8::Debugger* debugger) {
    if (!debugger) return "";
    if (!debugger->paused()) return "RUNNING";
    return debugger->atBreakpoint() ? "BREAK" : "PAUSED";
}

Image renderDebugView(const chip8::Chip8& machine, int scale, const chip8::Chip8* previous,
                      const chip8::Debugger* debugger, const Image* screen, bool beside) {
    const Image display = screen ? Image(0, 0) : renderDisplay(machine, scale);
    const Image& picture = screen ? *screen : display;
    const DebugLayout l = debugLayout(scale, picture.width, picture.height, beside);
    const int f = l.fontScale;
    Image image(l.width, l.height, kPanelBackground);
    blit(image, picture, 0, 0);
    const int dividerY = l.bottomY - 5 * f - f;
    if (beside) {
        fillRect(image, l.panelX, 0, f, l.height, kPanelDivider);
        fillRect(image, l.panelX, dividerY, l.width - l.panelX, f, kPanelDivider);
    } else {
        fillRect(image, l.panelX, 0, f, dividerY, kPanelDivider);
        fillRect(image, 0, dividerY, l.width, f, kPanelDivider);
    }

    drawRegisters(image, l, machine, previous);
    drawCode(image, l, machine, debugger);
    drawMemory(image, l, machine, previous);
    drawSprite(image, l, machine);
    drawStack(image, l, machine, previous);
    if (l.keypadX >= 0) drawKeypad(image, l, machine);
    return image;
}

}  // namespace gfx
