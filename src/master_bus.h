#pragma once

#include "biquad.h"

#include <cmath>

class MasterBus {
public:
    void setSampleRate(float sampleRate) {
        biquadHighPass(dcBlock_, sampleRate, 35.f);
        dcBlock_.reset();
    }

    void process(float& left, float& right) {
        left = dcBlock_.process(left);
        right = dcBlock_.process(right);

        auto softClip = [](float x) {
            const float t = x * 0.92f;
            return t / (1.f + std::fabs(t));
        };
        left = softClip(left);
        right = softClip(right);
    }

private:
    Biquad dcBlock_{};
};
