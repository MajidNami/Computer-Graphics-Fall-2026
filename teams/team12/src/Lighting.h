#pragma once

#include "StadiumLayout.h"

namespace team12 {

void applyBoothLight(float night);
float stadiumNightStrength(float daylight);
glm::vec3 pitchFloodlightPosition(const StadiumLayout& layout);
glm::vec3 entranceLampPosition(const StadiumLayout& layout);
void applyStadiumLights(const StadiumLayout& layout, float night, const glm::mat4& lensFrame,
                        float celebration, float pulse, int spotlightStudy);

}  // namespace team12
