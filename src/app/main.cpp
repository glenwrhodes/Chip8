// Chip8 - a CHIP-8 emulator.
// Copyright (c) 2026 Tiny Moosh Games Inc.
//
// Usage:
//   chip8 --check                 run the built-in program headless and exit
//   chip8 --frames DIR [--count N] [--scale S]
//                                 save N frames (default 60) of the display as PNGs

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <string_view>

#include "core/chip8.h"
#include "core/demo_program.h"
#include "gfx/png.h"
#include "gfx/screen.h"

namespace {

constexpr int kInstructionsPerFrame = 12;  // 60 frames/s -> 720 instructions/s

struct Options {
    bool check = false;
    std::string framesDir;
    int frameCount = 60;
    int scale = 10;
};

void printUsage() {
    std::fprintf(stderr,
                 "Chip8 - a CHIP-8 emulator. Copyright (c) 2026 Tiny Moosh Games Inc.\n"
                 "usage: chip8 --check\n"
                 "       chip8 --frames DIR [--count N] [--scale S]\n");
}

bool parseArgs(int argc, char** argv, Options& opts) {
    for (int a = 1; a < argc; ++a) {
        const std::string_view arg = argv[a];
        auto nextInt = [&](int& out) {
            if (a + 1 >= argc) return false;
            out = std::atoi(argv[++a]);
            return out > 0;
        };
        if (arg == "--check") {
            opts.check = true;
        } else if (arg == "--frames" && a + 1 < argc) {
            opts.framesDir = argv[++a];
        } else if (arg == "--count") {
            if (!nextInt(opts.frameCount)) return false;
        } else if (arg == "--scale") {
            if (!nextInt(opts.scale)) return false;
        } else {
            return false;
        }
    }
    return opts.check || !opts.framesDir.empty();
}

// Runs one 60 Hz frame worth of instructions. Returns false on an unknown opcode.
bool runFrame(chip8::Chip8& machine) {
    for (int n = 0; n < kInstructionsPerFrame; ++n) {
        const std::uint16_t at = machine.pc;
        if (machine.step() != chip8::StepResult::Ok) {
            std::fprintf(stderr, "error: unknown opcode %04X at %03X\n", machine.lastOpcode, at);
            return false;
        }
    }
    return true;
}

int litPixels(const chip8::Chip8& machine) {
    int count = 0;
    for (auto p : machine.display) count += p;
    return count;
}

int runCheck(chip8::Chip8& machine) {
    constexpr int kFrames = 60;
    for (int f = 0; f < kFrames; ++f) {
        if (!runFrame(machine)) return 1;
    }
    std::printf("check ok: %d frames, %d instructions, %d pixels lit, PC=%03X\n", kFrames,
                kFrames * kInstructionsPerFrame, litPixels(machine), machine.pc);
    return 0;
}

int runFrames(chip8::Chip8& machine, const Options& opts) {
    std::error_code ec;
    std::filesystem::create_directories(opts.framesDir, ec);
    if (ec) {
        std::fprintf(stderr, "error: cannot create %s: %s\n", opts.framesDir.c_str(), ec.message().c_str());
        return 1;
    }
    for (int f = 0; f < opts.frameCount; ++f) {
        if (!runFrame(machine)) return 1;
        char name[32];
        std::snprintf(name, sizeof name, "frame_%05d.png", f);
        const auto path = std::filesystem::path(opts.framesDir) / name;
        if (!gfx::writePng(path, gfx::renderDisplay(machine, opts.scale))) {
            std::fprintf(stderr, "error: cannot write %s\n", path.string().c_str());
            return 1;
        }
    }
    std::printf("saved %d frames to %s\n", opts.frameCount, opts.framesDir.c_str());
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    Options opts;
    if (!parseArgs(argc, argv, opts)) {
        printUsage();
        return 2;
    }

    chip8::Chip8 machine;
    machine.loadProgram(chip8::kDemoProgram);

    if (opts.check) return runCheck(machine);
    return runFrames(machine, opts);
}
