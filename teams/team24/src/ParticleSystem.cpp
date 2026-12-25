#include "ParticleSystem.h"

#include <algorithm>
#include <cmath>

#include <citylab/CityLab.h>

#include "MotionMath.h"
#include "PrisonTypes.h"

namespace team24 {

using namespace citylab;

namespace {
constexpr unsigned kSeed = 24024u;  // fixed seed: the same show after every F8
float uniform(std::mt19937& rng, float lo, float hi) {
    return std::uniform_real_distribution<float>(lo, hi)(rng);
}
}  // namespace

Sprinkler::Sprinkler() : pool_(static_cast<size_t>(sprinkler::kMaxParticles)), rng_(kSeed) {}

void Sprinkler::reset() {
    for (Particle& p : pool_) p.alive = false;
    rng_.seed(kSeed);
    emitCarry_ = 0.0f;
    headAngle_deg_ = 0.0f;
}

// The emitter: a random direction (azimuth jitter + elevation), speed and life for each new droplet.
void Sprinkler::spawn() {
    for (Particle& p : pool_) {
        if (p.alive) continue;
        const float az = (headAngle_deg_ + uniform(rng_, -sprinkler::kAzimuthJitter_deg, sprinkler::kAzimuthJitter_deg)) *
                         motion::kDegToRad;
        const float el = uniform(rng_, sprinkler::kElevationMin_deg, sprinkler::kElevationMax_deg) * motion::kDegToRad;
        const float speed = uniform(rng_, sprinkler::kSpeedMin_mPerS, sprinkler::kSpeedMax_mPerS);
        const glm::vec3 dir{std::sin(az) * std::cos(el), std::sin(el), std::cos(az) * std::cos(el)};
        p.position = {sprinkler::kPosX_m, sprinkler::kNozzleHeight_m, sprinkler::kPosZ_m};
        p.velocity = dir * speed;
        p.age = 0.0f;
        p.life = uniform(rng_, sprinkler::kLifeMin_s, sprinkler::kLifeMax_s);
        p.alive = true;
        return;
    }
    // pool full: the droplet is simply not emitted, so the cap holds.
}

void Sprinkler::update(float dt, bool emitting) {
    headAngle_deg_ = motion::wrapDegrees(headAngle_deg_ + sprinkler::kHeadTurnRate_degPerS * dt);

    if (emitting) {
        emitCarry_ += sprinkler::kEmitRate_perS * dt;
        while (emitCarry_ >= 1.0f) {
            spawn();
            emitCarry_ -= 1.0f;
        }
    } else {
        emitCarry_ = 0.0f;
    }

    const glm::vec3 gravity{0.0f, -sprinkler::kGravity_mPerS2, 0.0f};
    const glm::vec3 wind{sprinkler::kWindX_mPerS, 0.0f, sprinkler::kWindZ_mPerS};
    for (Particle& p : pool_) {
        if (!p.alive) continue;
        // explicit Euler: position first (with the old velocity), then velocity
        p.position += p.velocity * dt;
        const glm::vec3 acceleration = gravity - sprinkler::kDrag_perS * (p.velocity - wind);
        p.velocity += acceleration * dt;
        p.age += dt;
        if (p.age >= p.life || p.position.y <= 0.03f) p.alive = false;  // old, or landed on the lawn
    }
}

int Sprinkler::liveCount() const {
    int n = 0;
    for (const Particle& p : pool_) n += p.alive ? 1 : 0;
    return n;
}

void Sprinkler::drawHardware() const {
    glPushMatrix();
    glTranslatef(sprinkler::kPosX_m, 0.0f, sprinkler::kPosZ_m);

    // fixed base: a short steel stand-pipe with a concrete collar
    glColor3fv(palette::kConcreteDark);
    shapes::cylinder(0.22f, 0.08f, 10, true);
    glColor3fv(palette::kSteelDark);
    shapes::cylinder(0.09f, 0.34f, 8, true);

    // turning head (level 2): yaw about the stand-pipe axis
    glPushMatrix();
    glTranslatef(0.0f, 0.34f, 0.0f);
    glRotatef(headAngle_deg_, 0.0f, 1.0f, 0.0f);
    glColor3fv(palette::kIronPicket);
    shapes::cylinder(0.12f, 0.12f, 8, true);
    // nozzle arm (level 3): tilted up by the mean elevation, hinged at the head
    glPushMatrix();
    glTranslatef(0.0f, 0.10f, 0.0f);
    glRotatef(-45.0f, 1.0f, 0.0f, 0.0f);
    glColor3fv(palette::kSafetyYellow);
    glTranslatef(0.0f, 0.0f, 0.12f);
    glScalef(0.07f, 0.07f, 0.26f);
    shapes::box(1.0f, 1.0f, 1.0f);
    glPopMatrix();
    glPopMatrix();

    glPopMatrix();
}

void Sprinkler::drawParticles() const {
    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    glBegin(GL_QUADS);
    for (const Particle& p : pool_) {
        if (!p.alive) continue;
        const float u = std::min(1.0f, p.age / p.life);  // 0 = just born, 1 = about to die
        const float half = 0.5f * motion::lerp(sprinkler::kSizeNew_m, sprinkler::kSizeOld_m, u);
        const float alpha = motion::lerp(sprinkler::kAlphaNew, sprinkler::kAlphaOld, u);
        // the colour shifts from clear blue to white foam with age
        glColor4f(motion::lerp(0.45f, 0.92f, u), motion::lerp(0.75f, 0.96f, u), 1.0f, alpha);

        // camera-facing quad: right = up x toCamera, up' = toCamera x right
        glm::vec3 toCam = camera_ - p.position;
        const float len = glm::length(toCam);
        toCam = len > 1e-4f ? toCam / len : glm::vec3{0.0f, 0.0f, 1.0f};
        glm::vec3 right = glm::cross(glm::vec3{0.0f, 1.0f, 0.0f}, toCam);
        const float rl = glm::length(right);
        right = rl > 1e-4f ? right / rl : glm::vec3{1.0f, 0.0f, 0.0f};
        const glm::vec3 up = glm::cross(toCam, right);
        const glm::vec3 r = right * half, v = up * half;
        const glm::vec3 a = p.position - r - v, b = p.position + r - v, c = p.position + r + v, d = p.position - r + v;
        glVertex3f(a.x, a.y, a.z);
        glVertex3f(b.x, b.y, b.z);
        glVertex3f(c.x, c.y, c.z);
        glVertex3f(d.x, d.y, d.z);
    }
    glEnd();
    glPopAttrib();
}

}  // namespace team24
