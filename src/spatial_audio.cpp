#include "spatial_audio.h"

float SpatialAudioProcessor::fractionalDelay(const std::array<float, kDelayLen>& buf, int writeIndex,
                                             float delaySamples) {
    const int len = static_cast<int>(buf.size());
    const int d0 = static_cast<int>(delaySamples);
    const float frac = delaySamples - static_cast<float>(d0);
    const int i0 = (writeIndex - d0 - 1 + len * 2) % len;
    const int i1 = (i0 - 1 + len) % len;
    return buf[i0] * (1.f - frac) + buf[i1] * frac;
}

float SpatialAudioProcessor::readReflect(const std::array<float, kReflectLen>& buf, int writeIndex, int delaySamples) {
    const int len = static_cast<int>(buf.size());
    const int d = clampf(delaySamples, 1, len - 2);
    return buf[(writeIndex - d + len) % len];
}

void SpatialAudioProcessor::applyBandItd(float left, float right, float itdSeconds, float sampleRate,
                                       std::array<float, kDelayLen>& bufL, std::array<float, kDelayLen>& bufR,
                                       int writeIndex, float& outL, float& outR) {
    bufL[writeIndex] = left;
    bufR[writeIndex] = right;

    const float delaySamples = std::fabs(itdSeconds) * sampleRate;
    const float clampedDelay = clampf(delaySamples, 0.f, static_cast<float>(kDelayLen - 4));

    if (clampedDelay > 0.5f) {
        if (itdSeconds > 0.f) {
            outL = fractionalDelay(bufL, writeIndex, clampedDelay);
            outR = right;
        } else {
            outL = left;
            outR = fractionalDelay(bufR, writeIndex, clampedDelay);
        }
    } else {
        outL = left;
        outR = right;
    }
}

void SpatialAudioProcessor::setSampleRate(float sampleRate) {
    sampleRate_ = sampleRate;
    smoothAlpha_ = 1.f - std::exp(-1.f / (sampleRate * 0.018f));

    for (auto& src : sources_) {
        biquadLowPass(src.lpLow, sampleRate_, 160.f);
        biquadLowPass(src.lpMid, sampleRate_, 2400.f);
        biquadHighPass(src.hpMid, sampleRate_, 160.f);
        biquadHighPass(src.hpHigh, sampleRate_, 2400.f);
        biquadLowPass(src.rearDark, sampleRate_, 720.f);
        biquadNotch(src.rearNotch, sampleRate_, 3600.f, 2.6f);
        biquadLowPass(src.floorTapDark, sampleRate_, 480.f);
        biquadLowPass(src.ceilingTapBright, sampleRate_, 4800.f);

        src.lpLow.reset();
        src.lpMid.reset();
        src.hpMid.reset();
        src.hpHigh.reset();
        src.rearDark.reset();
        src.rearNotch.reset();
        src.floorTapDark.reset();
        src.ceilingTapBright.reset();
        src.delayLLow.fill(0.f);
        src.delayRLow.fill(0.f);
        src.delayLMid.fill(0.f);
        src.delayRMid.fill(0.f);
        src.delayLHigh.fill(0.f);
        src.delayRHigh.fill(0.f);
        src.backDelayBuf.fill(0.f);
        src.floorBuf.fill(0.f);
        src.ceilingBuf.fill(0.f);
        src.writeIndex = 0;
        src.backWrite = 0;
        src.floorWrite = 0;
        src.ceilingWrite = 0;
    }
    updateCue(0);
    updateCue(1);
}

void SpatialAudioProcessor::setListener(const SpatialListener& listener) {
    listener_ = listener;
    updateCue(0);
    updateCue(1);
}

void SpatialAudioProcessor::setSource(int index, const SpatialSourceState& source) {
    if (index < 0 || index > 1) return;
    sources_[index].state = source;
    updateCue(index);
}

StereoGains SpatialAudioProcessor::computeGains(int sourceIndex) const {
    if (sourceIndex < 0 || sourceIndex > 1) return {};
    return sources_[sourceIndex].displayGains;
}

void SpatialAudioProcessor::updateCue(int index) {
    auto& rt = sources_[index];
    rt.targetCue = spatial::computeCue(rt.state.position, listener_, rt.state.volume, rt.state.enabled,
                                       rt.state.spatialFx);

    const float master = rt.targetCue.distGain * rt.targetCue.rearAtten;
    rt.displayGains.left = rt.targetCue.gainL * master;
    rt.displayGains.right = rt.targetCue.gainR * master;
}

void SpatialAudioProcessor::snapSource(int index) {
    if (index < 0 || index > 1) return;
    updateCue(index);
    sources_[index].cue = sources_[index].targetCue;
}

void SpatialAudioProcessor::smoothCues(float sampleRate) {
    if (sampleRate != sampleRate_) setSampleRate(sampleRate);
    for (auto& rt : sources_) {
        spatial::smoothCueToward(rt.cue, rt.targetCue, smoothAlpha_);
    }
}

