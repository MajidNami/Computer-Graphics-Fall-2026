#include "Particles.h"

#include <algorithm>
#include <cmath>
#include <glm/gtc/constants.hpp>

#include <citylab/CityLab.h>

namespace team12 {
namespace {

constexpr unsigned spraySeed = 1206;
constexpr double integrationStep = 0.01;  // Seconds.
constexpr float nozzleHeight = 0.86f;
constexpr float waterHeight = 0.48f;
constexpr float basinRadius = 2.45f;
constexpr float insideRadius = 2.21f;
constexpr int basinSlices = 12;
constexpr float minLifetime = 0.98f;
constexpr float maxLifetime = 1.24f;
constexpr float celebrationDuration = 2.2f;
constexpr glm::vec3 acceleration{0.65f, -9.81f, -0.25f}; // Wind and gravity, m/s².

glm::vec3 ringPoint(float radius, float height, float angle) {
    const glm::vec2 p = ovalPoint({radius, radius}, angle);
    return {p.x, height, p.y};
}

}  // namespace

void ParticleFountain::init(const StadiumLayout& layout, citylab::Context& ctx) {
    scale_ = layout.outerSize.x / 112.0f;
    center_ = {27.0f * scale_, 0.0f, layout.plot.depth * 0.5f - 6.0f * scale_};

    for (int i = 0; i < basinSlices; ++i) {
        const float a = -glm::two_pi<float>() * i / basinSlices;
        const float b = -glm::two_pi<float>() * (i + 1) / basinSlices;
        const auto outerLowA = ringPoint(2.27f, 0.09f, a);
        const auto outerLowB = ringPoint(2.27f, 0.09f, b);
        const auto outerHighA = ringPoint(basinRadius, 0.60f, a);
        const auto outerHighB = ringPoint(basinRadius, 0.60f, b);
        const auto innerHighA = ringPoint(insideRadius, 0.60f, a);
        const auto innerHighB = ringPoint(insideRadius, 0.60f, b);
        addQuad(bowl_, outerLowB, outerHighB, outerHighA, outerLowA);
        addQuad(rim_, innerHighA, outerHighA, outerHighB, innerHighB);
        addQuad(bowl_, innerHighA, innerHighB, ringPoint(insideRadius, waterHeight, b),
                ringPoint(insideRadius, waterHeight, a));
    }

    // Approximate the circular basin with static rectangles inside its stone wall.
    constexpr int bands = 6;
    const float colliderRadius = basinRadius * std::cos(glm::pi<float>() / basinSlices) * 0.96f;
    for (int i = 0; i < bands; ++i) {
        const float near = colliderRadius * (-0.9f + 1.8f * i / bands);
        const float far = colliderRadius * (-0.9f + 1.8f * (i + 1) / bands);
        const float deepest = std::max(std::abs(near), std::abs(far));
        const float halfWidth = std::sqrt(colliderRadius * colliderRadius - deepest * deepest);
        ctx.addCollider(center_ + scale_ * glm::vec3{-halfWidth, 0.0f, near},
                        center_ + scale_ * glm::vec3{halfWidth, 0.60f, far});
    }
    basinList_.compile([&] { drawBasin(); });
    reset();
}

void ParticleFountain::reset() {
    pendingSeconds_ = 0.0;
    celebrationSeconds_ = 0.0f;
    random_.seed(spraySeed);
    for (std::size_t i = 0; i < droplets_.size(); ++i) {
        auto& droplet = droplets_[i];
        emit(droplet);
        const float stagger = droplet.lifetime * static_cast<float>(i) / droplets_.size();
        const float step = static_cast<float>(integrationStep);
        while (stagger - droplet.age > step) integrate(droplet, step);
        integrate(droplet, stagger - droplet.age);
    }
}

void ParticleFountain::emit(Droplet& droplet) {
    const auto sample = [&](float low, float high) {
        return std::uniform_real_distribution<float>(low, high)(random_);
    };
    const float spread = glm::smoothstep(0.0f, 0.45f, celebrationSeconds_);
    const float azimuth = sample(0.0f, glm::two_pi<float>());
    const float radialSpeed = sample(0.55f, 1.01f) + 0.18f * spread;
    const auto horizontal = ovalPoint(glm::vec2{radialSpeed}, azimuth);
    const float lifetime = sample(minLifetime, maxLifetime);
    // Choose the vertical launch speed so the Euler trajectory ends near the basin surface.
    const float vertical = (waterHeight - nozzleHeight) / lifetime
                         - 0.5f * acceleration.y * (lifetime - static_cast<float>(integrationStep));
    droplet = {{0.0f, nozzleHeight, 0.0f}, {horizontal.x, vertical, horizontal.y}, 0.0f, lifetime};
}

void ParticleFountain::integrate(Droplet& droplet, float dt) const {
    droplet.position += droplet.velocity * dt;
    droplet.velocity += acceleration * dt;
    droplet.age += dt;
}

void ParticleFountain::update(float dt, bool goal) {
    if (goal) celebrationSeconds_ = celebrationDuration;
    pendingSeconds_ += dt;
    while (pendingSeconds_ >= integrationStep) {
        pendingSeconds_ -= integrationStep;
        const float step = static_cast<float>(integrationStep);
        celebrationSeconds_ = std::max(0.0f, celebrationSeconds_ - step);
        for (auto& droplet : droplets_) {
            const float remaining = droplet.lifetime - droplet.age;
            if (remaining <= step) {
                emit(droplet);
                integrate(droplet, step - remaining);
            } else {
                integrate(droplet, step);
            }
        }
    }
}

void ParticleFountain::drawBasin() const {
    drawMesh(bowl_, palette::concrete);
    drawMesh(rim_, palette::facadeRed);
    {
        const ScopedMatrix poolFrame;
        glTranslatef(0.0f, waterHeight, 0.0f);
        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
        glDisable(GL_LIGHTING);
        glColor3f(0.10f, 0.34f, 0.44f);
        citylab::shapes::disk(insideRadius, basinSlices);
        glPopAttrib();
        glColor3f(0.26f, 0.31f, 0.38f);
        citylab::shapes::cylinder(0.27f, nozzleHeight - waterHeight - 0.05f, 8);
    }
    drawBox({0.0f, nozzleHeight - 0.075f, 0.0f}, {0.28f, 0.10f, 0.28f}, palette::steel);
}

void ParticleFountain::draw(glm::vec3 observer) const {
    const ScopedMatrix fountainFrame;
    glTranslatef(center_.x, center_.y, center_.z);
    glScalef(scale_, scale_, scale_);
    basinList_.draw([&] { drawBasin(); });

    const glm::vec3 offset = observer - center_;
    const float horizontalDistance = std::hypot(offset.x, offset.z);
    const glm::vec3 right = horizontalDistance > 0.01f
        ? glm::vec3{offset.z / horizontalDistance, 0.0f, -offset.x / horizontalDistance}
        : glm::vec3{1.0f, 0.0f, 0.0f};
    const glm::vec3 up = glm::dot(offset, offset) > 0.001f
        ? glm::normalize(glm::cross(glm::normalize(offset), right))
        : glm::vec3{0.0f, 1.0f, 0.0f};

    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glBegin(GL_QUADS);
    for (const auto& droplet : droplets_) {
        const float age = droplet.age / droplet.lifetime;
        const float size = glm::mix(0.065f, 0.030f, age);
        const auto vertex = [&](glm::vec3 p) { glVertex3f(p.x, p.y, p.z); };
        glColor4f(glm::mix(0.76f, 0.34f, age), glm::mix(0.93f, 0.67f, age), 1.0f,
                  glm::mix(0.92f, 0.38f, age));
        vertex(droplet.position - right * size);
        vertex(droplet.position - up * (size * 1.65f));
        vertex(droplet.position + right * size);
        vertex(droplet.position + up * (size * 1.65f));
    }
    glEnd();
    glPopAttrib();
}

}  // namespace team12
