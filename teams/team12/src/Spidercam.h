#pragma once

#include "BezierPath.h"
#include "Geometry.h"

namespace team12 {

class Spidercam {
public:
    void init(const StadiumLayout& layout, glm::vec3 ballPosition);
    void update(float dt, glm::vec3 ballPosition, bool toggleCruise = false);
    void reset(glm::vec3 ballPosition);
    void draw(bool showCurve, float night) const;

    float pathLength() const { return path_.length(); }
    const glm::mat4& lensFrame() const { return lensFrame_; }

private:
    void drawCurve() const;
    void aim(const BezierPath::Pose& pose, glm::vec3 target);

    BezierPath path_;
    glm::vec3 position_{};
    glm::mat4 lensFrame_{1.0f};
    glm::vec3 midpointMarker_{};
    std::array<glm::vec3, 4> anchors_{};
    float yaw_ = 0.0f;
    float scale_ = 1.0f;
    double distance_ = 0.0;
    float velocity_ = 0.0f;
    bool cruising_ = false;
    bool forward_ = true;
    DisplayList bodyList_;
    DisplayList lensList_;
    DisplayList mountsList_;
    DisplayList curveList_;
};

}  // namespace team12