void SpatialAudioProcessor::processSource(int sourceIndex, float monoSample, float sampleRate,
                                          float* outLeft, float* outRight) {
    smoothCues(sampleRate);

    auto& rt = sources_[sourceIndex];
    const auto& cue = rt.cue;

    if (!cue.enabled) {
        *outLeft = 0.f;
        *outRight = 0.f;
        return;
    }

    rt.backDelayBuf[rt.backWrite] = monoSample;
    float dry = monoSample;
    if (cue.backDelaySec > 0.0001f) {
        const float delaySamples = cue.backDelaySec * sampleRate;
        dry = fractionalDelay(rt.backDelayBuf, rt.backWrite, delaySamples);
    }
    rt.backWrite = (rt.backWrite + 1) % kDelayLen;

    if (cue.rearDarkMix > 0.001f) {
        dry = lerp(dry, rt.rearDark.process(dry), cue.rearDarkMix);
    }
    if (cue.rearNotchMix > 0.001f) {
        dry = lerp(dry, rt.rearNotch.process(dry), cue.rearNotchMix);
    }

    const float low = rt.lpLow.process(dry) * cue.lowGain;
    const float mid = rt.lpMid.process(rt.hpMid.process(dry)) * cue.midGain;
    const float high = rt.hpHigh.process(dry) * cue.highGain * cue.airHighGain;

    const float master = cue.distGain * cue.rearAtten;

    float panL = cue.gainL;
    float panR = cue.gainR;
    float panLHigh = panL;
    float panRHigh = panR;
    float panLMid = panL;
    float panRMid = panR;
    float panLLow = panL;
    float panRLow = panR;

    if (rt.state.spatialFx) {
        spatial::blendTowardCenter(panLHigh, panRHigh, cue.highCenter);
        spatial::blendTowardCenter(panLMid, panRMid, cue.midCenter);
        spatial::widenFromCenter(panLLow, panRLow, cue.lowSpread);
    }

    auto applyShadow = [&](float l, float r, float contralateral) {
        if (!rt.state.spatialFx) return std::pair{l, r};
        if (l > r)
            r *= contralateral;
        else if (r > l)
            l *= contralateral;
        return std::pair{l, r};
    };

    float lowL = low * panLLow;
    float lowR = low * panRLow;
    float midL = mid * panLMid;
    float midR = mid * panRMid;
    float highL = high * panLHigh;
    float highR = high * panRHigh;

    std::tie(lowL, lowR) = applyShadow(lowL, lowR, cue.shadowSide);
    std::tie(midL, midR) = applyShadow(midL, midR, cue.shadowSide);
    std::tie(highL, highR) = applyShadow(highL, highR, cue.shadowHigh);

    lowL *= master;
    lowR *= master;
    midL *= master;
    midR *= master;
    highL *= master;
    highR *= master;

    if (cue.rearMono > 0.001f) {
        const float lowMono = (lowL + lowR) * 0.5f;
        lowL = lerp(lowL, lowMono, cue.rearMono);
        lowR = lerp(lowR, lowMono, cue.rearMono);
        const float midMono = (midL + midR) * 0.5f;
        midL = lerp(midL, midMono, cue.rearMono);
        midR = lerp(midR, midMono, cue.rearMono);
        const float highMono = (highL + highR) * 0.5f;
        highL = lerp(highL, highMono, cue.rearMono);
        highR = lerp(highR, highMono, cue.rearMono);
    }

    const int wi = rt.writeIndex;
    float outLowL = 0.f;
    float outLowR = 0.f;
    float outMidL = 0.f;
    float outMidR = 0.f;
    float outHighL = 0.f;
    float outHighR = 0.f;

    applyBandItd(lowL, lowR, cue.itdSeconds * cue.itdLowScale, sampleRate, rt.delayLLow, rt.delayRLow, wi, outLowL,
                 outLowR);
    applyBandItd(midL, midR, cue.itdSeconds * cue.itdMidScale, sampleRate, rt.delayLMid, rt.delayRMid, wi, outMidL,
                 outMidR);
    applyBandItd(highL, highR, cue.itdSeconds * cue.itdHighScale, sampleRate, rt.delayLHigh, rt.delayRHigh, wi,
                 outHighL, outHighR);
    rt.writeIndex = (wi + 1) % kDelayLen;

    float outL = outLowL + outMidL + outHighL;
    float outR = outLowR + outMidR + outHighR;

    const float directMono = (low + mid + high) * master;

    auto addFloorTap = [&](float tapGain, float tapDelaySec) {
        if (tapGain <= 0.001f || tapDelaySec <= 0.0001f) return;
        const int fd = static_cast<int>(tapDelaySec * sampleRate);
        float tap = readReflect(rt.floorBuf, rt.floorWrite, fd);
        tap = rt.floorTapDark.process(tap);
        outL += tap * panLLow * tapGain;
        outR += tap * panRLow * tapGain;
    };

    if (cue.floorTapGain > 0.001f) {
        rt.floorBuf[rt.floorWrite] = directMono;
        addFloorTap(cue.floorTapGain, cue.floorTapDelaySec);
        addFloorTap(cue.floorTap2Gain, cue.floorTap2DelaySec);
        addFloorTap(cue.floorTap3Gain, cue.floorTap3DelaySec);
        rt.floorWrite = (rt.floorWrite + 1) % kReflectLen;
    }

    if (cue.ceilingTapGain > 0.001f && cue.ceilingTapDelaySec > 0.0001f) {
        rt.ceilingBuf[rt.ceilingWrite] = directMono;
        const int cd = static_cast<int>(cue.ceilingTapDelaySec * sampleRate);
        float tap = readReflect(rt.ceilingBuf, rt.ceilingWrite, cd);
        tap = rt.ceilingTapBright.process(tap);
        rt.ceilingWrite = (rt.ceilingWrite + 1) % kReflectLen;

        float cL = panLHigh;
        float cR = panRHigh;
        spatial::blendTowardCenter(cL, cR, 0.7f);
        outL += tap * cL * cue.ceilingTapGain;
        outR += tap * cR * cue.ceilingTapGain;
    }

    *outLeft = outL;
    *outRight = outR;
}
