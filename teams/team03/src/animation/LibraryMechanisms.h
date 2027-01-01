#pragma once

#include "common/Types.h"

#include <vector>

namespace citylab {
class Context;
struct Frame;
}

namespace team03 {

struct SceneLayout;

class ReturnHatchMotion {
public:
    void toggle();
    void advance(float seconds);
    float angleDegrees() const { return angle_; }

private:
    bool opening_ = false;
    float angle_ = 0.0f;
    float speed_ = 0.0f;
    float startAngle_ = 0.0f;
    float startSpeed_ = 0.0f;
    float brakeSeconds_ = 0.0f;
    float elapsed_ = 0.0f;
};

class LibraryMechanisms {
public:
    void init(const SceneLayout& layout, citylab::Context& context);
    void queueHatchToggle();
    void update(const citylab::Frame& frame);
    void reset();
    void drawStatic() const;
    void drawDynamic() const;

private:
    struct VentKeyframe {
        double seconds;
        float angleDegrees;
    };

    void loadVentKeyframes(const citylab::Context& context);

    Vec3 kiosk_{};
    Vec3 vent_{};
    ReturnHatchMotion hatch_{};
    std::vector<VentKeyframe> ventKeyframes_;
    float trayOffset_ = 0.0f;
    float ventAngle_ = 0.0f;
    bool hatchToggleQueued_ = false;
};

}  // namespace team03
