#include "Materials.h"
#include "Textures.h"
#include "Particles.h"
#include "Surfaces.h"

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
constexpr float minLifetime = 0.98f;
constexpr float maxLifetime = 1.24f;
constexpr float celebrationDuration = 2.2f;
constexpr glm::vec3 acceleration{0.65f, -9.81f, -0.25f}; // Wind and gravity, m/s².

}  // namespace

void ParticleFountain::init(const StadiumLayout& layout, citylab::Context& ctx, GLuint stone) {
    stone_ = stone;
    scale_ = layout.outerSize.x / 112.0f;
    center_ = {36.0f * scale_, 0.0f, 28.5f * scale_};

    bowl_ = makeFountainBasin();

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
    drawTexturedMesh(bowl_, {0.66f, 0.61f, 0.54f}, stone_);
    const auto disk = [](float y, float radius, glm::vec3 color) {
        const ScopedMatrix frame;
        glTranslatef(0,y,0);
        glColor3fv(&color.x);
        citylab::shapes::disk(radius,24);
    };
    disk(.11f, insideRadius, {.105f,.155f,.17f});
    const ScopedMaterial brass{polished};
    for (const auto band : std::array<glm::vec3,3>{{{.13f,.30f,.30f},{.43f,.21f,.21f},{.64f,.135f,.22f}}}) {
        const ScopedMatrix frame;
        glTranslatef(0,band.x,0);
        glColor3f(.55f,.34f,.18f);
        citylab::shapes::cylinder(band.y,band.z,10);
    }

}

void ParticleFountain::draw() const {
    const ScopedMatrix fountainFrame;
    glTranslatef(center_.x, center_.y, center_.z);
    glScalef(scale_, scale_, scale_);
    basinList_.draw([&] { drawBasin(); });
}

void ParticleFountain::drawWater(double time, float night) const {
    if (showingNormals()) return;
    const ScopedMatrix frame;
    glTranslatef(center_.x,center_.y+waterHeight*scale_,center_.z);
    glScalef(scale_,scale_,scale_);
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_LINE_BIT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    {
        const ScopedMaterial finish{polished};
        glBegin(GL_TRIANGLE_FAN);
        glColor4f(.12f,.40f,.51f,.52f);
        glNormal3f(0,1,0);
        glVertex3f(0,0,0);
        for (int i = 24; i >= 0; --i) {
            const auto p = ovalPoint(glm::vec2{insideRadius}, i*glm::two_pi<float>()/24);
            glVertex3f(p.x,0,p.y);
        }
        glEnd();
    }
    glDisable(GL_LIGHTING);
    const auto ring = [](float radius, float height) {
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 24; ++i) {
            const auto p = ovalPoint(glm::vec2{radius}, i*glm::two_pi<float>()/24);
            glVertex3f(p.x,height,p.y);
        }
        glEnd();
    };
    glLineWidth(1.35f);
    glColor4f(.24f,.73f,.95f,.42f*night);
    ring(2.14f,.006f);
    for (int i = 0; i < 3; ++i) {
        const float phase = static_cast<float>(std::fmod(time*.65 + i/3.0, 1.0));
        glColor4f(.61f,.83f,.92f,.32f*(1-phase));
        ring(.25f+1.86f*phase,.012f);
    }
    glPopAttrib();
}

void ParticleFountain::drawSpray(glm::vec3 observer) const {
    if (showingNormals()) return;
    const ScopedMatrix fountainFrame;
    glTranslatef(center_.x, center_.y, center_.z);
    glScalef(scale_, scale_, scale_);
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
    glBegin(GL_TRIANGLES);
    for (const auto& droplet : droplets_) {
        const float age = droplet.age / droplet.lifetime;
        const float size = glm::mix(0.065f, 0.030f, age);
        const auto vertex = [&](glm::vec3 p) { glVertex3f(p.x, p.y, p.z); };
        glColor4f(glm::mix(0.76f, 0.34f, age), glm::mix(0.93f, 0.67f, age), 1.0f,
                  glm::mix(0.92f, 0.38f, age));
        vertex(droplet.position-right*size-up*.65f*size);
        vertex(droplet.position+right*size-up*.65f*size);
        vertex(droplet.position+up*1.65f*size);
    }
    glEnd();
    glPopAttrib();
}

}  // namespace team12
