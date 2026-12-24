#pragma once

// Dust and leaves. windYawDegrees is the nacelle heading in degrees.

#include <citylab/CityLab.h>

namespace team26 {

struct WindParticles {};

inline void initWindParticles(WindParticles&, float halfWidth, float halfDepth) {
    (void)halfWidth;
    (void)halfDepth;
}

inline void resetWindParticles(WindParticles&) {}

inline void updateWindParticles(WindParticles&, const citylab::Frame&, float windYawDegrees) {
    (void)windYawDegrees;
}

inline void drawWindParticles(const WindParticles&) {}

}  // namespace team26
