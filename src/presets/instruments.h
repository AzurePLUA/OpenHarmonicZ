#pragma once

#include "audio/bank.h"
#include <algorithm>
#include <cmath>

namespace oh {

constexpr double tau = 6.283185307179586;

// All sounds are synthesized here, with no recordings or external samples.
// The partials fit a whole number of cycles into the sustain loop, including
// the slightly stretched strings and inharmonic metal and wood resonances.
struct Zone {
    int sound;
    double fundamental;
    double waves[frames]{};

    // The first 64 cycles are the attack. The next 64 have to loop cleanly.
    // One click here and all twelve voices get a turn at it.
    void partial(double ratio, double gain, double strike = 0., double decay = 10., double motion = .04,
                 int speed = 1, double phaseOffset = 0.) {
        ratio = round(ratio * loopCycles) / loopCycles;
        if (ratio > 1) {
            gain *= std::clamp((10900. - ratio * fundamental) / 2200., 0., 1.);
        }
        if (fabs(gain) < .0001) {
            return;
        }
        double phase = .73 * sound + ratio * ratio * .61 + phaseOffset;
        for (int i = 0; i < frames; i++) {
            double cycles = double(i) / samplesPerCycle;
            double hit = cycles < loopCycles ? exp(-cycles / decay) * (1 - cycles / loopCycles) : 0;
            double sway = sin(tau * speed * cycles / loopCycles + phase);
            double amp = gain * (1 + strike * hit) * (1 + motion * sway);
            waves[i] +=
                amp * sin(tau * ratio * cycles + phase + motion * .7 * sway + .024 * ratio * hit);
        }
    }

    void synthesize() {
        if (isOriginalSound(sound)) {
            synthesizeOriginal();
            return;
        }

        switch (sound) {
            case Drawbars:
                partial(1, 1);
                partial(2, .81);
                partial(3, .59, 1.4);
                partial(4, .18);
                partial(6, .36);
                partial(8, .26);
                partial(10, .11);
                return;
            case Pipes:
                partial(1, 1, -.35);
                partial(2, .39);
                partial(3, .14);
                partial(4, .68, -.68);
                partial(5, .12);
                partial(6, .19);
                partial(8, .32);
                partial(12, .11);
                return;
            case Tines:
                partial(1, 1);
                partial(2, .16, 2.8);
                partial(3, .085, 4);
                partial(5.18, .067, 7, 14);
                partial(10.32, .028, 9, 6);
                return;
            case Celesta:
                partial(1, 1);
                partial(2.01, .42, 1.2);
                partial(3.95, .26, 2.2, 16);
                partial(5.48, .16, 3.4);
                partial(8.65, .105, 4);
                partial(12.2, .04, 3);
                return;
            case Vibes:
                partial(1, 1, 0, 10, .28);
                partial(4, .34, 1, 20, .24);
                partial(9.23, .095, 4.1, 18, .15);
                partial(16.1, .035, 4);
                return;
            case Marimba:
                partial(1, 1);
                partial(4, .145, 6, 6);
                partial(9.92, .04, 12, 4);
                partial(2.67, .056, 7, 3);
                partial(14.32, .029, 9, 3);
                return;
            case Flute:
                partial(1, 1, -.26, 14, .12);
                partial(2, .19, -.75);
                partial(3, .115);
                partial(4, .046);
                partial(5, .032);
                partial(6, .012);
                for (int i = 0; i < 9; i++) {
                    partial(2.19 + i * .33, .009, 3, 10, .22, 5 + i);
                }
                return;
        }
        addHarmonics();
    }

