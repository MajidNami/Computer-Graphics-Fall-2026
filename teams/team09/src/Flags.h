// The four flags around the fountain: they fly downwind and flutter.
#pragma once

#include <vector>

#include <citylab/CityLab.h>

#include "Environment.h"
#include "Wind.h"

namespace team09 {

class Flags {
public:
    static constexpr int kCount = 4;
    static constexpr int kStrips = 4;  // the cloth is a chain of hinged strips

    void init(citylab::Context& ctx);
    void setPoles(const std::vector<env::Spot>& poles) { poles_ = poles; }  // plot frame
    void setWind(const Wind* wind) { wind_ = wind; }
    void update(const citylab::Frame& frame);
    void draw(const citylab::Context& ctx) const;
    void reset();
    void onKey(int key);

private:
    void pose(float time);

    std::vector<env::Spot> poles_;
    const Wind* wind_ = nullptr;
    float yawDeg_[kCount] = {};             // whole flag, about the pole
    float foldDeg_[kCount][kStrips] = {};   // each strip relative to the one before it
};

}  // namespace team09
