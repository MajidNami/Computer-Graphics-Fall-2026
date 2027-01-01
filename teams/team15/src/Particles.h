#pragma once
// A small particle system: emitters spawn particles with random direction,
// speed and life; every frame they move with explicit Euler under gravity,
// buoyancy, wind drag. Dead particles are recycled, so the count is bounded.
#include <random>
#include <vector>

#include "Layout.h"
#include "Wind.h"

namespace team15 {

inline constexpr float gravityMetersPerSecond2 = 9.81f;

struct EmitterConfig {
    glm::vec3 position{0.0f};  // m, plot-local
    glm::vec3 axis{0.0f, 1.0f, 0.0f};
    float emitRadiusMeters = 0.05f;
    float coneHalfAngleDeg = 10.0f;
    float speedMin = 1.0f, speedMax = 2.0f;  // m/s
    float lifeMin = 1.0f, lifeMax = 2.0f;    // s
    float sizeStart = 0.1f, sizeEnd = 0.1f;  // half width of the quad, m
    Color colorStart{1, 1, 1}, colorEnd{1, 1, 1};
    float alphaStart = 1.0f, alphaEnd = 1.0f;
    float buoyancy = 0.0f;       // extra upward acceleration, m/s^2
    float dragPerSecond = 0.0f;  // pulls the velocity towards the wind
    float windInfluence = 1.0f;  // 0 = ignores the wind
    float spawnPerSecond = 30.0f;
    int capacity = 64;           // hard limit on live particles
    float killBelowY = -100.0f;  // a particle under this height dies (water hits the basin)
    bool soft = false;           // true: round translucent puff, false: opaque diamond
};

class ParticleSystem {
public:
    ParticleSystem();
    void addEmitter(const EmitterConfig& config);
    void reset();  // empties every emitter and restarts the random sequence
    void warmUp(float seconds, const Wind& wind);  // so the system starts full
    void update(float dt, const Wind& wind);
    void draw(const citylab::Frame& frame) const;
    int aliveCount() const;
    int capacity() const;
    size_t emitterCount() const { return emitters_.size(); }
    // Lets a moving nozzle (a rotating sprinkler) aim its emitter every frame.
    void setEmitterAxis(size_t index, const glm::vec3& axis) { emitters_[index].config.axis = axis; }

private:
    struct Particle {
        glm::vec3 position{0.0f}, velocity{0.0f};
        float age = 0.0f, life = 1.0f;
        bool alive = false;
    };
    struct Emitter {
        EmitterConfig config;
        std::vector<Particle> pool;
        float carry = 0.0f;  // fraction of a particle still owed
    };

    float uniform(float lo, float hi);
    void spawn(Emitter& emitter, Particle& p, float dt);
    void drawGroup(const citylab::Frame& frame, bool soft) const;

    std::vector<Emitter> emitters_;
    std::mt19937 rng_;
};

}  // namespace team15
