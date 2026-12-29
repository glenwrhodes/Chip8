// A plain RGB pixel buffer that every output (window, PNG) is drawn from.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#pragma once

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

}  // namespace gfx
