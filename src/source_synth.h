#pragma once

#include "biquad.h"

#include <cmath>

class SoftTone {
public:
    void setSampleRate(float sampleRate) {
        sampleRate_ = sampleRate;
        biquadLowPass(warmth_, sampleRate_, voice_ == 0 ? 2600.f : 2200.f, 0.65f);
        warmth_.reset();
    }

    void setVoice(int index) {
        voice_ = index & 1;
        if (sampleRate_ > 0.f) setSampleRate(sampleRate_);
    }

    float render(float rootHz, float sampleRate) {
        if (sampleRate_ != sampleRate) setSampleRate(sampleRate);

        const float inc = kTwoPi * rootHz / sampleRate;
        phase_ += inc;
        if (phase_ > kTwoPi) phase_ -= kTwoPi;

        phase2_ += inc * (voice_ == 0 ? 2.002f : 2.51f);
        if (phase2_ > kTwoPi) phase2_ -= kTwoPi;

        lfo_ += kTwoPi * 0.11f / sampleRate;
        if (lfo_ > kTwoPi) lfo_ -= kTwoPi;
        const float trem = 0.88f + 0.12f * std::sin(lfo_);

        float s;
        if (voice_ == 0) {
            s = std::sin(phase_) * 0.82f + std::sin(phase2_) * 0.12f;
        } else {
            s = std::sin(phase_) * 0.78f + std::sin(phase2_) * 0.16f + std::sin(phase_ * 3.f) * 0.04f;
        }

        return warmth_.process(s) * trem * 0.46f;
    }

private:
    static constexpr float kTwoPi = 6.283185307179586f;

    int voice_ = 0;
    float sampleRate_ = 48000.f;
    float phase_ = 0.f;
    float phase2_ = 0.2f;
    float lfo_ = 0.f;
    Biquad warmth_{};
};
