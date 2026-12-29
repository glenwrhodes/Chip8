// The disassembler: readable text that the assembler turns back into the same bytes.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#include <doctest/doctest.h>

#include <array>
#include <string>

#include "asm/assembler.h"
#include "asm/disassembler.h"
#include "core/chip8.h"

using chip8asm::disassemble;

TEST_CASE("instructions disassemble to the classic mnemonics") {
    CHECK(disassemble(0x00E0) == "CLS");
    CHECK(disassemble(0x00EE) == "RET");
    CHECK(disassemble(0x12A4) == "JP 0x2A4");
    CHECK(disassemble(0x6A2B) == "LD VA, 0x2B");
    CHECK(disassemble(0x8126) == "SHR V1, V2");
    CHECK(disassemble(0xA2F0) == "LD I, 0x2F0");
    CHECK(disassemble(0xB300) == "JP V0, 0x300");
    CHECK(disassemble(0xD015) == "DRW V0, V1, 5");
    CHECK(disassemble(0xE59E) == "SKP V5");
    CHECK(disassemble(0xF155) == "LD [I], V1");
    CHECK(disassemble(0xF265) == "LD V2, [I]");
    CHECK(disassemble(0x5121) == "DB 0x51, 0x21");  // 5XY1 isn't an instruction
}

TEST_CASE("all 65536 opcodes: the text assembles back to the same bytes, and DB marks exactly the unknown ones") {
    int mismatches = 0, dataDisagrees = 0;
    chip8::Chip8 machine;
    for (int op = 0; op <= 0xFFFF; ++op) {
        const std::string text = disassemble(static_cast<std::uint16_t>(op));
        chip8asm::Assembly assembly;
        std::string error;
        const bool ok = chip8asm::assemble(text, assembly, error) && assembly.bytes.size() == 2 &&
                        assembly.bytes[0] == (op >> 8) && assembly.bytes[1] == (op & 0xFF);
        if (!ok && ++mismatches <= 5) MESSAGE(op, " -> '", text, "' ", error);

        machine.reset();
        const std::array<std::uint8_t, 2> program = {static_cast<std::uint8_t>(op >> 8), static_cast<std::uint8_t>(op)};
        machine.loadProgram(program);
        const bool unknown = machine.step() == chip8::StepResult::UnknownOpcode;
        if (unknown != text.starts_with("DB ") && ++dataDisagrees <= 5) MESSAGE(op, " -> '", text, "'");
    }
    CHECK(mismatches == 0);
    CHECK(dataDisagrees == 0);
}
