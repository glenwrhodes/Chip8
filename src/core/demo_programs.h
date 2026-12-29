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

// "counter": counts up by one every second and shows it in decimal, 000 to
// 255 (then wraps to 000), with the font digits at x = 24, 30, 36, y = 13.
//
// Redrawing three digits by erasing and drawing each one takes a whole frame,
// so a captured frame could show a half-updated number. Instead, while waiting
// out the second, the program prepares a "change" sprite per digit: the rows
// currently on screen XOR the rows of the new glyph. When the second is up,
// drawing those three sprites (6 instructions, early in a frame) turns the old
// number into the new one in one go; a digit that didn't change has an empty
// change sprite.
//   VE = the count   VA = digit index 0..2   VB = 5 * digit index
//   V0..V9 = scratch (glyph rows), then x, y for drawing
inline constexpr std::uint8_t kCounterFramesPerCount = 60;
inline constexpr std::uint8_t kCounterFirstWait = 12;  // longer than preparing the first number takes
inline constexpr std::uint8_t kCounterX = 24;
inline constexpr std::uint8_t kCounterY = 13;
inline constexpr int kCounterDigitSpacing = 6;

inline constexpr std::array<std::uint8_t, 139> kCounterDemo = {
    0x00, 0xE0,  // 200: CLS
    0x6E, 0x00,  // 202: VE = 0           the count
    0x65, kCounterFirstWait,  // 204: V5 = first wait
    0xF5, 0x15,  // 206: delay timer = V5  so the first number also appears on a frame start
    // prepare: work out the change sprites for the number in VE
    0xA2, 0x6A,  // 208: I = NEW
    0xFE, 0x33,  // 20A: NEW[0..2] = hundreds, tens, ones of VE
    0x6A, 0x00,  // 20C: VA = 0           digit index
    0x6B, 0x00,  // 20E: VB = 0           offset of this digit's 5 rows
    // digitLoop:
    0xA2, 0x6D,  // 210: I = SHOWN
    0xFB, 0x1E,  // 212: I += VB
    0xF4, 0x65,  // 214: V0..V4 = rows on screen now
    0x85, 0x00,  // 216: V5 = V0
    0x86, 0x10,  // 218: V6 = V1
    0x87, 0x20,  // 21A: V7 = V2
    0x88, 0x30,  // 21C: V8 = V3
    0x89, 0x40,  // 21E: V9 = V4
    0xA2, 0x6A,  // 220: I = NEW
    0xFA, 0x1E,  // 222: I += VA
    0xF0, 0x65,  // 224: V0 = new digit
    0xF0, 0x29,  // 226: I = glyph(V0)
    0xF4, 0x65,  // 228: V0..V4 = new glyph rows
    0xA2, 0x6D,  // 22A: I = SHOWN
    0xFB, 0x1E,  // 22C: I += VB
    0xF4, 0x55,  // 22E: SHOWN rows = new glyph rows
    0x80, 0x53,  // 230: V0 ^= V5
    0x81, 0x63,  // 232: V1 ^= V6
    0x82, 0x73,  // 234: V2 ^= V7
    0x83, 0x83,  // 236: V3 ^= V8
    0x84, 0x93,  // 238: V4 ^= V9      V0..V4 = change rows
    0xA2, 0x7C,  // 23A: I = CHANGE
    0xFB, 0x1E,  // 23C: I += VB
    0xF4, 0x55,  // 23E: CHANGE rows = V0..V4
    0x7A, 0x01,  // 240: VA += 1
    0x7B, 0x05,  // 242: VB += 5
    0x3A, 0x03,  // 244: skip next if VA == 3
    0x12, 0x10,  // 246: jump digitLoop
    0x60, kCounterX,  // 248: V0 = x of the hundreds digit
    0x61, kCounterX + kCounterDigitSpacing,  // 24A: V1 = x of tens
    0x62, kCounterX + 2 * kCounterDigitSpacing,  // 24C: V2 = x of ones
    0x63, kCounterY,  // 24E: V3 = y
    // wait: spin until the delay timer reaches 0
    0xF5, 0x07,  // 250: V5 = delay timer
    0x35, 0x00,  // 252: skip next if V5 == 0
    0x12, 0x50,  // 254: jump wait
    // show: apply the three change sprites, back to back
    0xA2, 0x7C,  // 256: I = CHANGE + 0
    0xD0, 0x35,  // 258: draw at (V0, V3)
    0xA2, 0x81,  // 25A: I = CHANGE + 5
    0xD1, 0x35,  // 25C: draw at (V1, V3)
    0xA2, 0x86,  // 25E: I = CHANGE + 10
    0xD2, 0x35,  // 260: draw at (V2, V3)
    0x65, kCounterFramesPerCount,  // 262: V5 = 60
    0xF5, 0x15,  // 264: delay timer = V5    time the next count from now
    0x7E, 0x01,  // 266: VE += 1
    0x12, 0x08,  // 268: jump prepare
    // data
    0, 0, 0,     // 26A: NEW      3 decimal digits
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  // 26D: SHOWN   5 rows per digit as on screen (blank at start)
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  // 27C: CHANGE  5 rows per digit to XOR onto the screen
};

struct Demo {
    std::string_view name;
    std::span<const std::uint8_t> program;
};

inline constexpr std::array<Demo, 3> kDemos = {{
    {"digits", kDigitsDemo},
    {"bounce", kBounceDemo},
    {"counter", kCounterDemo},
}};

}  // namespace chip8
