// A plain RGB pixel buffer that every output (window, PNG) is drawn from.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#pragma once

#include <algorithm>
#include <cstdint>
#include <vector>

namespace gfx {

struct Image {
    Image(int w, int h, std::uint32_t fill = 0) : width(w), height(h), pixels(static_cast<std::size_t>(w) * h, fill) {}

    std::uint32_t& at(int x, int y) { return pixels[static_cast<std::size_t>(y) * width + x]; }
    std::uint32_t at(int x, int y) const { return pixels[static_cast<std::size_t>(y) * width + x]; }

    int width;
    int height;
    std::vector<std::uint32_t> pixels;  // 0x00RRGGBB
};

// Fills a rectangle, cut off at the image's edges.
inline void fillRect(Image& image, int x, int y, int w, int h, std::uint32_t colour) {
    const int x0 = std::max(x, 0), y0 = std::max(y, 0);
    const int x1 = std::min(x + w, image.width), y1 = std::min(y + h, image.height);
    for (int py = y0; py < y1; ++py) {
        for (int px = x0; px < x1; ++px) image.at(px, py) = colour;
    }
}

// Copies `src` into `dst` with its top-left corner at (x, y), cut off at dst's edges.
inline void blit(Image& dst, const Image& src, int x, int y) {
    for (int sy = 0; sy < src.height; ++sy) {
        const int dy = y + sy;
        if (dy < 0 || dy >= dst.height) continue;
        for (int sx = 0; sx < src.width; ++sx) {
            const int dx = x + sx;
            if (dx >= 0 && dx < dst.width) dst.at(dx, dy) = src.at(sx, sy);
        }
    }
}

}  // namespace gfx
