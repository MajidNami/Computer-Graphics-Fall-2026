#pragma once

#include <cstdint>
#include <random>
#include <vector>

#include <citylab/CityLab.h>

#include "Palette.h"

namespace team14 {

struct EmitterConfig {
    int poolSize = 160;
    glm::vec3 origin{0.0f};
    glm::vec3 direction{0.0f, 1.0f, 0.0f};  // unit mean emission direction
    float coneHalfAngleRad = 0.35f;
    float minSpeed = 4.5f;
    float maxSpeed = 6.5f;
    float minLife = 1.0f;
    float maxLife = 1.6f;
    float startSize = 0.11f;
    float endSize = 0.04f;
    float floorY = 0.5f;  // recycle when y <= floorY
    glm::vec3 gravity{0.0f, -9.81f, 0.0f};
    glm::vec3 wind{0.6f, 0.0f, 0.4f};
    float drag = 0.20f;
    Color startColor{0.45f, 0.85f, 1.00f, 0.85f};
    Color endColor{0.92f, 0.98f, 1.00f, 0.0f};
    bool continuous = true;
    uint32_t seed = 1401u;
};

struct Particle {
    glm::vec3 pos{0.0f};
    glm::vec3 vel{0.0f};
    float age = 0.0f;
    float life = 1.0f;
    bool alive = false;
};

class ParticleSystem {
public:
    void init(const EmitterConfig& config);
    void reset();
    void prewarm();
    void emitBurst(int count);
    void update(float dt, bool emitEnabled);
    void draw() const;
    int aliveCount() const;

private:
    void spawn(Particle& p);

    EmitterConfig cfg_;
    std::vector<Particle> pool_;
    std::mt19937 rng_{1401u};
};

}  // namespace team14
