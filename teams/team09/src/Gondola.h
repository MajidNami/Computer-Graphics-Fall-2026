// Window-cleaning crane on the tower roof. Hierarchy (each level only relative
// to its parent):  roof rail -> trolley -> boom -> cable -> basket.
#pragma once

#include <citylab/CityLab.h>

#include "HotelPlan.h"
#include "Motion.h"

namespace team09 {

class Gondola {
public:
    void init(citylab::Context& ctx);
    void update(const citylab::Frame& frame);
    void draw(const citylab::Context& ctx) const;
    void reset();
    void onKey(int key);  // G: stop / restart the crane (it eases to a halt)

    // Joint values, for the report and for tests.
    float trolleyX() const { return trolleyX_; }     // m along the rail
    float slewDeg() const { return slewDeg_; }       // boom angle about the vertical
    float cableLength() const { return cable_; }     // m

private:
    void pose(float tau);  // joint values from the crane's own clock

    HotelLayout layout_{};
    float tau_ = 0.0f;         // crane clock: runs at `rate_` x real time
    Tween rate_;               // 1 = working, 0 = stopped (eased so it never jerks)
    bool running_ = true;
    float trolleyX_ = 0.0f, slewDeg_ = 0.0f, cable_ = 0.0f;
    // Follow-through: the basket swings like a pendulum when the boom tip accelerates.
    float swingX_ = 0.0f, swingXVel_ = 0.0f;  // about z (sideways), radians
    float swingZ_ = 0.0f, swingZVel_ = 0.0f;  // about x (to and from the facade)
};

}  // namespace team09
