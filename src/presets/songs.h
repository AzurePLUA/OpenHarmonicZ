#pragma once

#include "catalog.h"
#include <algorithm>
#include <array>

namespace oh {

struct Chord {
    int root;
    bool minor;
};

struct SongChord {
    Chord harmony;
    int top;
    int ticks;
};

// Each entry is a whole chord. The highest pitch picks its inversion.
// Chord names are relative to C. Press another key and everything moves.
namespace tunes {

constexpr Chord C{0, false}, D{2, false}, Eb{3, false}, F{5, false}, G{7, false};
constexpr Chord Ab{8, false}, Bb{10, false};
constexpr Chord Cm{0, true}, Dm{2, true}, Fm{5, true}, Am{9, true};

constexpr SongChord joy[] = {
    {C, 24, 4}, {G, 23, 3},  {Am, 21, 1}, {C, 19, 6},  {F, 17, 2}, {C, 16, 4}, {G, 14, 4}, {C, 12, 6},
    {C, 19, 2},

    {F, 21, 6}, {Dm, 21, 2}, {G, 23, 6},  {G, 23, 2},  {C, 24, 6},

    {C, 24, 2}, {C, 24, 2},  {G, 23, 2},  {Am, 21, 2}, {C, 19, 2}, {C, 19, 3}, {F, 17, 1}, {C, 16, 2},
    {C, 24, 2},

    {C, 24, 2}, {G, 23, 2},  {Am, 21, 2}, {C, 19, 2},  {C, 19, 3}, {F, 17, 1}, {C, 16, 2},

    {C, 16, 2}, {Am, 16, 2}, {C, 16, 2},  {Am, 16, 2}, {C, 16, 1}, {F, 17, 1}, {C, 19, 6}, {Dm, 17, 1},
    {C, 16, 1},

    {G, 14, 2}, {Dm, 14, 2}, {G, 14, 2},  {G, 14, 1},  {C, 16, 1}, {F, 17, 6}, {C, 16, 1}, {G, 14, 1},

    {C, 12, 2}, {C, 24, 4},  {F, 21, 2},  {C, 19, 3},  {F, 17, 1}, {C, 16, 2}, {F, 17, 2}, {C, 16, 4},
    {G, 14, 4}, {C, 12, 8},
};

constexpr SongChord silentNight[] = {
    {C, 19, 3}, {F, 21, 1}, {C, 19, 2},  {C, 16, 6}, {C, 19, 3}, {F, 21, 1}, {C, 19, 2},  {C, 16, 6},

    {G, 26, 4}, {G, 26, 2}, {G, 23, 6},  {C, 24, 4}, {C, 24, 2}, {C, 19, 6},

    {F, 21, 4}, {F, 21, 2}, {F, 24, 3},  {G, 23, 1}, {F, 21, 2}, {C, 19, 3}, {Am, 21, 1}, {C, 19, 2},
    {C, 16, 6},

    {F, 21, 4}, {F, 21, 2}, {F, 24, 3},  {G, 23, 1}, {F, 21, 2}, {C, 19, 3}, {Am, 21, 1}, {C, 19, 2},
    {C, 16, 6},

    {G, 26, 4}, {G, 26, 2}, {Dm, 29, 3}, {G, 26, 1}, {G, 23, 2}, {C, 24, 6}, {C, 28, 6},

    {C, 24, 2}, {C, 19, 2}, {C, 16, 2},  {C, 19, 3}, {F, 17, 1}, {G, 14, 2}, {C, 12, 12},
};

constexpr SongChord kings[] = {
    {Cm, 19, 2}, {Fm, 17, 1}, {Cm, 15, 2}, {Cm, 12, 1}, {G, 14, 1},  {Cm, 15, 1},
    {G, 14, 1},  {Cm, 12, 3},

    {Cm, 19, 2}, {Fm, 17, 1}, {Cm, 15, 2}, {Cm, 12, 1}, {G, 14, 1},  {Cm, 15, 1},
    {G, 14, 1},  {Cm, 12, 3},

    {Eb, 15, 2}, {Eb, 15, 1}, {Bb, 17, 2}, {Bb, 17, 1}, {Cm, 19, 2}, {Cm, 19, 1},
    {Eb, 22, 1}, {Ab, 20, 1}, {Cm, 19, 1},

    {Fm, 17, 1}, {Cm, 19, 1}, {Fm, 17, 1}, {Cm, 15, 2}, {G, 14, 1},  {Cm, 12, 6},
};

constexpr SongChord wenceslas[] = {
    {C, 12, 1}, {F, 12, 1}, {C, 12, 1}, {G, 14, 1}, {C, 12, 1},  {F, 12, 1},  {C, 7, 2},

    {F, 9, 1},  {C, 7, 1},  {Dm, 9, 1}, {G, 11, 1}, {C, 12, 2},  {C, 12, 2},

    {C, 12, 1}, {F, 12, 1}, {C, 12, 1}, {G, 14, 1}, {C, 12, 1},  {F, 12, 1},  {C, 7, 2},

    {F, 9, 1},  {C, 7, 1},  {Dm, 9, 1}, {G, 11, 1}, {C, 12, 2},  {C, 12, 2},

    {C, 19, 1}, {F, 17, 1}, {C, 16, 1}, {G, 14, 1}, {Am, 16, 1}, {G, 14, 1},  {C, 12, 2},

    {F, 9, 1},  {C, 7, 1},  {Dm, 9, 1}, {G, 11, 1}, {C, 12, 2},  {C, 12, 2},

    {C, 7, 1},  {G, 7, 1},  {Dm, 9, 1}, {G, 11, 1}, {C, 12, 1},  {Am, 12, 1}, {G, 14, 2},

    {C, 19, 1}, {F, 17, 1}, {C, 16, 1}, {G, 14, 1}, {C, 12, 1},  {F, 17, 1},  {C, 12, 2},
};

constexpr SongChord elise[] = {
    {Cm, 19, 1}, {D, 18, 1},  {Cm, 19, 1}, {D, 18, 1},  {Cm, 19, 1},
    {G, 14, 1},  {Fm, 17, 1}, {Cm, 15, 1},

    {Cm, 12, 3}, {Cm, 3, 1},  {Cm, 7, 1},  {Cm, 12, 1}, {G, 14, 3},
    {G, 7, 1},   {G, 11, 1},  {G, 14, 1},  {Cm, 15, 3}, {Cm, 7, 1},

    {Cm, 19, 1}, {D, 18, 1},  {Cm, 19, 1}, {D, 18, 1},  {Cm, 19, 1},
    {G, 14, 1},  {Fm, 17, 1}, {Cm, 15, 1},

    {Cm, 12, 3}, {Cm, 3, 1},  {Cm, 7, 1},  {Cm, 12, 1}, {G, 14, 3},
    {G, 7, 1},   {Cm, 15, 1}, {G, 14, 1},  {Cm, 12, 4},
};

constexpr SongChord ode[] = {
    {C, 16, 2}, {C, 16, 2},  {F, 17, 2}, {C, 19, 2}, {G, 19, 2}, {F, 17, 2}, {C, 16, 2}, {G, 14, 2},

    {C, 12, 2}, {Am, 12, 2}, {G, 14, 2}, {C, 16, 2}, {C, 16, 3}, {G, 14, 1}, {G, 14, 4},

    {C, 16, 2}, {C, 16, 2},  {F, 17, 2}, {C, 19, 2}, {G, 19, 2}, {F, 17, 2}, {C, 16, 2}, {G, 14, 2},

    {C, 12, 2}, {Am, 12, 2}, {G, 14, 2}, {C, 16, 2}, {G, 14, 3}, {C, 12, 1}, {C, 12, 4},
};

constexpr SongChord entertainer[] = {
    {G, 14, 1}, {Cm, 15, 1}, {C, 16, 1},  {C, 24, 2}, {C, 16, 1}, {C, 24, 2}, {C, 16, 1}, {C, 24, 6},

    {C, 24, 1}, {G, 26, 1},  {Cm, 27, 1}, {C, 28, 1}, {C, 24, 1}, {G, 26, 1}, {C, 28, 2}, {G, 23, 1},
    {G, 26, 2}, {C, 24, 7},

    {G, 14, 1}, {Cm, 15, 1}, {C, 16, 1},  {C, 24, 2}, {C, 16, 1}, {C, 24, 2}, {C, 16, 1}, {C, 24, 6},

    {F, 21, 1}, {C, 19, 1},  {D, 18, 1},  {D, 21, 1}, {F, 24, 1}, {C, 28, 2}, {G, 26, 1}, {C, 24, 1},
    {D, 21, 1}, {G, 26, 6},
};

constexpr SongChord twinkle[] = {
    {C, 12, 1}, {C, 12, 1}, {C, 19, 1}, {C, 19, 1}, {F, 21, 1}, {F, 21, 1}, {C, 19, 2},

    {F, 17, 1}, {F, 17, 1}, {C, 16, 1}, {C, 16, 1}, {G, 14, 1}, {G, 14, 1}, {C, 12, 2},

    {G, 19, 1}, {G, 19, 1}, {F, 17, 1}, {F, 17, 1}, {C, 16, 1}, {C, 16, 1}, {G, 14, 2},

    {G, 19, 1}, {G, 19, 1}, {F, 17, 1}, {F, 17, 1}, {C, 16, 1}, {C, 16, 1}, {G, 14, 2},

    {C, 12, 1}, {C, 12, 1}, {C, 19, 1}, {C, 19, 1}, {F, 21, 1}, {F, 21, 1}, {C, 19, 2},

    {F, 17, 1}, {F, 17, 1}, {C, 16, 1}, {C, 16, 1}, {G, 14, 1}, {G, 14, 1}, {C, 12, 2},
};

} // namespace tunes

constexpr int maxChords = 57; // This many columns fit in the saved song layout.

struct Song {
    const SongChord* chords;
    int count;
    Sound sound;
    int beats;
    std::array<float, maxChords + 1> boundaries;

