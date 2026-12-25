#include "Particles.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace team15 {
namespace {
constexpr unsigned seed = 1405u;
constexpr float maxStepSeconds = 0.05f;  // keeps Euler stable after a long frame
constexpr int puffCorners = 6;
}  // namespace

ParticleSystem::ParticleSystem() : rng_(seed) {}

void ParticleSystem::addEmitter(const EmitterConfig& config) {
    Emitter e;
    e.config = config;
    e.pool.assign(static_cast<size_t>(config.capacity), Particle{});
    emitters_.push_back(std::move(e));
}

void ParticleSystem::reset() {
    rng_.seed(seed);
    for (Emitter& e : emitters_) {
        for (Particle& p : e.pool) p.alive = false;
        e.carry = 0.0f;
    }
}

void ParticleSystem::warmUp(float seconds, const Wind& wind) {
    constexpr float step = 1.0f / 60.0f;
    for (float t = 0.0f; t < seconds; t += step) update(step, wind);
}

float ParticleSystem::uniform(float lo, float hi) {
    return std::uniform_real_distribution<float>(lo, hi)(rng_);
}

void ParticleSystem::spawn(Emitter& emitter, Particle& p, float dt) {
    const EmitterConfig& c = emitter.config;
    // A random direction inside a cone around the axis (uniform on the cap).
    const float cosMax = std::cos(c.coneHalfAngleDeg / kDegPerRad);
    const float cosT = 1.0f - uniform(0.0f, 1.0f) * (1.0f - cosMax);
    const float sinT = std::sqrt(std::max(0.0f, 1.0f - cosT * cosT));
    const float phi = uniform(0.0f, 2.0f * kPi);
    const glm::vec3 a = glm::normalize(c.axis);
    const glm::vec3 helper = std::fabs(a.y) < 0.99f ? glm::vec3(0, 1, 0) : glm::vec3(1, 0, 0);
    const glm::vec3 u = glm::normalize(glm::cross(helper, a));
    const glm::vec3 v = glm::cross(a, u);
    const glm::vec3 dir = u * (sinT * std::cos(phi)) + v * (sinT * std::sin(phi)) + a * cosT;

    p.velocity = dir * uniform(c.speedMin, c.speedMax);
    p.life = uniform(c.lifeMin, c.lifeMax);
    const float r = c.emitRadiusMeters * std::sqrt(uniform(0.0f, 1.0f));
    const float ang = uniform(0.0f, 2.0f * kPi);
    p.position = c.position + glm::vec3(r * std::cos(ang), 0.0f, r * std::sin(ang));
    // Born somewhere inside this frame, so a stream is smooth and not in bursts.
    const float inFrame = uniform(0.0f, dt);
    p.position += p.velocity * inFrame;
    p.age = inFrame;
    p.alive = true;
}

void ParticleSystem::update(float dt, const Wind& wind) {
    dt = std::min(dt, maxStepSeconds);
    if (dt <= 0.0f) return;
    for (Emitter& e : emitters_) {
        const EmitterConfig& c = e.config;
        // Move the live particles: a = g + buoyancy + drag * (wind - v), then Euler.
        const glm::vec3 windVelocity = wind.velocity * c.windInfluence;
        for (Particle& p : e.pool) {
            if (!p.alive) continue;
            const glm::vec3 acceleration = glm::vec3(0.0f, -gravityMetersPerSecond2 + c.buoyancy, 0.0f) +
                                           c.dragPerSecond * (windVelocity - p.velocity);
            p.velocity += acceleration * dt;
            p.position += p.velocity * dt;
            p.age += dt;
            if (p.age >= p.life || p.position.y < c.killBelowY) p.alive = false;
        }
        // Emit new ones into free slots; when the pool is full, emission waits.
        e.carry += c.spawnPerSecond * dt;
        for (Particle& p : e.pool) {
            if (e.carry < 1.0f) break;
            if (p.alive) continue;
            spawn(e, p, dt);
            e.carry -= 1.0f;
        }
        e.carry = std::min(e.carry, 1.0f);
    }
}

int ParticleSystem::aliveCount() const {
    int n = 0;
    for (const Emitter& e : emitters_)
        for (const Particle& p : e.pool) n += p.alive ? 1 : 0;
    return n;
}

int ParticleSystem::capacity() const {
    int n = 0;
    for (const Emitter& e : emitters_) n += static_cast<int>(e.pool.size());
    return n;
}

void ParticleSystem::drawGroup(const citylab::Frame& frame, bool soft) const {
    for (const Emitter& e : emitters_) {
        const EmitterConfig& c = e.config;
        if (c.soft != soft) continue;
        for (const Particle& p : e.pool) {
            if (!p.alive) continue;
            const float u = std::clamp(p.age / p.life, 0.0f, 1.0f);
            const float size = c.sizeStart + (c.sizeEnd - c.sizeStart) * u;
            const float alpha = c.alphaStart + (c.alphaEnd - c.alphaStart) * u;
            glColor4f(c.colorStart.r + (c.colorEnd.r - c.colorStart.r) * u,
                      c.colorStart.g + (c.colorEnd.g - c.colorStart.g) * u,
                      c.colorStart.b + (c.colorEnd.b - c.colorStart.b) * u, alpha);
            // A quad that faces the viewer: right and up are perpendicular to the view line.
            glm::vec3 toCamera = frame.cameraPosition - p.position;
            if (glm::dot(toCamera, toCamera) < 1e-6f) continue;
            toCamera = glm::normalize(toCamera);
            glm::vec3 right = glm::cross(glm::vec3(0, 1, 0), toCamera);
            right = glm::dot(right, right) < 1e-6f ? glm::vec3(1, 0, 0) : glm::normalize(right);
            const glm::vec3 up = glm::cross(toCamera, right);
            glNormal3f(toCamera.x, toCamera.y, toCamera.z);
            if (soft) {
                glBegin(GL_POLYGON);
                for (int k = 0; k < puffCorners; ++k) {
                    const float a = 2.0f * kPi * (static_cast<float>(k) + 0.5f) / static_cast<float>(puffCorners);
                    const glm::vec3 v = p.position + (right * std::cos(a) + up * std::sin(a)) * size;
                    glVertex3f(v.x, v.y, v.z);
                }
                glEnd();
            } else {
                const glm::vec3 r = right * size, w = up * size;
                const glm::vec3 corner[4] = {p.position - r, p.position - w, p.position + r, p.position + w};
                glBegin(GL_QUADS);
                for (const glm::vec3& v : corner) glVertex3f(v.x, v.y, v.z);
                glEnd();
            }
        }
    }
}

void ParticleSystem::draw(const citylab::Frame& frame) const {
    drawGroup(frame, false);  // opaque droplets first
    // Translucent puffs: blend, do not write depth, restore afterwards.
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    drawGroup(frame, true);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

}  // namespace team15
