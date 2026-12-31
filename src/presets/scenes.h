#pragma once

#include "tree.h"

namespace oh {

struct Chord {
    int root;
    bool minor;
};

inline int destination(const Values& values, int scene, int stage, int branch) {
    // Roots are semitones relative to the key you pressed.
    static constexpr Chord bloom[] = {{0, true},   {5, true}, {8, false}, {3, false},
                                      {-2, false}, {5, true}, {7, false}, {0, true}};
    static constexpr Chord fanfare[] = {{0, false}, {7, false}, {9, true},  {5, false},
                                        {2, true},  {9, true},  {7, false}, {0, false}};
    static constexpr Chord aurora[] = {{0, true}, {-3, false}, {2, true},  {5, false},
                                       {0, true}, {7, true},   {5, false}, {0, true}};

    // Each row is one stage. Each column follows one voice.
    static constexpr int tree[stages][branches] = {
        {-12, -12, -12, -5, -5, 0, 0, 4, 4, 7, 7, 7},   // Stage 1
        {-12, -12, -12, -5, -5, 0, 0, 4, 4, 7, 7, 7},   // Stage 2
        {-17, -17, -12, -5, -5, 0, 0, 3, 3, 7, 7, 7},   // Stage 3
        {-17, -12, -12, -5, 0, 0, 0, 3, 7, 7, 10, 10},  // Stage 4
        {-19, -12, -12, -5, 0, 0, 0, 3, 7, 10, 14, 17}, // Stage 5
        {-19, -12, -12, -5, 0, 0, 3, 7, 7, 12, 15, 19}, // Stage 6
        {-19, -12, -5, -5, 0, 0, 3, 7, 10, 14, 19, 22}, // Stage 7
        {-24, -12, -5, 0, 0, 2, 3, 7, 12, 14, 19, 24},  // Stage 8
    };

    // The THX-style Deep Note. A cluster wanders above the key, then every
    // voice is handed a final pitch and goes scooting off: bass sinks, tenors
    // rise, and the last chord stacks roots and fifths with the third alone
    // on top. Dots accelerate toward each landing, like the original ramps.
    static constexpr int deepNote[stages][branches] = {
        {5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16},      // Stage 1: the cluster forms
        {3, 8, 5, 12, 7, 15, 9, 4, 17, 11, 6, 13},        // Stage 2: random wander
        {1, 7, 4, 11, 7, 14, 9, 4, 16, 11, 6, 13},        // Stage 3: pitches assigned
        {-2, 5, 2, 10, 6, 12, 9, 5, 15, 12, 7, 15},       // Stage 4: the scoot begins
        {-6, 1, -1, 8, 5, 10, 8, 5, 14, 13, 9, 17},       // Stage 5: rising and falling
        {-11, -2, -4, 6, 3, 7, 8, 6, 13, 15, 12, 20},     // Stage 6: one voice at a time
        {-17, -7, -8, 3, 2, 4, 7, 6, 12, 16, 16, 23},     // Stage 7: the chord tightens
        {-24, -12, -12, 0, 0, 0, 7, 7, 12, 19, 24, 28},   // Stage 8: the big chord
    };

    if (scene == DeepNote) {
        return deepNote[stage - 1][branch];
    }
    if (scene == GlassOrchard || scene == EventHorizon) {
        int note = tree[stage - 1][branch];
        int pitchClass = (note + 24) % 12;
        if (scene == GlassOrchard) {
            if (pitchClass == 3 || pitchClass == 4) {
                note -= pitchClass - 2;
            }
            if (branch >= 8 && stage >= 4) {
                note += 12;
            }
            return note;
        }
        // The whole tree folds back into one note here.
        if (stage == 5) {
            return 0;
        }
        return -note + (pitchClass == 4 ? 1 : 0);
    }

    const Chord* progression = bloom;
    if (scene == SolarFanfare) {
        progression = fanfare;
    }
    if (scene == SlowAurora) {
        progression = aurora;
    }
    const auto chord = progression[stage - 1];
    return voiceChord(values, stage, branch, chord.root, chord.minor);
}

inline Values preset(int scene) {
    // Values follow the row of knobs, from Growth through Output.
    static constexpr float settings[scenes][Clock] = {
        {0, .75f, .48f, .79f, .41f, .88f, .51f, .24f, .52f, .70f},
        {0, .25f, .33f, .87f, .32f, .78f, .32f, .08f, .33f, .65f},
        {0, .50f, .77f, .28f, .19f, .96f, .68f, .35f, .72f, .70f},
        {0, .75f, .91f, .73f, .69f, .82f, .63f, .41f, .56f, .63f},
        // Deep Note: a long swell, a continuous glide and a shimmering chord.
        {0, .625f, .90f, .78f, .34f, .52f, .38f, .70f, .50f, .68f},
        {0, .75f, .98f, .42f, .47f, .94f, .70f, .52f, .77f, .68f},
    };

    constexpr Sound sceneSounds[] = {Atlas, Golden, Prism, Velvet, Golden, Vesper};
    Values values{};
    std::copy_n(settings[scene], Clock, values.begin());
    values[Clock] = scene == SlowAurora ? float(Cycle) / step(Clock) : 0;
    values[Instrument] = sceneSounds[scene] / float(instruments - 1);
    values[Blend] = .7f;
    values[Bend] = .5f;
    values[Patch] = scene / float(scenes - 1);

    // Build left to right. Each chord can see where the previous one landed.
    for (int stage = 1; stage <= stages; stage++) {
        for (int branch = 0; branch < branches; branch++) {
            int note = destination(values, scene, stage, branch);
            values[node(stage, branch)] = normPitch(note);
        }
    }
    return values;
}

// Projects saved with five scenes stored the scene knob on a k/4 grid. The
// Deep Note moves the grid to k/5, so only the three old midpoints shift.
// The endpoints already agree: 0 is Cathedral Bloom and 1 is still the last
// scene, because the new one was inserted before Slow Aurora on purpose.
inline float migratePatch(float value) {
    if (std::abs(value - .25f) < 1e-4f) {
        return 1.f / float(scenes - 1);
    }
    if (std::abs(value - .5f) < 1e-4f) {
        return 2.f / float(scenes - 1);
    }
    if (std::abs(value - .75f) < 1e-4f) {
        return 3.f / float(scenes - 1);
    }
    return value;
}

} // namespace oh
