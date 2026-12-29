// Minimal PNG encoder: 8-bit RGB, one deflate block with fixed Huffman codes
// and run-length matches. Flat-colour frames compress very well this way.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#pragma once

#include <cstdint>
#include <filesystem>
#include <span>
#include <vector>

#include "gfx/image.h"

namespace gfx {

std::uint32_t crc32(std::span<const std::uint8_t> data);
std::uint32_t adler32(std::span<const std::uint8_t> data);

// Returns a complete zlib stream (header, deflate data, Adler-32). Matches are
// looked for one RGB pixel back and, if rowStride > 0, one image row back.
std::vector<std::uint8_t> zlibCompress(std::span<const std::uint8_t> data, std::size_t rowStride = 0);

std::vector<std::uint8_t> encodePng(const Image& image);
bool writePng(const std::filesystem::path& path, const Image& image);

}  // namespace gfx
