// Four inflatable rings floating in the pool, each bobbing with its own phase.
#pragma once

#include <citylab/CityLab.h>

#include "HotelPlan.h"

namespace team09 {

class PoolFloaters {
public:
    static constexpr int kCount = 4;

    void init(citylab::Context& ctx);
    void update(const citylab::Frame& frame);
    void draw(const citylab::Context& ctx) const;
    void reset();
    void onKey(int key);

private:
    struct Pose {
        glm::vec3 p{0.0f};
        float rollDeg = 0.0f, pitchDeg = 0.0f, yawDeg = 0.0f;
    };
    void place(float time);

    HotelLayout layout_{};
    Pose poses_[kCount];
};

}  // namespace team09
