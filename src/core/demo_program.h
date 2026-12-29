// A tiny built-in CHIP-8 program written for this project: it clears the
// screen and draws the font digits 1 2 3 in the middle, then loops forever.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#pragma once

#include <array>
#include <cstdint>

namespace chip8 {

inline constexpr std::array<std::uint8_t, 30> kDemoProgram = {
    0x00, 0xE0,  // 200: CLS
    0x6A, 0x0D,  // 202: VA = 13      y for all digits (screen is 32 tall, glyph is 5)
    0x60, 0x01,  // 204: V0 = 1       digit
    0x61, 0x18,  // 206: V1 = 24      x
    0xF0, 0x29,  // 208: I = glyph(V0)
    0xD1, 0xA5,  // 20A: draw 5 rows at (V1, VA)
    0x60, 0x02,  // 20C: V0 = 2
    0x61, 0x1E,  // 20E: V1 = 30
    0xF0, 0x29,  // 210: I = glyph(V0)
    0xD1, 0xA5,  // 212: draw
    0x60, 0x03,  // 214: V0 = 3
    0x61, 0x24,  // 216: V1 = 36
    0xF0, 0x29,  // 218: I = glyph(V0)
    0xD1, 0xA5,  // 21A: draw
    0x12, 0x1C,  // 21C: jump to 21C (halt)
};

}  // namespace chip8
