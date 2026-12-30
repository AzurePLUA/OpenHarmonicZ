#include "synth.h"

namespace oh {

float Synth::sine(float phase) const {
    float position = phase * 4096;
    int index = std::min(4095, int(position));
    return table[index] + (table[index + 1] - table[index]) * (position - index);
}

// Round off the jump at the end of the saw wave to tame aliasing.
static float saw(float phase, float width) {
    float value = phase + phase - 1;
    if (phase < width) {
        float distance = phase / width - 1;
        value += distance * distance;
    } else if (phase > 1 - width) {
        float distance = (phase - 1) / width + 1;
        value -= distance * distance;
    }
    return value;
}

static void stepPhase(float& phase, float increment) {
    phase += increment;
    if (phase >= 1) {
        phase -= 1;
    }
}

Synth::Synth() {
    for (int i = 0; i <= 4096; i++) {
        table[i] = std::sin(2 * pi * i / 4096);
    }
}

void Synth::reset(float sampleRate) {
    rate = sampleRate;
    hall.reset(rate);
    silence();
}

void Synth::silence() {
    filterLeft = filterRight = driftPhase = 0;
    first = true;
    preview = false;
    hall.clear();
    pool.clear();
}

void Synth::readControls(const Values& target, bool audition) {
    if (preview != audition) {
        preview = audition;
        if (preview) {
            start(48, .81f, 0, auditionChannel);
        } else {
            stop(48, 0, auditionChannel);
        }
    }

    if (first) {
        controls = target;
        first = false;
        currentSound = nextSound = indexOf(Instrument, controls[Instrument]);
        morph = 1;
    }

    // Switches and pitch destinations take effect at the block boundary.
    // Leave the continuous knobs alone here so they can glide into place.
    for (int i = Clock; i < Count; i++) {
        if (i != Bend && i != Blend) {
            controls[i] = target[i];
        }
    }
    controls[Length] = target[Length];
}

Synth::Step Synth::prepareStep(int count, const Values& target) {
    int instrument = indexOf(Instrument, controls[Instrument]);
    Step step{};
    step.count = count;
    step.shape = articulation(instrument);
    float dt = count / rate;
    step.seconds = dt;

    // Crossfade at the current oscillator phase when browsing held notes.
    if (morph >= 1) {
        currentSound = nextSound;
        if (instrument != currentSound) {
            nextSound = instrument;
            morph = 0;
        }
    }
    step.fadeStep = std::min(1.f - morph, dt / .018f);
    step.smoothing = 1 - std::exp(-dt * 44);
    controls[Blend] += (target[Blend] - controls[Blend]) * step.smoothing;
    for (int i = 0; i <= Bend; i++) {
        if (i != Length && i != Clock) {
            controls[i] += (target[i] - controls[i]) * step.smoothing;
        }
    }

    step.brightness = std::min(1.f, controls[Radiance] + .19f * controls[Growth]);
    step.filter = 1 - std::exp(-2 * pi * (450 + 14500 * step.brightness * step.brightness) / rate);
    step.outputGain = std::pow(10.f, db(controls[Level]) * .05f);
    float attackTime = attack(controls[Attack]);
    if (step.shape.attackScale != 1) {
        attackTime *= std::pow(step.shape.attackScale, controls[Blend]);
    }

    step.attackStep = 1 / (attackTime * rate);
    step.releaseFactor = std::exp(-6.9f / (release(controls[Release]) * rate));
    step.glide = 1 - std::exp(-dt / (.012f + .16f * controls[Slide]));
    step.tuning = 1 - std::exp(-dt * 300);

    return step;
}

void Synth::renderBranch(Oscillator& osc, float interval, float base, float position, int branch,
                         const Step& step, Stereo& output) {
    float wobble = driftPhase + branch * .3171f;
    float cents = controls[Drift] * (osc.pan * 12 + 4.4f * sine(wobble - int(wobble)));
    float semitones = interval + cents * .01f;
    float cyclesPerSample = base * std::exp2(semitones / 12);
    float targetIncrement = std::min(.45f, cyclesPerSample);
    if (!osc.increment) {
        osc.increment = targetIncrement;
    }
    float incrementStep = (targetIncrement - osc.increment) * step.tuning / step.count;
    float gain = std::clamp((.45f - cyclesPerSample) * 10, 0.f, 1.f) *
                 std::min(1.15f, std::exp2(-semitones / 48));
    osc.gain += (gain - osc.gain) * std::min(1.f, step.seconds * 240);

    float spread = osc.pan * controls[Width] * (.52f + .48f * position);
    float leftGain = osc.gain * std::sqrt(1 - spread), rightGain = osc.gain * std::sqrt(1 + spread);

    // The bank was voiced against 48 kHz. Using the host rate here
    // would change which samples get blended in old projects.
    float zone =
        std::clamp(std::log2(std::max(55.f, cyclesPerSample * 48000) / 55), 0.f, float(zones - 1));
    int lowerZone = std::min(zones - 2, int(zone));
    float zoneMix = zone - lowerZone;

    for (int j = 0; j < step.count; j++) {
        osc.increment += incrementStep;
        float sampleValue = sine(osc.phase) * (1 - .51f * step.brightness) -
                            saw(osc.phase, osc.increment) * step.brightness * .93f;
        if (bank) {
            auto sample = [&](int sound) {
                float lower = bank->read(sound, lowerZone, osc.samplePhase);
                float upper = bank->read(sound, lowerZone + 1, osc.samplePhase);
                return lower + zoneMix * (upper - lower);
            };
            float bankValue = sample(currentSound);
            if (morph < 1) {
                bankValue +=
                    (morph + j * (step.fadeStep / step.count)) * (sample(nextSound) - bankValue);
            }
            sampleValue += controls[Blend] * (bankValue - sampleValue);
            osc.samplePhase += osc.increment * (1 + .00073f * osc.pan);
            if (osc.samplePhase >= 2 * loopCycles) {
                osc.samplePhase -= loopCycles;
            }
        }
        output.left[j] += sampleValue * leftGain;
        output.right[j] += sampleValue * rightGain;
        stepPhase(osc.phase, osc.increment);
    }
}

void Synth::renderLead(Note& note, const Song& song, float base, const Step& step, Stereo& mix) {
    auto& lead = note.lead;
    int index = song.at(note.position);
    int scene = indexOf(Patch, controls[Patch]);
    if (scene != lead.scene || index != lead.index) {
        // A new strike has to restart the sample, even on repeated notes.
        // Fade out the last sample value so we never cut a wave in half.
        lead.carry = lead.last;
        lead.oscillator = {};
        lead.age = 0;
        lead.scene = scene;
        lead.index = index;
    }

    Stereo tone;
    float interval = float(12 + song.notes[index].semitones);
    renderBranch(lead.oscillator, interval, base, note.position, 0, step, tone);
    float sustain = .24f + .22f * step.shape.sustain;
    float decay = sustain + (1 - sustain) * std::exp(-lead.age / .25f);
    for (int i = 0; i < step.count; ++i) {
        float attack = std::min(1.f, lead.age / .004f);
        lead.last = lead.carry * (1 - attack) + tone.left[i] * attack * decay;
        lead.age += 1 / rate;
        mix.left[i] = mix.left[i] * .36f + lead.last * 4.2f;
        mix.right[i] = mix.right[i] * .36f + lead.last * 4.2f;
    }
}

void Synth::renderNote(Note& note, const Step& step, Stereo& mix) {
    int clockMode = indexOf(Clock, controls[Clock]);
    int scene = indexOf(Patch, controls[Patch]);
    auto song = songFor(scene);
    if (song && note.lead.scene != scene) {
        note.clock = 0;
        note.lead.clock = 0;
    }
    // Let the current syllable ring out. Starting the next one on a
    // released key sounds like somebody kept a finger on the keyboard.
    if (song) {
        if (!note.tail) {
            auto& clock = note.lead.clock;
            note.position = advance(float(clock), clockMode, controls[Growth]);
            clock += step.count * double(tempo) / (rate * 60.0 * duration(controls[Length]));
            if (clock >= 1) {
                clock = clockMode == 1 ? clock - 1 : 1;
            }
        }
    } else {
        note.position = advance(note.clock, clockMode, controls[Growth]);
        note.clock += step.seconds * tempo / (60 * duration(controls[Length]));
        if (note.clock >= 2) {
            note.clock = clockMode == 1 ? note.clock - 2 : 1;
        }
    }
    note.baseKey += (note.key - note.baseKey) * step.glide;

    const float base = 440.f * std::exp2((note.baseKey - 69 + controls[Bend] * 4 - 2) / 12.f) / rate;
    Stereo branchesMix;
    float bass = 0;
    for (int branch = 0; branch < branches; branch++) {
        float interval = path(controls, branch, note.position);
        bass = std::min(bass, interval);
        renderBranch(note.oscillators[branch], interval, base, note.position, branch, step,
                     branchesMix);
    }
    if (song) {
        renderLead(note, *song, base, step, branchesMix);
    } else {
        note.lead = {};
    }
    note.subIncrement = std::min(.45f, base * std::exp2(bass / 12));
    float body = 1;
    if (!song && step.shape.sustain != 1) {
        body -=
            controls[Blend] * (1 - step.shape.sustain) * (1 - std::exp(-note.age / step.shape.decay));
    }
    note.age += step.seconds;
    note.body += (body - note.body) * step.smoothing;

    for (int j = 0; j < step.count; j++) {
        note.envelope = note.tail ? note.envelope * step.releaseFactor
                                  : std::min(1.f, note.envelope + step.attackStep);
        float sub = (song ? .42f : 1.55f) * sine(note.subPhase);
        stepPhase(note.subPhase, note.subIncrement);
        float gain = .092f * note.velocity * note.envelope * note.body;
        mix.left[j] += (branchesMix.left[j] + sub) * gain;
        mix.right[j] += (branchesMix.right[j] + sub) * gain;
    }
}

void Synth::finishStep(const Step& step, const Stereo& mix, float* left, float* right, float& peak) {
    auto limit = [&](float sample) {
        sample *= step.outputGain;
        return .97f * sample / std::sqrt(1 + sample * sample);
    };
    for (int i = 0; i < step.count; i++) {
        filterLeft += step.filter * (mix.left[i] - filterLeft);
        filterRight += step.filter * (mix.right[i] - filterRight);
        float wetLeft = filterLeft, wetRight = filterRight;
        hall.tick(wetLeft, wetRight, controls[Space]);
        left[i] = limit(wetLeft);
        right[i] = limit(wetRight);
        peak = std::max({peak, std::abs(left[i]), std::abs(right[i])});
    }
}

void Synth::render(float* left, float* right, int samples, const Values& target, Display& display) {
    readControls(target, display.preview.load());
    float peak = 0;
    for (int offset = 0; offset < samples;) {
        const Step step = prepareStep(std::min(stepSize, samples - offset), target);
        Stereo mix;
        int active = 0;
        const Note* newest = nullptr;
        for (auto& note : pool.notes) {
            if (!note.order) {
                continue;
            }
            if (!note.down && (controls[Pedal] < .5f || note.channel == auditionChannel)) {
                note.tail = true;
            }
            if (note.tail && note.envelope < .0001f) {
                note.order = 0;
                continue;
            }
            ++active;
            renderNote(note, step, mix);
            if (!newest || note.order > newest->order) {
                newest = &note;
            }
        }
        morph += step.fadeStep;
        stepPhase(driftPhase, step.seconds * .213f);
        finishStep(step, mix, left + offset, right + offset, peak);
        offset += step.count;
        if (offset == samples) {
            display.active = active;
            display.root = newest ? newest->key : -1;
            display.position = newest ? newest->position : -1;
        }
    }
    display.peak = std::max(peak, display.peak.load() * std::exp(-5 * samples / rate));
    display.tempo = tempo;
}

} // namespace oh
