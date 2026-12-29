// A small CHIP-8 assembler, using the classic mnemonics.
// Copyright (c) 2026 Tiny Moosh Games Inc.
//
// One statement per line; ';' starts a comment. Case doesn't matter.
//
//   label:                      a name for the current address (may share a line)
//   NAME equ 5 * 2              a constant
//   db 0xF0, 0x90, 255, -1      bytes
//   ds 16                       16 zero bytes
//
// Numbers: 42, 0x2A, 0b101010. Expressions: + - * ( ) with numbers, labels
// and constants. The program starts at 0x200.
//
// Instructions (x, y = V0..VF; b = byte; a = 12-bit address; n = nibble):
//   CLS  RET  SYS a  JP a  JP V0, a  CALL a
//   SE x, b|y   SNE x, b|y   SKP x   SKNP x
//   LD x, b|y|DT|K|[I]   LD I, a   LD DT, x   LD ST, x   LD F, x   LD B, x   LD [I], x
//   ADD x, b|y   ADD I, x   OR x, y   AND x, y   XOR x, y   SUB x, y   SUBN x, y
//   SHR x[, y]   SHL x[, y]   RND x, b   DRW x, y, n
#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace chip8asm {

constexpr int kOrigin = 0x200;

struct Assembly {
    std::vector<std::uint8_t> bytes;    // loaded at kOrigin
    std::map<std::string, int> symbols;  // labels (addresses) and constants, by lower-case name
};

// Assembles `source`. On failure returns false and sets `error` to a message
// that names the line.
bool assemble(std::string_view source, Assembly& out, std::string& error);

}  // namespace chip8asm
