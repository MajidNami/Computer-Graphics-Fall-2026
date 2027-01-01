// Entrance barrier: the arm turns about its hinge, eased, when B is pressed.
#pragma once

#include <citylab/CityLab.h>

#include "Environment.h"
#include "Motion.h"

namespace team09 {

class Barrier {
public:
    static constexpr float kOpenDeg = 75.0f;    // arm up
    static constexpr float kClosedDeg = 0.0f;   // arm across the road

    void init(citylab::Context& ctx);
    void setSpot(const env::Spot& spot) { spot_ = spot; }  // post position (plot frame)
    void setHeld(bool held) { held_ = held; }  // something is under the arm: do not lower it yet
    void update(const citylab::Frame& frame);
    void draw(const citylab::Context& ctx) const;
    void reset();
    void onKey(int key);  // B: open or close

    float angleDeg() const { return arm_.value(); }
    bool open() const { return wantOpen_ && arm_.value() > kOpenDeg - 5.0f; }  // traffic may pass

private:
    void moveTo(bool open);

    env::Spot spot_{0.0f, 0.0f, 0.0f, 1.0f};
    Tween arm_;
    bool wantOpen_ = true;
    bool held_ = false;
    bool closePending_ = false;  // B was pressed while the arm was held up
};

}  // namespace team09
