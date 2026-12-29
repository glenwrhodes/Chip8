// Turns the 64x32 CHIP-8 display into a scaled-up image.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#pragma once

#include "core/chip8.h"
#include "gfx/image.h"

namespace gfx {

constexpr std::uint32_t kPixelOn = 0x9BE36B;    // green phosphor
constexpr std::uint32_t kPixelOff = 0x16261A;
constexpr std::uint32_t kPixelGap = 0x101C13;   // thin grid between cells, so each pixel reads clearly

// Each CHIP-8 pixel becomes a scale x scale block; with scale >= 4 the
// right and bottom edge of every block is drawn as a 1px grid line.
Image renderDisplay(const chip8::Chip8& machine, int scale);

}  // namespace gfx
