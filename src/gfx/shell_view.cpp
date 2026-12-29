// Copyright (c) 2026 Tiny Moosh Games Inc.
#include "gfx/shell_view.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "gfx/debug_view.h"
#include "gfx/font.h"

namespace gfx {

namespace {

// A rectangle with corners rounded to radius r, cut off at the image's edges.
void fillRoundRect(Image& image, int x, int y, int w, int h, int r, std::uint32_t colour) {
    r = std::min({r, w / 2, h / 2});
    for (int row = 0; row < h; ++row) {
        int inset = 0;
        const int fromEdge = std::min(row, h - 1 - row);
        if (fromEdge < r) {
            const double dy = r - fromEdge - 0.5;
            inset = static_cast<int>(std::lround(r - std::sqrt(static_cast<double>(r) * r - dy * dy)));
        }
        fillRect(image, x + inset, y + row, w - 2 * inset, 1, colour);
    }
}

void fillCircle(Image& image, int cx, int cy, int radius, std::uint32_t colour) {
    for (int dy = -radius; dy <= radius; ++dy) {
        const int half = static_cast<int>(std::lround(std::sqrt(static_cast<double>(radius) * radius - dy * dy)));
        fillRect(image, cx - half, cy + dy, 2 * half + 1, 1, colour);
    }
}

// One key. Up: raised on its shadow, with a lighter rim along its top.
// Down: sunk onto its shadow, darker, with no rim.
void drawKey(Image& image, const ShellLayout& l, int x, int y, int key, bool down) {
    const int size = l.keySize, r = size / 4, f = l.fontScale, travel = l.keyTravel;
    const bool hex = key >= 0xA;
    fillRoundRect(image, x, y + travel, size, size, r, kShellKeyShadow);
    if (down) {
        y += travel;
        fillRoundRect(image, x, y, size, size, r, hex ? kShellKeyHexPressed : kShellKeyPressed);
    } else {
        fillRoundRect(image, x, y, size, size, r, hex ? 0xB0455A : 0x6A6E78);  // the rim
        fillRoundRect(image, x, y + f, size, size - f, r, hex ? kShellKeyHex : kShellKey);
    }
    const char digit[2] = {"0123456789ABCDEF"[key], 0};
    const int scale = 2 * f;
    drawText(image, x + (size - kGlyphWidth * scale) / 2, y + (size - kGlyphHeight * scale) / 2, digit,
             down ? kShellLabel : kShellKeyLabel, scale);
}

void drawLed(Image& image, const ShellLayout& l, int x, int y, std::uint32_t colour, const char* label) {
    const int f = l.fontScale;
    fillCircle(image, x, y, l.ledRadius + f, kShellBodyShadow);
    fillCircle(image, x, y, l.ledRadius, colour);
    drawText(image, x + l.ledRadius + 2 * f + l.unit / 2, y - kGlyphHeight * f / 2, label, kShellBezel, f);
}

}  // namespace

ShellLayout shellLayout(int scale) {
    ShellLayout l{};
    const int u = scale;
    l.unit = u;
    l.fontScale = std::max(1, scale / 5);

    // Left to right inside the body: a margin, the LED and speaker (18u),
    // the bezel (screen plus 4u either side), a margin, the keypad (26u), a margin.
    l.bodyX = 2 * u;
    l.bodyY = 2 * u;
    l.bezelX = l.bodyX + 3 * u + 18 * u;
    l.bezelY = l.bodyY + 5 * u;
    l.bezelW = chip8::kDisplayWidth * u + 8 * u;
    l.bezelH = chip8::kDisplayHeight * u + 4 * u + 8 * u;  // 8u under the screen for the name
    l.screenX = l.bezelX + 4 * u;
    l.screenY = l.bezelY + 4 * u;
    l.bodyW = 3 * u + 18 * u + l.bezelW + 3 * u + 26 * u + 3 * u;
    l.bodyH = 5 * u + l.bezelH + 5 * u;
    l.width = l.bodyW + 4 * u;
    l.height = l.bodyH + 4 * u;

    l.keySize = 5 * u;
    l.keyGap = 3 * u / 2;
    l.keyTravel = std::max(1, u / 2);
    const int keypadSize = 4 * l.keySize + 3 * l.keyGap;
    l.keypadX = l.bezelX + l.bezelW + 3 * u + (26 * u - keypadSize) / 2;
    l.keypadY = l.bezelY + (l.bezelH - keypadSize) / 2;

    l.ledRadius = std::max(2, u);
    l.ledX = l.bodyX + 3 * u + 3 * u;
    l.ledY = l.bezelY + 3 * u;
    l.soundLedX = l.ledX;
    l.soundLedY = l.ledY + 4 * u;
    return l;
}

int shellKeyAt(const ShellLayout& l, int x, int y) {
    const int pitch = l.keySize + l.keyGap;
    const int dx = x - l.keypadX, dy = y - l.keypadY;
    if (dx < 0 || dy < 0) return -1;
    const int col = dx / pitch, row = dy / pitch;
    // Inside a key (or its travel), not the gap between keys.
    if (col > 3 || row > 3 || dx % pitch >= l.keySize || dy % pitch >= l.keySize + l.keyTravel) return -1;
    return kKeypadLayout[row][col];
}

Image renderShellView(const chip8::Chip8& machine, int scale, const Image& screen) {
    const ShellLayout l = shellLayout(scale);
    const int u = l.unit, f = l.fontScale;
    Image image(l.width, l.height, kShellBackdrop);

    // The body: a shadow on the table, the darker lower edge, the face.
    const int bodyR = 5 * u;
    fillRoundRect(image, l.bodyX + u / 2, l.bodyY + u, l.bodyW, l.bodyH, bodyR, kShellBackdropShadow);
    fillRoundRect(image, l.bodyX, l.bodyY, l.bodyW, l.bodyH, bodyR, kShellBodyShadow);
    fillRoundRect(image, l.bodyX, l.bodyY, l.bodyW, l.bodyH - u / 2, bodyR, kShellBody);

    // The bezel, two stripes and a label across its top, and the screen set in a dark rim.
    fillRoundRect(image, l.bezelX, l.bezelY, l.bezelW, l.bezelH, 2 * u, kShellBezel);
    const std::string topLabel = "HEX DISPLAY 64X32";
    const int labelW = textWidth(topLabel, f);
    const int labelX = l.bezelX + (l.bezelW - labelW) / 2;
    const int stripeY = l.bezelY + 3 * u / 2;
    for (const auto& [left, right] : {std::pair{l.bezelX + 3 * u, labelX - u}, std::pair{labelX + labelW + u - f, l.bezelX + l.bezelW - 3 * u}}) {
        fillRect(image, left, stripeY - f, right - left, f, kShellStripeRed);
        fillRect(image, left, stripeY + f, right - left, f, kShellStripeOrange);
    }
    drawText(image, labelX, stripeY - kGlyphHeight * f / 2, topLabel, kShellLabel, f);
    const int rim = std::max(1, u / 2);
    fillRect(image, l.screenX - rim, l.screenY - rim, screen.width + 2 * rim, screen.height + 2 * rim, kShellScreenEdge);
    blit(image, screen, l.screenX, l.screenY);

    // The name under the screen.
    const int nameScale = 2 * f;
    const int nameY = l.screenY + screen.height + 2 * u;
    drawText(image, l.screenX, nameY, "CHIP8", kShellBody, nameScale);
    drawText(image, l.screenX + textWidth("CHIP8 ", nameScale), nameY + (kGlyphHeight * (nameScale - f)), "POCKET",
             kShellStripeOrange, f);

    // Left: the power and sound LEDs, and the speaker grille below.
    drawLed(image, l, l.ledX, l.ledY, kShellLedOn, "POWER");
    drawLed(image, l, l.soundLedX, l.soundLedY, machine.soundTimer > 0 ? kShellSoundOn : kShellSoundOff, "SOUND");
    const int holeR = std::max(1, 3 * u / 5), pitch = 5 * u / 2;
    const int grilleX = l.bodyX + 3 * u + (18 * u - 4 * pitch) / 2;
    const int grilleY = l.bezelY + 14 * u;
    for (int row = 0; row < 7; ++row) {
        for (int col = 0; col < 5; ++col) fillCircle(image, grilleX + col * pitch, grilleY + row * pitch, holeR, kShellGrille);
    }

    // Right: the keypad, laid out as on the COSMAC VIP, with the keys that are down pressed in.
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            const int key = kKeypadLayout[row][col];
            drawKey(image, l, l.keypadX + col * (l.keySize + l.keyGap), l.keypadY + row * (l.keySize + l.keyGap), key,
                    machine.keyDown(key));
        }
    }
    return image;
}

}  // namespace gfx
