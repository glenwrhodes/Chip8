// Chip8 - a CHIP-8 emulator.
// Copyright (c) 2026 Tiny Moosh Games Inc.
//
// Usage:
//   chip8 [options] --check        run headless and exit (60 frames, or until the input script ends)
//   chip8 [options] --frames DIR [--count N] [--scale S]
//                                  save N frames (default 60) of the display as PNGs
// Options:
//   --demo NAME     built-in program: digits (default), bounce, counter, ship
//   --input FILE    keypad script, e.g. "frame 120: press 6" (see core/input_script.h)
//   --seed N        seed for the random opcode (CXNN); runs with the same seed are identical

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>

#include "core/chip8.h"
#include "core/demo_programs.h"
#include "core/input_script.h"
#include "gfx/png.h"
#include "gfx/screen.h"

namespace {

using chip8::kInstructionsPerFrame;

struct Options {
    bool check = false;
    const chip8::Demo* demo = &chip8::kDemos[0];
    std::string framesDir;
    std::string inputFile;
    std::uint32_t seed = chip8::kDefaultSeed;
    int frameCount = 60;
    int scale = 10;
};

void printUsage() {
    std::fprintf(stderr,
                 "Chip8 - a CHIP-8 emulator. Copyright (c) 2026 Tiny Moosh Games Inc.\n"
                 "usage: chip8 [options] --check\n"
                 "       chip8 [options] --frames DIR [--count N] [--scale S]\n"
                 "options: --demo NAME   --input SCRIPT   --seed N\n"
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
        const bool hasValue = a + 1 < argc;
        auto nextInt = [&](int& out) {
            if (!hasValue) return false;
            out = std::atoi(argv[++a]);
            return out > 0;
        };
        if (arg == "--check") {
            opts.check = true;
        } else if (arg == "--demo" && hasValue) {
            opts.demo = findDemo(argv[++a]);
            if (!opts.demo) {
                std::fprintf(stderr, "error: no demo called '%s'\n", argv[a]);
                return false;
            }
        } else if (arg == "--frames" && hasValue) {
            opts.framesDir = argv[++a];
        } else if (arg == "--input" && hasValue) {
            opts.inputFile = argv[++a];
        } else if (arg == "--seed" && hasValue) {
            opts.seed = static_cast<std::uint32_t>(std::strtoul(argv[++a], nullptr, 0));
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

bool loadScript(const std::string& path, chip8::InputScript& script) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        std::fprintf(stderr, "error: cannot open input script %s\n", path.c_str());
        return false;
    }
    std::stringstream text;
    text << file.rdbuf();
    std::string error;
    if (!chip8::parseInputScript(text.str(), script, error)) {
        std::fprintf(stderr, "error: %s: %s\n", path.c_str(), error.c_str());
        return false;
    }
    return true;
}

// Applies this frame's scripted input, then runs one 60 Hz frame.
// Returns false (and says why) if the program hits an error.
bool runFrame(chip8::Chip8& machine, chip8::InputPlayer& input, int frame) {
    input.apply(frame, machine);
    const auto result = machine.runFrame();
    if (result != chip8::StepResult::Ok) {
        // PC has already moved past the failed instruction.
        std::fprintf(stderr, "error: frame %d: %s, opcode %04X at %03X\n", frame, chip8::describe(result),
                     machine.lastOpcode, (machine.pc - 2) & 0xFFF);
        return false;
    }
    return true;
}

int litPixels(const chip8::Chip8& machine) {
    int count = 0;
    for (auto p : machine.display) count += p;
    return count;
}

int runCheck(chip8::Chip8& machine, const chip8::InputScript& script) {
    const int frames = std::max(60, script.lastFrame() + 1);
    chip8::InputPlayer input(script);
    for (int f = 0; f < frames; ++f) {
        if (!runFrame(machine, input, f)) return 1;
    }
    std::printf("check ok: %d frames, %d instructions, %zu key events, %d pixels lit, PC=%03X\n", frames,
                frames * kInstructionsPerFrame, script.events.size(), litPixels(machine), machine.pc);
    return 0;
}

int runFrames(chip8::Chip8& machine, const chip8::InputScript& script, const Options& opts) {
    std::error_code ec;
    std::filesystem::create_directories(opts.framesDir, ec);
    if (ec) {
        std::fprintf(stderr, "error: cannot create %s: %s\n", opts.framesDir.c_str(), ec.message().c_str());
        return 1;
    }
    chip8::InputPlayer input(script);
    for (int f = 0; f < opts.frameCount; ++f) {
        if (!runFrame(machine, input, f)) return 1;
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

    chip8::InputScript script;
    if (!opts.inputFile.empty() && !loadScript(opts.inputFile, script)) return 2;

    chip8::Chip8 machine;
    machine.seedRandom(opts.seed);
    machine.loadProgram(opts.demo->program);

    if (opts.check) return runCheck(machine, script);
    return runFrames(machine, script, opts);
}
