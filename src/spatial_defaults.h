#pragma once

#include "spatial_types.h"

namespace spatial_defaults {

inline SpatialSourceState makeSourceA() {
    SpatialSourceState s{};
    s.position = {2.8f, 0.f, 2.5f};
    s.frequency = 220.f;
    s.volume = 0.58f;
    s.enabled = true;
    s.spatialFx = true;
    s.useWav = false;
    return s;
}

inline SpatialSourceState makeSourceB() {
    SpatialSourceState s{};
    s.position = {-2.8f, 0.f, 2.5f};
    s.frequency = 277.18f;
    s.volume = 0.58f;
    s.enabled = true;
    s.spatialFx = true;
    s.useWav = false;
    return s;
}

} // namespace spatial_defaults
