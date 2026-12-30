#pragma once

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

constexpr Chord C{0, false}, Db{1, false}, D{2, false}, Eb{3, false}, E{4, false}, F{5, false},
    Gb{6, false}, G{7, false}, Ab{8, false}, A{9, false}, Bb{10, false}, B{11, false};
constexpr Chord Cm{0, true}, Dbm{1, true}, Dm{2, true}, Ebm{3, true}, Em{4, true}, Fm{5, true},
    Gbm{6, true}, Gm{7, true}, Abm{8, true}, Am{9, true}, Bbm{10, true}, Bm{11, true};

} // namespace tunes
} // namespace oh
