// The beep: a square wave while the CHIP-8 sound timer is above zero.
// Copyright (c) 2026 Tiny Moosh Games Inc.
#pragma once

#include <cstdint>

namespace frontend {

constexpr int kBeepFrequency = 440;      // Hz
constexpr std::int16_t kBeepLevel = 3000;  // out of 32767: a gentle beep

class SquareWave {
public:
    SquareWave(int sampleRate, int frequency = kBeepFrequency, std::int16_t level = kBeepLevel)
        : sampleRate_(sampleRate), frequency_(frequency), level_(level) {}

    // Writes `count` mono samples: the wave if `on`, silence otherwise.
    // The wave carries on from where the last call stopped, so there is no
    // click between audio buffers.
    void fill(std::int16_t* out, int count, bool on);

private:
    int sampleRate_;
    int frequency_;
    std::int16_t level_;
    long long position_ = 0;  // samples of wave written so far
};

}  // namespace frontend
