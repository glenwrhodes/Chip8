// Chip8 - a CHIP-8 emulator.
// Copyright (c) 2026 Tiny Moosh Games Inc.
//
// Usage:
//   chip8 [--demo NAME] --check   run a built-in program headless and exit
//   chip8 [--demo NAME] --frames DIR [--count N] [--scale S]
//                                 save N frames (default 60) of the display as PNGs
// Demos: digits (default), bounce.

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <string_view>

#include "core/chip8.h"
#include "core/demo_programs.h"
#include "gfx/png.h"
#include "gfx/screen.h"

namespace {

using chip8::kInstructionsPerFrame;

struct Options {
    bool check = false;
    const chip8::Demo* demo = &chip8::kDemos[0];
    std::string framesDir;
    int frameCount = 60;
    int scale = 10;
};

void printUsage() {
    std::fprintf(stderr,
                 "Chip8 - a CHIP-8 emulator. Copyright (c) 2026 Tiny Moosh Games Inc.\n"
                 "usage: chip8 [--demo NAME] --check\n"
                 "       chip8 [--demo NAME] --frames DIR [--count N] [--scale S]\n"
                 "demos:");
    for (const auto& demo : chip8::kDemos) {
        std::fprintf(stderr, " %.*s", static_cast<int>(demo.name.size()), demo.name.data());
    }
    std::fprintf(stderr, "\n");
}

const chip8::Demo* findDemo(std::string_view name) {
    for (const auto& demo : chip8::kDemos) {
        if (demo.name == name) return &demo;
    }
    return nullptr;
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
        } else if (arg == "--demo" && a + 1 < argc) {
            opts.demo = findDemo(argv[++a]);
            if (!opts.demo) {
                std::fprintf(stderr, "error: no demo called '%s'\n", argv[a]);
                return false;
            }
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

// Runs one 60 Hz frame. Returns false (and says why) if the program hits an error.
bool runFrame(chip8::Chip8& machine) {
    const auto result = machine.runFrame();
    if (result != chip8::StepResult::Ok) {
        // PC has already moved past the failed instruction.
        std::fprintf(stderr, "error: %s, opcode %04X at %03X\n", chip8::describe(result), machine.lastOpcode,
                     (machine.pc - 2) & 0xFFF);
        return false;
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
    std::printf("check ok: %d frames, %d instructions, %d pixels lit, PC=%03X\n", kFrames, kFrames * kInstructionsPerFrame,
                litPixels(machine), machine.pc);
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
    machine.loadProgram(opts.demo->program);

    if (opts.check) return runCheck(machine);
    return runFrames(machine, opts);
}
