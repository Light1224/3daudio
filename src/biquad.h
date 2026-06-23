#pragma once

#include "math3d.h"

#include <cmath>

// Direct-form II transposed biquad.
struct Biquad {
    float b0 = 1.f;
    float b1 = 0.f;
    float b2 = 0.f;
    float a1 = 0.f;
    float a2 = 0.f;
    float z1 = 0.f;
    float z2 = 0.f;

    float process(float x) {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

    void reset() { z1 = z2 = 0.f; }
};

inline void biquadLowPass(Biquad& f, float sampleRate, float freq, float q = 0.707f) {
    freq = clampf(freq, 20.f, sampleRate * 0.45f);
    const float w0 = 2.f * 3.14159265358979323846f * freq / sampleRate;
    const float cosw = std::cos(w0);
    const float sinw = std::sin(w0);
    const float alpha = sinw / (2.f * q);

    const float b0 = (1.f - cosw) * 0.5f;
    const float b1 = 1.f - cosw;
    const float b2 = (1.f - cosw) * 0.5f;
    const float a0 = 1.f + alpha;
    f.b0 = b0 / a0;
    f.b1 = b1 / a0;
    f.b2 = b2 / a0;
    f.a1 = -2.f * cosw / a0;
    f.a2 = (1.f - alpha) / a0;
}

inline void biquadHighPass(Biquad& f, float sampleRate, float freq, float q = 0.707f) {
    freq = clampf(freq, 20.f, sampleRate * 0.45f);
    const float w0 = 2.f * 3.14159265358979323846f * freq / sampleRate;
    const float cosw = std::cos(w0);
    const float sinw = std::sin(w0);
    const float alpha = sinw / (2.f * q);

    const float b0 = (1.f + cosw) * 0.5f;
    const float b1 = -(1.f + cosw);
    const float b2 = (1.f + cosw) * 0.5f;
    const float a0 = 1.f + alpha;
    f.b0 = b0 / a0;
    f.b1 = b1 / a0;
    f.b2 = b2 / a0;
    f.a1 = -2.f * cosw / a0;
    f.a2 = (1.f - alpha) / a0;
}

inline void biquadNotch(Biquad& f, float sampleRate, float freq, float q = 2.8f) {
    freq = clampf(freq, 80.f, sampleRate * 0.45f);
    const float w0 = 2.f * 3.14159265358979323846f * freq / sampleRate;
    const float cosw = std::cos(w0);
    const float sinw = std::sin(w0);
    const float alpha = sinw / (2.f * q);

    const float b0 = 1.f;
    const float b1 = -2.f * cosw;
    const float b2 = 1.f;
    const float a0 = 1.f + alpha;
    f.b0 = b0 / a0;
    f.b1 = b1 / a0;
    f.b2 = b2 / a0;
    f.a1 = -2.f * cosw / a0;
    f.a2 = (1.f - alpha) / a0;
}
