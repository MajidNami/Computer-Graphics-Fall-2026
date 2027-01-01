#include "FountainJets.h"

#include <algorithm>
#include <cmath>

#include <citylab/CityLab.h>

#include "Animation.h"
#include "Layout.h"

namespace team08 {

namespace {
constexpr unsigned kSeed = 20261213u;  // the same droplets after every reset (F8)
constexpr float kDegrees = anim::kPi / 180.0f;

// The central jet, from the nozzle in the bowl.
constexpr float kCentralSpeedMin = 6.0f, kCentralSpeedMax = 7.0f;  // m/s
constexpr float kCentralSpreadDegrees = 5.0f;                      // half-angle of the cone round +y
constexpr float kCentralLifeMin = 1.2f, kCentralLifeMax = 1.6f;    // s

// The rim jets, aimed at the centre.
constexpr float kRingNozzleRadius = kFountainRadius - 0.5f;
constexpr float kRingNozzleY = 0.75f;
constexpr float kRingSpeedMin = 4.3f, kRingSpeedMax = 4.9f;        // m/s
constexpr float kRingElevationMin = 52.0f, kRingElevationMax = 60.0f;  // degrees above horizontal
constexpr float kRingAimJitter = 3.0f;                             // degrees, left or right of the centre
constexpr float kRingLifeMin = 0.6f, kRingLifeMax = 1.0f;          // s

// Size (half the side of the billboard) and colour over a droplet's life.
constexpr float kSizeYoung = 0.11f, kSizeOld = 0.04f;  // m
const glm::vec3 kFoam(0.92f, 0.97f, 1.0f), kWater(0.35f, 0.62f, 0.92f);
constexpr float kAlphaYoung = 0.9f, kAlphaOld = 0.45f;

float uniform(std::mt19937& random, float lo, float hi) {
    return std::uniform_real_distribution<float>(lo, hi)(random);
}
}  // namespace

void FountainJets::reset() {
    random_.seed(kSeed);
    particles_.assign(kJetParticles, Particle{});
    for (int i = 0; i < kJetParticles; ++i) {
        Particle& p = particles_[i];
        p.jet = i < kCentralParticles ? -1 : (i - kCentralParticles) / kParticlesPerRingJet;
        emit(p);
        p.age = -uniform(random_, 0.0f, p.life);  // staggered start: the jets build up smoothly
    }
}

void FountainJets::emit(Particle& p) {
    p.age = 0.0f;
    if (p.jet < 0) {
        const float speed = uniform(random_, kCentralSpeedMin, kCentralSpeedMax);
        const float tilt = uniform(random_, 0.0f, kCentralSpreadDegrees) * kDegrees;
        const float around = uniform(random_, 0.0f, 2.0f * anim::kPi);
        p.position = glm::vec3(0.0f, kFountainNozzleY, 0.0f);
        p.velocity = speed * glm::vec3(std::sin(tilt) * std::cos(around), std::cos(tilt),
                                       std::sin(tilt) * std::sin(around));
        p.life = uniform(random_, kCentralLifeMin, kCentralLifeMax);
    } else {
        const float slot = static_cast<float>(p.jet) * 2.0f * anim::kPi / kRingJets;
        const float aim = slot + uniform(random_, -kRingAimJitter, kRingAimJitter) * kDegrees;
        const float elevation = uniform(random_, kRingElevationMin, kRingElevationMax) * kDegrees;
        const float speed = uniform(random_, kRingSpeedMin, kRingSpeedMax);
        p.position = glm::vec3(kRingNozzleRadius * std::sin(slot), kRingNozzleY, kRingNozzleRadius * std::cos(slot));
        // Horizontally towards the centre: -(sin aim, cos aim).
        p.velocity = speed * glm::vec3(-std::cos(elevation) * std::sin(aim), std::sin(elevation),
                                       -std::cos(elevation) * std::cos(aim));
        p.life = uniform(random_, kRingLifeMin, kRingLifeMax);
    }
}

void FountainJets::step(Particle& p, float h) {
    // a = g + k (w - v): gravity, and drag that pulls the droplet's velocity towards the wind's.
    const glm::vec3 a(kDragPerSecond * (kWindX - p.velocity.x), -kGravity - kDragPerSecond * p.velocity.y,
                      kDragPerSecond * (kWindZ - p.velocity.z));
    p.position += h * p.velocity;  // explicit Euler: position with the old velocity ...
    p.velocity += h * a;           // ... then velocity with the acceleration
    p.age += h;
}

void FountainJets::update(float dt) {
    for (Particle& p : particles_) {
        if (p.age < 0.0f) {  // still waiting for its first launch
            p.age += dt;
            if (p.age >= 0.0f) emit(p);
            continue;
        }
        for (float left = dt; left > 0.0f; left -= kMaxEulerStep) step(p, std::min(left, kMaxEulerStep));

        const float r = std::sqrt(p.position.x * p.position.x + p.position.z * p.position.z);
        const bool inBowl = p.velocity.y < 0.0f && r < kFountainBowlRadius && p.position.y < kFountainBowlWaterY;
        const bool inBasin = r < kFountainRadius - 0.3f && p.position.y < kFountainWaterY;
        if (p.age >= p.life || inBowl || inBasin || p.position.y < 0.0f) emit(p);  // recycled, never added
    }
}

void FountainJets::draw(const glm::vec3& eye, float brightness) const {
    // Camera-facing squares: one pair of axes for the whole fountain, at
    // right angles to the line from the jets to the eye (no glGet, which
    // would make the driver wait for the graphics card).
    glm::vec3 toEye = eye - glm::vec3(0.0f, kFountainNozzleY, 0.0f);
    toEye = glm::length(toEye) > 0.01f ? glm::normalize(toEye) : glm::vec3(0.0f, 0.0f, 1.0f);
    glm::vec3 right = glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), toEye);
    right = glm::length(right) > 0.01f ? glm::normalize(right) : glm::vec3(1.0f, 0.0f, 0.0f);
    const glm::vec3 up = glm::cross(toEye, right);

    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);  // translucent droplets do not hide each other

    glBegin(GL_QUADS);
    for (const Particle& p : particles_) {
        if (p.age < 0.0f) continue;
        const float f = std::min(p.age / p.life, 1.0f);  // 0 = just emitted, 1 = end of life
        const float s = kSizeYoung + (kSizeOld - kSizeYoung) * f;
        const glm::vec3 c = brightness * (kFoam + (kWater - kFoam) * f);
        glColor4f(c.x, c.y, c.z, kAlphaYoung + (kAlphaOld - kAlphaYoung) * f);
        const glm::vec3 a = p.position - s * right - s * up, b = p.position + s * right - s * up;
        const glm::vec3 c2 = p.position + s * right + s * up, d = p.position - s * right + s * up;
        glVertex3f(a.x, a.y, a.z);
        glVertex3f(b.x, b.y, b.z);
        glVertex3f(c2.x, c2.y, c2.z);
        glVertex3f(d.x, d.y, d.z);
    }
    glEnd();
    glPopAttrib();
}

}  // namespace team08
