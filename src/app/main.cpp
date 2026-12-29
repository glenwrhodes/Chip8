// Chip8 - a CHIP-8 emulator.
// Copyright (c) 2026 Tiny Moosh Games Inc.
//
// Usage:
//   chip8 [ROM] [options]          play in a window (the ROM file, or a built-in demo)
//   chip8 FOLDER [options]         choose a game from the ROMs in a folder (the cartridge picker)
//   chip8                          the window, with the picker for the roms folder next to the
//                                  program if there is one (otherwise the digits demo)
//   chip8 [ROM] [options] --check  run headless and exit; no window
//   chip8 [ROM] [options] --frames DIR
//                                  save every frame of the display as a PNG; no window
// Options:
//   --demo NAME       built-in program: digits (default), bounce, counter, ship, selftest
//   --input FILE      keypad script, e.g. "frame 120: press 6" (see core/input_script.h)
//   --seed N          seed for the random opcode (CXNN); runs with the same seed are identical
//   --count N         frames to run (window: quit after N frames)
//   --scale S         pixels per CHIP-8 pixel (default 10)
//   --mute            window: no sound
//   --screenshot PNG  window, with --count: save the window's picture when it quits
//   --quirks P        quirk preset: vip (default) or octo
//   --quirk Q=on|off  one quirk (see core/settings.h)
//   --speed N         instructions per frame (default 12)
//   --view V          what to show: screen, debug (registers, code, memory, stack, keypad),
//                     shell (the handheld) or shell+debug (the handheld with the debugger
//                     beside it). The window opens in shell, --frames in screen. In the
//                     shell views, clicking a key on the handheld presses it.
//   --break ADDR      pause just before the instruction at ADDR (hex) runs; may be repeated
//
// A ROM can carry its settings in a file next to it with the same name and a
// .cfg extension (game.ch8 -> game.cfg); options on the command line win.
//
// Keypad: 1 2 3 4 / Q W E R / A S D F / Z X C V. Esc quits.
// Cartridge picker: keypad 5 / 8 (W / S, or the arrow keys) choose, 6 (E, or Enter) starts.
// Window: F2 resets the game, F3 goes back to the picker, and dropping a ROM
// file (or a folder) on the window loads it.
// Debugger keys (window): Space or F5 pause/run, N or F10 one instruction,
// M or F11 to the end of the frame, F9 breakpoint at PC on/off.
// Input scripts can pause, step and set breakpoints too (see core/input_script.h).
//
// Headless runs use the demo's own frame count (60 for most; the self-test
// needs longer) and its default input script, or until the input script ends.
// A program that keeps its test results at a "results" label with a
// RESULT_COUNT constant (the self-test) gets them reported; --check then fails
// if any test failed.

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "app/session.h"
#include "app/window.h"
#include "asm/assembler.h"
#include "core/chip8.h"
#include "core/debugger.h"
#include "core/demo_programs.h"
#include "core/input_script.h"
#include "core/settings.h"
#include "gfx/png.h"
#include "gfx/view.h"

namespace {

using chip8::kInstructionsPerFrame;

struct Options {
    bool check = false;
    const chip8::Demo* demo = &chip8::kDemos[0];
    bool demoGiven = false;
    std::string romPath;  // a ROM file, or a folder of them for the picker
    std::string framesDir;
    std::string inputFile;
    std::uint32_t seed = chip8::kDefaultSeed;
    bool seedGiven = false;
    int frameCount = 0;  // 0: the demo's default (headless) or no limit (window)
    int scale = 10;
    bool mute = false;
    std::string screenshot;
    gfx::View view = gfx::View::Screen;  // for --frames; the window opens in the shell unless --view is given
    bool viewGiven = false;
    std::vector<std::uint16_t> breakpoints;
    std::vector<std::pair<std::string, std::string>> settings;  // from the command line, in order

