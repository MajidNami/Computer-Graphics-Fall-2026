#include "Particles.h"

#include <algorithm>
#include <cmath>

#include "Palette.h"
#include "Primitives.h"

namespace team29 {

namespace {

constexpr float kPi = 3.14159265358979f;
constexpr float kMaxStepDt = 0.05f;  // clamp dt spikes to keep Euler stable

Rgb lerpRgb(const Rgb& a, const Rgb& b, float t) {
    const float u = std::clamp(t, 0.0f, 1.0f);
    return {a.r + (b.r - a.r) * u, a.g + (b.g - a.g) * u, a.b + (b.b - a.b) * u};
}

}  // namespace

void FountainSystem::spawn(Particle& p, int nozzleIndex) {
    std::uniform_real_distribution<float> speedDist(kMinSpeed, kMaxSpeed);
    std::uniform_real_distribution<float> lifeDist(kMinLifetime, kMaxLifetime);
    std::uniform_real_distribution<float> spreadDist(-0.22f, 0.22f);
    std::uniform_real_distribution<float> sizeDist(0.07f, 0.11f);

    const float angle = (2.0f * kPi * static_cast<float>(nozzleIndex)) / static_cast<float>(kNozzleCount);
    const float ca = std::cos(angle);
    const float sa = std::sin(angle);

    p.pos = {center_.x + kNozzleRingRadius * ca, center_.y + kNozzleHeight, center_.z + kNozzleRingRadius * sa};

    // Jet arcs upward and slightly inward toward the central emblem mast, with
    // random angular spread around each nozzle.
    const float radialOut = -0.18f + spreadDist(rng_);
    const float tangential = spreadDist(rng_) * 0.8f;
    glm::vec3 dir{ca * radialOut - sa * tangential, 1.0f, sa * radialOut + ca * tangential};
    dir = glm::normalize(dir);

    p.vel = dir * speedDist(rng_);
    p.age = 0.0f;
    p.lifetime = lifeDist(rng_);
    p.baseSize = sizeDist(rng_);
}

void FountainSystem::reset(const glm::vec3& center) {
    center_ = center;
    rng_.seed(2929u);
    nextNozzle_ = 0;
    particles_.resize(kParticleCount);

    // Pre-warm particles across staggered ages so the fountain is immediately
    // full and continuous at t = 0 and right after F8.
    for (int i = 0; i < kParticleCount; ++i) {
        spawn(particles_[i], i % kNozzleCount);
        const float preAge = (static_cast<float>(i) / static_cast<float>(kParticleCount)) * particles_[i].lifetime;
        const int steps = 12;
        const float stepDt = preAge / static_cast<float>(steps);
        const glm::vec3 gravityWind{kWindAccelX, kGravityY, kWindAccelZ};
        for (int s = 0; s < steps; ++s) {
            const glm::vec3 accel = gravityWind - kDragCoeff * particles_[i].vel;
            particles_[i].vel += accel * stepDt;
            particles_[i].pos += particles_[i].vel * stepDt;
            particles_[i].age += stepDt;
        }
    }
}

void FountainSystem::update(float dt) {
    if (dt <= 0.0f) return;
    const float h = std::min(dt, kMaxStepDt);
    const glm::vec3 gravityWind{kWindAccelX, kGravityY, kWindAccelZ};

    for (Particle& p : particles_) {
        // Euler integration with gravity + wind + linear air drag.
        const glm::vec3 accel = gravityWind - kDragCoeff * p.vel;
        p.vel += accel * h;
        p.pos += p.vel * h;
        p.age += h;

        if (p.age >= p.lifetime || p.pos.y < center_.y + kBasinY) {
            spawn(p, nextNozzle_);
            nextNozzle_ = (nextNozzle_ + 1) % kNozzleCount;
        }
    }
}

void FountainSystem::draw() const {
    constexpr Rgb kFoam{0.85f, 0.96f, 1.00f};
    constexpr Rgb kAqua{0.16f, 0.62f, 0.82f};
    constexpr Rgb kMist{0.68f, 0.86f, 0.94f};

    for (const Particle& p : particles_) {
        const float alpha = std::clamp(p.age / p.lifetime, 0.0f, 1.0f);

        // Colour shifts from bright foam at birth -> rich aqua -> pale mist.
        const Rgb color = alpha < 0.5f ? lerpRgb(kFoam, kAqua, alpha * 2.0f)
                                       : lerpRgb(kAqua, kMist, (alpha - 0.5f) * 2.0f);

        // Size grows smoothly then shrinks to zero at the end of life.
        const float sizeScale = 0.45f + 0.75f * std::sin(kPi * alpha);
        const float s = p.baseSize * sizeScale;

        // Principle of Animation (Squash & Stretch): droplets stretch vertically
        // in proportion to vertical speed and squash slightly near the apex.
        const float speedFactor = std::clamp(std::fabs(p.vel.y) / kMaxSpeed, 0.0f, 1.0f);
        const float stretchY = 0.85f + 1.15f * speedFactor;
        const float squashXZ = 1.0f / std::sqrt(stretchY);

        paint(color);
        glPushMatrix();
        glTranslatef(p.pos.x, p.pos.y, p.pos.z);
        prim::block(s * squashXZ, s * stretchY, s * squashXZ);
        glPopMatrix();
    }
}

}  // namespace team29
