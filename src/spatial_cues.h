#pragma once

#include "math3d.h"
#include "spatial_types.h"

#include <cmath>

struct SpatialCue {
    float gainL = 0.5f;
    float gainR = 0.5f;
    float lowGain = 1.f;
    float midGain = 1.f;
    float highGain = 1.f;
    float airHighGain = 1.f;
    float highCenter = 0.f;
    float midCenter = 0.f;
    float lowSpread = 0.f;
    float itdSeconds = 0.f;
    float itdLowScale = 0.32f;
    float itdMidScale = 0.72f;
    float itdHighScale = 1.f;
    float distGain = 1.f;
    float rearAtten = 1.f;
    float rearMono = 0.f;
    float rearDarkMix = 0.f;
    float rearNotchMix = 0.f;
    float backDelaySec = 0.f;
    float shadowSide = 1.f;
    float shadowHigh = 1.f;
    float floorTapGain = 0.f;
    float floorTapDelaySec = 0.f;
    float floorTap2Gain = 0.f;
    float floorTap2DelaySec = 0.f;
    float floorTap3Gain = 0.f;
    float floorTap3DelaySec = 0.f;
    float ceilingTapGain = 0.f;
    float ceilingTapDelaySec = 0.f;
    bool enabled = false;
};

namespace spatial {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kSpeedOfSound = 343.f;
constexpr float kHeadRadius = 0.0875f;
constexpr float kMinDist = 0.25f;
constexpr float kMaxDist = 14.f;
constexpr float kRefDist = 1.5f;
constexpr float kMaxItd = 0.00112f;
constexpr float kCeilingY = 3.2f;
constexpr float kSpeakerAngle = 0.7853982f;

inline float smooth01(float x) {
    x = clampf(x, 0.f, 1.f);
    return x * x * (3.f - 2.f * x);
}

inline void headRelativeXZ(const Vec3& delta, float listenerYaw, float& headX, float& headZ) {
    const float c = std::cos(listenerYaw);
    const float s = std::sin(listenerYaw);
    headX = delta.x * c + delta.z * s;
    headZ = -delta.x * s + delta.z * c;
}

inline void blendTowardCenter(float& gL, float& gR, float amount) {
    const float mid = (gL + gR) * 0.5f;
    gL = lerp(gL, mid, amount);
    gR = lerp(gR, mid, amount);
}

inline void widenFromCenter(float& gL, float& gR, float amount) {
    const float mid = (gL + gR) * 0.5f;
    gL = lerp(gL, gL + (gL - mid) * 0.55f, amount);
    gR = lerp(gR, gR + (gR - mid) * 0.55f, amount);
    const float n = 1.f / std::sqrt(gL * gL + gR * gR + 1e-8f);
    gL *= n;
    gR *= n;
}

inline void normalizeBandGains(float& low, float& mid, float& high) {
    const float avg = (low + mid + high) / 3.f;
    if (avg > 1.05f) {
        const float s = 1.f / avg;
        low *= s;
        mid *= s;
        high *= s;
    }
}

inline float woodworthItd(float azimuth) {
    return (kHeadRadius / kSpeedOfSound) * (azimuth + std::sin(azimuth));
}

inline float airAbsorptionHighGain(float horizDist) {
    const float ratio = horizDist / kRefDist;
    if (ratio <= 1.f) return 1.f;
    const float excess = ratio - 1.f;
    return clampf(std::exp(-excess * 0.38f), 0.42f, 1.f);
}

inline void speakerPan(float azimuth, float horizDist, float elevation, float volume, float& outL, float& outR,
                      float& outItd) {
    const float sLx = -std::sin(kSpeakerAngle);
    const float sLz = std::cos(kSpeakerAngle);
    const float sRx = std::sin(kSpeakerAngle);
    const float sRz = std::cos(kSpeakerAngle);

    const float dx = std::sin(azimuth);
    const float dz = std::cos(azimuth);

    float gL = dx * sLx + dz * sLz;
    float gR = dx * sRx + dz * sRz;
    gL = std::fmax(0.f, gL);
    gR = std::fmax(0.f, gR);

    if (gL < 1e-4f && gR < 1e-4f) {
        gL = gR = 0.5f;
    } else {
        constexpr float kIld = 2.85f;
        if (gL > gR)
            gR = std::pow(gR, kIld);
        else
            gL = std::pow(gL, kIld);
    }

    const float norm = 1.f / std::sqrt(gL * gL + gR * gR + 1e-8f);
    outL = gL * norm * volume;
    outR = gR * norm * volume;

    float itd = woodworthItd(azimuth);
    const float elevScale = clampf(std::cos(elevation), 0.12f, 1.f);
    itd *= elevScale;
    const float distScale = clampf(kRefDist / horizDist, 0.3f, 1.f);
    itd *= distScale;
    outItd = clampf(itd, -kMaxItd, kMaxItd);
}

inline void smoothCueToward(SpatialCue& cur, const SpatialCue& target, float alpha) {
    auto blend = [&](float& c, float t) { c = lerp(c, t, alpha); };
    blend(cur.gainL, target.gainL);
    blend(cur.gainR, target.gainR);
    blend(cur.lowGain, target.lowGain);
    blend(cur.midGain, target.midGain);
    blend(cur.highGain, target.highGain);
    blend(cur.airHighGain, target.airHighGain);
    blend(cur.highCenter, target.highCenter);
    blend(cur.midCenter, target.midCenter);
    blend(cur.lowSpread, target.lowSpread);
    blend(cur.itdSeconds, target.itdSeconds);
    blend(cur.itdLowScale, target.itdLowScale);
    blend(cur.itdMidScale, target.itdMidScale);
    blend(cur.itdHighScale, target.itdHighScale);
    blend(cur.distGain, target.distGain);
    blend(cur.rearAtten, target.rearAtten);
    blend(cur.rearMono, target.rearMono);
    blend(cur.rearDarkMix, target.rearDarkMix);
    blend(cur.rearNotchMix, target.rearNotchMix);
    blend(cur.backDelaySec, target.backDelaySec);
    blend(cur.shadowSide, target.shadowSide);
    blend(cur.shadowHigh, target.shadowHigh);
    blend(cur.floorTapGain, target.floorTapGain);
    blend(cur.floorTapDelaySec, target.floorTapDelaySec);
    blend(cur.floorTap2Gain, target.floorTap2Gain);
    blend(cur.floorTap2DelaySec, target.floorTap2DelaySec);
    blend(cur.floorTap3Gain, target.floorTap3Gain);
    blend(cur.floorTap3DelaySec, target.floorTap3DelaySec);
    blend(cur.ceilingTapGain, target.ceilingTapGain);
    blend(cur.ceilingTapDelaySec, target.ceilingTapDelaySec);
    cur.enabled = target.enabled;
}

inline SpatialCue computeCue(const Vec3& src, const SpatialListener& listener, float volume, bool enabled,
                             bool spatialFx) {
    SpatialCue cue{};
    if (!enabled) return cue;
    cue.enabled = true;

    const Vec3 delta = src - listener.position;
    const Vec3 dir = delta.normalized();
    const float directLen = clampf(delta.length(), kMinDist, kMaxDist);

    float headX = 0.f;
    float headZ = 0.f;
    headRelativeXZ(delta, listener.yawRadians, headX, headZ);
    const float horizDist = clampf(std::sqrt(headX * headX + headZ * headZ), kMinDist, kMaxDist);
    cue.distGain = kRefDist / horizDist;

    const float azimuth = std::atan2(headX, headZ);
    const float elevation = std::asin(clampf(-dir.y, -1.f, 1.f));
    const float elevDeg = elevation * 57.2958f;

    speakerPan(azimuth, horizDist, elevation, volume, cue.gainL, cue.gainR, cue.itdSeconds);
    cue.itdLowScale = 0.32f;
    cue.itdMidScale = 0.72f;
    cue.itdHighScale = 1.f;
    cue.airHighGain = airAbsorptionHighGain(horizDist);

    if (!spatialFx) {
        cue.itdSeconds = 0.f;
        return cue;
    }

    const float behind = clampf(-headZ / horizDist, 0.f, 1.f);
    const float behindSq = behind * behind;
    const float ahead = clampf(headZ / horizDist, 0.f, 1.f);

    cue.rearAtten = lerp(1.f, 0.28f, behindSq);
    cue.rearMono = behindSq * 0.93f;
    cue.rearDarkMix = behindSq * 0.42f;
    cue.rearNotchMix = behindSq * 0.38f;
    cue.backDelaySec = behind * 0.0023f;

    if (ahead > 0.25f) {
        const float centered = smooth01(1.f - std::fabs(std::sin(azimuth)) / 0.95f);
        const float focus = smooth01((ahead - 0.25f) / 0.75f) * centered;
        blendTowardCenter(cue.gainL, cue.gainR, focus * 0.40f);
    }

    const float up = smooth01(clampf(elevDeg / 55.f, 0.f, 1.f));
    const float down = smooth01(clampf(-elevDeg / 40.f, 0.f, 1.f));
    const float heightM = std::fmax(0.f, listener.position.y - src.y);

    cue.lowGain = lerp(1.f, 1.75f, down);
    cue.midGain = lerp(1.f, 0.80f, up);
    cue.highGain = lerp(1.f, 0.38f, down) * lerp(1.f, 1.9f, up);
    normalizeBandGains(cue.lowGain, cue.midGain, cue.highGain);

    cue.highCenter = up * up * 0.88f;
    cue.midCenter = up * 0.48f;
    cue.lowSpread = down * 0.75f;

    const float lateral = std::fabs(clampf(std::sin(azimuth) * 1.15f, -1.f, 1.f));
    cue.shadowSide = lerp(1.f, 0.45f, lateral * lateral);
    cue.shadowHigh = lerp(1.f, 0.28f, lateral * lateral * lateral);

    const float frontMask = smooth01(clampf((headZ / horizDist + 0.1f) / 1.1f, 0.f, 1.f));
    const float heightMask = cue.rearAtten * frontMask;
    const float reflDist = clampf(cue.distGain, 0.18f, 1.f);

    if (heightM > 0.08f) {
        const float bounceLen = std::sqrt(horizDist * horizDist + (2.f * heightM) * (2.f * heightM));
        float extra = bounceLen - directLen;
        if (extra < 0.0004f) {
            extra = (2.f * heightM) / kSpeedOfSound;
        }
        cue.floorTapDelaySec = clampf(extra, 0.0004f, 0.075f);
        const float heightFactor = smooth01(heightM / 2.5f);
        const float baseGain = heightFactor * heightFactor * 0.20f * volume * heightMask * reflDist;
        cue.floorTapGain = baseGain;
        cue.floorTap2DelaySec = clampf(cue.floorTapDelaySec * 1.55f, 0.0004f, 0.11f);
        cue.floorTap2Gain = baseGain * 0.38f;
        cue.floorTap3DelaySec = clampf(cue.floorTapDelaySec * 2.25f, 0.0004f, 0.14f);
        cue.floorTap3Gain = baseGain * 0.16f;
    }

    if (heightM > 0.35f) {
        const float toCeiling = std::fmax(0.12f, kCeilingY - src.y);
        const float ceilBounce = std::sqrt(horizDist * horizDist + (2.f * toCeiling) * (2.f * toCeiling));
        float extra = ceilBounce - directLen;
        if (extra < 0.0004f) {
            extra = (2.f * toCeiling) / kSpeedOfSound;
        }
        cue.ceilingTapDelaySec = clampf(extra, 0.0004f, 0.09f);
        cue.ceilingTapGain = smooth01((heightM - 0.35f) / 1.8f) * 0.15f * volume * heightMask * reflDist;
    }

    return cue;
}

} // namespace spatial
