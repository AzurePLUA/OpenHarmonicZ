#pragma once

#include "tree.h"

namespace oh {

// Double the bass and the inner parts. Four voices share the top.
// These are only the starting dots. The synth never sees the score.
inline int songPitch(const SongChord& chord, int branch) {
    int root = chord.harmony.root;
    int third = chord.harmony.minor ? 3 : 4;
    int top = chord.top;
    int bass = root - 12 - (root > 6 ? 12 : 0);
    int inversion = (top - root + 12) % 12;
    int low, high;
    if (inversion == 0) {
        low = top - 12 + third;
        high = top - 5;
    } else if (inversion == third) {
        high = top - third;
        low = high - 5;
    } else {
        low = top - 7;
        high = low + third;
    }
    int parts[] = {bass, top - 12, low, high, top, top};
    return parts[branch / 2];
}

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

    if (auto song = songFor(scene)) {
        return songPitch(song->chords[stage - 1], branch);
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
    static constexpr float settings[][Clock] = {
        {0, .75f, .48f, .79f, .41f, .88f, .51f, .24f, .52f, .70f},
        {0, .25f, .33f, .87f, .32f, .78f, .32f, .08f, .33f, .65f},
        {0, .50f, .77f, .28f, .19f, .96f, .68f, .35f, .72f, .70f},
        {0, .75f, .91f, .73f, .69f, .82f, .63f, .41f, .56f, .63f},
        {0, .75f, .98f, .42f, .47f, .94f, .70f, .52f, .77f, .68f},
    };

    constexpr Sound sceneSounds[] = {Atlas, Golden, Prism, Velvet, Vesper};
    Values values{};
    if (auto song = songFor(scene)) {
        constexpr float songSettings[] = {0, 0, .12f, .62f, .15f, .68f, .27f, .045f, .26f, .69f};
        std::copy_n(songSettings, Clock, values.begin());
        auto length = std::find(std::begin(beats), std::end(beats), song->beats);
        values[Length] = float(length - beats) / step(Length);
        values[Instrument] = song->sound / float(instruments - 1);
        values[Blend] = .96f;
    } else {
        int original = scene / 3;
        std::copy_n(settings[original], Clock, values.begin());
        values[Clock] = scene == SlowAurora ? .5f : 0;
        values[Instrument] = sceneSounds[original] / float(instruments - 1);
        values[Blend] = .7f;
    }
    values[Bend] = .5f;
    values[Patch] = scene / float(scenes - 1);

    // Build left to right. Each chord can see where the previous one landed.
    auto song = songFor(scene);
    int columns = song ? song->count : stages;
    for (int stage = 1; stage <= columns; stage++) {
        for (int branch = 0; branch < branches; branch++) {
            int note = destination(values, scene, stage, branch);
            values[node(stage, branch)] = normPitch(note);
        }
    }
    return values;
}

} // namespace oh
