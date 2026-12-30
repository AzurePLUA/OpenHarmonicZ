#pragma once

#include "parameters.h"

namespace oh {

struct Oscillator {
    float phase = 0, increment = 0, gain = 0, pan = 0, samplePhase = 0;
};

struct Lead {
    Oscillator oscillator;
    int scene = -1, index = -1;
    double clock = 0;
    float age = 0;
    float last = 0, carry = 0;
};

struct Note {
    Lead lead;
    Oscillator oscillators[branches];
    int key = 0, id = 0, channel = 0;
    uint64_t order = 0; // Zero means this slot is free.
    bool down = false, tail = false;
    float velocity = 0, envelope = 0;
    float clock = 0, position = 0;
    float subPhase = 0, subIncrement = 0;
    float baseKey = 0;
    float age = 0, body = 1;
};

// MIDI channels are numbered 0 through 15. The audition button gets
// channel 16 so the pedal cannot leave it singing after you let go.
constexpr int auditionChannel = 16;

struct VoicePool {
    Note notes[voices]{};

    struct Key {
        int pitch, id, channel;
        uint64_t order;
    };

    Key held[128]{};
    uint64_t legatoOrder = 0;
    // This also seeds the oscillator phases. Keep it across transport stops.
    uint64_t serial = 0;

    void clear() {
        for (auto& note : notes) {
            note = Note{};
        }
        clearHeldKeys();
    }

    void clearHeldKeys() {
        for (auto& key : held) {
            key = {};
        }
        legatoOrder = 0;
    }

    Note& takeVoice() {
        Note* oldest = notes;
        for (auto& note : notes) {
            if (!note.order) {
                return note;
            }
            // Steal a fading note before a held one. Oldest loses the tie.
            if (note.tail != oldest->tail) {
                if (note.tail) {
                    oldest = &note;
                }
            } else if (note.order < oldest->order) {
                oldest = &note;
            }
        }
        if (legatoOrder == oldest->order) {
            clearHeldKeys();
        }
        return *oldest;
    }

    bool continueLegato(int key, int id, int channel) {
        auto slot = std::min_element(std::begin(held), std::end(held), olderKey);
        *slot = {key, id, channel, ++serial};
        for (auto& note : notes) {
            if (legatoOrder && note.order == legatoOrder && note.down) {
                note.key = key;
                note.id = id;
                note.channel = channel;
                return true;
            }
        }
        return false;
    }

    static bool olderKey(const Key& a, const Key& b) {
        return a.order < b.order;
    }

    void start(int key, float velocity, int id, int channel, bool poly = false) {
        if (velocity <= 0) {
            stop(key, id, channel);
            return;
        }
        if (key < 0 || key > 127 || !std::isfinite(velocity)) {
            return;
        }

        bool legato = !poly && channel != auditionChannel;
        if (legato && continueLegato(key, id, channel)) {
            return;
        }

        Note& note = takeVoice();
        note = Note{};
        note.order = ++serial;
        note.down = true;
        note.key = key;
        note.id = id;
        note.channel = channel;
        note.baseKey = float(key);
        if (legato) {
            legatoOrder = note.order;
        }
        note.velocity = std::sqrt(std::min(1.f, velocity));

        for (int branch = 0; branch < branches; branch++) {
            auto& oscillator = note.oscillators[branch];
            oscillator.phase = std::fmod(.618034f * branch + .11f * (serial % 7), 1.f);
            oscillator.samplePhase = 1.45f * oscillator.phase;
            oscillator.pan = (branch % 2 ? 1 : -1) * (.14f + .81f * ((branch * 5) % 12) / 11.f);
        }
    }

    void stop(int key, int id, int channel) {
        Key* removed = nullptr;
        for (auto& heldKey : held) {
            if (!heldKey.order || heldKey.channel != channel) {
                continue;
            }
            if (id >= 0 ? id != heldKey.id : key != heldKey.pitch) {
                continue;
            }
            if (!removed || heldKey.order < removed->order) {
                removed = &heldKey;
            }
        }
        if (removed) {
            removed->order = 0;
            // Lift the top finger and the previous key is still down.
            // Going back to it should never restart the clock.
            auto last = std::max_element(std::begin(held), std::end(held), olderKey);
            for (auto& note : notes) {
                if (!legatoOrder || note.order != legatoOrder) {
                    continue;
                }
                if (last->order) {
                    note.key = last->pitch;
                    note.id = last->id;
                    note.channel = last->channel;
                } else {
                    note.down = false;
                    legatoOrder = 0;
                }
                return;
            }
        }
        Note* oldest = nullptr;
        for (auto& note : notes) {
            if (!note.order || !note.down || note.channel != channel) {
                continue;
            }
            if (id >= 0 ? id != note.id : key != note.key) {
                continue;
            }
            if (!oldest || note.order < oldest->order) {
                oldest = &note;
            }
        }
        if (oldest) {
            oldest->down = false;
        }
    }
};

} // namespace oh