    void addHarmonics() {
        for (int harmonic = 1; harmonic <= 54 && harmonic * fundamental < 10900; harmonic++) {
            double hz = harmonic * fundamental;
            auto resonance = [&](double center, double width) {
                double x = (hz - center) / width;
                return exp(-x * x);
            };
            double level = 1. / harmonic;
            switch (sound) {
                case Cello:
                    partial(harmonic,
                            level * (.55 + 2.4 * resonance(280, 110) + 1.7 * resonance(940, 310) +
                                     .65 * resonance(2200, 460)),
                            harmonic == 1 ? 0 : .84, 8, .095, 1 + harmonic % 3);
                    break;
                case Viola:
                    partial(harmonic,
                            level * (.7 + 1.85 * resonance(620, 190) + 2.6 * resonance(3200, 810)), .28,
                            12, .13, 1 + harmonic % 2);
                    break;
                case Bassoon:
                    partial(harmonic,
                            level * (.38 + 3.8 * resonance(485, 135) + 1.7 * resonance(1420, 290)) *
                                (harmonic % 2 ? 1. : .65),
                            .42, 9, .09);
                    break;
                case Trumpet:
                    partial(harmonic,
                            level * (.5 + 5.8 * resonance(1510, 390) + 2.1 * resonance(3100, 500)),
                            harmonic == 1 ? 0 : 1.6, 6);
                    break;
                case Horn:
                    partial(harmonic, level * (.7 + 2. * resonance(520, 320)) * exp(-.19 * harmonic),
                            harmonic == 1 ? 0 : -.96, 24, .07);
                    break;
                case Voices:
                    partial(harmonic,
                            level * (.23 + 4.1 * resonance(335, 93) + 3.6 * resonance(2100, 220) +
                                     2.4 * resonance(3020, 330)),
                            -.35, 26, .24, 1 + harmonic % 2);
                    break;
                case Aurora:
                    partial(harmonic, level * exp(-.15 * harmonic), -.6, 30, .08);
                    // Keep the fundamental steady and let upper partials shimmer.
                    if (harmonic > 1) {
                        partial(harmonic + 1. / 64, level * .28 * exp(-.12 * harmonic), -.75, 25, .16,
                                2, 1.45);
                        partial(harmonic - 1. / 64, level * .21 * exp(-.19 * harmonic), -.55, 19, .12,
                                3, -1.2);
                    }
                    break;
                case Square:
                    if (harmonic % 2) {
                        partial(harmonic, level, 0, 10, 0, 1, -.73 * sound - harmonic * harmonic * .61);
                    }
                    break;
                case Saw:
                    partial(harmonic, level, 0, 10, .025, 1, -.73 * sound - harmonic * harmonic * .61);
                    if (harmonic >= 3) {
                        partial(harmonic + 1. / 64, level * .38, 0, 10, .08, 1, .9);
                    }
                    break;
                case Felt:
                    partial(harmonic * sqrt(1 + .00029 * harmonic * harmonic),
                            level * exp(-.32 * harmonic), harmonic == 1 ? 0 : 1.45, 19, .023);
                    break;
                case Nylon:
                    partial(harmonic, level * std::abs(sin(harmonic * .67)) * exp(-.155 * harmonic),
                            harmonic == 1 ? 0 : 2.65, 13, .04);
                    break;
                case Harp:
                    partial(harmonic, level * std::abs(sin(harmonic * 1.36)) * exp(-.075 * harmonic),
                            harmonic == 1 ? 0 : 2.18, 21, .09);
                    break;
                case Bass:
                    partial(harmonic, level * exp(-.38 * harmonic) * (harmonic == 2 ? 1.8 : 1),
                            harmonic == 1 ? 0 : 1.2, 14, .065);
                    break;
            }
        }
    }

    static double glassPartial(int harmonic) {
        switch (harmonic) {
            case 1:
                return 1;
            case 3:
                return .26;
            case 5:
                return .34;
            case 8:
                return .21;
            case 13:
                return .09;
            default:
                return 0;
        }
    }

    void synthesizeOriginal() {
        // The first six patches used their slot number as a phase seed.
        // We spaced them out later to make room on the instrument knob.
        int seed = sound / 5;
        for (int harmonic = 1; harmonic <= std::min(54, int(10000 / fundamental)); harmonic++) {
            double hz = harmonic * fundamental;
            auto resonance = [&](double freq, double width) {
                double a = (hz - freq) / width;
                return exp(-a * a);
            };
            double level = 1. / harmonic, accent = .0;
            switch (sound) {
                case Atlas:
                    level *= .88 + 1.1 * resonance(510, 150) + 1.36 * resonance(2450, 960);
                    accent = .63;
                    break;
                case Golden:
                    level *= 1 + 1.9 * resonance(700, 470) + .8 * resonance(1550, 740);
                    accent = -.72;
                    break;
                case Vesper:
                    level *= .17 + 3.4 * resonance(720, 125) + 4 * resonance(1160, 145) +
                             2.2 * resonance(2800, 280);
                    accent = -.35;
                    break;
                case Prism:
                    level = glassPartial(harmonic);
                    accent = 2.4;
                    break;
                case Silk:
                    level *= .38 + .84 * std::abs(sin(harmonic * 1.17));
                    accent = 3.1;
                    break;
                case Velvet:
                    level *= (harmonic % 2 ? 1.2 : .12) * exp(-.067 * harmonic);
                    accent = .42;
            }
            if (harmonic == 1) {
                level = std::max(.78, level);
            }
            if (!level) {
                continue;
            }
            double phase = .58 * seed + .77 * harmonic * harmonic;
            for (int i = 0; i < frames; i++) {
                double cycles = double(i) / samplesPerCycle;
                double hit = cycles < loopCycles
                                 ? exp(-cycles / (sound == Silk ? 12 : 8)) * (1 - cycles / loopCycles)
                                 : 0;
                double breath = sin(cycles * tau / loopCycles + phase);
                double envelope = 1 + (harmonic == 1 ? 0 : accent * hit) + .075 * breath;
                double motion =
                    .14 * breath + (sound == Prism ? .09 * harmonic * hit : .04 * hit * harmonic);
                waves[i] += level * envelope * sin(tau * cycles * harmonic + phase + motion);
            }
        }
    }

    bool store(int16_t* samples) const {
        double sumSquares = 0, peak = 0;
        for (double x : waves) {
            sumSquares += x * x;
            peak = std::max(peak, std::abs(x));
        }
        if (!(peak > 0 && std::isfinite(sumSquares))) {
            return false;
        }
        double gain = std::min(9400 / sqrt(sumSquares / frames), 32000 / peak);
        for (int i = 0; i < frames; i++) {
            samples[i] = int16_t(waves[i] * gain);
        }
        samples[frames] = samples[frames / 2];

        return true;
    }
};

} // namespace oh
