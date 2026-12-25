#include "FountainSpray.h"

#include "RideMotion.h"
#include <citylab/OpenGL.h>
#include <algorithm>
#include <cmath>

namespace team13 {
namespace {

constexpr unsigned kSpraySeed = 1302;
constexpr int kStepsPerSecond = 120;
constexpr double kSimulationStepSeconds = 1.0 / kStepsPerSecond;
constexpr glm::vec3 kGravityMps2{0, -9.81f, 0};
constexpr glm::vec3 kDriftMps2{0.22f, 0, 0};
constexpr float kDragPerSecond = 0.38f;

constexpr float kMinHorizontalSpeedMps = 0.95f;
constexpr float kMaxHorizontalSpeedMps = 1.45f;
constexpr float kMinVerticalSpeedMps = 2.8f;
constexpr float kMaxVerticalSpeedMps = 3.3f;
constexpr float kMinLifetimeSeconds = 1.12f;
constexpr float kMaxLifetimeSeconds = 1.40f;

constexpr float kInitialSizeM = 0.052f;
constexpr float kFinalSizeM = 0.022f;
constexpr float kBaseStretch = 1.35f;
constexpr float kStretchPerMps = 0.12f;
constexpr glm::vec3 kInitialColor{0.45f, 0.87f, 1.0f};
constexpr glm::vec3 kFinalColor{0.08f, 0.44f, 1.0f};

void vertex(const glm::vec3& position) {
    glVertex3f(position.x, position.y, position.z);
}

} // namespace

float FountainSpray::sample(float low, float high) {
    return std::uniform_real_distribution<float>(low, high)(random_);
}

void FountainSpray::emit(Droplet& droplet) {
    const float azimuth = sample(0, 2 * kPi);
    const float horizontalSpeed = sample(kMinHorizontalSpeedMps, kMaxHorizontalSpeedMps);
    const float verticalSpeed = sample(kMinVerticalSpeedMps, kMaxVerticalSpeedMps);
    droplet.position = {0, kNozzleHeightM, 0};
    droplet.velocity = {std::cos(azimuth) * horizontalSpeed, verticalSpeed,
                        std::sin(azimuth) * horizontalSpeed};
    droplet.age = 0;
    droplet.lifetime = sample(kMinLifetimeSeconds, kMaxLifetimeSeconds);
}

void FountainSpray::advance(Droplet& droplet, float dt) {
    const auto acceleration = kGravityMps2 + kDriftMps2 - kDragPerSecond * droplet.velocity;
    droplet.velocity += dt * acceleration;
    droplet.position += dt * droplet.velocity;
    droplet.age += dt;
}

void FountainSpray::reset() {
    random_.seed(kSpraySeed);
    accumulatedSeconds_ = 0;
    for (int i = 0; i < kDropletCount; ++i) {
        auto& droplet = droplets_[i];
        emit(droplet);
        // Spread initial ages over the first second of simulation.
        const int steps = i * kStepsPerSecond / kDropletCount;
        for (int step = 0; step < steps; ++step) advance(droplet, static_cast<float>(kSimulationStepSeconds));
    }
}

void FountainSpray::update(float dt) {
    accumulatedSeconds_ += dt;
    while (accumulatedSeconds_ >= kSimulationStepSeconds) {
        for (auto& droplet : droplets_) {
            advance(droplet, static_cast<float>(kSimulationStepSeconds));
            if (droplet.age >= droplet.lifetime || droplet.position.y <= kPoolSurfaceM)
                emit(droplet);
        }
        accumulatedSeconds_ -= kSimulationStepSeconds;
    }
}

void FountainSpray::draw() const {
    glPushAttrib(GL_ENABLE_BIT);
    glDisable(GL_LIGHTING);
    glBegin(GL_TRIANGLES);
    for (const auto& droplet : droplets_) {
        const float u = std::clamp(droplet.age / droplet.lifetime, 0.0f, 1.0f);
        const float size = interpolate(kInitialSizeM, kFinalSizeM, u);
        const float stretch = size * (kBaseStretch + kStretchPerMps * glm::length(droplet.velocity));
        glColor3f(interpolate(kInitialColor.x, kFinalColor.x, u),
                  interpolate(kInitialColor.y, kFinalColor.y, u),
                  interpolate(kInitialColor.z, kFinalColor.z, u));
        const auto top = droplet.position + glm::vec3(0, stretch, 0);
        const auto a = droplet.position + glm::vec3(-size, -size, -size);
        const auto b = droplet.position + glm::vec3(size, -size, -size);
        const auto c = droplet.position + glm::vec3(0, -size, size);
        vertex(a); vertex(b); vertex(c);
        vertex(a); vertex(top); vertex(b);
        vertex(b); vertex(top); vertex(c);
        vertex(c); vertex(top); vertex(a);
    }
    glEnd();
    glPopAttrib();
}

} // namespace team13
