// Copyright (c) 2026 Tiny Moosh Games Inc.
#include "gfx/debug_view.h"

#include <algorithm>
#include <cstdio>

#include "asm/disassembler.h"
#include "gfx/font.h"
#include "gfx/screen.h"

namespace gfx {

namespace {

constexpr int kRegisterLines = 14;  // as many as registerLines() returns
constexpr int kRegisterChars = 15;  // the longest register line
constexpr int kColumnGap = 3;       // characters between the register and code columns
constexpr int kCodeChars = 24;      // "2A4 D015  DRW VA, VB, 15"
constexpr int kCodeBefore = 4;      // instructions shown above the one at PC
// Two characters of margin, the two columns, two characters of margin.
constexpr int kPanelChars = 2 + kRegisterChars + kColumnGap + kCodeChars + 2;

std::string format(const char* pattern, int a, int b) {
    char text[32];
    std::snprintf(text, sizeof text, pattern, a, b);
    return text;
}

}  // namespace

std::vector<std::string> registerLines(const chip8::Chip8& m) {
    // Two columns: labels at characters 0 and 9, values at 3 and 12.
    std::vector<std::string> lines = {"REGISTERS", ""};
    for (int r = 0; r < 8; ++r) {
        char text[32];
        std::snprintf(text, sizeof text, "V%X %02X    V%X %02X", r, m.v[r], r + 8, m.v[r + 8]);
        lines.emplace_back(text);
    }
    lines.emplace_back("");
    lines.push_back(format("PC %03X   I  %03X", m.pc, m.i));
    lines.push_back(format("OP %04X  SP %02X", m.lastOpcode, m.sp));
    lines.push_back(format("DT %02X    ST %02X", m.delayTimer, m.soundTimer));
    return lines;
}

CodeListing codeListing(const chip8::Chip8& m) {
    // Two bytes per line from a little before PC, kept inside memory.
    const int pc = m.pc & 0xFFF;
    const int last = static_cast<int>(chip8::kMemorySize) - 2 * kCodeLines;
    const int start = std::clamp(pc - 2 * kCodeBefore, 0, last);
    CodeListing listing;
    listing.current = (pc - start) / 2;
    for (int k = 0; k < kCodeLines; ++k) {
        const int address = start + 2 * k;
        const auto opcode = static_cast<std::uint16_t>(m.memory[address] << 8 | m.memory[(address + 1) & 0xFFF]);
        char text[48];
        std::snprintf(text, sizeof text, "%03X %04X  %s", address, opcode, chip8asm::disassemble(opcode).c_str());
        listing.lines.emplace_back(text);
    }
    return listing;
}

DebugLayout debugLayout(int scale) {
    DebugLayout layout{};
    layout.fontScale = std::max(1, scale / 5);
    const int f = layout.fontScale;
    const int displayWidth = chip8::kDisplayWidth * scale;
    const int displayHeight = chip8::kDisplayHeight * scale;
    layout.panelX = displayWidth;
    layout.textX = displayWidth + 2 * kGlyphAdvance * f;
    layout.codeX = layout.textX + (kRegisterChars + kColumnGap) * kGlyphAdvance * f;
    layout.textY = 5 * f;
    layout.lineHeight = 10 * f;
    layout.width = displayWidth + kPanelChars * kGlyphAdvance * f;
    layout.height = std::max(displayHeight, layout.textY + kRegisterLines * layout.lineHeight + 2 * f);
    return layout;
}

Image renderDebugView(const chip8::Chip8& machine, int scale) {
    const DebugLayout layout = debugLayout(scale);
    const int f = layout.fontScale;
    Image image(layout.width, layout.height, kPanelBackground);
    blit(image, renderDisplay(machine, scale), 0, 0);
    fillRect(image, layout.panelX, 0, f, layout.height, kPanelDivider);

    const auto lines = registerLines(machine);
    for (std::size_t n = 0; n < lines.size(); ++n) {
        const int y = layout.textY + static_cast<int>(n) * layout.lineHeight;
        const std::string& line = lines[n];
        if (n == 0) {
            drawText(image, layout.textX, y, line, kPanelHeading, f);
            continue;
        }
        // Words alternate label, value; spaces keep their place so columns line up.
        bool value = false;
        for (std::size_t c = 0; c < line.size(); ++c) {
            if (line[c] == ' ') continue;
            if (c > 0 && line[c - 1] == ' ') value = !value;  // a new word starts
            const int x = layout.textX + static_cast<int>(c) * kGlyphAdvance * f;
            drawText(image, x, y, std::string_view(&line[c], 1), value ? kPanelValue : kPanelLabel, f);
        }
    }

    // The code column: its heading level with REGISTERS, the listing level with V0.
    drawText(image, layout.codeX, layout.textY, "CODE", kPanelHeading, f);
    const CodeListing listing = codeListing(machine);
    const int advance = kGlyphAdvance * f;
    for (int k = 0; k < static_cast<int>(listing.lines.size()); ++k) {
        const std::string& line = listing.lines[k];
        const int y = layout.textY + (kCodeFirstLine + k) * layout.lineHeight;
        if (k == listing.current) {
            // The instruction at PC: dark text on an amber bar.
            fillRect(image, layout.codeX - 3 * f, y - 2 * f, kCodeChars * advance + 4 * f, 11 * f, kPanelHighlight);
            drawText(image, layout.codeX, y, line, kPanelBackground, f);
            continue;
        }
        // Address and opcode dim, the instruction bright.
        drawText(image, layout.codeX, y, std::string_view(line).substr(0, 8), kPanelLabel, f);
        drawText(image, layout.codeX + 10 * advance, y, std::string_view(line).substr(10), kPanelValue, f);
    }
    return image;
}

}  // namespace gfx
