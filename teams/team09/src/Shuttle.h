// The hotel shuttle: drives the Bezier loop at constant speed (by arc length),
// slows for curves and stops behind the barrier when it is down.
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

    bool underBarrier() const;  // the barrier must not come down now
    float speed() const { return speed_; }

private:
    float allowedSpeed() const;  // from the curves and the barrier ahead

    const BezierPath* path_ = nullptr;
    const Barrier* barrier_ = nullptr;
    float crossing_[2] = {0.0f, 0.0f};  // arc length where the path passes under the barrier arm
    float s_ = 0.0f;                    // distance along the path, m
    float speed_ = 0.0f;                // m/s
    float wheelDeg_ = 0.0f;             // wheel spin, follows the distance driven
    float pitchDeg_ = 0.0f;             // the body dips when braking, rises when speeding up
    glm::vec2 pos_{0.0f}, dir_{0.0f, -1.0f};
};

}  // namespace team09
