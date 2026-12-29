// Draws the cartridge picker in place of the 64x32 display, at the same size,
// so the window and the views keep their shape when a game starts.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#pragma once

#include <string>
#include <vector>

#include "gfx/image.h"

namespace gfx {

struct PickerItem {
    std::string title;
    std::string detail;  // author and year, drawn at the right-hand end
};

struct PickerScreen {
    std::string heading;
    std::vector<PickerItem> items;
    int selected = 0;
    std::string footer;
};

// Rows of items that fit at this scale; longer lists scroll with the selection.
int pickerVisibleRows(int scale);

// The first item shown, keeping the selected one in view.
int pickerFirstRow(const PickerScreen& screen, int scale);

Image renderPicker(const PickerScreen& screen, int scale);

}  // namespace gfx
