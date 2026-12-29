// Copyright (c) 2026 Tiny Moosh Games Inc.
#include "asm/disassembler.h"

#include <cstdio>

namespace chip8asm {

namespace {

template <typename... Args>
std::string format(const char* pattern, Args... args) {
    char text[32];
    std::snprintf(text, sizeof text, pattern, args...);
    return text;
}

}  // namespace

std::string disassemble(std::uint16_t op) {
    const int x = (op >> 8) & 0xF;
    const int y = (op >> 4) & 0xF;
    const int n = op & 0xF;
    const int nn = op & 0xFF;
    const int nnn = op & 0xFFF;

    switch (op >> 12) {
        case 0x0:
            if (op == 0x00E0) return "CLS";
            if (op == 0x00EE) return "RET";
            return format("SYS 0x%03X", nnn);
        case 0x1: return format("JP 0x%03X", nnn);
        case 0x2: return format("CALL 0x%03X", nnn);
        case 0x3: return format("SE V%X, 0x%02X", x, nn);
        case 0x4: return format("SNE V%X, 0x%02X", x, nn);
        case 0x5:
            if (n == 0) return format("SE V%X, V%X", x, y);
            break;
        case 0x6: return format("LD V%X, 0x%02X", x, nn);
        case 0x7: return format("ADD V%X, 0x%02X", x, nn);
        case 0x8: {
            static const char* const kAlu[16] = {"LD", "OR", "AND", "XOR", "ADD", "SUB", "SHR", "SUBN",
                                                 nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "SHL", nullptr};
            if (kAlu[n]) return format("%s V%X, V%X", kAlu[n], x, y);
            break;
        }
        case 0x9:
            if (n == 0) return format("SNE V%X, V%X", x, y);
            break;
        case 0xA: return format("LD I, 0x%03X", nnn);
        case 0xB: return format("JP V0, 0x%03X", nnn);
        case 0xC: return format("RND V%X, 0x%02X", x, nn);
        case 0xD: return format("DRW V%X, V%X, %d", x, y, n);
        case 0xE:
            if (nn == 0x9E) return format("SKP V%X", x);
            if (nn == 0xA1) return format("SKNP V%X", x);
            break;
        case 0xF:
            switch (nn) {
                case 0x07: return format("LD V%X, DT", x);
                case 0x0A: return format("LD V%X, K", x);
                case 0x15: return format("LD DT, V%X", x);
                case 0x18: return format("LD ST, V%X", x);
                case 0x1E: return format("ADD I, V%X", x);
                case 0x29: return format("LD F, V%X", x);
                case 0x33: return format("LD B, V%X", x);
                case 0x55: return format("LD [I], V%X", x);
                case 0x65: return format("LD V%X, [I]", x);
                default: break;
            }
            break;
        default: break;
    }
    return format("DB 0x%02X, 0x%02X", op >> 8, nn);
}

}  // namespace chip8asm
