// Doors of the two lobby lifts: they open and close on a fixed time cycle.
#pragma once

#include <citylab/CityLab.h>

#include "HotelPlan.h"

namespace team09 {

class LiftDoors {
public:
    void init(citylab::Context& ctx);
    void update(const citylab::Frame& frame);
    void draw(const citylab::Context& ctx) const;  // only called when the lobby is drawn
    void reset();
    void onKey(int key);

    float openness(int lift) const { return open_[lift]; }  // 0 closed .. 1 open

private:
    HotelLayout layout_{};
    float open_[2] = {0.0f, 0.0f};
};

}  // namespace team09
