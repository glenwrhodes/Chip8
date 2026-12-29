// Copyright (c) 2026 Tiny Moosh Games Inc.
#include "app/tone.h"

namespace frontend {

void SquareWave::fill(std::int16_t* out, int count, bool on) {
    for (int n = 0; n < count; ++n) {
        if (!on) {
            out[n] = 0;
            continue;
        }
        // position_ counts samples; the phase within one cycle decides the half.
        const long long phase = (position_ * frequency_ * 2 / sampleRate_) % 2;
        out[n] = phase == 0 ? level_ : static_cast<std::int16_t>(-level_);
        ++position_;
    }
}

}  // namespace frontend
