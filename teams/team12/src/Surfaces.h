#pragma once

#include "Geometry.h"

namespace team12 {

inline constexpr int basinSlices = 24;
inline constexpr int canopySteps = 10;

struct Canopy {
    StripMesh clothFront, clothBack;
    glm::vec3 midpoint{};
};

StripMesh makeFountainBasin();
Canopy makeEntranceCanopy(glm::vec2 size);
void drawSurfaceMarker(glm::vec3 position);

}  // namespace team12
