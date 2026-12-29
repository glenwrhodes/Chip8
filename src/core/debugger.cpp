// Copyright (c) 2026 Tiny Moosh Games Inc.
#include "core/debugger.h"

#include <algorithm>
#include <cstdio>

namespace chip8 {

void Debugger::toggleBreakpoint(std::uint16_t address) {
    address &= 0xFFF;
    const auto it = std::find(breakpoints_.begin(), breakpoints_.end(), address);
    if (it != breakpoints_.end()) {
        breakpoints_.erase(it);
    } else {
        breakpoints_.push_back(address);
    }
}

void Debugger::addBreakpoint(std::uint16_t address) {
    if (!hasBreakpoint(address)) breakpoints_.push_back(static_cast<std::uint16_t>(address & 0xFFF));
}

void Debugger::removeBreakpoint(std::uint16_t address) {
    if (hasBreakpoint(address)) toggleBreakpoint(address);
}

bool Debugger::hasBreakpoint(std::uint16_t address) const {
    return std::find(breakpoints_.begin(), breakpoints_.end(), address & 0xFFF) != breakpoints_.end();
}

void Debugger::restart() {
    cycle_ = 0;
    atBreakpoint_ = false;
    resumed_ = false;
    pendingSteps_ = 0;
    pendingFrameStep_ = false;
}

void Debugger::run() {
    if (paused_) resumed_ = true;
    paused_ = false;
}

StepResult Debugger::execute() {
    const StepResult result = machine_.step();
    if (result != StepResult::Ok) return result;
    ++executed_;
    ++cycle_;
    atBreakpoint_ = false;
    // As Chip8::runFrame: the timers tick after a frame's instructions, or
    // straight after a sprite draw when the display-wait quirk is on.
    const bool drewAndWaits = machine_.quirks.displayWait && (machine_.lastOpcode & 0xF000) == 0xD000;
    if (cycle_ >= machine_.instructionsPerFrame || drewAndWaits) {
        machine_.tickTimers();
        cycle_ = 0;
    }
    return StepResult::Ok;
}

StepResult Debugger::runToFrameEnd(bool checkFirst) {
    bool first = true;  // speed is at least 1, so a frame always has an instruction
    do {
        if ((checkFirst || !first) && hasBreakpoint(machine_.pc)) {
            paused_ = true;
            atBreakpoint_ = true;
            ++breakHits_;
            return StepResult::Ok;
        }
        first = false;
        const StepResult result = execute();
        if (result != StepResult::Ok) return result;
    } while (cycle_ != 0);
    return StepResult::Ok;
}

StepResult Debugger::tick() {
    if (!paused_) {
        const bool checkFirst = !resumed_;
        resumed_ = false;
        return runToFrameEnd(checkFirst);
    }
    for (; pendingSteps_ > 0; --pendingSteps_) {
        const StepResult result = execute();
        if (result != StepResult::Ok) {
            pendingSteps_ = 0;
            return result;
        }
    }
    if (pendingFrameStep_) {
        pendingFrameStep_ = false;
        return runToFrameEnd(false);  // the instruction at PC runs even if it has a breakpoint
    }
    return StepResult::Ok;
}

std::string describeBreak(const Chip8& m) {
    char text[32];
    std::snprintf(text, sizeof text, "break at %03X:", m.pc);
    std::string out = text;
    for (int r = 0; r < 16; ++r) {
        std::snprintf(text, sizeof text, " V%X=%02X", r, m.v[r]);
        out += text;
    }
    std::snprintf(text, sizeof text, " I=%03X SP=%d DT=%02X ST=%02X", m.i, m.sp, m.delayTimer, m.soundTimer);
    return out + text;
}

}  // namespace chip8
