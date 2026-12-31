#pragma once

#include "parameters.h"

namespace oh {

// A dot is a destination. Glide decides how late we leave the previous dot.
// The keyboard, the drawn curves and the oscillators all take this route.
inline float path(const Values& values, int branch, float time) {
    float position = time * stages;
    int segment = std::min(stages - 1, int(position));
    float from = segment ? float(pitch(values[node(segment, branch)])) : 0.f;
    float to = float(pitch(values[node(segment + 1, branch)]));
    if (indexOf(Patch, values[Patch]) == DeepNote) {
        // Point sequence: the unison start (0) followed by the eight stage
        // dots. Carry velocity through every point with Catmull-Rom so the
        // whole rise reads as one continuous glissando, never stopping.
        auto pt = [&](int s) { return s > 0 ? float(pitch(values[node(s, branch)])) : 0.f; };
        float before = segment > 0 ? pt(segment - 1) : 2 * from - to;
        float after = segment < stages - 1 ? pt(segment + 2) : 2 * to - from;
        float t = position - segment;
        float t2 = t * t, t3 = t2 * t;
        return (2 * t3 - 3 * t2 + 1) * from + (t3 - 2 * t2 + t) * .5f * (to - before) +
               (-2 * t3 + 3 * t2) * to + (t3 - t2) * .5f * (after - from);
    }
    float span = .09f + .91f * values[Slide];
    float progress = std::clamp((position - segment - 1 + span) / span, 0.f, 1.f);
    return from + (to - from) * progress * progress * (3 - 2 * progress);
}

inline float advance(float clock, int mode, float growth) {
    if (mode == Wheel) {
        return growth;
    }
    float progress = std::min(1.f, clock);
    if (mode == Cycle) {
        progress = 1 - std::abs(1 - std::fmod(clock, 2.f));
    } else if (mode == Loop) {
        progress = clock - std::floor(clock);
    }
    return progress + (1 - progress) * growth;
}

inline int voiceChord(const Values& values, int stage, int branch, int root, bool minor) {
    // Give the bass the root. Everyone else gets to negotiate.
    if (branch == 0) {
        return root - 12 - (root > 6 ? 12 : 0);
    }
    int choice = 0;
    constexpr int anchors[] = {-12, -7, -3, 0, 3, 7, 10, 13, 16, 19, 22, 26};
    int third = minor ? 3 : 4;
    int goal = anchors[branch];
    // Prefer the usual register but charge for jumps from the previous chord.
    int best = 1000;
    for (int candidate = -12; candidate <= 30; candidate++) {
        int interval = (candidate - root + 36) % 12;
        if (interval != 0 && interval != third && interval != 7) {
            continue;
        }
        int cost = 3 * std::abs(candidate - goal);
        if (stage > 1) {
            cost += 2 * std::abs(candidate - pitch(values[node(stage - 1, branch)]));
        }
        if (cost < best) {
            choice = candidate;
            best = cost;
        }
    }
    return choice;
}

} // namespace oh
