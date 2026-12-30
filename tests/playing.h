#pragma once

#include "presets/scenes.h"
#include "audio/synth.h"
#include <cassert>

namespace oh {
static void testTree() {
    for (int scene = 0; scene < scenes; scene++) {
        auto values = preset(scene);
        for (float x : values) {
            assert(x >= 0 && x <= 1);
        }
        for (int branch = 0; branch < branches; branch++) {
            auto song = songFor(scene);
            if (!song) {
                assert(path(values, branch, 0) == 0);
            }
            int columns = song ? song->count : stages;
            for (int stage = 1; stage <= columns; stage++) {
                float time = song ? song->center(stage) : stage / float(stages);
                assert(std::abs(path(values, branch, time) - pitch(values[node(stage, branch)])) <
                       .001);
                for (int root = 0; root < 12; root++) {
                    for (bool minor : {false, true}) {
                        int n = voiceChord(values, stage, branch, root, minor);
                        int pitchClass = (n - root + 36) % 12;
                        assert(n >= -24 && n <= 36 &&
                               (pitchClass == 0 || pitchClass == 7 || pitchClass == (minor ? 3 : 4)));
                    }
                }
            }
        }
    }
}

static void testSpreadChords() {
    for (auto scene : {FinalForm, Ascended, DomainExpansion}) {
        auto values = preset(scene);
        auto song = songFor(scene);
        assert(song->voicing == Voicing::Spread);
        for (int i = 0; i <= 1024; ++i) {
            auto motion = motionAt(*song, i / 1024.f, values[Slide]);
            float previous = -25;
            for (int branch = 0; branch < branches; ++branch) {
                float note = motion.pitchAt(values, branch);
                assert(note > previous);
                previous = note;
            }
        }
    }
    for (int root = 0; root < 12; ++root) {
        for (bool minor : {false, true}) {
            Chord chord{root, minor};
            for (int target = -24; target <= 36; ++target) {
                int top = spreadTop(chord, target);
                int previous = -25;
                for (int branch = 0; branch < branches; ++branch) {
                    int note = songPitch({chord, top, 1}, branch, Voicing::Spread);
                    assert(note > previous && note <= 31);
                    int interval = (note - root + 36) % 12;
                    assert(interval == 0 || interval == 7 || interval == (minor ? 3 : 4));
                    previous = note;
                }
                assert(previous == top);
            }
        }
    }
    puts("PASS: 12 distinct pitches through every spread chord, glide and chord picker choice");
}

// Once the dots match, two different scores must sound identical.
// This catches an extra player following the original tune behind our backs.
static void testOnlyDotsPlay() {
    auto render = [](int scene, int top) {
        Synth synth;
        synth.reset(48000);
        Display display;
        // Give every song identical controls, then replace the chord under the wheel.
        auto values = preset(Entertainer);
        values[Patch] = sceneValue(scene);
        values[Clock] = 1;
        values[Growth] = 1;
        values[Instrument] = 0;
        values[Blend] = 0;
        int last = songFor(scene)->count;
        for (int branch = 0; branch < branches; ++branch) {
            values[node(last, branch)] = normPitch(branch < 8 ? 0 : top);
        }
        std::array<float, 2048> left{}, right{};
        synth.start(48, 1, 0, 0);
        synth.render(left.data(), right.data(), int(left.size()), values, display);
        return left;
    };
    auto notes = render(Entertainer, 7);
    for (int scene = 0; scene < scenes; ++scene) {
        if (isSong(scene)) {
            assert(notes == render(scene, 7));
            assert(notes != render(scene, 9));
        }
    }
    puts("PASS: song audio follows only the editable chord pitches");
}

static void testSongClock() {
    Synth synth;
    Display display;
    float left[240], right[240];
    auto values = preset(OdeToJoy);
    values[Clock] = .5f;
    values[Length] = 0; // Two beats at 120 BPM take one second.
    synth.reset(48000);
    synth.start(48, 1, 0, 0);
    auto play = [&](int blocks) {
        for (int i = 0; i < blocks; ++i) {
            synth.render(left, right, 240, values, display);
        }
    };
    play(250);
    assert(std::abs(display.position - .25f) < .001f);
    values = preset(SilentNight);
    play(1);
    assert(display.position < .001f);
    values[Clock] = 1;
    values[Growth] = .75f;
    play(60);
    assert(std::abs(display.position - .75f) < .001f);
    synth.stop(48, 0, 0);
    float released = display.position;
    values[Growth] = 0;
    play(10);
    assert(display.position == released);
    play(200);
    assert(display.active == 0);
    puts("PASS: forward song repeat, held key change, wheel and release");
}

static void testPlaying() {
    auto values = preset(0);
    Synth synth;
    Display display;
    synth.reset(48000);
    float left[256], right[256];
    auto run = [&] {
        synth.render(left, right, 256, values, display);
    };
    synth.start(48, 1, 0, 0);
    run();
    float start = display.position;
    synth.start(55, 1, 1, 0);
    run();
    assert(display.root == 55 && display.active == 1 && display.position > start);
    synth.stop(55, 1, 0);
    run();
    assert(display.root == 48);
    values[Clock] = 1;
    values[Growth] = .75f;
    values[Pedal] = 1;
    for (int i = 0; i < 80; i++) {
        run();
    }
    assert(fabs(display.position - .75f) < .0001);
    synth.stop(48, 0, 0);
    for (int i = 0; i < 600; i++) {
        run();
    }
    assert(display.active == 1);
    values[Pedal] = 0;
    for (int i = 0; i < 650; i++) {
        run();
    }
    assert(display.active == 0);
    assert(advance(1.25f, 1, 0) == .75f && advance(1.5f, 0, 0) == 1);
    puts("PASS: stages, chord picker, legato return, wheel, sustain and release");
    for (float rate : {44100.f, 48000.f, 96000.f}) {
        synth.reset(rate);
        values = preset(0);
        values[Release] = 0;
        run();
        for (int j = 0; j < 256; j++) {
            assert(left[j] == 0 && right[j] == 0);
        }
        synth.start(0, 1, 1, 0, true);
        synth.start(127, 1, 2, 0, true);
        for (int i = 0; i < 200; i++) {
            if (i == 20) {
                synth.stop(0, 1, 0);
            }
            if (i == 100) {
                assert(display.active == 1 && display.root == 127);
                synth.stop(127, 2, 0);
            }
            run();
            for (int j = 0; j < 256; j++) {
                assert(std::isfinite(left[j]) && std::isfinite(right[j]) && fabs(left[j]) < 1 &&
                       fabs(right[j]) < 1);
            }
        }
        assert(display.active == 0);
    }
    puts("PASS: silence, extreme pitches and overlapping releases at 44.1/48/96 kHz");
}

// Three things which are easy to get wrong when changing voice allocation.
static void testVoices() {
    VoicePool pool;
    pool.start(60, 1, 4, 0, true);
    pool.start(60, 1, 5, 0, true);
    pool.stop(60, 5, 0);
    assert(pool.notes[0].down && !pool.notes[1].down);

    pool.clear();
    pool.start(48, 1, 6, 0);
    pool.start(48, 1, 0, auditionChannel);
    pool.stop(48, 0, auditionChannel);
    assert(pool.notes[0].down && !pool.notes[1].down);

    pool.clear();
    for (int i = 0; i < voices; i++) {
        pool.start(60 + i, 1, i, 0, true);
    }
    pool.stop(63, 3, 0);
    pool.notes[3].tail = true;
    pool.start(90, 1, 100, 0, true);
    assert(pool.notes[3].key == 90 && pool.notes[0].key == 60);
}
} // namespace oh
