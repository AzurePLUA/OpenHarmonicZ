#pragma once

#include "catalog.h"

namespace oh {

struct Chord {
    int root;
    bool minor;
};

struct Tone {
    int semitones;
    int ticks;
};

// The top line sits one octave above the key. Durations are relative,
// so a dotted rhythm survives a change to the Length knob.
// The README lists the print editions for these themes.
namespace tunes {

// Two adjacent notes at the same pitch get two strikes.
// One long note gets one.
constexpr Tone joy[] = {
    {12, 4}, {11, 3}, {9, 1},  {7, 6},  {5, 2},  {4, 4},  {2, 4},  {0, 6}, {7, 2},  {9, 6},
    {9, 2},  {11, 6}, {11, 2}, {12, 6}, {12, 2}, {12, 2}, {11, 2}, {9, 2}, {7, 2},  {7, 3},
    {5, 1},  {4, 2},  {12, 2}, {12, 2}, {11, 2}, {9, 2},  {7, 2},  {7, 3}, {5, 1},  {4, 2},
    {4, 2},  {4, 2},  {4, 2},  {4, 2},  {4, 1},  {5, 1},  {7, 6},  {5, 1}, {4, 1},  {2, 2},
    {2, 2},  {2, 2},  {2, 1},  {4, 1},  {5, 6},  {4, 1},  {2, 1},  {0, 2}, {12, 4}, {9, 2},
    {7, 3},  {5, 1},  {4, 2},  {5, 2},  {4, 4},  {2, 4},  {0, 8},
};

constexpr Tone silentNight[] = {
    {7, 3},  {9, 1},  {7, 2},  {4, 6},  {7, 3},  {9, 1},  {7, 2},  {4, 6},  {14, 4}, {14, 2},
    {11, 6}, {12, 4}, {12, 2}, {7, 6},  {9, 4},  {9, 2},  {12, 3}, {11, 1}, {9, 2},  {7, 3},
    {9, 1},  {7, 2},  {4, 6},  {9, 4},  {9, 2},  {12, 3}, {11, 1}, {9, 2},  {7, 3},  {9, 1},
    {7, 2},  {4, 6},  {14, 4}, {14, 2}, {17, 3}, {14, 1}, {11, 2}, {12, 6}, {16, 6}, {12, 2},
    {7, 2},  {4, 2},  {7, 3},  {5, 1},  {2, 2},  {0, 12},
};

constexpr Tone kings[] = {
    {7, 2},  {5, 1}, {3, 2}, {0, 1}, {2, 1}, {3, 1}, {2, 1}, {0, 3}, {7, 2}, {5, 1}, {3, 2},
    {0, 1},  {2, 1}, {3, 1}, {2, 1}, {0, 3}, {3, 2}, {3, 1}, {5, 2}, {5, 1}, {7, 2}, {7, 1},
    {10, 1}, {8, 1}, {7, 1}, {5, 1}, {7, 1}, {5, 1}, {3, 2}, {2, 1}, {0, 6},
};

constexpr Tone wenceslas[] = {
    {0, 1},  {0, 1},  {0, 1},  {2, 1},  {0, 1}, {0, 1}, {-5, 2}, {-3, 1}, {-5, 1}, {-3, 1}, {-1, 1},
    {0, 2},  {0, 2},  {0, 1},  {0, 1},  {0, 1}, {2, 1}, {0, 1},  {0, 1},  {-5, 2}, {-3, 1}, {-5, 1},
    {-3, 1}, {-1, 1}, {0, 2},  {0, 2},  {7, 1}, {5, 1}, {4, 1},  {2, 1},  {4, 1},  {2, 1},  {0, 2},
    {-3, 1}, {-5, 1}, {-3, 1}, {-1, 1}, {0, 2}, {0, 2}, {-5, 1}, {-5, 1}, {-3, 1}, {-1, 1}, {0, 1},
    {0, 1},  {2, 2},  {7, 1},  {5, 1},  {4, 1}, {2, 1}, {0, 1},  {5, 1},  {0, 2},
};

constexpr Tone elise[] = {
    {7, 1},  {6, 1},  {7, 1}, {6, 1}, {7, 1},  {2, 1},  {5, 1}, {3, 1}, {0, 3},
    {-9, 1}, {-5, 1}, {0, 1}, {2, 3}, {-5, 1}, {-1, 1}, {2, 1}, {3, 3}, {-5, 1},
    {7, 1},  {6, 1},  {7, 1}, {6, 1}, {7, 1},  {2, 1},  {5, 1}, {3, 1}, {0, 3},
    {-9, 1}, {-5, 1}, {0, 1}, {2, 3}, {-5, 1}, {3, 1},  {2, 1}, {0, 4},
};

constexpr Tone ode[] = {
    {4, 2}, {4, 2}, {5, 2}, {7, 2}, {7, 2}, {5, 2}, {4, 2}, {2, 2}, {0, 2}, {0, 2},
    {2, 2}, {4, 2}, {4, 3}, {2, 1}, {2, 4}, {4, 2}, {4, 2}, {5, 2}, {7, 2}, {7, 2},
    {5, 2}, {4, 2}, {2, 2}, {0, 2}, {0, 2}, {2, 2}, {4, 2}, {2, 3}, {0, 1}, {0, 4},
};

constexpr Tone entertainer[] = {
    {2, 1},  {3, 1},  {4, 1},  {12, 2}, {4, 1},  {12, 2}, {4, 1},  {12, 6}, {12, 1},
    {14, 1}, {15, 1}, {16, 1}, {12, 1}, {14, 1}, {16, 2}, {11, 1}, {14, 2}, {12, 7},
    {2, 1},  {3, 1},  {4, 1},  {12, 2}, {4, 1},  {12, 2}, {4, 1},  {12, 6}, {9, 1},
    {7, 1},  {6, 1},  {9, 1},  {12, 1}, {16, 2}, {14, 1}, {12, 1}, {9, 1},  {14, 6},
};

constexpr Tone twinkle[] = {
    {0, 1}, {0, 1}, {7, 1}, {7, 1}, {9, 1}, {9, 1}, {7, 2}, {5, 1}, {5, 1}, {4, 1}, {4, 1},
    {2, 1}, {2, 1}, {0, 2}, {7, 1}, {7, 1}, {5, 1}, {5, 1}, {4, 1}, {4, 1}, {2, 2}, {7, 1},
    {7, 1}, {5, 1}, {5, 1}, {4, 1}, {4, 1}, {2, 2}, {0, 1}, {0, 1}, {7, 1}, {7, 1}, {9, 1},
    {9, 1}, {7, 2}, {5, 1}, {5, 1}, {4, 1}, {4, 1}, {2, 1}, {2, 1}, {0, 2},
};

} // namespace tunes

struct Song {
    const Tone* notes;
    int count;
    int ticks;
    Sound sound;
    int beats;
    Chord backing[8];

