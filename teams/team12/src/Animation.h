#pragma once

#include <string>
#include <vector>

namespace team12 {

float smoothUnit(float progress);

class EasedAngle {
public:
    void toggle(float openAngle);
    void update(float dt);
    float value() const { return value_; }

private:
    float start_ = 0.0f;
    float target_ = 0.0f;
    float value_ = 0.0f;
    float progress_ = 1.0f;
};

class AngleKeyframes {
public:
    bool load(const std::string& path);
    float sample(float time) const;
    float duration() const { return points_.back().time; }
    float travel() const { return points_.back().angle - points_.front().angle; }

private:
    struct Point {
        float time;
        float angle;
    };

    std::vector<Point> points_{{0.0f, 0.0f}, {0.3f, 15.0f}, {1.0f, 105.0f}, {1.4f, 120.0f}};
};

}  // namespace team12
