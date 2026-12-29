// Copyright (c) 2026 Tiny Moosh Games Inc.
#include <doctest/doctest.h>

#include <string>
#include <vector>

#include "asm/assembler.h"
#include "core/demo_programs.h"

using chip8asm::Assembly;

namespace {

std::uint16_t assembleOne(const std::string& line) {
    Assembly a;
    std::string error;
    INFO(line);
    REQUIRE(chip8asm::assemble(line, a, error));
    REQUIRE(a.bytes.size() == 2);
    return static_cast<std::uint16_t>(a.bytes[0] << 8 | a.bytes[1]);
}

std::string errorOf(const std::string& source) {
    Assembly a;
    std::string error;
    if (chip8asm::assemble(source, a, error)) return "(no error)";
    return error;
}

}  // namespace

TEST_CASE("every instruction form assembles to the right opcode") {
    const std::vector<std::pair<std::string, int>> cases = {
        {"CLS", 0x00E0},         {"RET", 0x00EE},          {"SYS 0x123", 0x0123},     {"JP 0x345", 0x1345},
        {"CALL 0x456", 0x2456},  {"SE V3, 0x42", 0x3342},  {"SNE VA, 7", 0x4A07},     {"SE V1, V2", 0x5120},
        {"LD V5, 255", 0x65FF},  {"ADD V6, 1", 0x7601},    {"LD V1, V2", 0x8120},     {"OR V1, V2", 0x8121},
        {"AND V1, V2", 0x8122},  {"XOR V1, V2", 0x8123},   {"ADD V1, V2", 0x8124},    {"SUB V1, V2", 0x8125},
        {"SHR V1, V2", 0x8126},  {"SUBN V1, V2", 0x8127},  {"SHL V1, V2", 0x812E},    {"SNE V1, V2", 0x9120},
        {"LD I, 0x300", 0xA300}, {"JP V0, 0x300", 0xB300}, {"RND V2, 0x0F", 0xC20F},  {"DRW V1, V2, 5", 0xD125},
        {"SKP V4", 0xE49E},      {"SKNP V4", 0xE4A1},      {"LD V7, DT", 0xF707},     {"LD V7, K", 0xF70A},
        {"LD DT, V7", 0xF715},   {"LD ST, V7", 0xF718},    {"ADD I, V7", 0xF71E},     {"LD F, V7", 0xF729},
        {"LD B, V7", 0xF733},    {"LD [I], V7", 0xF755},   {"LD V7, [I]", 0xF765},
        // Variations: case, shift with one register, negative bytes.
        {"ld vf, 0x10", 0x6F10}, {"SHR V3", 0x8336},       {"ADD V1, -1", 0x71FF},    {"shl ve", 0x8EEE},
    };
    for (const auto& [line, opcode] : cases) {
        CAPTURE(line);
        CHECK(assembleOne(line) == opcode);
    }
}

TEST_CASE("labels (forward and back), constants, expressions, db and ds") {
    const char* source =
        "WIDTH equ 64\n"
        "start:\n"
        "  JP main        ; forward reference\n"
        "data: db 1, 2, 0xFF, -1\n"
        "space: ds 3\n"
        "main: LD I, data + 2\n"
        "  LD V0, WIDTH - (2 * 3)\n"
        "  JP start\n";
    Assembly a;
    std::string error;
    REQUIRE(chip8asm::assemble(source, a, error));
    CHECK(a.symbols.at("start") == 0x200);
    CHECK(a.symbols.at("data") == 0x202);
    CHECK(a.symbols.at("space") == 0x206);
    CHECK(a.symbols.at("main") == 0x209);
    CHECK(a.symbols.at("width") == 64);
    const std::vector<std::uint8_t> expected = {
        0x12, 0x09,              // JP main
        0x01, 0x02, 0xFF, 0xFF,  // db
        0x00, 0x00, 0x00,        // ds 3
        0xA2, 0x04,              // LD I, 0x204
        0x60, 58,                // LD V0, 58
        0x12, 0x00,              // JP start
    };
    CHECK(a.bytes == expected);
}

TEST_CASE("the digits demo assembled from source matches the hand-assembled bytes") {
    const char* source =
        "  CLS\n"
        "  LD VA, 13\n"
        "  LD V0, 1\n  LD V1, 24\n  LD F, V0\n  DRW V1, VA, 5\n"
        "  LD V0, 2\n  LD V1, 30\n  LD F, V0\n  DRW V1, VA, 5\n"
        "  LD V0, 3\n  LD V1, 36\n  LD F, V0\n  DRW V1, VA, 5\n"
        "halt: JP halt\n";
    Assembly a;
    std::string error;
    REQUIRE(chip8asm::assemble(source, a, error));
    CHECK(a.bytes == std::vector<std::uint8_t>(chip8::kDigitsDemo.begin(), chip8::kDigitsDemo.end()));
}

TEST_CASE("assembler errors name the line and the problem") {
    CHECK(errorOf("CLS\nFOO V1\n") == "line 2: unknown instruction 'foo'");
    CHECK(errorOf("JP nowhere\n") == "line 1: unknown name 'nowhere'");
    CHECK(errorOf("LD V1, 256\n") == "line 1: value 256 doesn't fit in a byte");
    CHECK(errorOf("JP 0x1000\n") == "line 1: address 4096 is outside 0-0xFFF");
    CHECK(errorOf("a:\na:\n") == "line 2: 'a' is defined twice");
    CHECK(errorOf("DRW V1, V2, 16\n") == "line 1: sprite height must be 0-15");
    CHECK(errorOf("ADD V1\n") == "line 1: add takes 2 operands, got 1");
    CHECK(errorOf("LD VG, 1\n") == "line 1: expected a register V0-VF, got 'VG'");
    CHECK(errorOf("JP V1, 0x300\n") == "line 1: JP with two operands must be 'JP V0, address'");
    CHECK(errorOf("ds 4000\n") == "line 1: program doesn't fit in memory (ends past 0xFFF)");
}
