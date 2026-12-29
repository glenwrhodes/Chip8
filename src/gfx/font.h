// A small built-in 5x7 pixel font for the debugger and other panels, drawn
// straight into an Image (no font files).
// Copyright (c) 2026 Tiny Moosh Games Inc.
#pragma once

#include <array>
#include <cstdint>
#include <string_view>

#include "gfx/image.h"

namespace gfx {

constexpr int kGlyphWidth = 5;
constexpr int kGlyphHeight = 7;
constexpr int kGlyphAdvance = 6;  // one blank column between characters

// The glyph's rows, top first; bit 4 is the leftmost pixel. Lower case is
// drawn as upper case, except a small 'x' for hex numbers (0x2A); a character
// the font doesn't have is a hollow box.
std::array<std::uint8_t, kGlyphHeight> glyphRows(char c);
bool hasGlyph(char c);

// Width of `text` in pixels, including the blank column after the last character.
int textWidth(std::string_view text, int scale = 1);

// Draws `text` with its top-left corner at (x, y), each font pixel a
// scale x scale block. Anything outside the image is cut off.
void drawText(Image& image, int x, int y, std::string_view text, std::uint32_t colour, int scale = 1);

}  // namespace gfx
