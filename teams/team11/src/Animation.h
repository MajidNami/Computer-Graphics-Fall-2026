#pragma once

#include <array>
#include <random>
#include "Car.h"

namespace team11 {

struct Circuit;

// All animation state is owned by AutoShowZone and is changed only by update().
// drawAnimations() is read-only and can therefore be called repeatedly per frame.
struct Particle {
    glm::vec3 position{0.0f};
    glm::vec3 velocity{0.0f};
    float age = 0.0f;
    float lifetime = 1.0f;
};

class AnimationState {
public:
    void reset();
    void setPlotBounds(float width, float depth, float height);
    void update(float dt, double time);
    void onKey(char key);

    float turntableYawDegrees() const;
    float gateAngleDegrees() const { return gateAngle_; }
    bool showBezier() const { return showBezier_; }
    const std::array<Particle, 144>& particles() const { return particles_; }
    double time() const { return time_; }

private:
    void respawn(Particle& particle);
    double time_ = 0.0;
    float gateAngle_ = 0.0f;
    float gateStartAngle_ = 0.0f;
    float gateTargetAngle_ = 0.0f;
    float gateElapsed_ = 0.0f;
    bool gateAnimating_ = false;
    bool showBezier_ = false;
    glm::vec3 boundsMin_{-40.0f, -5.0f, -50.0f};
    glm::vec3 boundsMax_{40.0f, 40.0f, 50.0f};
    std::array<Particle, 144> particles_{};
    std::mt19937 random_{0xC17A11u};
};

void drawAnimations(const AnimationState& animation, const Circuit& circuit, GLuint demoCarList = 0);

}  // namespace team11
