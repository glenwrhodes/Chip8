// The pixel font and the debugger view.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <string>
#include <vector>

#include "core/chip8.h"
#include "core/debugger.h"
#include "gfx/debug_view.h"
#include "gfx/font.h"
#include "gfx/screen.h"
#include "gfx/view.h"

namespace {

// Which pixels of a w x h area at (x, y) differ from `background`, as a string of '#' and '.'.
std::string ink(const gfx::Image& image, int x, int y, int w, int h, std::uint32_t background) {
    std::string out;
    for (int py = y; py < y + h; ++py) {
        for (int px = x; px < x + w; ++px) out += image.at(px, py) == background ? '.' : '#';
        out += '\n';
    }
    return out;
}

// True if `text`, drawn at (x, y) in the view's font, has the same shape as
// the same text drawn on its own (colours aside).
bool showsText(const gfx::Image& image, int x, int y, const std::string& text, int f, std::uint32_t background) {
    const int w = gfx::textWidth(text, f), h = gfx::kGlyphHeight * f;
    gfx::Image expected(w, h, background);
    gfx::drawText(expected, 0, 0, text, background ^ 0xFFFFFF, f);
    return ink(image, x, y, w, h, background) == ink(expected, 0, 0, w, h, background);
}

}  // namespace

TEST_CASE("the font draws 5x7 glyphs, upper and lower case alike, scaled in blocks") {
    gfx::Image a(6, 7);
    gfx::drawText(a, 0, 0, "A", 0xFFFFFF);
    CHECK(ink(a, 0, 0, 5, 7, 0) ==
          ".###.\n"
          "#...#\n"
          "#...#\n"
          "#####\n"
          "#...#\n"
          "#...#\n"
          "#...#\n");

    gfx::Image lower(6, 7);
    gfx::drawText(lower, 0, 0, "a", 0xFFFFFF);
    CHECK(lower.pixels == a.pixels);

    gfx::Image big(12, 14);
    gfx::drawText(big, 0, 0, "A", 0xFFFFFF, 2);
    CHECK(big.at(2, 0) == 0xFFFFFF);  // font pixel (1, 0) covers (2..3, 0..1)
    CHECK(big.at(3, 1) == 0xFFFFFF);
    CHECK(big.at(1, 1) == 0);
    CHECK(gfx::textWidth("AB", 2) == 24);

    for (char c : std::string("0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ :-./()+=<>?#!")) {
        CHECK_MESSAGE(gfx::hasGlyph(c), "no glyph for '", c, "'");
    }
    CHECK_FALSE(gfx::hasGlyph('~'));  // drawn as a hollow box
}

TEST_CASE("the register panel lists V0-VF, PC, I, the opcode, SP and both timers in hex") {
    chip8::Chip8 m;
    for (int r = 0; r < 16; ++r) m.v[r] = static_cast<std::uint8_t>(r * 0x11);
    m.pc = 0x2A4;
    m.i = 0x05F;
    m.lastOpcode = 0xD015;
    m.sp = 2;
    m.delayTimer = 0x3C;
    m.soundTimer = 0x05;
    const auto lines = gfx::registerLines(m);
    REQUIRE(lines.size() == 14);
    CHECK(lines[0] == "REGISTERS");
    CHECK(lines[2] == "V0 00    V8 88");
    CHECK(lines[9] == "V7 77    VF FF");
    CHECK(lines[11] == "PC 2A4   I  05F");
    CHECK(lines[12] == "OP D015  SP 02");
    CHECK(lines[13] == "DT 3C    ST 05");
}

TEST_CASE("the code listing disassembles around PC, with the instruction at PC marked") {
    chip8::Chip8 m;
    const std::array<std::uint8_t, 8> program = {0x6A, 0x2B, 0xA2, 0xF0, 0xD0, 0x15, 0x12, 0x00};
    m.loadProgram(program);
    m.pc = 0x204;
    auto listing = gfx::codeListing(m);
    REQUIRE(listing.lines.size() == gfx::kCodeLines);
    CHECK(listing.current == 4);  // four instructions above it: 1FC 1FE 200 202
    CHECK(listing.lines[2] == "200 6A2B  LD VA, 0x2B");
    CHECK(listing.lines[3] == "202 A2F0  LD I, 0x2F0");
    CHECK(listing.lines[4] == "204 D015  DRW V0, V1, 5");
    CHECK(listing.lines[5] == "206 1200  JP 0x200");
    CHECK(listing.lines[6] == "208 0000  SYS 0x000");

    m.pc = 0x000;  // at the start of memory the listing can't go back
    listing = gfx::codeListing(m);
    CHECK(listing.current == 0);
    CHECK(listing.lines[0].starts_with("000 "));
    m.pc = 0xFFE;  // nor past the end
    listing = gfx::codeListing(m);
    CHECK(listing.current == gfx::kCodeLines - 1);
    CHECK(listing.lines.back().starts_with("FFE "));
}

