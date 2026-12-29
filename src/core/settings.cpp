// Copyright (c) 2026 Tiny Moosh Games Inc.
#include "core/settings.h"

#include <array>
#include <cctype>
#include <charconv>

namespace chip8 {

namespace {

struct QuirkName {
    std::string_view name;
    bool Quirks::*flag;
};

constexpr std::array<QuirkName, 6> kQuirkNames = {{
    {"logic-vf", &Quirks::logicResetsVF},
    {"shift-vy", &Quirks::shiftUsesVY},
    {"loadstore-i", &Quirks::loadStoreMovesI},
    {"clip", &Quirks::clipSprites},
    {"jump-vx", &Quirks::jumpUsesVX},
    {"display-wait", &Quirks::displayWait},
}};

std::string_view trim(std::string_view s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.remove_prefix(1);
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.remove_suffix(1);
    return s;
}

}  // namespace

bool applySetting(std::string_view name, std::string_view value, Settings& settings, std::string& error) {
    if (name == "quirks") {
        if (value == "vip") settings.quirks = Quirks::vip();
        else if (value == "octo") settings.quirks = Quirks::octo();
        else {
            error = "unknown quirks preset '" + std::string(value) + "' (use vip or octo)";
            return false;
        }
        return true;
    }
    if (name == "speed") {
        int speed = 0;
        const auto r = std::from_chars(value.data(), value.data() + value.size(), speed);
        if (r.ec != std::errc() || r.ptr != value.data() + value.size() || speed < 1 || speed > kMaxSpeed) {
            error = "speed must be 1-" + std::to_string(kMaxSpeed) + " instructions per frame";
            return false;
        }
        settings.speed = speed;
        return true;
    }
    for (const auto& q : kQuirkNames) {
        if (name != q.name) continue;
        if (value != "on" && value != "off") {
            error = std::string(name) + " must be on or off";
            return false;
        }
        settings.quirks.*q.flag = value == "on";
        return true;
    }
    error = "unknown setting '" + std::string(name) + "'";
    return false;
}

bool parseSettings(std::string_view text, Settings& settings, std::string& error) {
    int lineNumber = 0;
    std::size_t pos = 0;
    while (pos <= text.size()) {
        std::size_t end = text.find('\n', pos);
        if (end == std::string_view::npos) end = text.size();
        std::string_view line = text.substr(pos, end - pos);
        pos = end + 1;
        ++lineNumber;
        if (const auto hash = line.find('#'); hash != std::string_view::npos) line = line.substr(0, hash);
        line = trim(line);
        if (line.empty()) continue;
        std::size_t split = 0;
        while (split < line.size() && !std::isspace(static_cast<unsigned char>(line[split]))) ++split;
        std::string why;
        if (!applySetting(line.substr(0, split), trim(line.substr(split)), settings, why)) {
            error = "line " + std::to_string(lineNumber) + ": " + why;
            return false;
        }
    }
    return true;
}

std::string describe(const Settings& settings) {
    std::string out = "speed " + std::to_string(settings.speed) + ", quirks: ";
    if (settings.quirks == Quirks::vip()) return out + "vip";
    if (settings.quirks == Quirks::octo()) return out + "octo";
    std::string list;
    for (const auto& q : kQuirkNames) {
        if (!list.empty()) list += ' ';
        list += std::string(q.name) + (settings.quirks.*q.flag ? "=on" : "=off");
    }
    return out + list;
}

}  // namespace chip8