    // Stage numbers start at one, just like the dots in a regular tree.
    int stageAt(float position) const {
        auto start = boundaries.begin();
        return int(std::upper_bound(start + 1, start + count, position) - start);
    }

    float center(int stage) const {
        return (boundaries[stage - 1] + boundaries[stage]) * .5f;
    }
};

template <size_t N> constexpr Song arrange(const SongChord (&chords)[N], Sound sound, int beats) {
    static_assert(N <= maxChords);
    Song song{chords, int(N), sound, beats, {}};
    int ticks = 0;
    for (int i = 0; i < int(N); ++i) {
        ticks += chords[i].ticks;
        song.boundaries[i + 1] = float(ticks);
    }
    for (float& boundary : song.boundaries) {
        boundary /= ticks;
    }
    return song;
}

inline const Song* songFor(int scene) {
    static constexpr Song songs[scenes] = {
        {}, // Cathedral Bloom
        arrange(tunes::joy, Celesta, 32),
        arrange(tunes::silentNight, Harp, 48),
        {}, // Solar Fanfare
        arrange(tunes::kings, Nylon, 24),
        arrange(tunes::wenceslas, Vibes, 32),
        {}, // Glass Orchard
        arrange(tunes::elise, Tines, 16),
        arrange(tunes::ode, Square, 16),
        {}, // Event Horizon
        arrange(tunes::entertainer, Felt, 16),
        arrange(tunes::twinkle, Silk, 24),
        {}, // Slow Aurora
    };
    return isSong(scene) ? &songs[scene] : nullptr;
}

} // namespace oh