TEST_CASE("the debug view is the display with the registers and code drawn beside it") {
    chip8::Chip8 m;
    m.display[5] = 1;
    m.v[3] = 0xAB;
    m.pc = 0x31C;
    const auto image = gfx::renderDebugView(m, 10);
    const auto layout = gfx::debugLayout(10);
    CHECK(image.width == layout.width);
    CHECK(image.height == layout.height);
    CHECK(layout.panelX == 640);

    // Left part: exactly the plain display.
    const auto display = gfx::renderDisplay(m, 10);
    bool same = true;
    for (int y = 0; y < display.height; ++y) {
        for (int x = 0; x < display.width; ++x) same = same && image.at(x, y) == display.at(x, y);
    }
    CHECK(same);

    // Each line of the panel has the same shape as that text drawn on its own.
    const int f = layout.fontScale;
    const auto lines = gfx::registerLines(m);
    for (std::size_t n = 0; n < lines.size(); ++n) {
        const int y = layout.textY + static_cast<int>(n) * layout.lineHeight;
        CHECK_MESSAGE(showsText(image, layout.textX, y, lines[n], f, gfx::kPanelBackground), "line ", n, ": ", lines[n]);
    }
    CHECK(showsText(image, layout.codeX, layout.textY, "CODE", f, gfx::kPanelBackground));
    const auto listing = gfx::codeListing(m);
    for (int k = 0; k < gfx::kCodeLines; ++k) {
        const int y = layout.textY + (gfx::kCodeFirstLine + k) * layout.lineHeight;
        // The instruction at PC is dark text on the highlight bar; the others are on the panel.
        const bool current = k == listing.current;
        const auto background = current ? gfx::kPanelHighlight : gfx::kPanelBackground;
        CHECK_MESSAGE(showsText(image, layout.codeX, y, listing.lines[k], f, background), "code ", k, ": ",
                      listing.lines[k]);
        CHECK(image.at(layout.codeX - 2 * f, y) == background);
    }
}

TEST_CASE("--view screen is the plain display, so existing frames don't change") {
    chip8::Chip8 m;
    m.display[100] = 1;
    gfx::View view = gfx::View::Debug;
    REQUIRE(gfx::parseView("screen", view));
    CHECK(view == gfx::View::Screen);
    CHECK(gfx::renderView(view, m, 10).pixels == gfx::renderDisplay(m, 10).pixels);
    CHECK(gfx::parseView("debug", view));
    CHECK(view == gfx::View::Debug);
    CHECK_FALSE(gfx::parseView("nope", view));
}

TEST_CASE("registers that differ from the previous picture are marked changed, except PC and the opcode") {
    chip8::Chip8 before, now;
    now.v[3] = 7;
    now.i = 0x300;
    now.delayTimer = 9;
    now.pc = 0x204;
    now.lastOpcode = 0x6307;
    std::vector<std::string> changed;
    for (const auto& field : gfx::registerFields(now, &before)) {
        if (field.changed) changed.push_back(field.label);
    }
    CHECK(changed == std::vector<std::string>{"V3", "I", "DT"});
    for (const auto& field : gfx::registerFields(now)) CHECK_FALSE(field.changed);  // no previous picture
}

TEST_CASE("the memory dump shows 8 rows of 8 bytes from two rows above I, kept inside memory") {
    chip8::Chip8 m;
    m.memory[0x211] = 0xAB;
    m.i = 0x211;
    auto dump = gfx::memoryDump(m);
    CHECK(dump.start == 0x200);
    REQUIRE(dump.lines.size() == gfx::kMemoryRows);
    CHECK(dump.lines[2] == "210  00 AB 00 00 00 00 00 00");
    m.i = 0x003;
    CHECK(gfx::memoryDump(m).start == 0x000);
    m.i = 0xFFF;
    CHECK(gfx::memoryDump(m).start == 0x1000 - 64);
}

