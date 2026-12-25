#pragma once

#include <citylab/CityLab.h>

#include "Animation.h"
#include "Layout.h"

namespace team14 {

struct CraneState {
    float panDeg = 0.0f;        // Joint 1: turret pan about +y
    float boomPitchDeg = 0.0f;  // Joint 2: main boom pitch about local +x
    float headPitchDeg = 0.0f;  // Joint 3: camera gimbal pitch about local +x
};

struct DroneState {
    glm::vec3 position{0.0f, 12.0f, 36.0f};
    float yawDeg = 0.0f;
    float pitchDeg = 0.0f;
    float rollDeg = 0.0f;
    float rotorAngleDeg = 0.0f;
};

void drawDiveCamCrane(const CraneState& state);
void drawPatrolDrone(const DroneState& state);
void drawTippingBucket(float angleDeg);
void drawHallSlidingDoors(const SiteLayout& site, float openOffset);
void drawFloatingBuoys(const SiteLayout& site, float timeSec);
void drawSpringboardDive(const SiteLayout& site, const DiveKeyframe& dive);

}  // namespace team14
