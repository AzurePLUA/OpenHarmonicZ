#pragma once

#include "presets/catalog.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cwchar>
#include <cstdint>
#include <iterator>

namespace oh {

constexpr int branches = 12, stages = 8, voices = 8;

// Parameter numbers live in DAW projects. Even a tidy alphabetical sort here
// would turn somebody's volume automation into an exciting new problem.
enum Param {
    Growth,
    Length,
    Slide,
    Radiance,
    Drift,
    Width,
    Space,
    Attack,
    Release,
    Level,
    Clock,
    Bend,
    Pedal,
    Patch,
    Playing,
    Instrument,
    Blend,
    Nodes,
    Count = Nodes + branches * stages
};

static_assert(Growth == 0 && Instrument == 15 && Blend == 16 && Nodes == 17 && Count == 113);

// The first column is unison. Only the eight destinations take up storage.
constexpr int node(int stage, int branch) {
    return Nodes + (stage - 1) * branches + branch;
}

using Values = std::array<float, Count>;
using Params = std::array<std::atomic<float>, Count>;
constexpr const wchar_t* labels[] = {
    L"Growth",  L"Length", L"Glide",     L"Radiance",   L"Drift",     L"Width",
    L"Space",   L"Attack", L"Release",   L"Output",     L"Clock",     L"Pitch bend",
    L"Sustain", L"Scene",  L"Play mode", L"Instrument", L"Sample mix"};

// Old projects saved Cycle at .5. With three steps that rounds to slot 2.
enum ClockMode { Once, Loop, Cycle, Wheel };

constexpr const wchar_t* modes[] = {L"Once", L"Loop", L"Cycle", L"Wheel"};

constexpr int beats[] = {2, 4, 8, 12, 16, 24, 32, 48, 64};

inline int step(int id) {
    switch (id) {
        case Instrument:
            return instruments - 1;
        case Length:
            return int(std::size(beats)) - 1;
        case Clock:
            return int(std::size(modes)) - 1;
        case Patch:
            return scenes - 1;
        case Pedal:
        case Playing:
            return 1;
        default:
            return id >= Nodes ? 60 : 0;
    }
}

static_assert(std::size(labels) == Nodes && std::size(titles) == scenes);

inline int indexOf(int id, float value) {
    return int(value * step(id) + .5f);
}

inline float normPitch(int semitones) {
    return (semitones + 24) / 60.f;
}

inline int pitch(float value) {
    return int(value * 60 + .5f) - 24;
}

inline int duration(float value) {
    return beats[indexOf(Length, value)];
}

inline float attack(float value) {
    return .008f + value * value * 3.f;
}

inline float release(float value) {
    return .06f + value * value * 8.f;
}

inline float db(float value) {
    return 36 * value - 30;
}

inline void format(int id, float value, wchar_t* text, size_t capacity = 128) {
    if (id >= Nodes) {
        swprintf_s(text, capacity, L"%+d st", pitch(value));
    } else if (id == Length) {
        swprintf_s(text, capacity, L"%d beats", duration(value));
    } else if (id == Clock) {
        wcscpy_s(text, capacity, modes[indexOf(id, value)]);
    } else if (id == Instrument) {
        wcscpy_s(text, capacity, sounds[indexOf(id, value)]);
    } else if (id == Playing) {
        wcscpy_s(text, capacity, value > .5f ? L"Poly" : L"Legato");
    } else if (id == Patch) {
        wcscpy_s(text, capacity, titles[indexOf(id, value)]);
    } else if (id == Bend) {
        swprintf_s(text, capacity, L"%+.2f st", value * 4 - 2);
    } else if (id == Attack || id == Release) {
        swprintf_s(text, capacity, L"%.2f s", id == Attack ? attack(value) : release(value));
    } else if (id == Level) {
        swprintf_s(text, capacity, L"%+.1f dB", db(value));
    } else {
        swprintf_s(text, capacity, L"%d%%", int(100 * value + .5f));
    }
}

// The audio thread publishes the newest note here. The audition button
// sends preview back in the other direction.
struct Display {
    std::atomic<float> position{-1}, peak{0}, tempo{120};
    std::atomic<int> root{-1}, active{0};
    std::atomic<bool> preview{false};

    void clearMeters() {
        active = 0;
        position = -1;
        root = -1;
        peak = 0;
    }
};

} // namespace oh
