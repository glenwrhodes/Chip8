// Copyright (c) 2026 Tiny Moosh Games Inc.
#include "core/chip8.h"

#include <algorithm>

namespace chip8 {

namespace {

// The standard 4x5 hex digit font, 0 to F.
constexpr std::array<std::uint8_t, 16 * kFontGlyphBytes> kFont = {
    0xF0, 0x90, 0x90, 0x90, 0xF0,  // 0
    0x20, 0x60, 0x20, 0x20, 0x70,  // 1
    0xF0, 0x10, 0xF0, 0x80, 0xF0,  // 2
    0xF0, 0x10, 0xF0, 0x10, 0xF0,  // 3
    0x90, 0x90, 0xF0, 0x10, 0x10,  // 4
    0xF0, 0x80, 0xF0, 0x10, 0xF0,  // 5
    0xF0, 0x80, 0xF0, 0x90, 0xF0,  // 6
    0xF0, 0x10, 0x20, 0x40, 0x40,  // 7
    0xF0, 0x90, 0xF0, 0x90, 0xF0,  // 8
    0xF0, 0x90, 0xF0, 0x10, 0xF0,  // 9
    0xF0, 0x90, 0xF0, 0x90, 0x90,  // A
    0xE0, 0x90, 0xE0, 0x90, 0xE0,  // B
    0xF0, 0x80, 0x80, 0x80, 0xF0,  // C
    0xE0, 0x90, 0x90, 0x90, 0xE0,  // D
    0xF0, 0x80, 0xF0, 0x80, 0xF0,  // E
    0xF0, 0x80, 0xF0, 0x80, 0x80,  // F
};

constexpr std::uint16_t kAddressMask = 0x0FFF;

}  // namespace

const char* describe(StepResult result) {
    switch (result) {
        case StepResult::Ok: return "ok";
        case StepResult::UnknownOpcode: return "unknown opcode";
        case StepResult::StackOverflow: return "stack overflow (too many nested calls)";
        case StepResult::StackUnderflow: return "stack underflow (return with no call)";
    }
    return "?";
}

Chip8::Chip8() { reset(); }

void Chip8::tickTimers() {
    if (delayTimer > 0) --delayTimer;
    if (soundTimer > 0) --soundTimer;
}

StepResult Chip8::runFrame(int instructions) {
    for (int n = 0; n < instructions; ++n) {
        const StepResult result = step();
        if (result != StepResult::Ok) return result;
        if (quirks.displayWait && (lastOpcode & 0xF000) == 0xD000) break;  // wait for the next frame
    }
    tickTimers();
    return StepResult::Ok;
}

void Chip8::reset() {
    memory.fill(0);
    v.fill(0);
    stack.fill(0);
    display.fill(0);
    i = 0;
    pc = kProgramStart;
    sp = 0;
    delayTimer = 0;
    soundTimer = 0;
    lastOpcode = 0;
    keys.fill(false);
    waitingKey = -1;
    rngState_ = seed_;
    std::copy(kFont.begin(), kFont.end(), memory.begin() + kFontStart);
}

void Chip8::seedRandom(std::uint32_t seed) {
    seed_ = seed != 0 ? seed : kDefaultSeed;
    rngState_ = seed_;
}

void Chip8::setKey(int key, bool down) { keys[key & 0xF] = down; }

// xorshift32: small, fast and the same on every platform.
std::uint8_t Chip8::nextRandom() {
    rngState_ ^= rngState_ << 13;
    rngState_ ^= rngState_ >> 17;
    rngState_ ^= rngState_ << 5;
    return static_cast<std::uint8_t>(rngState_ >> 24);
}

// FX0A, as on the COSMAC VIP: wait for a key to go down and then come back
// up, then store it in VX. Until then the instruction repeats (the timers
// keep running).
StepResult Chip8::waitForKey(int x) {
    if (waitingKey < 0) {
        for (int k = 0; k < kKeyCount; ++k) {
            if (keys[k]) {
                waitingKey = k;
                break;
            }
        }
    } else if (!keys[waitingKey]) {
        v[x] = static_cast<std::uint8_t>(waitingKey);
        waitingKey = -1;
        return StepResult::Ok;
    }
    pc = (pc - 2) & kAddressMask;  // run FX0A again
    return StepResult::Ok;
}

bool Chip8::loadProgram(std::span<const std::uint8_t> program) {
    if (program.size() > kMemorySize - kProgramStart) return false;
    std::copy(program.begin(), program.end(), memory.begin() + kProgramStart);
    return true;
}

StepResult Chip8::step() {
    const std::uint16_t opcode =
        static_cast<std::uint16_t>(memory[pc & kAddressMask] << 8 | memory[(pc + 1) & kAddressMask]);
    lastOpcode = opcode;
    pc = (pc + 2) & kAddressMask;

    const int x = (opcode >> 8) & 0xF;
    const int y = (opcode >> 4) & 0xF;
    const int n = opcode & 0xF;
    const std::uint8_t nn = opcode & 0xFF;
    const std::uint16_t nnn = opcode & 0xFFF;

    switch (opcode >> 12) {
        case 0x0:
            if (opcode == 0x00E0) {  // 00E0: clear the screen
                display.fill(0);
                return StepResult::Ok;
            }
            if (opcode == 0x00EE) {  // 00EE: return from subroutine
                if (sp == 0) return StepResult::StackUnderflow;
                pc = stack[--sp];
                return StepResult::Ok;
            }
            // 0NNN: call a COSMAC VIP machine-code routine. Not emulated; ignored.
            return StepResult::Ok;
        case 0x1:  // 1NNN: jump to NNN
            pc = nnn;
            return StepResult::Ok;
        case 0x2:  // 2NNN: call subroutine at NNN
            if (sp == kStackDepth) return StepResult::StackOverflow;
            stack[sp++] = pc;
            pc = nnn;
            return StepResult::Ok;
        case 0x3:  // 3XNN: skip the next instruction if VX == NN
            if (v[x] == nn) pc = (pc + 2) & kAddressMask;
            return StepResult::Ok;
        case 0x4:  // 4XNN: skip the next instruction if VX != NN
            if (v[x] != nn) pc = (pc + 2) & kAddressMask;
            return StepResult::Ok;
        case 0x5:  // 5XY0: skip the next instruction if VX == VY
            if (n != 0) break;
            if (v[x] == v[y]) pc = (pc + 2) & kAddressMask;
            return StepResult::Ok;
        case 0x6:  // 6XNN: VX = NN
            v[x] = nn;
            return StepResult::Ok;
        case 0x7:  // 7XNN: VX += NN (wraps at 256, VF is not touched)
            v[x] = static_cast<std::uint8_t>(v[x] + nn);
            return StepResult::Ok;
        case 0x8:
            if (executeAlu(x, y, n)) return StepResult::Ok;
            break;
        case 0x9:  // 9XY0: skip the next instruction if VX != VY
            if (n != 0) break;
            if (v[x] != v[y]) pc = (pc + 2) & kAddressMask;
            return StepResult::Ok;
        case 0xA:  // ANNN: I = NNN
            i = nnn;
            return StepResult::Ok;
        case 0xB:  // BNNN: jump to NNN + V0 (COSMAC VIP), or NNN + VX with quirks.jumpUsesVX
            pc = (nnn + v[quirks.jumpUsesVX ? x : 0]) & kAddressMask;
            return StepResult::Ok;
        case 0xC:  // CXNN: VX = random byte AND NN
            v[x] = nextRandom() & nn;
            return StepResult::Ok;
        case 0xD:  // DXYN: draw an 8xN sprite from memory[I] at (VX, VY)
            drawSprite(x, y, n);
            return StepResult::Ok;
        case 0xE:
            if (nn == 0x9E) {  // EX9E: skip the next instruction if key VX is down
                if (keys[v[x] & 0xF]) pc = (pc + 2) & kAddressMask;
                return StepResult::Ok;
            }
            if (nn == 0xA1) {  // EXA1: skip the next instruction if key VX is up
                if (!keys[v[x] & 0xF]) pc = (pc + 2) & kAddressMask;
                return StepResult::Ok;
            }
            break;
        case 0xF:
            switch (nn) {
                case 0x07:  // FX07: VX = delay timer
                    v[x] = delayTimer;
                    return StepResult::Ok;
                case 0x0A:  // FX0A: wait for a key press and release, VX = key
                    return waitForKey(x);
                case 0x15:  // FX15: delay timer = VX
                    delayTimer = v[x];
                    return StepResult::Ok;
                case 0x18:  // FX18: sound timer = VX (beeps while non-zero)
                    soundTimer = v[x];
                    return StepResult::Ok;
                case 0x1E:  // FX1E: I += VX (VF is not touched)
                    i = static_cast<std::uint16_t>(i + v[x]);
                    return StepResult::Ok;
                case 0x29:  // FX29: I = address of the font glyph for the low nibble of VX
                    i = static_cast<std::uint16_t>(kFontStart + (v[x] & 0xF) * kFontGlyphBytes);
                    return StepResult::Ok;
                case 0x33:  // FX33: store VX as three decimal digits at I, I+1, I+2 (I unchanged)
                    memory[i & kAddressMask] = static_cast<std::uint8_t>(v[x] / 100);
                    memory[(i + 1) & kAddressMask] = static_cast<std::uint8_t>(v[x] / 10 % 10);
                    memory[(i + 2) & kAddressMask] = static_cast<std::uint8_t>(v[x] % 10);
                    return StepResult::Ok;
                case 0x55:  // FX55: store V0..VX at I; on the COSMAC VIP, I ends up at I + X + 1
                    for (int r = 0; r <= x; ++r) memory[(i + r) & kAddressMask] = v[r];
                    if (quirks.loadStoreMovesI) i = static_cast<std::uint16_t>(i + x + 1);
                    return StepResult::Ok;
                case 0x65:  // FX65: load V0..VX from I; I ends up at I + X + 1, as FX55
                    for (int r = 0; r <= x; ++r) v[r] = memory[(i + r) & kAddressMask];
                    if (quirks.loadStoreMovesI) i = static_cast<std::uint16_t>(i + x + 1);
                    return StepResult::Ok;
                default:
                    break;
            }
            break;
        default:
            break;
    }
    return StepResult::UnknownOpcode;
}

// 8XYN: register-to-register arithmetic and logic, with VF as on the original
// COSMAC VIP (see Quirks for the variations). The flag is computed from the
// inputs and written last, so when X is F the flag wins over the result.
bool Chip8::executeAlu(int x, int y, int n) {
    const std::uint8_t vx = v[x];
    const std::uint8_t vy = v[y];
    const std::uint8_t shiftIn = quirks.shiftUsesVY ? vy : vx;
    switch (n) {
        case 0x0:  // 8XY0: VX = VY
            v[x] = vy;
            return true;
        case 0x1:  // 8XY1: VX |= VY, VF = 0
            v[x] = vx | vy;
            if (quirks.logicResetsVF) v[0xF] = 0;
            return true;
        case 0x2:  // 8XY2: VX &= VY, VF = 0
            v[x] = vx & vy;
            if (quirks.logicResetsVF) v[0xF] = 0;
            return true;
        case 0x3:  // 8XY3: VX ^= VY, VF = 0
            v[x] = vx ^ vy;
            if (quirks.logicResetsVF) v[0xF] = 0;
            return true;
        case 0x4:  // 8XY4: VX += VY, VF = 1 on carry
            v[x] = static_cast<std::uint8_t>(vx + vy);
            v[0xF] = (vx + vy > 0xFF) ? 1 : 0;
            return true;
        case 0x5:  // 8XY5: VX -= VY, VF = 1 if there was no borrow (VX >= VY)
            v[x] = static_cast<std::uint8_t>(vx - vy);
            v[0xF] = (vx >= vy) ? 1 : 0;
            return true;
        case 0x6:  // 8XY6: VX = VY >> 1, VF = the bit shifted out
            v[x] = static_cast<std::uint8_t>(shiftIn >> 1);
            v[0xF] = shiftIn & 1;
            return true;
        case 0x7:  // 8XY7: VX = VY - VX, VF = 1 if there was no borrow (VY >= VX)
            v[x] = static_cast<std::uint8_t>(vy - vx);
            v[0xF] = (vy >= vx) ? 1 : 0;
            return true;
        case 0xE:  // 8XYE: VX = VY << 1, VF = the bit shifted out
            v[x] = static_cast<std::uint8_t>(shiftIn << 1);
            v[0xF] = shiftIn >> 7;
            return true;
        default:
            return false;
    }
}

// The start position wraps around the screen; the sprite itself is clipped at
// the edges (original COSMAC VIP behaviour), or wraps round to the other side
// with quirks.clipSprites off. VF = 1 if any lit pixel was erased.
void Chip8::drawSprite(int vx, int vy, int rows) {
    const int x0 = v[vx] % kDisplayWidth;
    const int y0 = v[vy] % kDisplayHeight;
    const bool clip = quirks.clipSprites;
    v[0xF] = 0;
    for (int row = 0; row < rows; ++row) {
        int py = y0 + row;
        if (py >= kDisplayHeight) {
            if (clip) break;
            py -= kDisplayHeight;
        }
        const std::uint8_t bits = memory[(i + row) & kAddressMask];
        for (int col = 0; col < 8; ++col) {
            int px = x0 + col;
            if (px >= kDisplayWidth) {
                if (clip) break;
                px -= kDisplayWidth;
            }
            if ((bits & (0x80 >> col)) == 0) continue;
            std::uint8_t& cell = display[py * kDisplayWidth + px];
            if (cell) v[0xF] = 1;
            cell ^= 1;
        }
    }
}

}  // namespace chip8
