#pragma once

#include "Landscape.h"
#include "Pitch.h"
#include "ParkingTrip.h"

namespace team12 {

void drawStadiumShadows(const StadiumLayout& layout, const StadiumGrounds& grounds, const citylab::Frame& frame,
                        const ParkingCarPose& car, const std::array<glm::vec3,2>& entryArm,
                        glm::vec3 craneHead, const glm::mat4& dish, float night, bool hasStencil);
void drawPitchShadows(const StadiumLayout& layout, const PitchScene& pitch, glm::vec3 craneHead,
                      float night, bool hasStencil);

}  // namespace team12
