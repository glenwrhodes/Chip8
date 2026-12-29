// Small built-in CHIP-8 programs written for this project.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string_view>

namespace chip8 {

// "digits": clears the screen and draws the font digits 1 2 3 in the middle,
// then loops forever.
inline constexpr std::array<std::uint8_t, 30> kDigitsDemo = {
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

// "bounce": a 4x4 ball moves one pixel diagonally every 2 frames (30 px/s),
// paced by the delay timer, and bounces off all four edges. It moves by
// erasing itself (drawing again in XOR mode) and drawing at the new spot.
// The new position is worked out while waiting for the timer, so the erase
// and the redraw are back to back right after a frame starts: the ball never
// disappears in a captured frame.
//   V1, V2 = new x, y    V6, V7 = x, y where the ball is drawn now
//   V3 = 0 moving right / 1 left     V4 = 0 down / 1 up     V5 = timer scratch
inline constexpr std::uint8_t kBounceTicksPerStep = 2;
inline constexpr std::uint8_t kBounceStartX = 40;
inline constexpr std::uint8_t kBounceStartY = 20;
inline constexpr std::uint8_t kBounceMaxX = 64 - 4;
inline constexpr std::uint8_t kBounceMaxY = 32 - 4;

inline constexpr std::array<std::uint8_t, 94> kBounceDemo = {
    0x00, 0xE0,  // 200: CLS
    0xA2, 0x5A,  // 202: I = 25A      ball sprite
    0x61, kBounceStartX,  // 204: V1 = start x
    0x62, kBounceStartY,  // 206: V2 = start y
    0x66, kBounceStartX,  // 208: V6 = start x
    0x67, kBounceStartY,  // 20A: V7 = start y
    0x63, 0x00,  // 20C: V3 = 0       moving right
    0x64, 0x00,  // 20E: V4 = 0       moving down
    0x65, 0x01,  // 210: V5 = 1
    0xF5, 0x15,  // 212: delay timer = 1   so the first step also starts on a frame
    0xD6, 0x74,  // 214: draw ball at (V6, V7)
    // loop:
    0x22, 0x32,  // 216: call moveX         new position into V1, V2
    0x22, 0x46,  // 218: call moveY
    0x22, 0x2A,  // 21A: call waitTimer
    0xD6, 0x74,  // 21C: erase ball at old position
    0xD1, 0x24,  // 21E: draw ball at new position
    0x65, kBounceTicksPerStep,  // 220: V5 = ticks per step
    0xF5, 0x15,  // 222: delay timer = V5    time the next step from now
    0x86, 0x10,  // 224: V6 = V1
    0x87, 0x20,  // 226: V7 = V2
    0x12, 0x16,  // 228: jump loop
    // waitTimer: spin until the delay timer reaches 0
    0xF5, 0x07,  // 22A: V5 = delay timer
    0x35, 0x00,  // 22C: skip next if V5 == 0
    0x12, 0x2A,  // 22E: jump 22A
    0x00, 0xEE,  // 230: return
    // moveX
    0x33, 0x00,  // 232: skip next if V3 == 0 (moving right)
    0x12, 0x3E,  // 234: jump moveLeft
    0x71, 0x01,  // 236: V1 += 1
    0x41, kBounceMaxX,  // 238: skip next if V1 != right edge
    0x63, 0x01,  // 23A: V3 = 1          turn left
    0x00, 0xEE,  // 23C: return
    // moveLeft
    0x71, 0xFF,  // 23E: V1 -= 1 (adds 255, wraps)
    0x41, 0x00,  // 240: skip next if V1 != 0
    0x63, 0x00,  // 242: V3 = 0          turn right
    0x00, 0xEE,  // 244: return
    // moveY
    0x34, 0x00,  // 246: skip next if V4 == 0 (moving down)
    0x12, 0x52,  // 248: jump moveUp
    0x72, 0x01,  // 24A: V2 += 1
    0x42, kBounceMaxY,  // 24C: skip next if V2 != bottom edge
    0x64, 0x01,  // 24E: V4 = 1          turn up
    0x00, 0xEE,  // 250: return
    // moveUp
    0x72, 0xFF,  // 252: V2 -= 1
    0x42, 0x00,  // 254: skip next if V2 != 0
    0x64, 0x00,  // 256: V4 = 0          turn down
    0x00, 0xEE,  // 258: return
    // ball sprite
    0x60,        // 25A: .XX.
    0xF0,        // 25B: XXXX
    0xF0,        // 25C: XXXX
    0x60,        // 25D: .XX.
};

struct Demo {
    std::string_view name;
    std::span<const std::uint8_t> program;
};

inline constexpr std::array<Demo, 2> kDemos = {{
    {"digits", kDigitsDemo},
    {"bounce", kBounceDemo},
}};

}  // namespace chip8
