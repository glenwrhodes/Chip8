// Copyright (c) 2026 Tiny Moosh Games Inc.
#include "core/input_script.h"

#include <algorithm>
#include <cctype>
#include <charconv>

namespace chip8 {

namespace {

// Splits a line into whitespace-separated words, treating ':' as a word end.
std::vector<std::string_view> words(std::string_view line) {
    std::vector<std::string_view> out;
    std::size_t pos = 0;
    while (pos < line.size()) {
        while (pos < line.size() && std::isspace(static_cast<unsigned char>(line[pos]))) ++pos;
        const std::size_t start = pos;
        while (pos < line.size() && !std::isspace(static_cast<unsigned char>(line[pos])) && line[pos] != ':') ++pos;
        if (pos > start) out.push_back(line.substr(start, pos - start));
        if (pos < line.size() && line[pos] == ':') ++pos;
    }
    return out;
}

bool parseNumber(std::string_view word, int& out) {
    const auto result = std::from_chars(word.data(), word.data() + word.size(), out);
    return result.ec == std::errc() && result.ptr == word.data() + word.size() && out >= 0;
}

bool parseKey(std::string_view word, int& out) {
    if (word.size() != 1) return false;
    const char c = static_cast<char>(std::toupper(static_cast<unsigned char>(word[0])));
    if (c >= '0' && c <= '9') out = c - '0';
    else if (c >= 'A' && c <= 'F') out = c - 'A' + 10;
    else return false;
    return true;
}

}  // namespace

bool parseInputScript(std::string_view text, InputScript& script, std::string& error) {
    script.events.clear();
    script.endFrame = -1;
    int lineNumber = 0;
    std::size_t pos = 0;
    while (pos <= text.size()) {
        std::size_t end = text.find('\n', pos);
        if (end == std::string_view::npos) end = text.size();
        std::string_view line = text.substr(pos, end - pos);
        pos = end + 1;
        ++lineNumber;

        if (const auto hash = line.find('#'); hash != std::string_view::npos) line = line.substr(0, hash);
        const auto w = words(line);
        if (w.empty()) continue;

        auto fail = [&](const std::string& why) {
            error = "line " + std::to_string(lineNumber) + ": " + why;
            return false;
        };

        int frame = 0, key = 0;
        if (w.size() == 3 && w[0] == "frame" && parseNumber(w[1], frame) && w[2] == "end") {
            script.endFrame = std::max(script.endFrame, frame);
            continue;
        }
        if (w.size() < 4 || w[0] != "frame" || !parseNumber(w[1], frame)) {
            return fail("expected 'frame N: press|hold|release KEY' or 'frame N: end'");
        }
        if (!parseKey(w[3], key)) return fail("key must be one hex digit 0-9 or A-F");

        const std::string_view action = w[2];
        if (action == "press") {
            int frames = kDefaultPressFrames;
            if (w.size() == 6 && w[4] == "for") {
                if (!parseNumber(w[5], frames) || frames == 0) return fail("'for' needs a frame count above 0");
            } else if (w.size() != 4) {
                return fail("expected 'press KEY' or 'press KEY for N'");
            }
            script.events.push_back({frame, key, true});
            script.events.push_back({frame + frames, key, false});
        } else if ((action == "hold" || action == "release") && w.size() == 4) {
            script.events.push_back({frame, key, action == "hold"});
        } else {
            return fail("unknown command '" + std::string(action) + "'");
        }
    }
    std::stable_sort(script.events.begin(), script.events.end(),
                     [](const KeyEvent& a, const KeyEvent& b) { return a.frame < b.frame; });
    return true;
}

void InputPlayer::apply(int frame, Chip8& machine) {
    while (next_ < script_.events.size() && script_.events[next_].frame <= frame) {
        const KeyEvent& e = script_.events[next_++];
        machine.setKey(e.key, e.down);
    }
}

}  // namespace chip8
