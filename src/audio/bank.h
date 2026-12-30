#pragma once

#include "presets/catalog.h"
#include <cstdint>

namespace oh {

constexpr int zones = 8;
constexpr int samplesPerCycle = 256;
constexpr int loopCycles = 64;
constexpr int frames = samplesPerCycle * loopCycles * 2;

// Frame 32768 repeats the first sample of the loop. That extra sample is
// why the player can always read the neighbour on the right.
struct Bank {
    int16_t pcm[instruments][zones][frames + 1];

    float read(int sound, int zone, float phase) const {
        float position = phase * samplesPerCycle;
        int i = int(position);
        const auto* samples = pcm[sound][zone];
        return (samples[i] + (samples[i + 1] - samples[i]) * (position - i)) * (1.f / 10500);
    }
};

} // namespace oh
