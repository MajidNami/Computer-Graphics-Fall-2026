#pragma once

// Phase 2 - particle system: a fixed pool of droplets, an emitter that gives every new droplet a
// random direction, speed and lifetime, and explicit Euler integration with dt = frame.dt.
//
// Per particle and per frame:   x <- x + v * dt        (position with the OLD velocity)
//                               v <- v + a(v) * dt     a(v) = g - kDrag * (v - wind)
// The pool never grows: dead droplets are re-used, so the count cannot run away.

#include <random>
#include <vector>

#include <glm/glm.hpp>

namespace team24 {

namespace sprinkler {
// Where the sprinkler stands: on the front-west lawn, in view of the gate (plot-local metres).
constexpr float kPosX_m = -23.0f;
constexpr float kPosZ_m = 35.0f;
constexpr float kNozzleHeight_m = 0.55f;

constexpr float kHeadTurnRate_degPerS = 36.0f;  // one full turn every 10 s

// Emitter ranges (each droplet draws one random value from its range).
constexpr float kEmitRate_perS = 240.0f;
constexpr float kSpeedMin_mPerS = 5.5f, kSpeedMax_mPerS = 7.5f;
constexpr float kElevationMin_deg = 38.0f, kElevationMax_deg = 52.0f;
constexpr float kAzimuthJitter_deg = 6.0f;
constexpr float kLifeMin_s = 0.9f, kLifeMax_s = 1.4f;

// Accelerations.
constexpr float kGravity_mPerS2 = 9.81f;                     // g = (0, -9.81, 0)
constexpr float kDrag_perS = 0.5f;                           // a_drag = -kDrag * (v - wind)
constexpr float kWindX_mPerS = 1.8f, kWindZ_mPerS = 0.6f;    // air velocity that the droplets relax to

// Look.
constexpr float kSizeNew_m = 0.14f, kSizeOld_m = 0.05f;      // quad edge at age 0 and at end of life
constexpr float kAlphaNew = 0.85f, kAlphaOld = 0.15f;
constexpr int kMaxParticles = 360;                           // pool size = hard cap (4 vertices each)
}  // namespace sprinkler

struct Particle {
    glm::vec3 position{0.0f};
    glm::vec3 velocity{0.0f};
    float age = 0.0f;
    float life = 1.0f;
    bool alive = false;
};

class Sprinkler {
public:
    Sprinkler();

    void update(float dt, bool emitting);
    void reset();
    void setCameraPosition(const glm::vec3& cam) { camera_ = cam; }

    // Opaque hardware (base + turning head).
    void drawHardware() const;
    // Droplets as camera-facing quads; call in the blended pass with lighting off.
    void drawParticles() const;

    int liveCount() const;
    float headAngleDeg() const { return headAngle_deg_; }
    const std::vector<Particle>& particles() const { return pool_; }

private:
    void spawn();

    std::vector<Particle> pool_;
    std::mt19937 rng_;
    float emitCarry_ = 0.0f;       // fractional droplets not yet emitted
    float headAngle_deg_ = 0.0f;   // azimuth of the nozzle
    glm::vec3 camera_{0.0f, 2.0f, 60.0f};
};

}  // namespace team24
