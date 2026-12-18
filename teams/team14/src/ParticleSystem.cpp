#include "ParticleSystem.h"

#include <algorithm>
#include <cmath>

#include "Primitives.h"

namespace team14 {

namespace {

constexpr float kTwoPi = 6.28318530718f;

}  // namespace

void ParticleSystem::init(const EmitterConfig& config) {
    cfg_ = config;
    pool_.assign(static_cast<size_t>(std::max(1, cfg_.poolSize)), Particle{});
    reset();
}

void ParticleSystem::reset() {
    rng_.seed(cfg_.seed);
    for (Particle& p : pool_) {
        p.alive = false;
        p.age = 0.0f;
    }
    if (cfg_.continuous) {
        prewarm();
    }
}

void ParticleSystem::prewarm() {
    // Stagger initial ages so all pool particles are alive and distributed from frame 0.
    const size_t n = pool_.size();
    for (size_t i = 0; i < n; ++i) {
        spawn(pool_[i]);
        const float frac = static_cast<float>(i) / static_cast<float>(n);
        const float step = 0.04f;
        const float targetAge = frac * pool_[i].life * 0.85f;
        for (float t = 0.0f; t < targetAge; t += step) {
            const float h = std::min(step, targetAge - t);
            const glm::vec3 acc = cfg_.gravity + cfg_.wind - cfg_.drag * pool_[i].vel;
            pool_[i].vel += acc * h;
            pool_[i].pos += pool_[i].vel * h;
            pool_[i].age += h;
            if (pool_[i].pos.y <= cfg_.floorY) {
                spawn(pool_[i]);
                break;
            }
        }
    }
}

void ParticleSystem::spawn(Particle& p) {
    std::uniform_real_distribution<float> u01(0.0f, 1.0f);
    const float speed = cfg_.minSpeed + (cfg_.maxSpeed - cfg_.minSpeed) * u01(rng_);
    const float life = cfg_.minLife + (cfg_.maxLife - cfg_.minLife) * u01(rng_);

    // Sample a direction inside a cone around cfg_.direction.
    const glm::vec3 up = glm::normalize(cfg_.direction);
    const glm::vec3 ref = std::abs(up.y) < 0.9f ? glm::vec3{0.0f, 1.0f, 0.0f} : glm::vec3{1.0f, 0.0f, 0.0f};
    const glm::vec3 tangent = glm::normalize(glm::cross(ref, up));
    const glm::vec3 bitangent = glm::cross(up, tangent);

    const float phi = kTwoPi * u01(rng_);
    const float cosMin = std::cos(cfg_.coneHalfAngleRad);
    const float cosTheta = cosMin + (1.0f - cosMin) * u01(rng_);
    const float sinTheta = std::sqrt(std::max(0.0f, 1.0f - cosTheta * cosTheta));

    const glm::vec3 dir =
        up * cosTheta + (tangent * std::cos(phi) + bitangent * std::sin(phi)) * sinTheta;

    p.pos = cfg_.origin;
    p.vel = dir * speed;
    p.age = 0.0f;
    p.life = std::max(life, 0.1f);
    p.alive = true;
}

void ParticleSystem::emitBurst(int count) {
    int spawned = 0;
    for (Particle& p : pool_) {
        if (!p.alive) {
            spawn(p);
            if (++spawned >= count) break;
        }
    }
}

void ParticleSystem::update(float dt, bool emitEnabled) {
    const float clampedDt = std::min(dt, 0.05f);
    if (clampedDt <= 0.0f) return;

    for (Particle& p : pool_) {
        if (!p.alive) {
            if (cfg_.continuous && emitEnabled) {
                spawn(p);
            }
            continue;
        }

        const glm::vec3 acc = cfg_.gravity + cfg_.wind - cfg_.drag * p.vel;
        p.vel += acc * clampedDt;
        p.pos += p.vel * clampedDt;
        p.age += clampedDt;

        if (p.age >= p.life || p.pos.y <= cfg_.floorY) {
            if (cfg_.continuous && emitEnabled) {
                spawn(p);
            } else {
                p.alive = false;
            }
        }
    }
}

void ParticleSystem::draw() const {
    beginTransparent(cfg_.startColor);
    glBegin(GL_TRIANGLES);
    for (const Particle& p : pool_) {
        if (!p.alive) continue;
        const float u = std::clamp(p.age / p.life, 0.0f, 1.0f);
        const float s = cfg_.startSize + (cfg_.endSize - cfg_.startSize) * u;
        const float r = cfg_.startColor.r + (cfg_.endColor.r - cfg_.startColor.r) * u;
        const float g = cfg_.startColor.g + (cfg_.endColor.g - cfg_.startColor.g) * u;
        const float b = cfg_.startColor.b + (cfg_.endColor.b - cfg_.startColor.b) * u;
        const float a = cfg_.startColor.a + (cfg_.endColor.a - cfg_.startColor.a) * u;
        glColor4f(r, g, b, a);

        // Compact 4-face tetrahedron (12 vertices per particle).
        const glm::vec3 v0{p.pos.x, p.pos.y + s, p.pos.z};
        const glm::vec3 v1{p.pos.x - s, p.pos.y - s * 0.6f, p.pos.z + s};
        const glm::vec3 v2{p.pos.x + s, p.pos.y - s * 0.6f, p.pos.z + s};
        const glm::vec3 v3{p.pos.x, p.pos.y - s * 0.6f, p.pos.z - s};

        glNormal3f(0.0f, 0.5f, 0.866f);
        glVertex3f(v0.x, v0.y, v0.z); glVertex3f(v1.x, v1.y, v1.z); glVertex3f(v2.x, v2.y, v2.z);
        glNormal3f(0.866f, 0.5f, -0.5f);
        glVertex3f(v0.x, v0.y, v0.z); glVertex3f(v2.x, v2.y, v2.z); glVertex3f(v3.x, v3.y, v3.z);
        glNormal3f(-0.866f, 0.5f, -0.5f);
        glVertex3f(v0.x, v0.y, v0.z); glVertex3f(v3.x, v3.y, v3.z); glVertex3f(v1.x, v1.y, v1.z);
        glNormal3f(0.0f, -1.0f, 0.0f);
        glVertex3f(v1.x, v1.y, v1.z); glVertex3f(v3.x, v3.y, v3.z); glVertex3f(v2.x, v2.y, v2.z);
    }
    glEnd();
    endTransparent();
}

int ParticleSystem::aliveCount() const {
    int count = 0;
    for (const Particle& p : pool_) {
        if (p.alive) ++count;
    }
    return count;
}

}  // namespace team14
