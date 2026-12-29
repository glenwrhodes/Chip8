// Pause, single-step, frame-step and breakpoints, on top of the machine.
// No SDL or I/O: the window, --frames and --check all drive it the same way.
// Copyright (c) 2026 Tiny Moosh Games Inc.
//
// The debugger is driven by ticks, one per 60th of a second (one per saved
// PNG frame). While running, a tick runs the rest of the current 60 Hz frame:
// instructions until `speed` have run since the timers last ticked, then the
// timers tick. While paused, a tick does nothing except the steps asked for.
// Because it counts instructions within the frame, the timers tick at the same
// point whether a frame runs in one go or is split up by pauses and steps.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "core/chip8.h"

namespace chip8 {

class Debugger {
public:
    explicit Debugger(Chip8& machine) : machine_(machine) {}

    // Breakpoints: running (or frame-stepping) pauses just before the
    // instruction at one of these addresses runs.
    void toggleBreakpoint(std::uint16_t address);
    void addBreakpoint(std::uint16_t address);
    void removeBreakpoint(std::uint16_t address);
    bool hasBreakpoint(std::uint16_t address) const;
    const std::vector<std::uint16_t>& breakpoints() const { return breakpoints_; }

    void pause() { paused_ = true; }
    // Carries on running. The instruction at PC runs even if it has a
    // breakpoint, so continuing from a breakpoint doesn't stop straight away.
    void run();
    void togglePause() { paused_ ? run() : pause(); }
    // While paused: the next tick runs one more instruction (asking twice runs two).
    void step() { ++pendingSteps_; }
    // While paused: the next tick runs to the end of the current 60 Hz frame,
    // stopping early at a breakpoint.
    void stepFrame() { pendingFrameStep_ = true; }

    // A new program has started (or the same one again): forget where the run
    // was within the frame and any steps asked for. Breakpoints and pausing stay.
    void restart();

    // One 60th of a second. Returns the first error the machine hits.
    StepResult tick();

    bool paused() const { return paused_; }
    // True when the run paused itself at a breakpoint and is still there.
    bool atBreakpoint() const { return atBreakpoint_; }
    // Instructions run since the timers last ticked (0 at a frame boundary).
    int cycle() const { return cycle_; }
    // Instructions run in total; unchanged by a tick that ran nothing.
    long long executed() const { return executed_; }
    // How many times the run has stopped at a breakpoint.
    int breakHits() const { return breakHits_; }

private:
    StepResult execute();       // one instruction, ticking the timers at the end of a frame
    StepResult runToFrameEnd(bool checkFirst);

    Chip8& machine_;
    std::vector<std::uint16_t> breakpoints_;
    bool paused_ = false;
    bool atBreakpoint_ = false;
    bool resumed_ = false;  // run() was called: don't stop at the first instruction's breakpoint
    int pendingSteps_ = 0;
    bool pendingFrameStep_ = false;
    int cycle_ = 0;
    long long executed_ = 0;
    int breakHits_ = 0;
};

// "break at 35C: V0=00 V1=34 ... VF=00 I=211 SP=2 DT=00 ST=00", for printing when a run stops.
std::string describeBreak(const Chip8& machine);

}  // namespace chip8
