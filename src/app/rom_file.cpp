// Copyright (c) 2026 Tiny Moosh Games Inc.
#include "app/rom_file.h"

#include <fstream>
#include <iterator>

namespace frontend {

bool loadRomFile(const std::filesystem::path& path, std::vector<std::uint8_t>& bytes, std::string& error) {
    std::error_code ec;
    if (!std::filesystem::is_regular_file(path, ec)) {
        error = "no ROM file at " + path.string();
        return false;
    }
    const auto size = std::filesystem::file_size(path, ec);
    if (ec) {
        error = "cannot read " + path.string() + ": " + ec.message();
        return false;
    }
    if (size == 0) {
        error = path.string() + " is empty";
        return false;
    }
    if (size > kMaxRomSize) {
        error = path.string() + " is " + std::to_string(size) + " bytes; a CHIP-8 program can be at most " +
                std::to_string(kMaxRomSize);
        return false;
    }
    std::ifstream file(path, std::ios::binary);
    bytes.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    if (bytes.size() != size) {
        error = "cannot read " + path.string();
        return false;
    }
    return true;
}

}  // namespace frontend
