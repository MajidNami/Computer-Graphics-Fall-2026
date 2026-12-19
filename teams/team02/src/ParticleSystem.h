#pragma once
// A small particle system: an emitter, a fixed pool of particles and an
// explicit-Euler integrator. Used by the fountain and by the sprinklers.

#include <random>

#include "Config.h"

namespace team02 {

// Everything that describes one emitter. All lengths in metres, times in
// seconds, accelerations in m/s^2. The values live in Config.h.
struct EmitterSpec {
    glm::vec3 position;        // where a particle is born (local frame of the system)
    float     spawnRadius;     // birth point is scattered inside this horizontal disc (m)
    float     muzzleOffset;    // birth point is moved this far along the nozzle azimuth (m)
    float     startAimDeg;     // aim at the start / after reset (degrees about y)
    float     spinDegPerSec;   // the aim turns at this rate (0 = fixed nozzles)
    int       nozzles;         // equally spaced azimuth directions (1 = all round)
    Range     azimuthDeg;      // random azimuth added to the nozzle direction
    Range     elevationDeg;    // random angle above the horizon
    Range     speed;           // random launch speed (m/s)
    Range     lifeSec;         // random life span (s)
    float     ratePerSec;      // particles born per second
    glm::vec3 gravity;         // m/s^2
    glm::vec3 wind;            // m/s^2, constant push
    float     dragPerSec;      // acceleration = -dragPerSec * velocity
    float     floorY;          // a particle dies when it falls below this height
    float     sizeStart, sizeEnd;      // half-size of a droplet at birth / at the end of its life (m)
    Rgb       colorYoung, colorOld;    // colour at birth / at the end of its life
    int       maxParticles;    // size of the pool: the count never grows
    unsigned  seed;
};

class ParticleSystem {
public:
    void init(const EmitterSpec& spec);

    // Empties the pool, restarts the random numbers and runs a short warm-up,
    // so the spray is already flowing when the plot (re)starts.
    void reset();

    // Moves every particle one Euler step and gives birth to new ones.
    void update(float dt);

    // The direction the first nozzle currently points in (degrees about y).
    float aimDeg() const { return aimDeg_; }

    // Draws every live particle as a small tetrahedron (12 vertices each),
    // unlit, in the current local frame.
    void draw() const;

    int aliveCount() const;

private:
    struct Particle {
        glm::vec3 position{0.0f};
        glm::vec3 velocity{0.0f};
        float age = 0.0f;
        float life = 1.0f;
        bool  alive = false;
    };

    float random(const Range& r);
    void  spawn(Particle& p);
    void  step(float dt);

    EmitterSpec spec_{};
    std::vector<Particle> pool_;
    std::mt19937 rng_;
    float aimDeg_ = 0.0f;
    float bornDebt_ = 0.0f;   // fraction of a particle still owed to the emitter
    int   nextSlot_ = 0;      // where to start looking for a free slot
    int   birthCount_ = 0;    // picks the nozzle of the next particle
};

}  // namespace team02
