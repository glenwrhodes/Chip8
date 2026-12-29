// CHIP-8 machine state and interpreter core. No SDL or I/O in here.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace chip8 {

constexpr int kDisplayWidth = 64;
constexpr int kDisplayHeight = 32;
constexpr std::size_t kMemorySize = 4096;
constexpr std::uint16_t kProgramStart = 0x200;
constexpr std::uint16_t kFontStart = 0x050;
constexpr int kFontGlyphBytes = 5;  // each hex digit is 4x5 pixels, one byte per row

constexpr int kStackDepth = 16;
constexpr int kInstructionsPerFrame = 12;  // at 60 frames/s: 720 instructions/s
constexpr int kKeyCount = 16;              // hex keypad 0..F
constexpr std::uint32_t kDefaultSeed = 0x2026C8u;

enum class StepResult { Ok, UnknownOpcode, StackOverflow, StackUnderflow };

const char* describe(StepResult result);

// Places where CHIP-8 interpreters disagree. The defaults are the original
// COSMAC VIP; games written in Octo usually expect Quirks::octo().
struct Quirks {
    bool logicResetsVF = true;      // 8XY1/2/3 set VF = 0 afterwards
    bool shiftUsesVY = true;        // 8XY6/8XYE shift VY into VX (false: shift VX in place)
    bool loadStoreMovesI = true;    // FX55/FX65 leave I at I + X + 1 (false: I unchanged)
    bool clipSprites = true;        // sprites are cut off at the screen edges (false: they wrap)
    bool jumpUsesVX = false;        // BNNN jumps to NNN + VX, X = N's top nibble (false: NNN + V0)
    bool displayWait = false;       // DXYN waits for the next frame, as the VIP waited for vblank

    static Quirks vip() { return {}; }
    // Octo's defaults: VF kept by logic ops, sprites wrap; otherwise as the VIP.
    static Quirks octo() {
        Quirks q;
        q.logicResetsVF = false;
        q.clipSprites = false;
        return q;
    }
    bool operator==(const Quirks&) const = default;
};

class Chip8 {
public:
    Chip8();

    // Clears everything, reloads the built-in font and puts PC at 0x200.
    // The random generator restarts from its seed.
    void reset();

    // CXNN draws from this generator. The same seed gives the same run, so
    // saved frames are reproducible. A seed of 0 is replaced by the default.
    void seedRandom(std::uint32_t seed);

    // Keypad input from the host: key 0..F down or up.
    void setKey(int key, bool down);
    bool keyDown(int key) const { return keys[key & 0xF]; }

    // Copies a program to 0x200. Returns false if it doesn't fit.
    bool loadProgram(std::span<const std::uint8_t> program);

    // Fetches, decodes and executes one instruction.
    StepResult step();

    // Counts the delay and sound timers down by one. Call this 60 times a second.
    void tickTimers();

    // One 60 Hz frame: runs `instructions` instructions, then ticks the timers.
    // Stops at the first error and returns it (the timers are not ticked then).
    // With quirks.displayWait, a sprite draw ends the frame's instructions early.
    StepResult runFrame(int instructions);
    StepResult runFrame() { return runFrame(instructionsPerFrame); }

    // Settings; they can be changed at any time and reset() keeps them.
    Quirks quirks;
    int instructionsPerFrame = kInstructionsPerFrame;  // emulation speed

    bool pixel(int x, int y) const { return display[y * kDisplayWidth + x] != 0; }

    // Machine state is public so the debugger and tests can read it directly.
    std::array<std::uint8_t, kMemorySize> memory{};
    std::array<std::uint8_t, 16> v{};  // V0..VF
    std::uint16_t i = 0;
    std::uint16_t pc = kProgramStart;
    std::array<std::uint16_t, kStackDepth> stack{};  // return addresses
    std::uint8_t sp = 0;                             // number of entries on the stack
    std::uint8_t delayTimer = 0;
    std::uint8_t soundTimer = 0;
    std::array<std::uint8_t, kDisplayWidth * kDisplayHeight> display{};  // 0 or 1 per pixel
    std::uint16_t lastOpcode = 0;
    std::array<bool, kKeyCount> keys{};
    int waitingKey = -1;  // FX0A: the key that went down, waiting for it to be released

private:
    bool executeAlu(int x, int y, int n);
    StepResult waitForKey(int x);
    std::uint8_t nextRandom();

    void drawSprite(int vx, int vy, int rows);

    std::uint32_t seed_ = kDefaultSeed;
    std::uint32_t rngState_ = kDefaultSeed;
};

}  // namespace chip8
