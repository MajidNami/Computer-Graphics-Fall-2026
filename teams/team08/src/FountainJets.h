#pragma once

// Phase 2, section 5: the particle system. The fountain on the plaza gets
// real jets: one tall jet from the nozzle in the bowl and eight arcing jets
// from the rim of the basin, aimed at the centre.
//
// Every particle is moved with Euler's method, once per sub-step h <= dt:
//     a   = g + k (w - v)            gravity, plus drag towards the wind velocity w
//     p' = p + h v,    v' = v + h a
// A fixed pool of kJetParticles: a particle that falls into the water or
// lives out its (random) life is emitted again, so the count never grows.
// Speed, direction and life are random in fixed ranges; a droplet shrinks
// and turns from white foam to blue water with its age.

#include <random>
#include <vector>

#include <glm/glm.hpp>

namespace team08 {

constexpr int kCentralParticles = 160;
constexpr int kRingJets = 8;
constexpr int kParticlesPerRingJet = 25;
constexpr int kJetParticles = kCentralParticles + kRingJets * kParticlesPerRingJet;  // 360

constexpr float kGravity = 9.81f;                          // m/s^2, downwards
constexpr float kDragPerSecond = 0.35f;                    // k, 1/s
constexpr float kWindX = 0.8f, kWindZ = 0.4f;              // w = (0.8, 0, 0.4) m/s: a light breeze
constexpr float kMaxEulerStep = 1.0f / 60.0f;              // s

class FountainJets {
public:
    void init() { reset(); }
    void update(float dt);
    void reset();
    // In the fountain frame. `eye` is the camera position in the same frame
    // (the droplets turn to face it); `brightness` dims them at night.
    void draw(const glm::vec3& eye, float brightness) const;
    int count() const { return static_cast<int>(particles_.size()); }

private:
    struct Particle {
        glm::vec3 position{0.0f};  // fountain frame, metres
        glm::vec3 velocity{0.0f};  // m/s
        float age = 0.0f;          // s; negative = still waiting in the nozzle
        float life = 1.0f;         // s
        int jet = 0;               // -1 = the central jet, 0..7 = a rim jet
    };
    void emit(Particle& p);
    void step(Particle& p, float h);

    std::vector<Particle> particles_;
    std::mt19937 random_;
};

}  // namespace team08
