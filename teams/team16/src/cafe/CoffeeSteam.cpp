#include "cafe/CoffeeSteam.h"

#include <citylab/CityLab.h>
#include <algorithm>
#include <cmath>

namespace team16 {
namespace {
constexpr float GRAVITY = -9.81f;
constexpr float BUOYANCY = 10.20f;
constexpr float DRAG = 0.85f;
constexpr float WIND_X = 0.18f;
constexpr float WIND_Z = -0.06f;
constexpr float PI = 3.14159265f;

// Three soft, perpendicular fans give each particle volume from any view.
void drawSoftParticle(float x, float y, float z, float size, float alpha) {
    const float corners[3][4][3] = {
        {{-1,-1,0},{1,-1,0},{1,1,0},{-1,1,0}},
        {{0,-1,-1},{0,-1,1},{0,1,1},{0,1,-1}},
        {{-1,0,-1},{1,0,-1},{1,0,1},{-1,0,1}}
    };
    for (const auto& plane : corners) {
        for (int i = 0; i < 4; ++i) {
            glColor4f(0.88f, 0.91f, 0.91f, alpha);
            glVertex3f(x, y, z);
            glColor4f(0.88f, 0.91f, 0.91f, 0.0f);
            for (int j : {i, (i + 1) % 4})
                glVertex3f(x + size * plane[j][0], y + size * plane[j][1],
                           z + size * plane[j][2]);
        }
    }
}
} // namespace

float CoffeeSteam::randomRange(float low, float high) {
    return std::uniform_real_distribution<float>(low, high)(random_);
}

void CoffeeSteam::spawn(Particle& p, float x, float y, float z) {
    p.x = x + randomRange(-0.04f, 0.04f);
    p.y = y;
    p.z = z + randomRange(-0.04f, 0.04f);
    p.vx = randomRange(-0.16f, 0.16f);
    p.vy = randomRange(0.65f, 1.05f);
    p.vz = randomRange(-0.12f, 0.12f);
    p.age = 0.0f;
    p.lifetime = randomRange(0.8f, 1.55f);
    p.active = true;
}

void CoffeeSteam::integrate(Particle& p, float dt) {
    // Euler integration with gravity, buoyancy and drag relative to the wind.
    p.vx += DRAG * (WIND_X - p.vx) * dt;
    p.vy += (GRAVITY + BUOYANCY - DRAG * p.vy) * dt;
    p.vz += DRAG * (WIND_Z - p.vz) * dt;
    p.x += p.vx * dt;
    p.y += p.vy * dt;
    p.z += p.vz * dt;
    p.age += dt;
}

void CoffeeSteam::update(float dt, float x, float y, float z, bool emitting) {
    if (dt <= 0.0f) return;
    if (emitting && !emitting_) {
        // Start with particles spread across their lifetimes.
        for (Particle& p : particles_) {
            spawn(p, x, y, z);
            float age = randomRange(0.0f, p.lifetime);
            while (age > 0.0f) {
                const float step = std::min(age, 0.025f);
                integrate(p, step);
                age -= step;
            }
        }
    }
    emitting_ = emitting;
    float remaining = dt;
    while (remaining > 0.0f) {
        const float step = std::min(remaining, 0.025f);
        for (Particle& p : particles_) {
            if (!p.active) continue;
            integrate(p, step);
            if (p.age >= p.lifetime) {
                if (emitting) spawn(p, x, y, z);
                else p.active = false;
            }
        }
        remaining -= step;
    }
}

void CoffeeSteam::reset() {
    particles_ = {};
    random_.seed(42);
    emitting_ = false;
}

void CoffeeSteam::draw() const {
    glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glBegin(GL_TRIANGLES);
    for (const Particle& p : particles_) {
        if (!p.active) continue;
        const float t = std::clamp(p.age / p.lifetime, 0.0f, 1.0f);
        const float alpha = 0.22f * std::sin(PI * t);
        drawSoftParticle(p.x, p.y, p.z, 0.035f + 0.065f * t, alpha);
    }
    glEnd();
    glPopAttrib();
}

} // namespace team16
