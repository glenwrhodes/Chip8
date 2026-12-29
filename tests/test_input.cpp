// Copyright (c) 2026 Tiny Moosh Games Inc.
#include <doctest/doctest.h>

#include "core/input_script.h"

using chip8::InputScript;
using chip8::parseInputScript;

TEST_CASE("an input script turns press, hold and release into key events") {
    const char* text =
        "# steer the ship\n"
        "frame 120: press 6\n"
        "frame 10: press a for 3   # out of order and lower case is fine\r\n"
        "\n"
        "frame 200: hold F\n"
        "frame 260: release F\n";
    InputScript script;
    std::string error;
    REQUIRE(parseInputScript(text, script, error));
    REQUIRE(script.events.size() == 6);

    // Sorted by frame.
    CHECK(script.events[0].frame == 10);
    CHECK(script.events[0].key == 0xA);
    CHECK(script.events[0].down);
    CHECK(script.events[1].frame == 13);  // "for 3"
    CHECK_FALSE(script.events[1].down);
    CHECK(script.events[2].frame == 120);
    CHECK(script.events[2].key == 6);
    CHECK(script.events[3].frame == 120 + chip8::kDefaultPressFrames);
    CHECK(script.events[4].frame == 200);
    CHECK(script.events[4].down);
    CHECK(script.events[5].frame == 260);
    CHECK_FALSE(script.events[5].down);
    CHECK(script.lastFrame() == 260);
}

TEST_CASE("'frame N: end' sets how long a run lasts without adding key events") {
    InputScript script;
    std::string error;
    REQUIRE(parseInputScript("frame 10: press 5\nframe 500: end\n", script, error));
    CHECK(script.events.size() == 2);
    CHECK(script.endFrame == 500);
    CHECK(script.lastFrame() == 500);
    REQUIRE(parseInputScript("frame 50: end\nframe 90: press 5\n", script, error));
    CHECK(script.lastFrame() == 98);  // the release at 90 + 8 is later
}

TEST_CASE("input script errors name the line") {
    InputScript script;
    std::string error;
    CHECK_FALSE(parseInputScript("frame 1: press 6\nframe 2: push 6\n", script, error));
    CHECK(error.find("line 2") != std::string::npos);
    CHECK_FALSE(parseInputScript("frame 1: press G\n", script, error));
    CHECK(error.find("line 1") != std::string::npos);
    CHECK_FALSE(parseInputScript("press 6\n", script, error));
    CHECK_FALSE(parseInputScript("frame -3: press 6\n", script, error));
    CHECK_FALSE(parseInputScript("frame 3: press 6 for 0\n", script, error));
    CHECK(parseInputScript("", script, error));
    CHECK(script.events.empty());
}

TEST_CASE("InputPlayer sets keys before the frame they are scheduled for") {
    InputScript script;
    std::string error;
    REQUIRE(parseInputScript("frame 2: press 5 for 2\n", script, error));
    chip8::InputPlayer player(script);
    chip8::Chip8 m;

    player.apply(0, m);
    player.apply(1, m);
    CHECK_FALSE(m.keyDown(5));
    player.apply(2, m);
    CHECK(m.keyDown(5));
    player.apply(3, m);
    CHECK(m.keyDown(5));
    player.apply(4, m);
    CHECK_FALSE(m.keyDown(5));
}