    bool headless() const { return check || !framesDir.empty(); }
};

// The program to run, plus its symbols if it was assembled.
struct Program {
    std::vector<std::uint8_t> bytes;
    std::map<std::string, int> symbols;
};

void printUsage() {
    std::fprintf(stderr,
                 "Chip8 - a CHIP-8 emulator. Copyright (c) 2026 Tiny Moosh Games Inc.\n"
                 "usage: chip8 [ROM|FOLDER] [options]       play in a window (a folder: choose a game)\n"
                 "       chip8 [ROM] [options] --check      run headless and exit\n"
                 "       chip8 [ROM] [options] --frames DIR save each frame as a PNG\n"
                 "options: --demo NAME  --input SCRIPT  --seed N  --count N  --scale S\n"
                 "         --mute  --screenshot PNG (window, with --count)\n"
                 "         --view screen|debug|shell|shell+debug  --break ADDR  --quirks vip|octo  --quirk NAME=on|off  --speed N\n"
                 "keypad: 1 2 3 4 / Q W E R / A S D F / Z X C V   Esc quits\n"
                 "debugger: Space/F5 pause/run  N/F10 step  M/F11 step frame  F9 breakpoint at PC\n"
                 "games: F2 reset  F3 back to the picker  drop a ROM on the window to load it\n"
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
            opts.demoGiven = true;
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
            opts.seedGiven = true;
        } else if (arg == "--count") {
            if (!nextInt(opts.frameCount)) return false;
        } else if (arg == "--scale") {
            if (!nextInt(opts.scale)) return false;
        } else if (arg == "--mute") {
            opts.mute = true;
        } else if (arg == "--screenshot" && hasValue) {
            opts.screenshot = argv[++a];
        } else if (arg == "--view" && hasValue) {
            if (!gfx::parseView(argv[++a], opts.view)) {
                std::fprintf(stderr, "error: no view called '%s' (views: %.*s)\n", argv[a],
                             static_cast<int>(gfx::kViewNames.size()), gfx::kViewNames.data());
                return false;
            }
            opts.viewGiven = true;
        } else if (arg == "--break" && hasValue) {
            const unsigned long address = std::strtoul(argv[++a], nullptr, 16);
            if (address > 0xFFF) {
                std::fprintf(stderr, "error: --break wants an address 0-FFF in hex\n");
                return false;
            }
            opts.breakpoints.push_back(static_cast<std::uint16_t>(address));
        } else if (arg == "--quirks" && hasValue) {
            opts.settings.emplace_back("quirks", argv[++a]);
        } else if (arg == "--speed" && hasValue) {
            opts.settings.emplace_back("speed", argv[++a]);
        } else if (arg == "--quirk" && hasValue) {
            const std::string_view q = argv[++a];
            const auto eq = q.find('=');
            if (eq == std::string_view::npos) {
                std::fprintf(stderr, "error: --quirk wants NAME=on or NAME=off\n");
                return false;
            }
            opts.settings.emplace_back(std::string(q.substr(0, eq)), std::string(q.substr(eq + 1)));
        } else if (!arg.starts_with("--") && opts.romPath.empty()) {
            opts.romPath = argv[a];
        } else {
            std::fprintf(stderr, "error: don't understand '%s'\n", argv[a]);
            return false;
        }
    }
    if (!opts.romPath.empty() && opts.demoGiven) {
        std::fprintf(stderr, "error: give either a ROM file or --demo, not both\n");
        return false;
    }
    if (!opts.screenshot.empty() && (opts.headless() || opts.frameCount == 0)) {
        std::fprintf(stderr, "error: --screenshot is for the window, together with --count\n");
        return false;
    }
    return true;
}

// A built-in demo, assembled if it is written in assembly.
bool loadDemo(const Options& opts, Program& program) {
    const chip8::Demo& demo = *opts.demo;
    if (demo.source.empty()) {
        program.bytes.assign(demo.program.begin(), demo.program.end());
        return true;
    }
    chip8asm::Assembly assembly;
    std::string error;
    if (!chip8asm::assemble(demo.source, assembly, error)) {
        std::fprintf(stderr, "error: demo %.*s doesn't assemble: %s\n", static_cast<int>(demo.name.size()),
                     demo.name.data(), error.c_str());
        return false;
    }
    program.bytes = std::move(assembly.bytes);
    program.symbols = std::move(assembly.symbols);
    return true;
}

