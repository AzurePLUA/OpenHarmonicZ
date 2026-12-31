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
            assert(path(values, branch, 0) == 0);
            for (int stage = 1; stage <= stages; stage++) {
                assert(std::abs(path(values, branch, stage / 8.f) -
                                pitch(values[node(stage, branch)])) < .001);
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

static void testLoop() {
    assert(advance(1, Loop, 0) == 0);
    assert(advance(1.25f, Loop, 0) == .25f);
    assert(advance(1.5f, Loop, .25f) == .625f);
    assert(indexOf(Clock, preset(SlowAurora)[Clock]) == Cycle);

    for (int rate : {44100, 48000, 96000}) {
        Synth synth;
        synth.reset(float(rate));
        synth.tempo = 137;
        auto values = preset(CathedralBloom);
        values[Clock] = float(Loop) / step(Clock);
        values[Length] = 0; // Two beats, deliberately not a whole number of blocks.
        Display display;
        float left[256], right[256];
        synth.start(48, 1, 0, 0);

        int wraps = 0;
        float previous = 0;
        double pass = rate * 120.0 / synth.tempo;
        for (int frame = 0; frame < 5.95 * pass; frame += 256) {
            synth.render(left, right, 256, values, display);
            float position = display.position;
            // The playhead reports the start of the last group of 16 samples.
            double expected = std::fmod((frame + 240) / pass, 1.0);
            assert(std::abs(position - expected) < .00001);
            if (position < previous) {
                ++wraps;
            }
            previous = position;
        }
        assert(wraps == 5);
        synth.stop(48, 0, 0);
        for (int i = 0; i < 30; ++i) {
            synth.render(left, right, 256, values, display);
            assert(display.position == previous);
        }
    }
    puts("PASS: forward loops at 137 BPM, Growth, repeat timing and release");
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
    assert(advance(1.25f, Cycle, 0) == .75f && advance(1.5f, Once, 0) == 1);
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
