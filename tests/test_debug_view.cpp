// The pixel font and the debugger view.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#include <doctest/doctest.h>

#include <string>

#include "core/chip8.h"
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

TEST_CASE("the debug view is the display with the register text drawn beside it") {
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
    const auto lines = gfx::registerLines(m);
    for (std::size_t n = 0; n < lines.size(); ++n) {
        const int f = layout.fontScale;
        const int w = gfx::textWidth(lines[n], f), h = gfx::kGlyphHeight * f;
        gfx::Image expected(w, h, gfx::kPanelBackground);
        gfx::drawText(expected, 0, 0, lines[n], gfx::kPanelValue, f);
        const int y = layout.textY + static_cast<int>(n) * layout.lineHeight;
        CHECK_MESSAGE(ink(image, layout.textX, y, w, h, gfx::kPanelBackground) ==
                          ink(expected, 0, 0, w, h, gfx::kPanelBackground),
                      "line ", n, ": ", lines[n]);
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
