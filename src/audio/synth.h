#pragma once

#include "tree.h"
#include "presets/songs.h"
#include "bank.h"
#include "voices.h"
#include "hall.h"

namespace oh {

constexpr float pi = 3.141592654f;

class Synth {
public:
    const Bank* bank = nullptr;
    float tempo = 120;

    Synth();
    void reset(float sampleRate);
    void silence();

    void start(int key, float velocity, int id, int channel, bool poly = false) {
        pool.start(key, velocity, id, channel, poly);
    }

    void stop(int key, int id, int channel) {
        pool.stop(key, id, channel);
    }

    void render(float* left, float* right, int samples, const Values& target, Display& display);

private:
    // A host block can be any size. We update the controls every 16 samples
    // and also at note boundaries. Changing this number changes the sound.
    static constexpr int stepSize = 16;

    struct Stereo {
        float left[stepSize]{};
        float right[stepSize]{};
    };

    struct Step {
        int count;
        float seconds, fadeStep, smoothing, brightness, filter, outputGain;
        float attackStep, releaseFactor, glide, tuning;
        Articulation shape;
    };

    VoicePool pool;
    Hall hall;
    Values controls{};
    float rate = 48000;
    float table[4097]{};
    float filterLeft = 0, filterRight = 0, driftPhase = 0;
    bool preview = false, first = true;
    int currentSound = Atlas, nextSound = Atlas;
    float morph = 1;

    void readControls(const Values& target, bool audition);
    Step prepareStep(int count, const Values& target);
    void renderLead(Note& note, const Song& song, float base, const Step& step, Stereo& mix);
    void renderNote(Note& note, const Step& step, Stereo& mix);
    void renderBranch(Oscillator& osc, float interval, float base, float position, int branch,
                      const Step& step, Stereo& output);
    void finishStep(const Step& step, const Stereo& mix, float* left, float* right, float& peak);
    float sine(float phase) const;
};

} // namespace oh
