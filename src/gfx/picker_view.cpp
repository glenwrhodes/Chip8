// Copyright (c) 2026 Tiny Moosh Games Inc.
#include "gfx/picker_view.h"

#include <algorithm>

#include "core/chip8.h"
#include "gfx/font.h"
#include "gfx/screen.h"

namespace gfx {

namespace {

constexpr std::uint32_t kPickerDim = 0x4E8A55;  // footer and frame, dimmer than the text

struct PickerLayout {
    int f;          // font scale
    int width, height;
    int headingY;
    int dividerY;
    int listY;      // top of the first row
    int rowHeight;
    int footerY;
};

PickerLayout layout(int scale) {
    PickerLayout l{};
    l.f = std::max(1, scale / 5);
    l.width = chip8::kDisplayWidth * scale;
    l.height = chip8::kDisplayHeight * scale;
    l.headingY = 7 * l.f;
    l.dividerY = l.headingY + 11 * l.f;
    l.listY = l.dividerY + 5 * l.f;
    l.rowHeight = 12 * l.f;
    l.footerY = l.height - 13 * l.f;
    return l;
}

void drawCentred(Image& image, int y, const std::string& text, std::uint32_t colour, int f) {
    drawText(image, (image.width - textWidth(text, f)) / 2 + f / 2, y, text, colour, f);
}

}  // namespace

int pickerVisibleRows(int scale) {
    const PickerLayout l = layout(scale);
    return std::max(1, (l.footerY - 4 * l.f - l.listY) / l.rowHeight);
}

int pickerFirstRow(const PickerScreen& screen, int scale) {
    const int rows = pickerVisibleRows(scale);
    const int count = static_cast<int>(screen.items.size());
    return std::clamp(screen.selected - rows / 2, 0, std::max(0, count - rows));
}

Image renderPicker(const PickerScreen& screen, int scale) {
    const PickerLayout l = layout(scale);
    const int f = l.f;
    Image image(l.width, l.height, kPixelOff);

    // A thin frame inside the edge, the heading and a rule under it.
    fillRect(image, 2 * f, 2 * f, l.width - 4 * f, f, kPickerDim);
    fillRect(image, 2 * f, l.height - 3 * f, l.width - 4 * f, f, kPickerDim);
    fillRect(image, 2 * f, 2 * f, f, l.height - 4 * f, kPickerDim);
    fillRect(image, l.width - 3 * f, 2 * f, f, l.height - 4 * f, kPickerDim);
    drawCentred(image, l.headingY, screen.heading, kPixelOn, f);
    fillRect(image, 6 * f, l.dividerY, l.width - 12 * f, f, kPickerDim);

    // The list: the selected row is dark text on a lit bar.
    const int first = pickerFirstRow(screen, scale);
    const int rows = pickerVisibleRows(scale);
    for (int r = 0; r < rows && first + r < static_cast<int>(screen.items.size()); ++r) {
        const int index = first + r;
        const PickerItem& item = screen.items[index];
        const int y = l.listY + r * l.rowHeight;
        const bool selected = index == screen.selected;
        if (selected) fillRect(image, 5 * f, y, l.width - 10 * f, l.rowHeight - f, kPixelOn);
        const std::uint32_t colour = selected ? kPixelOff : kPixelOn;
        const int textY = y + (l.rowHeight - f - kGlyphHeight * f) / 2;
        drawText(image, 8 * f, textY, selected ? ">" : " ", colour, f);
        drawText(image, 8 * f + 2 * kGlyphAdvance * f, textY, item.title, colour, f);
        drawText(image, l.width - 8 * f - textWidth(item.detail, f), textY, item.detail,
                 selected ? kPixelOff : kPickerDim, f);
    }
    drawCentred(image, l.footerY, screen.footer, kPickerDim, f);
    return image;
}

}  // namespace gfx
