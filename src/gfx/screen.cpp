// Copyright (c) 2026 Tiny Moosh Games Inc.
#include "gfx/screen.h"

namespace gfx {

Image renderDisplay(const chip8::Chip8& machine, int scale) {
    Image image(chip8::kDisplayWidth * scale, chip8::kDisplayHeight * scale, kPixelGap);
    const int cell = scale >= 4 ? scale - 1 : scale;
    for (int cy = 0; cy < chip8::kDisplayHeight; ++cy) {
        for (int cx = 0; cx < chip8::kDisplayWidth; ++cx) {
            const std::uint32_t colour = machine.pixel(cx, cy) ? kPixelOn : kPixelOff;
            for (int dy = 0; dy < cell; ++dy) {
                for (int dx = 0; dx < cell; ++dx) image.at(cx * scale + dx, cy * scale + dy) = colour;
            }
        }
    }
    return image;
}

}  // namespace gfx
