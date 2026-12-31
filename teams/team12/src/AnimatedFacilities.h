#pragma once

#include "Animation.h"
#include "Facilities.h"

namespace team12 {

class AnimatedFacilities {
public:
    void init(citylab::Context& ctx, const StadiumLayout& layout);
    void reset();
    void update(const citylab::Frame& frame, bool toggleShutter, bool admit, bool requestVehicle);
    void draw(const StadiumLayout& layout, float night) const;
    std::array<glm::vec3,2> entryArm(const StadiumLayout& layout) const;
    bool entryGreen() const { return parking_.gate.green; }
    const ParkingCarPose& parkingCar() const { return parking_.car; }

private:
    ParkingTrip parkingTrip_;
    ParkingTripSample parking_;
    MovingParkingCar movingCar_;
    EasedAngle shutter_;
    AngleKeyframes admission_;
    float admissionElapsed_ = 0.0f;
    float admissionBaseAngle_ = 0.0f;
    bool admissionActive_ = false;
    double tripElapsed_ = 0.0;
    float completedWheelDistance_ = 0.0f;
    bool parkingRequested_ = false;
    DisplayList validationPedestalLeft_, validationPedestalRight_;
    DisplayList turnstileRotor_;
};

}  // namespace team12
