// Loading a CHIP-8 ROM (a raw program image, loaded at 0x200) from disk.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace frontend {

// The largest program that fits between 0x200 and the end of memory.
constexpr std::size_t kMaxRomSize = 4096 - 0x200;

// Reads a ROM. On failure returns false and sets `error`.
bool loadRomFile(const std::filesystem::path& path, std::vector<std::uint8_t>& bytes, std::string& error);

}  // namespace frontend
