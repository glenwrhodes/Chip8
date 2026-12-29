// The handheld shell view: a retro pocket console drawn in code around the
// screen, with the 4x4 hex keypad beside it. The design is original; all
// sizes are in CHIP-8 pixels (`scale` image pixels each), so it scales with
// the display.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#pragma once

#include <cstdint>

#include "core/chip8.h"
#include "gfx/image.h"

namespace gfx {

constexpr std::uint32_t kShellBackdrop = 0x23262C;        // the table it sits on
constexpr std::uint32_t kShellBackdropShadow = 0x17191D;
constexpr std::uint32_t kShellBody = 0xD9D3C3;            // cream plastic
constexpr std::uint32_t kShellBodyShadow = 0xB3AC9B;      // its lower edge
constexpr std::uint32_t kShellBezel = 0x393C43;           // charcoal around the screen
constexpr std::uint32_t kShellScreenEdge = 0x101511;      // the glass's dark rim
constexpr std::uint32_t kShellStripeRed = 0xC0392B;
constexpr std::uint32_t kShellStripeOrange = 0xE67E22;
constexpr std::uint32_t kShellLabel = 0xA9A396;           // small print on the bezel
constexpr std::uint32_t kShellKey = 0x4B4E56;             // keys 0-9
constexpr std::uint32_t kShellKeyHex = 0x8C2D3B;          // keys A-F
constexpr std::uint32_t kShellKeyShadow = 0x2A2C31;
constexpr std::uint32_t kShellKeyLabel = 0xEDE8DC;
constexpr std::uint32_t kShellLedOn = 0xFF4A3D;
constexpr std::uint32_t kShellGrille = 0x9C9584;          // speaker holes

// Where things go in the shell for a given display scale.
struct ShellLayout {
    int unit;                      // one CHIP-8 pixel, in image pixels
    int fontScale;                 // small print
    int width, height;             // whole view
    int bodyX, bodyY, bodyW, bodyH;
    int bezelX, bezelY, bezelW, bezelH;
    int screenX, screenY;          // top-left of the 64x32 screen
    int keypadX, keypadY;          // top-left of the keypad's first key
    int keySize, keyGap;
    int ledX, ledY, ledRadius;     // the power LED's centre
};
ShellLayout shellLayout(int scale);

// The shell with `screen` (the display, or the picker, at this scale) set into it.
Image renderShellView(const chip8::Chip8& machine, int scale, const Image& screen);

}  // namespace gfx
