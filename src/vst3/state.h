#pragma once

#include "presets/scenes.h"

namespace oh {

constexpr uint32_t treeTag = 0x314D484F;
constexpr uint32_t songTag = 0x324D484F;
constexpr int treeBytes = sizeof(uint32_t) + TreeCount * sizeof(float);

struct State {
    uint32_t tag = treeTag;
    Values values{};
};

static_assert(treeBytes == 456 && sizeof(State) == 2808);

// In 0.3 each of the eight backing chords covered an equal slice of time.
// Keep a user's edits as offsets from those original pitches. Apply each
// offset to the new chords whose centers fall inside that slice.
inline void migrateSong(Values& values, int scene, const Song& song) {
    using namespace tunes;
    constexpr Chord backing[SlowAurora + 1][stages] = {
        {}, // Cathedral Bloom
        {C, C, F, C, C, C, G, C},
        {C, G, C, F, C, F, G, C},
        {}, // Solar Fanfare
        {Cm, Cm, Cm, Cm, Eb, Ab, G, Cm},
        {C, C, C, C, C, C, G, C},
        {}, // Glass Orchard
        {Cm, Cm, G, Cm, Cm, Cm, G, Cm},
        {C, G, C, G, C, G, C, C},
        {}, // Event Horizon
        {C, C, C, G, C, C, Am, G},
        {C, F, C, G, C, G, C, C},
        {}, // Slow Aurora
    };
    Values previous = values;
    for (int i = 1; i <= song.count; ++i) {
        int slice = int(song.center(i) * stages);
        auto chord = backing[scene][slice];
        int root = chord.root > 6 ? chord.root - 12 : chord.root;
        int original[] = {root - 12, root - 5, root, root + (chord.minor ? 3 : 4)};
        for (int branch = 0; branch < branches; ++branch) {
            int delta = pitch(previous[node(slice + 1, branch)]) - original[branch / 3];
            int note = songPitch(song.chords[i - 1], branch) + delta;
            values[node(i, branch)] = normPitch(std::clamp(note, -24, 36));
        }
    }
}

} // namespace oh
