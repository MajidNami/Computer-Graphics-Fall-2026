#pragma once
#include "ShutterTrack.h"
#include "WaterSpray.h"
#include "WashPose.h"
#include <array>
#include <random>
#include <citylab/CityLab.h>

namespace team22 {
class WashStation {
public:
    void build(citylab::Context& ctx);
    void reset();
    void update(float dt, double seconds, float washSeconds);
    void draw() const;
private:
    WaterSpray spray_;
    ShutterTrack shutter_;
    WashPose pose_;
};
}