    int at(float position) const {
        float tick = position * ticks;
        for (int i = 0; i < count - 1; ++i) {
            tick -= notes[i].ticks;
            if (tick < 0) {
                return i;
            }
        }
        return count - 1;
    }
};

template <size_t N>
constexpr Song arrange(const Tone (&melody)[N], Sound sound, int beats, const Chord (&chords)[8]) {
    Song song{melody, int(N), 0, sound, beats, {}};
    for (auto tone : melody) {
        song.ticks += tone.ticks;
    }
    for (int i = 0; i < 8; ++i) {
        song.backing[i] = chords[i];
    }
    return song;
}

inline const Song* songFor(int scene) {
    constexpr Chord tonic{0, false}, fourth{5, false}, fifth{7, false}, relativeMinor{9, true};
    constexpr Chord minor{0, true}, dominant{7, false}, flatThird{3, false}, flatSixth{8, false};
    static constexpr Song songs[scenes] = {
        {}, // Cathedral Bloom
        arrange(tunes::joy, Celesta, 32, {tonic, tonic, fourth, tonic, tonic, tonic, fifth, tonic}),
        arrange(tunes::silentNight, Harp, 48,
                {tonic, fifth, tonic, fourth, tonic, fourth, fifth, tonic}),
        {}, // Solar Fanfare
        arrange(tunes::kings, Nylon, 24,
                {minor, minor, minor, minor, flatThird, flatSixth, dominant, minor}),
        arrange(tunes::wenceslas, Vibes, 32, {tonic, tonic, tonic, tonic, tonic, tonic, fifth, tonic}),
        {}, // Glass Orchard
        arrange(tunes::elise, Tines, 16,
                {minor, minor, dominant, minor, minor, minor, dominant, minor}),
        arrange(tunes::ode, Square, 16, {tonic, fifth, tonic, fifth, tonic, fifth, tonic, tonic}),
        {}, // Event Horizon
        arrange(tunes::entertainer, Felt, 16,
                {tonic, tonic, tonic, fifth, tonic, tonic, relativeMinor, fifth}),
        arrange(tunes::twinkle, Silk, 24, {tonic, fourth, tonic, fifth, tonic, fifth, tonic, tonic}),
        {}, // Slow Aurora
    };
    return isSong(scene) ? &songs[scene] : nullptr;
}

} // namespace oh
