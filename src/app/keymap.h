// PC keyboard to CHIP-8 keypad, in the usual layout:
//
//   keyboard        keypad
//   1 2 3 4         1 2 3 C
//   Q W E R         4 5 6 D
//   A S D F         7 8 9 E
//   Z X C V         A 0 B F
//
// Keys are matched by position (scancode), so the layout is the same on
// AZERTY or QWERTZ keyboards.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#pragma once

#include <SDL_scancode.h>

namespace frontend {

// The keypad key (0x0-0xF) for a keyboard key, or -1 if it isn't mapped.
int keypadKeyFor(SDL_Scancode scancode);

}  // namespace frontend