// Starts what the command line asks for: the picker for a folder, a ROM
// file, or a demo. Prints the settings when they aren't the defaults.
bool start(const Options& opts, const Program& demo, frontend::Session& session) {
    std::string error;
    std::error_code ec;
    bool ok;
    if (!opts.romPath.empty() && std::filesystem::is_directory(opts.romPath, ec)) {
        ok = session.openPicker(opts.romPath, error);
    } else if (!opts.romPath.empty()) {
        ok = session.startRom(opts.romPath, error);
    } else {
        ok = session.startProgram(demo.bytes, std::string(opts.demo->name), error);
    }
    if (!ok) {
        std::fprintf(stderr, "error: %s\n", error.c_str());
        return false;
    }
    const chip8::Settings& settings = session.settings();
    if (!session.inPicker() &&
        (!(settings.quirks == chip8::Quirks::vip()) || settings.speed != chip8::kInstructionsPerFrame)) {
        std::printf("settings: %s\n", chip8::describe(settings).c_str());
    }
    return true;
}

bool loadScript(const Options& opts, chip8::InputScript& script) {
    std::string text;
    std::string name = "default input";
    if (!opts.inputFile.empty()) {
        std::ifstream file(opts.inputFile, std::ios::binary);
        if (!file) {
            std::fprintf(stderr, "error: cannot open input script %s\n", opts.inputFile.c_str());
            return false;
        }
        std::stringstream buffer;
        buffer << file.rdbuf();
        text = buffer.str();
        name = opts.inputFile;
    } else if (opts.headless() && opts.romPath.empty()) {
        text = opts.demo->defaultInput;  // in the window, the player has the keyboard instead
    }
    std::string error;
    if (!chip8::parseInputScript(text, script, error)) {
        std::fprintf(stderr, "error: %s: %s\n", name.c_str(), error.c_str());
        return false;
    }
    return true;
}

// Applies this frame's scripted input and debugger commands, then runs one
// tick (a 60 Hz frame while running, or the picker reading the keypad). Says
// so when the picker starts a game or a breakpoint stops the run.
// Returns false (and says why) if the program hits an error.
bool runTick(frontend::Session& session, chip8::InputPlayer& input, int frame) {
    chip8::Chip8& machine = session.machine();
    chip8::Debugger& debugger = session.debugger();
    input.apply(frame, machine, &debugger);
    const int hits = debugger.breakHits();
    const auto tick = session.tick();
    if (tick.started) {
        std::printf("frame %d: started %s (%s)\n", frame, session.name().c_str(),
                    chip8::describe(session.settings()).c_str());
    }
    if (!tick.error.empty()) std::fprintf(stderr, "frame %d: cannot start that game: %s\n", frame, tick.error.c_str());
    const auto result = tick.step;
    if (result != chip8::StepResult::Ok) {
        // PC has already moved past the failed instruction.
        std::fprintf(stderr, "error: frame %d: %s, opcode %04X at %03X\n", frame, chip8::describe(result),
                     machine.lastOpcode, (machine.pc - 2) & 0xFFF);
        return false;
    }
    if (debugger.breakHits() != hits) std::printf("frame %d: %s\n", frame, chip8::describeBreak(machine).c_str());
    return true;
}

int litPixels(const chip8::Chip8& machine) {
    int count = 0;
    for (auto p : machine.display) count += p;
    return count;
}

// For programs that keep results at "results" (RESULT_COUNT bytes, 1 = pass):
// prints a summary and returns true if all passed. Programs without them pass.
bool reportResults(const chip8::Chip8& machine, const Program& program) {
    const auto results = program.symbols.find("results");
    const auto count = program.symbols.find("result_count");
    if (results == program.symbols.end() || count == program.symbols.end()) return true;
    int passed = 0;
    std::string failed;
    for (int k = 0; k < count->second; ++k) {
        if (machine.memory[(results->second + k) & 0xFFF] == 1) {
            ++passed;
        } else {
            failed += " " + std::to_string(k);
        }
    }
    std::printf("self-test: %d/%d passed%s%s\n", passed, count->second, failed.empty() ? "" : ", failed:", failed.c_str());
    return passed == count->second;
}

int frameCount(const Options& opts, const chip8::InputScript& script) {
    if (opts.frameCount > 0) return opts.frameCount;
    return std::max(opts.demo->defaultFrames, script.lastFrame() + 1);
}

