#pragma once

#include "Animation.h"
#include "Geometry.h"

namespace team12 {

class AnimatedFacilities {
public:
    void init(citylab::Context& ctx, const StadiumLayout& layout);
    void reset();
    void update(const citylab::Frame& frame, bool toggleShutter, bool admit, bool requestVehicle);
    void draw(const StadiumLayout& layout) const;

private:
    EasedAngle shutter_;
    AngleKeyframes admission_;
    float admissionElapsed_ = 0.0f;
    float admissionBaseAngle_ = 0.0f;
    bool admissionActive_ = false;
    double parkingStart_ = 0.0;
    double nextParkingStart_ = 0.0;
    bool parkingActive_ = false;
    bool parkingRequested_ = false;
    float cartDistance_ = 0.0f;
    float barrierAngle_ = 0.0f;
    DisplayList validationPedestal_;
    DisplayList turnstileRotor_;
    DisplayList cartBody_;
    DisplayList wheel_;
};

}  // namespace team12
