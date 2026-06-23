#pragma once

#include "biquad.h"
#include "spatial_cues.h"
#include "spatial_types.h"

#include <array>
#include <cmath>
#include <utility>

class SpatialAudioProcessor {
public:
    static constexpr int kDelayLen = 8192;
    static constexpr int kReflectLen = 4096;

    void setSampleRate(float sampleRate);
    void setListener(const SpatialListener& listener);
    void setSource(int index, const SpatialSourceState& source);
    void snapSource(int index);

    StereoGains computeGains(int sourceIndex) const;

    void processSource(int sourceIndex, float monoSample, float sampleRate, float* outLeft, float* outRight);

    float sampleRate() const { return sampleRate_; }

private:
    struct SourceRuntime {
        SpatialSourceState state{};
        SpatialCue targetCue{};
        SpatialCue cue{};
        StereoGains displayGains{};

        std::array<float, kDelayLen> delayLLow{};
        std::array<float, kDelayLen> delayRLow{};
        std::array<float, kDelayLen> delayLMid{};
        std::array<float, kDelayLen> delayRMid{};
        std::array<float, kDelayLen> delayLHigh{};
        std::array<float, kDelayLen> delayRHigh{};
        std::array<float, kDelayLen> backDelayBuf{};
        std::array<float, kReflectLen> floorBuf{};
        std::array<float, kReflectLen> ceilingBuf{};
        int writeIndex = 0;
        int backWrite = 0;
        int floorWrite = 0;
        int ceilingWrite = 0;

        Biquad lpLow{};
        Biquad lpMid{};
        Biquad hpMid{};
        Biquad hpHigh{};
        Biquad rearDark{};
        Biquad rearNotch{};
        Biquad floorTapDark{};
        Biquad ceilingTapBright{};
    };

    static float fractionalDelay(const std::array<float, kDelayLen>& buf, int writeIndex, float delaySamples);
    static float readReflect(const std::array<float, kReflectLen>& buf, int writeIndex, int delaySamples);

    static void applyBandItd(float left, float right, float itdSeconds, float sampleRate,
                             std::array<float, kDelayLen>& bufL, std::array<float, kDelayLen>& bufR, int writeIndex,
                             float& outL, float& outR);

    void updateCue(int index);
    void smoothCues(float sampleRate);

    float sampleRate_ = 48000.f;
    float smoothAlpha_ = 0.02f;
    SpatialListener listener_{};
    std::array<SourceRuntime, 2> sources_{};
};
