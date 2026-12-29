// Turns CHIP-8 instructions back into the assembler's syntax.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#pragma once

#include <cstdint>
#include <string>

namespace chip8asm {

// One instruction as text, e.g. 0xD015 -> "DRW V0, V1, 5". Encodings that
// aren't CHIP-8 instructions (the core reports them as unknown) come out as
// data: "DB 0x51, 0x21". Assembling the text gives back the same two bytes.
// BNNN is always written "JP V0, a", the only form the assembler takes.
std::string disassemble(std::uint16_t opcode);

}  // namespace chip8asm
