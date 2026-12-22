#include "CoolingSpray.h"

#include <cmath>

#include <citylab/CityLab.h>

namespace team25 {
namespace {

constexpr float kNozzleHeight = 0.92f;                  // m
constexpr float kBasinHalfWidth = 0.94f;                // m
constexpr float kStepSeconds = 1.0f / 120.0f;
constexpr glm::vec3 kAcceleration{0.35f, -9.81f, 0.0f};  // wind and gravity, m/s²
constexpr float kMinSpeed = 2.4f, kMaxSpeed = 3.3f;      // m/s
constexpr float kMinTilt = 8.0f, kMaxTilt = 19.0f;       // degrees from vertical
constexpr float kMinLifetime = 0.42f, kMaxLifetime = 0.66f;  // s

}  // namespace

void CoolingSpray::init(citylab::Context& ctx) {
    basin_ = {3.60f, 0.0f, -0.285f * ctx.plot().depth};
    ctx.addCollider(basin_ + glm::vec3(-kBasinHalfWidth, 0.0f, -kBasinHalfWidth),
                    basin_ + glm::vec3(kBasinHalfWidth, 1.0f, kBasinHalfWidth));
    reset();
}

void CoolingSpray::respawn(Particle& particle) {
    auto sample = [this](float low, float high) {
        return std::uniform_real_distribution<float>(low, high)(random_);
    };
    const float azimuth = sample(0.0f, 6.2831853f);
    const float tilt = glm::radians(sample(kMinTilt, kMaxTilt));
    const float speed = sample(kMinSpeed, kMaxSpeed);
    const float horizontal = speed * std::sin(tilt);
    particle = {basin_ + glm::vec3(0.0f, kNozzleHeight, 0.0f),
                {horizontal * std::cos(azimuth), speed * std::cos(tilt), horizontal * std::sin(azimuth)},
                0.0f, sample(kMinLifetime, kMaxLifetime)};
}

void CoolingSpray::reset() {
    random_.seed(25);
    for (auto& particle : particles_) respawn(particle);
    // Start with a spread of ages, including immediately after F8.
    for (int i = 0; i < 95; ++i) step(kStepSeconds);
}

void CoolingSpray::step(float dt) {
    for (auto& particle : particles_) {
        particle.velocity += kAcceleration * dt;
        particle.position += particle.velocity * dt;
        particle.age += dt;
        if (particle.age >= particle.lifetime) respawn(particle);
    }
}

void CoolingSpray::update(float dt) {
    while (dt > kStepSeconds) {
        step(kStepSeconds);
        dt -= kStepSeconds;
    }
    if (dt > 0.0f) step(dt);
}

void CoolingSpray::drawFixture() const {
    using namespace citylab::shapes;
    glPushMatrix();
    glTranslatef(basin_.x, basin_.y, basin_.z);
    glColor3f(0.27f, 0.34f, 0.35f);
    glTranslatef(0.0f, 0.13f, 0.0f);
    box(2.0f * kBasinHalfWidth, 0.26f, 2.0f * kBasinHalfWidth);
    glTranslatef(0.0f, 0.132f, 0.0f);
    glColor3f(0.15f, 0.48f, 0.59f);
    plane(1.66f, 1.66f);
    glColor3f(0.56f, 0.65f, 0.67f);
    cylinder(0.13f, kNozzleHeight - 0.262f, 12);
    glPopMatrix();
}

void CoolingSpray::drawParticles() const {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT);
    glDisable(GL_LIGHTING);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    for (const auto& particle : particles_) {
        const float youth = 1.0f - particle.age / particle.lifetime;
        const glm::vec3 tail = particle.position - particle.velocity * (0.034f * youth + 0.015f);
        glColor3f(0.30f, 0.61f, 0.81f);
        glVertex3fv(glm::value_ptr(tail));
        glColor3f(0.30f + 0.60f * youth, 0.66f + 0.31f * youth, 1.0f);
        glVertex3fv(glm::value_ptr(particle.position));
    }
    glEnd();
    glPopAttrib();
}

}  // namespace team25
