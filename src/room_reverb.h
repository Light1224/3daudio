#pragma once

#include "biquad.h"

#include <array>
#include <cmath>

class RoomReverb {
public:
    void setSampleRate(float sampleRate) {
        sampleRate_ = sampleRate;
        const int delays[] = {1583, 1889, 2213, 2651, 3001, 3391};
        for (int i = 0; i < 6; ++i) {
            combs_[i].delaySamples = delays[i];
            combs_[i].reset();
            biquadLowPass(combs_[i].damp, sampleRate_, 3400.f);
        }
        for (auto& a : allpass_) a.reset();
    }

    void process(float send, float& left, float& right) {
        if (std::fabs(send) < 1e-8f) return;

        float combL = 0.f;
        float combR = 0.f;
        for (int i = 0; i < 6; ++i) {
            const float out = combs_[i].process(send);
            if (i % 2 == 0)
                combL += out;
            else
                combR += out;
        }
        combL *= 0.21f;
        combR *= 0.21f;

        float mono = allpass_[0].process(combL + combR);
        mono = allpass_[1].process(mono);

        left += mono * 0.55f + combL * 0.45f;
        right += mono * 0.55f + combR * 0.45f;
    }

private:
    struct Comb {
        static constexpr int kLen = 4096;
        int delaySamples = 1500;
        std::array<float, kLen> buf{};
        int pos = 0;
        Biquad damp{};

        void reset() {
            buf.fill(0.f);
            pos = 0;
            damp.reset();
        }

        float process(float in) {
            const int read = (pos - delaySamples + kLen) % kLen;
            const float out = buf[read];
            buf[pos] = in + damp.process(out) * 0.8f;
            pos = (pos + 1) % kLen;
            return out;
        }
    };

    struct Allpass {
        static constexpr int kLen = 2048;
        static constexpr int kDelay = 347;
        std::array<float, kLen> buf{};
        int pos = 0;

        void reset() {
            buf.fill(0.f);
            pos = 0;
        }

        float process(float in) {
            const int read = (pos - kDelay + kLen) % kLen;
            const float delayed = buf[read];
            const float out = -in + delayed;
            buf[pos] = in + delayed * 0.6f;
            pos = (pos + 1) % kLen;
            return out;
        }
    };

    float sampleRate_ = 48000.f;
    std::array<Comb, 6> combs_{};
    std::array<Allpass, 2> allpass_{};
};
