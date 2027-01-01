#pragma once

#include <array>
#include <cmath>
#include <random>
#include <citylab/CityLab.h>

namespace team26 {

struct WindParticle {
    glm::vec3 position, velocity;
    float age, lifetime;
};

struct WindParticles {
    static constexpr unsigned seed = 2602;
    static constexpr float gravity = 3.0f;
    static constexpr float wind = 4.0f;
    std::array<WindParticle, 160> dust{};
    std::minstd_rand random{seed};
    glm::vec3 source{};
    glm::vec2 tower{};
};

inline void emitDust(WindParticles& system, WindParticle& p) {
    auto sample = [&](float low, float high) {
        return std::uniform_real_distribution<float>(low, high)(system.random);
    };
    constexpr float fullTurn = 6.2831853f;
    constexpr float maxTiltRadians = 0.6f;
    constexpr float minSpeed = 2, maxSpeed = 4;
    constexpr float minLifetime = 1.2f, maxLifetime = 2.2f;
    const float azimuth = sample(0, fullTurn);
    const float tilt = sample(0, maxTiltRadians);
    const float speed = sample(minSpeed, maxSpeed);
    const float lateral = speed * std::sin(tilt);
    p.velocity = {lateral * std::cos(azimuth), speed * std::cos(tilt), lateral * std::sin(azimuth)};
    p.position = system.source + glm::vec3(sample(-1, 1), 0, sample(-0.5f, 0.5f));
    p.age = 0;
    p.lifetime = sample(minLifetime, maxLifetime);
}

inline void updateWindParticles(WindParticles& system, const citylab::Frame& frame, float windYawDegrees) {
    const float yaw = glm::radians(windYawDegrees);
    const glm::vec3 acceleration{system.wind * std::sin(yaw), -system.gravity, system.wind * std::cos(yaw)};
    // Recycle flakes before they enter the central turbine pedestal.
    constexpr float clearance = 1.95f;
    for (auto& p : system.dust) {
        p.age += frame.dt;
        p.velocity += acceleration * frame.dt;
        p.position += p.velocity * frame.dt;
        const glm::vec2 offset = glm::vec2(p.position.x, p.position.z) - system.tower;
        if (p.age >= p.lifetime || p.position.y < 0.1f || glm::dot(offset, offset) < clearance * clearance)
            emitDust(system, p);
    }
}

inline void resetWindParticles(WindParticles& system) {
    system.random.seed(system.seed);
    for (auto& p : system.dust) emitDust(system, p);
    // Start with dust already airborne and stagger subsequent births.
    citylab::Frame step{};
    step.dt = 0.05f;
    for (int i = 0; i < 50; ++i) updateWindParticles(system, step, 0);
}

inline void initWindParticles(WindParticles& system, float halfWidth, float halfDepth) {
    system.tower = {0, -halfDepth * 0.24f};
    system.source = {-halfWidth * 0.3f, 0.15f, -halfDepth * 0.4f};
    resetWindParticles(system);
}

inline void drawWindParticles(const WindParticles& system) {
    glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);
    glBegin(GL_TRIANGLES);
    for (const auto& p : system.dust) {
        const float age = p.age / p.lifetime;
        const float r = 0.085f - 0.06f * age;
        glColor3f(0.94f, 0.65f + 0.23f * age, 0.28f + 0.4f * age);
        const auto& v = p.position;
        // Two crossing flakes keep the plume visible from the path and the ground.
        glVertex3f(v.x-r, v.y-r, v.z);
        glVertex3f(v.x+r, v.y-r, v.z);
        glVertex3f(v.x, v.y+r, v.z);
        glVertex3f(v.x, v.y-r, v.z-r);
        glVertex3f(v.x, v.y-r, v.z+r);
        glVertex3f(v.x, v.y+r, v.z);
    }
    glEnd();
    glPopAttrib();
}

}  // namespace team26