int runCheck(frontend::Session& session, const Program& program, const chip8::InputScript& script,
             const Options& opts) {
    const chip8::Chip8& machine = session.machine();
    const int frames = frameCount(opts, script);
    chip8::InputPlayer input(script);
    for (int f = 0; f < frames; ++f) {
        if (!runTick(session, input, f)) return 1;
    }
    if (session.inPicker()) std::printf("still in the cartridge picker\n");
    std::printf("check ok: %d frames at %d instructions each, %zu key events, %d pixels lit, PC=%03X\n", frames,
                machine.instructionsPerFrame, script.events.size(), litPixels(machine), machine.pc);
    return reportResults(machine, program) ? 0 : 1;
}

int runFrames(frontend::Session& session, const Program& program, const chip8::InputScript& script,
              const Options& opts) {
    const chip8::Chip8& machine = session.machine();
    const chip8::Debugger& debugger = session.debugger();
    std::error_code ec;
    std::filesystem::create_directories(opts.framesDir, ec);
    if (ec) {
        std::fprintf(stderr, "error: cannot create %s: %s\n", opts.framesDir.c_str(), ec.message().c_str());
        return 1;
    }
    const int frames = frameCount(opts, script);
    chip8::InputPlayer input(script);
    // The debugger view highlights what the last instructions to run changed;
    // while paused, the highlights of the last step stay up.
    chip8::Chip8 previous = machine;
    for (int f = 0; f < frames; ++f) {
        const chip8::Chip8 before = machine;
        const long long executed = debugger.executed();
        if (!runTick(session, input, f)) return 1;
        if (debugger.executed() != executed) previous = before;
        const auto picker = session.picker() ? std::optional(session.picker()->screen()) : std::nullopt;
        char name[32];
        std::snprintf(name, sizeof name, "frame_%05d.png", f);
        const auto path = std::filesystem::path(opts.framesDir) / name;
        if (!gfx::writePng(path, gfx::renderView(opts.view, machine, opts.scale, &previous, &debugger, picker ? &*picker : nullptr))) {
            std::fprintf(stderr, "error: cannot write %s\n", path.string().c_str());
            return 1;
        }
    }
    std::printf("saved %d frames to %s\n", frames, opts.framesDir.c_str());
    reportResults(machine, program);
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    Options opts;
    if (!parseArgs(argc, argv, opts)) {
        printUsage();
        return 2;
    }
    // Started with nothing to run (double-clicked): the window shows the
    // picker for the roms folder next to the program, if there is one.
    if (opts.romPath.empty() && !opts.demoGiven && !opts.headless() && argc > 0) {
        std::error_code ec;
        const auto roms = std::filesystem::absolute(argv[0], ec).parent_path() / "roms";
        if (!ec && std::filesystem::is_directory(roms, ec)) opts.romPath = roms.string();
    }

    Program program;  // a demo's bytes and symbols; empty for ROMs
    if (opts.romPath.empty() && !loadDemo(opts, program)) return 1;
    chip8::InputScript script;
    if (!loadScript(opts, script)) return 2;

    // Headless runs are reproducible; a game in the window gets fresh random numbers.
    if (!opts.headless() && !opts.seedGiven) {
        opts.seed = static_cast<std::uint32_t>(std::chrono::steady_clock::now().time_since_epoch().count());
    }
    frontend::Session session(opts.settings, opts.seed);
    for (const auto address : opts.breakpoints) session.debugger().addBreakpoint(address);
    if (!start(opts, program, session)) return 1;

    if (opts.check) return runCheck(session, program, script, opts);
    if (!opts.framesDir.empty()) return runFrames(session, program, script, opts);

    frontend::WindowOptions window;
    window.title = "Chip8";
    window.scale = opts.scale;
    window.frameLimit = opts.frameCount;
    window.screenshot = opts.screenshot;
    window.mute = opts.mute;
    window.view = opts.viewGiven ? opts.view : gfx::View::Shell;
    chip8::InputPlayer input(script);
    const int code = frontend::runWindow(session, input, window);
    reportResults(session.machine(), program);
    return code;
}
