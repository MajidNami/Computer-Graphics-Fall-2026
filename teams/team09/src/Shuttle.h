#pragma once

#include <citylab/CityLab.h>

#include "Barrier.h"
#include "BezierPath.h"

namespace team09 {

class Shuttle {
public:
    void init(citylab::Context& ctx);
    void setPath(const BezierPath* path) { path_ = path; }
    void setBarrier(const Barrier* barrier) { barrier_ = barrier; }
    void update(const citylab::Frame& frame);
    void draw(const citylab::Context& ctx) const;
    void reset();
    void onKey(int key);

    bool underBarrier() const;
    float speed() const { return speed_; }

private:
    enum class Mode { Normal, ConstantSpeed, EqualSteps };

    float allowedSpeed() const;

    const BezierPath* path_ = nullptr;
    const Barrier* barrier_ = nullptr;
    float crossing_[2] = {0.0f, 0.0f};
    Mode mode_ = Mode::Normal;
    float param_ = 0.0f;
    float s_ = 0.0f;
    float speed_ = 0.0f;
    float wheelDeg_ = 0.0f;
    float pitchDeg_ = 0.0f;
    glm::vec2 pos_{0.0f}, dir_{0.0f, -1.0f};
};

}  // namespace team09