TEST_CASE("the lower sections show the sprite at I, the byte at I, what changed, the stack and the keys down") {
    chip8::Chip8 before;
    chip8::Chip8 m = before;
    m.i = 0x211;
    m.memory[0x211] = 0x81;  // sprite row 0: leftmost and rightmost pixels
    m.memory[0x205] = 0x42;  // written this frame
    m.v[3] = 1;              // changed this frame
    m.stack[0] = 0x3EC;      // a call this frame
    m.sp = 1;
    m.setKey(5, true);
    const auto image = gfx::renderDebugView(m, 10, &before);
    const auto l = gfx::debugLayout(10);
    const int f = l.fontScale, advance = gfx::kGlyphAdvance * f;
    const int firstLine = l.bottomY + gfx::kCodeFirstLine * l.lineHeight;

    // Sprite preview: row 0 of the sprite at I is 1000 0001.
    for (int col = 0; col < 8; ++col) {
        const bool on = col == 0 || col == 7;
        CHECK(image.at(l.spriteX + col * l.spriteCell, firstLine) == (on ? gfx::kPixelOn : gfx::kPixelOff));
    }
    CHECK(image.at(l.spriteX, firstLine + l.spriteCell) == gfx::kPixelOff);  // row 1 is 00

    // Memory: the byte at I (row 2, byte 1) has the amber box; 205 (row 0, byte 5) changed; 206 didn't.
    auto byteBox = [&](int row, int k) {
        return image.at(l.memoryX + (5 + 3 * k) * advance - f, firstLine + row * l.lineHeight - f);
    };
    CHECK(byteBox(2, 1) == gfx::kPanelHighlight);
    CHECK(byteBox(0, 5) == gfx::kPanelChangedBox);
    CHECK(byteBox(0, 6) == gfx::kPanelBackground);

    // Registers: V3 changed, V4 didn't.
    auto valueBox = [&](int line) { return image.at(l.textX + 3 * advance - f, l.textY + line * l.lineHeight - f); };
    CHECK(valueBox(5) == gfx::kPanelChangedBox);
    CHECK(valueBox(6) == gfx::kPanelBackground);

    // Stack: the new entry, boxed as changed.
    CHECK(showsText(image, l.stackX + 3 * advance, firstLine, "3EC", f, gfx::kPanelChangedBox));

    // Keypad: 5 (row 1, column 1 on the VIP's layout) is lit, 6 isn't.
    const int key5x = l.keypadX + l.keySize + l.keyGap, key5y = firstLine + l.keySize + l.keyGap;
    CHECK(image.at(key5x + 1, key5y + 1) == gfx::kPanelValue);
    CHECK(image.at(key5x + l.keySize + l.keyGap + 1, key5y + 1) == gfx::kPanelDivider);

    // Without a previous picture nothing is boxed as changed.
    const auto plain = gfx::renderDebugView(m, 10);
    CHECK(std::count(plain.pixels.begin(), plain.pixels.end(), gfx::kPanelChangedBox) == 0);
}

TEST_CASE("stepping moves the bar down a line at a time, and the listing pages on every 8 lines") {
    chip8::Chip8 m;
    m.pc = 0x380;  // (0x380 / 2) % 8 == 0: the bar starts a page on line 2
    std::vector<int> bars;
    for (int k = 0; k < 10; ++k, m.pc += 2) bars.push_back(gfx::codeListing(m).current);
    CHECK(bars == std::vector<int>{2, 3, 4, 5, 6, 7, 8, 9, 2, 3});
    m.pc = 0x285;  // code at odd addresses stays aligned
    CHECK(gfx::codeListing(m).lines[gfx::codeListing(m).current].starts_with("285 "));
}

TEST_CASE("the debug view shows whether the run is paused, and a marker beside each breakpoint") {
    chip8::Chip8 m;
    chip8::Debugger debugger(m);
    CHECK(gfx::debugStatus(nullptr).empty());
    CHECK(gfx::debugStatus(&debugger) == "RUNNING");
    chip8::Chip8 other;
    chip8::Debugger paused(other);
    paused.pause();
    CHECK(gfx::debugStatus(&paused) == "PAUSED");

    debugger.addBreakpoint(0x200);
    debugger.tick();  // stops at once, before the instruction at 200
    CHECK(gfx::debugStatus(&debugger) == "BREAK");

    const auto l = gfx::debugLayout(10);
    const auto listing = gfx::codeListing(m);
    const int f = l.fontScale, advance = gfx::kGlyphAdvance * f;
    const auto image = gfx::renderDebugView(m, 10, nullptr, &debugger);
    const int markerX = l.codeX - 2 * advance + f;
    auto markerAt = [&](int k) {
        return image.at(markerX, l.textY + (gfx::kCodeFirstLine + k) * l.lineHeight + 2 * f);
    };
    CHECK(markerAt(listing.current) == gfx::kPanelBreak);
    CHECK(markerAt(listing.current + 1) == gfx::kPanelBackground);
    CHECK(showsText(image, l.codeX + 19 * advance, l.textY, "BREAK", f, gfx::kPanelBreak));
}
