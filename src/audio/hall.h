#pragma once

#include <algorithm>
#include <vector>

namespace oh {

struct Hall {
    struct Line {
        std::vector<float> samples;
        size_t pos = 0;
        float tone = 0;
    };

    Line delay[8];

    void reset(float rate) {
        constexpr float delayMs[] = {41.31f, 47.77f, 53.11f, 59.47f, 64.81f, 71.93f, 79.21f, 89.17f};
        for (int i = 0; i < 8; i++) {
            auto& line = delay[i];
            line.samples.assign(size_t(delayMs[i] * rate * .001f) | 1, 0);
            line.pos = 0;
            line.tone = 0;
        }
    }

    void clear() {
        for (auto& line : delay) {
            std::fill(line.samples.begin(), line.samples.end(), 0.f);
            line.tone = 0;
        }
    }

    void tick(float& left, float& right, float wet) {
        float sum = 0, leftSum = 0, rightSum = 0;
        for (int i = 0; i < 8; i++) {
            auto& line = delay[i];
            line.tone += .54f * (line.samples[line.pos] - line.tone);
            sum += line.tone;
            leftSum += (i & 2 ? 1 : -1) * line.tone;
            rightSum += (i & 4 ? 1 : -1) * line.tone;
        }
        // Householder reflection keeps the feedback matrix lossless before damping.
        for (int i = 0; i < 8; i++) {
            auto& line = delay[i];
            const float input = (i & 1) ? left : right;
            constexpr float signs[] = {1, -1, -1, 1, -1, 1, 1, -1};
            line.samples[line.pos] =
                .27f * input * signs[i] + (.66f + .265f * wet) * (.25f * sum - line.tone);
            if (++line.pos == line.samples.size()) {
                line.pos = 0;
            }
        }
        left = left * (1 - .23f * wet) + leftSum * .63f * wet;
        right = right * (1 - .23f * wet) + rightSum * .63f * wet;
    }
};

} // namespace oh
