#include "FountainSpray.h"

#include "RideMotion.h"
#include <citylab/OpenGL.h>

namespace team13 {
namespace {

constexpr unsigned kSpraySeed = 1302;
constexpr double kSimulationStepSeconds = 1.0 / 120.0;
constexpr float kPoolSurfaceM = 0.48f;
constexpr glm::vec3 kGravityMps2{0, -9.81f, 0};
constexpr glm::vec3 kDriftMps2{0.22f, 0, 0};
constexpr float kDragPerSecond = 0.38f;

void vertex(const glm::vec3& position) {
    glVertex3f(position.x, position.y, position.z);
}

} // namespace

float FountainSpray::sample(float low, float high) {
    return std::uniform_real_distribution<float>(low, high)(random_);
}

void FountainSpray::emit(Droplet& droplet) {
    const float azimuth = sample(0, 2 * kPi);
    const float horizontalSpeed = sample(0.95f, 1.45f);
    droplet.position = {0, kNozzleHeightM, 0};
    droplet.velocity = {std::cos(azimuth) * horizontalSpeed, sample(2.8f, 3.3f),
                        std::sin(azimuth) * horizontalSpeed};
    droplet.age = 0;
    droplet.lifetime = sample(1.12f, 1.40f);
}

void FountainSpray::advance(Droplet& droplet, float dt) {
    const auto acceleration = kGravityMps2 + kDriftMps2 - kDragPerSecond * droplet.velocity;
    droplet.position += dt * droplet.velocity;
    droplet.velocity += dt * acceleration;
    droplet.age += dt;
}

void FountainSpray::reset() {
    random_.seed(kSpraySeed);
    accumulatedSeconds_ = 0;
    for (int i = 0; i < kDropletCount; ++i) {
        auto& droplet = droplets_[i];
        emit(droplet);
        // Fill different ages across the spray from the very first frame.
        const int steps = i * 120 / kDropletCount;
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
        const float size = interpolate(0.052f, 0.022f, u);
        const float stretch = size * (1.35f + 0.12f * glm::length(droplet.velocity));
        glColor3f(interpolate(0.45f, 0.08f, u), interpolate(0.87f, 0.44f, u), 1.0f);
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
