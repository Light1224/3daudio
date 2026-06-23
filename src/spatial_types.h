#pragma once

#include "math3d.h"

struct StereoGains {
    float left = 1.f;
    float right = 1.f;
};

struct SpatialSourceState {
    Vec3 position{1.5f, 0.f, 0.f};
    float frequency = 220.f;
    float volume = 0.5f;
    bool enabled = true;
    bool spatialFx = true;
    bool useWav = false;
    char wavPath[384]{};
};

struct SpatialListener {
    Vec3 position{0.f, 0.f, 0.f};
    float yawRadians = 0.f;
};
