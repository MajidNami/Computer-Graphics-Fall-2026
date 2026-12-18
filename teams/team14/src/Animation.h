#pragma once

#include <string>
#include <vector>

namespace team14 {

// Cubic smoothstep easing: S(u) = 3u^2 - 2u^3, with S'(0) = S'(1) = 0.
float smoothstep(float u);
float smoothstepDeriv(float u);
float lerp(float a, float b, float t);

// Smoothly interpolates a scalar value from its current state to a target.
// Re-triggering mid-motion starts from the current value so there is no jump.
struct EasedValue {
    float start = 0.0f;
    float target = 0.0f;
    float current = 0.0f;
    float elapsed = 0.0f;
    float duration = 1.0f;
    bool moving = false;

    void reset(float value);
    void setTarget(float newTarget, float durationSec);
    void update(float dt);
};

// Keyframe for the file-driven springboard dive (Bonus 4).
struct DiveKeyframe {
    float time = 0.0f;         // seconds within the cycle
    float bendDeg = 0.0f;      // springboard downward flex (positive = down)
    float diverY = 0.0f;       // diver height offset relative to board tip (m)
    float diverZ = 0.0f;       // diver forward offset along +z (m)
    float diverPitchDeg = 0.0f;
    float scaleY = 1.0f;
    float scaleXZ = 1.0f;
};

// Loads looping keyframes from a text file (or falls back to defaults).
class KeyframeTrack {
public:
    bool loadFromFile(const std::string& path);
    void loadDefaults();
    DiveKeyframe evaluate(double timeSec) const;
    float cycleDuration() const;

private:
    std::vector<DiveKeyframe> keys_;
};

}  // namespace team14
