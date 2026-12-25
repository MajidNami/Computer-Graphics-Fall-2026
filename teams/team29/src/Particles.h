#pragma once

// Recycled-water eco-fountain particle system around the plaza landmark.
// Fixed pool of 180 particles integrated with Euler's method using frame.dt,
// driven by gravity + wind + linear air drag, with age-dependent colour,
// size, and velocity-based squash-and-stretch.

#include <random>
#include <vector>

#include <citylab/CityLab.h>

namespace team29 {

struct Particle {
    glm::vec3 pos{0.0f};
    glm::vec3 vel{0.0f};
    float age = 0.0f;
    float lifetime = 1.0f;
    float baseSize = 0.09f;
};

class FountainSystem {
public:
    // Named physical constants (SI units).
    static constexpr int kParticleCount = 180;
    static constexpr int kNozzleCount = 6;
    static constexpr float kNozzleRingRadius = 1.55f;   // m
    static constexpr float kNozzleHeight = 0.65f;       // m above ground
    static constexpr float kBasinY = 0.62f;             // m (plinth top)
    static constexpr float kMinSpeed = 5.2f;            // m/s
    static constexpr float kMaxSpeed = 6.8f;            // m/s
    static constexpr float kMinLifetime = 1.0f;         // s
    static constexpr float kMaxLifetime = 1.5f;         // s
    static constexpr float kDragCoeff = 0.35f;          // 1/s
    static constexpr float kGravityY = -9.81f;          // m/s^2
    static constexpr float kWindAccelX = 1.20f;         // m/s^2
    static constexpr float kWindAccelZ = -0.40f;        // m/s^2

    void reset(const glm::vec3& center);
    void update(float dt);
    void draw() const;

private:
    void spawn(Particle& p, int nozzleIndex);

    glm::vec3 center_{0.0f};
    std::vector<Particle> particles_;
    std::mt19937 rng_{2929u};
    int nextNozzle_ = 0;
};

}  // namespace team29
