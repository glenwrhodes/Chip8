// The handheld shell view.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#include <doctest/doctest.h>

#include "core/chip8.h"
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
