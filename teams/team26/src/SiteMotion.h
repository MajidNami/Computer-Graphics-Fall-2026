#pragma once

// Hatch, anemometer and windsocks. The entrance barrier lives at the gate.

#include <array>
#include <cmath>

#include <citylab/CityLab.h>

#include "Furniture.h"
#include "Motion.h"

namespace team26 {

inline constexpr float kHatchClosed = 35.0f;
inline constexpr float kHatchOpen = 110.0f;  // 75 degrees about the hinge
inline constexpr float kHatchSeconds = 1.6f;
inline constexpr int kHatchKey = 'h';

inline constexpr float kAnemometerDegreesPerSecond = 140.0f;
inline constexpr float kWindsockAmplitude = 28.0f;
inline constexpr float kWindsockPeriod = 2.6f;

struct SiteMotion {
    Sweep hatch;
    bool hatchOpen = false;
    float anemometer = 0.0f;

    void reset() {
        hatch.setHome(kHatchClosed);
        hatch.duration = kHatchSeconds;
        hatchOpen = false;
        anemometer = 0.0f;
    }

    void toggleHatch() {
        hatchOpen = !hatchOpen;
        hatch.duration = kHatchSeconds;
        hatch.start(hatchOpen ? kHatchOpen : kHatchClosed);
    }

    void advance(float dt, double time) {
        (void)time;
        hatch.advance(dt);
        anemometer += kAnemometerDegreesPerSecond * dt;
        if (anemometer > 360.0f) anemometer -= 360.0f;
    }
};

inline void onSiteKey(SiteMotion& motion, int key) {
    if (key == kHatchKey) motion.toggleHatch();
}

inline void drawAnemometer(const SiteMotion& motion) {
    const glm::vec3 base{30.0f, 0.0f, 18.0f};
    furnitureBox({base.x, 1.6f, base.z}, {0.12f, 3.2f, 0.12f}, kMetal);
    glPushMatrix();
    glTranslatef(base.x, 3.3f, base.z);
    glRotatef(motion.anemometer, 0.0f, 1.0f, 0.0f);
    for (int cup = 0; cup < 3; ++cup) {
        glPushMatrix();
        glRotatef(120.0f * cup, 0.0f, 1.0f, 0.0f);
        furnitureBox({0.55f, 0.0f, 0.0f}, {1.1f, 0.06f, 0.06f}, kMetal);
        glTranslatef(1.05f, 0.0f, 0.0f);
        glColor3f(0.75f, 0.78f, 0.80f);
        citylab::shapes::sphere(0.22f, 8, 6);
        glPopMatrix();
    }
    glPopMatrix();
}

inline void drawWindsocks(double time) {
    constexpr std::array<glm::vec3, 4> kPoles{{
        {-14.0f, 0.0f, 34.0f}, {14.0f, 0.0f, 34.0f},
        {-14.0f, 0.0f, 18.0f}, {14.0f, 0.0f, 18.0f}
    }};
    constexpr std::array<float, 4> kPhase{{0.0f, 1.57f, 3.14f, 4.71f}};
    const float omega = 6.2831853f / kWindsockPeriod;
    for (std::size_t i = 0; i < kPoles.size(); ++i) {
        const float swing = kWindsockAmplitude * std::sin(omega * static_cast<float>(time) + kPhase[i]);
        const glm::vec3 pole = kPoles[i];
        furnitureBox({pole.x, 1.7f, pole.z}, {0.10f, 3.4f, 0.10f}, kMetal);
        glPushMatrix();
        glTranslatef(pole.x, 3.5f, pole.z);
        glRotatef(swing, 0.0f, 0.0f, 1.0f);
        glTranslatef(0.7f, 0.0f, 0.0f);
        glRotatef(90.0f, 0.0f, 0.0f, 1.0f);
        glColor3f(0.86f, 0.45f, 0.16f);
        citylab::shapes::cone(0.28f, 1.3f, 8);
        glPopMatrix();
    }
}

inline void drawSiteMotion(const SiteMotion& motion, double time) {
    drawAnemometer(motion);
    drawWindsocks(time);
}

}  // namespace team26
