// The handheld shell view.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#include <doctest/doctest.h>

#include "core/chip8.h"
#include "gfx/debug_view.h"
#include "gfx/screen.h"
#include "gfx/shell_view.h"
#include "gfx/view.h"

TEST_CASE("the shell sets the display into the handheld pixel for pixel, with the keypad beside it") {
    chip8::Chip8 m;
    m.display[0] = 1;
    m.display[chip8::kDisplayWidth * chip8::kDisplayHeight - 1] = 1;
    const auto screen = gfx::renderDisplay(m, 10);
    const auto image = gfx::renderShellView(m, 10, screen);
    const auto l = gfx::shellLayout(10);
    CHECK(image.width == l.width);
    CHECK(image.height == l.height);

    bool same = true;
    for (int y = 0; y < screen.height; ++y) {
        for (int x = 0; x < screen.width; ++x) same = same && image.at(l.screenX + x, l.screenY + y) == screen.at(x, y);
    }
    CHECK(same);
    CHECK(image.at(l.screenX - 1, l.screenY - 1) == gfx::kShellScreenEdge);  // the glass's rim

    // Everything sits inside the image, the keypad to the right of the bezel.
    CHECK(l.bodyX + l.bodyW <= l.width);
    CHECK(l.keypadX > l.bezelX + l.bezelW);
    CHECK(l.keypadX + 4 * l.keySize + 3 * l.keyGap <= l.bodyX + l.bodyW);
    CHECK(l.keypadY + 4 * l.keySize + 3 * l.keyGap <= l.bodyY + l.bodyH);

    // Key 1 (top left) is a grey key, F (bottom right) a maroon one; the LED is lit.
    const int corner = l.keySize / 2;
    CHECK(image.at(l.keypadX + 2, l.keypadY + corner) == gfx::kShellKey);
    const int last = 3 * (l.keySize + l.keyGap);
    CHECK(image.at(l.keypadX + last + 2, l.keypadY + last + corner) == gfx::kShellKeyHex);
    CHECK(image.at(l.ledX, l.ledY) == gfx::kShellLedOn);
}

TEST_CASE("keys that are down sink and darken; the sound LED lights with the sound timer") {
    chip8::Chip8 m;
    const auto l = gfx::shellLayout(10);
    const auto screen = gfx::renderDisplay(m, 10);
    // Key 5 is row 1, column 1 on the VIP's layout.
    const int x = l.keypadX + (l.keySize + l.keyGap), y = l.keypadY + (l.keySize + l.keyGap);
    auto up = gfx::renderShellView(m, 10, screen);
    CHECK(up.at(x + l.keySize / 2, y + 1) == 0x6A6E78);  // the rim along its top
    CHECK(up.at(l.soundLedX, l.soundLedY) == gfx::kShellSoundOff);

    m.setKey(5, true);
    m.soundTimer = 3;
    auto down = gfx::renderShellView(m, 10, screen);
    CHECK(down.at(x + l.keySize / 2, y + 1) == gfx::kShellBody);  // sunk: the case shows where its top was
    CHECK(down.at(x + 2, y + l.keyTravel + l.keySize / 2) == gfx::kShellKeyPressed);
    CHECK(down.at(l.soundLedX, l.soundLedY) == gfx::kShellSoundOn);
    const int x6 = x + l.keySize + l.keyGap;  // key 6, next to it, is still up
    CHECK(down.at(x6 + l.keySize / 2, y + 1) == 0x6A6E78);
}

TEST_CASE("a click on the handheld finds the key under it, and nothing between keys") {
    const auto l = gfx::shellLayout(10);
    const int pitch = l.keySize + l.keyGap;
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            const int cx = l.keypadX + col * pitch + l.keySize / 2, cy = l.keypadY + row * pitch + l.keySize / 2;
            CHECK(gfx::shellKeyAt(l, cx, cy) == gfx::kKeypadLayout[row][col]);
        }
    }
    CHECK(gfx::shellKeyAt(l, l.keypadX + l.keySize + l.keyGap / 2, l.keypadY + 5) == -1);  // the gap
    CHECK(gfx::shellKeyAt(l, l.screenX + 5, l.screenY + 5) == -1);                        // the screen
    CHECK(gfx::shellKeyAt(l, l.keypadX + 4 * pitch + 5, l.keypadY + 5) == -1);             // past the last column
}

TEST_CASE("shell+debug is the handheld with the debugger's panels laid out around it") {
    gfx::View view = gfx::View::Screen;
    REQUIRE(gfx::parseView("shell+debug", view));
    CHECK(gfx::hasShell(view));
    chip8::Chip8 m;
    m.setKey(0xA, true);
    const auto shell = gfx::renderShellView(m, 10, gfx::renderDisplay(m, 10));
    const auto image = gfx::renderView(view, m, 10);
    const auto l = gfx::debugLayout(10, shell.width, shell.height, true);
    CHECK(image.width == l.width);
    CHECK(image.height == shell.height);  // everything fits beside the handheld
    CHECK(l.panelX == shell.width);
    CHECK(l.memoryX > shell.width);
    CHECK(l.stackX > l.memoryX);
    CHECK(l.keypadX == -1);  // the handheld's own keypad is enough
    bool same = true;
    for (int y = 0; y < shell.height; ++y) {
        for (int x = 0; x < shell.width; ++x) same = same && image.at(x, y) == shell.at(x, y);
    }
    CHECK(same);
}

TEST_CASE("--view shell is the shell around the display, at any scale") {
    gfx::View view = gfx::View::Screen;
    REQUIRE(gfx::parseView("shell", view));
    CHECK(view == gfx::View::Shell);
    chip8::Chip8 m;
    for (int scale : {4, 10}) {
        const auto image = gfx::renderView(gfx::View::Shell, m, scale);
        const auto l = gfx::shellLayout(scale);
        CHECK(image.width == l.width);
        CHECK(image.height == l.height);
        CHECK(image.at(l.screenX, l.screenY) == gfx::renderDisplay(m, scale).at(0, 0));
    }
}
