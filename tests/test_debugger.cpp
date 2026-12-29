// Pause, step, frame-step and breakpoints, and driving them from an input script.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#include <doctest/doctest.h>

#include <vector>

#include "core/chip8.h"
#include "core/debugger.h"
#include "core/input_script.h"

using chip8::Chip8;
using chip8::Debugger;

namespace {

// A loop of ADD V0, 1 (V0 counts instructions) with a JP back, plus a delay
// timer so frame boundaries show: 200: LD V1, 30; 202: LD DT, V1; 204: ADD V0, 1;
// 206..: more ADDs; 210: JP 204.
Chip8 counter(int speed) {
    Chip8 m;
    const std::vector<std::uint8_t> program = {0x61, 0x1E, 0xF1, 0x15, 0x70, 0x01, 0x70, 0x01, 0x70, 0x01,
                                               0x70, 0x01, 0x70, 0x01, 0x70, 0x01, 0x12, 0x04};
    m.loadProgram(program);
    m.instructionsPerFrame = speed;
    return m;
}

}  // namespace

TEST_CASE("running through the debugger matches runFrame exactly") {
    Chip8 plain = counter(7);
    Chip8 debugged = counter(7);
    Debugger debugger(debugged);
    for (int frame = 0; frame < 50; ++frame) {
        plain.runFrame();
        debugger.tick();
        REQUIRE(debugged.pc == plain.pc);
        REQUIRE(debugged.v == plain.v);
        REQUIRE(debugged.delayTimer == plain.delayTimer);
    }
}

TEST_CASE("paused, a tick runs nothing; step runs one instruction; the timers still tick after a frame's worth") {
    Chip8 m = counter(4);
    Debugger debugger(m);
    debugger.tick();  // frame 0: LD V1, LD DT (DT = 30), ADD, ADD, then DT ticks to 29
    CHECK(m.v[0] == 2);
    CHECK(m.delayTimer == 29);

    debugger.pause();
    debugger.tick();
    CHECK(m.v[0] == 2);  // nothing ran
    CHECK(debugger.executed() == 4);

    for (int k = 0; k < 3; ++k) {
        debugger.step();
        debugger.tick();
    }
    CHECK(m.v[0] == 5);
    CHECK(m.delayTimer == 29);  // 3 of this frame's 4 instructions
    CHECK(debugger.cycle() == 3);
    debugger.step();
    debugger.tick();
    CHECK(m.delayTimer == 28);  // the 4th ends the frame
    CHECK(debugger.cycle() == 0);

    debugger.step();
    debugger.step();  // two asked for before one tick: both run
    debugger.tick();
    CHECK(debugger.cycle() == 2);
    debugger.stepFrame();  // the rest of the frame: 2 more, then the timers
    debugger.tick();
    CHECK(debugger.cycle() == 0);
    CHECK(m.delayTimer == 27);
    CHECK(debugger.paused());
}

TEST_CASE("a breakpoint pauses before its instruction; run carries on from it, and it stops there again next time") {
    Chip8 m = counter(12);
    Debugger debugger(m);
    debugger.addBreakpoint(0x210);  // JP 204
    debugger.tick();
    CHECK(debugger.paused());
    CHECK(debugger.atBreakpoint());
    CHECK(debugger.breakHits() == 1);
    CHECK(m.pc == 0x210);
    CHECK(m.v[0] == 6);  // the JP hasn't run

    debugger.run();
    debugger.tick();  // finishes this frame: the JP and 3 ADDs (8 + 4 = 12 instructions)
    CHECK_FALSE(debugger.paused());
    CHECK(m.pc == 0x20A);
    CHECK(m.v[0] == 9);
    debugger.tick();  // 3 more ADDs, then 210 again
    CHECK(debugger.breakHits() == 2);
    CHECK(m.pc == 0x210);
    CHECK(m.v[0] == 12);

    debugger.removeBreakpoint(0x210);
    debugger.run();
    debugger.tick();
    CHECK_FALSE(debugger.paused());

    debugger.toggleBreakpoint(0x204);
    CHECK(debugger.hasBreakpoint(0x204));
    debugger.toggleBreakpoint(0x204);
    CHECK(debugger.breakpoints().empty());
}

TEST_CASE("input scripts pause, step, frame-step, set breakpoints and run") {
    chip8::InputScript script;
    std::string error;
    REQUIRE(chip8::parseInputScript("frame 2: break 0x210\n"
                                    "frame 5: step 3 every 2   # frames 5, 7, 9\n"
                                    "frame 12: step frame\n"
                                    "frame 13: clear 210\n"
                                    "frame 14: run\n"
                                    "frame 1: pause\n"
                                    "frame 1: step\n",
                                    script, error));
    REQUIRE(script.debugEvents.size() == 9);
    CHECK(script.debugEvents[0].frame == 1);
    CHECK(script.debugEvents[0].action == chip8::DebugAction::Pause);
    CHECK(script.debugEvents[2].action == chip8::DebugAction::Break);
    CHECK(script.debugEvents[2].address == 0x210);
    CHECK(script.debugEvents[3].frame == 5);
    CHECK(script.debugEvents[5].frame == 9);
    CHECK(script.debugEvents[6].action == chip8::DebugAction::StepFrame);
    CHECK(script.lastFrame() == 14);

    Chip8 m = counter(12);
    Debugger debugger(m);
    chip8::InputPlayer input(script);
    std::vector<long long> executed;
    for (int frame = 0; frame <= 15; ++frame) {
        input.apply(frame, m, &debugger);
        debugger.tick();
        executed.push_back(debugger.executed());
    }
    CHECK(executed[0] == 12);  // frame 0 runs
    CHECK(executed[1] == 13);  // frame 1: paused, one step
    CHECK(executed[4] == 13);  // nothing while paused
    CHECK(executed[5] == 14);
    CHECK(executed[6] == 14);
    CHECK(executed[9] == 16);
    CHECK(executed[12] == 22);  // step frame: runs the JP at 210, then stops at its breakpoint next time round
    CHECK(debugger.breakHits() == 1);
    CHECK(executed[14] == 24);  // run: the last 2 of that frame's 12
    CHECK(executed[15] == 36);  // then whole frames
    CHECK_FALSE(debugger.paused());

    CHECK_FALSE(chip8::parseInputScript("frame 1: break 1000\n", script, error));  // past FFF
    CHECK_FALSE(chip8::parseInputScript("frame 1: step 3 every\n", script, error));
}
