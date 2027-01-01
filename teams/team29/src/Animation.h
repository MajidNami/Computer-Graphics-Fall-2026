#pragma once

// Central Phase 2 animation state for the Recycling Plant (team29).
// All state mutates exclusively in update() / onKey() / reset(); draw() is const.

#include <array>
#include <string>
#include <vector>

#include <citylab/CityLab.h>

#include "Crane.h"
#include "Curves.h"
#include "Particles.h"
#include "SiteLayout.h"

namespace team29 {

// Smoothstep easing: s(u) = u^2 * (3 - 2u), s'(0) = s'(1) = 0.
float smoothstep(float u);

// Smoothly eases a scalar from start to target with zero jump if retargeted mid-motion.
struct EasedScalar {
    float value = 0.0f;
    float start = 0.0f;
    float target = 0.0f;
    float elapsed = 0.0f;
    float duration = 1.5f;
    bool active = false;

    void setImmediate(float v);
    void setTarget(float newTarget, float newDuration);
    void update(float dt);
};

// Bonus #4: Keyframe track loaded from a text file in teams/team29/assets/.
struct Keyframe {
    float time = 0.0f;
    float value = 0.0f;
};

class KeyframeTrack {
public:
    bool loadFromFile(const std::string& path);
    float evaluate(double time) const;
    size_t size() const { return keys_.size(); }

private:
    std::vector<Keyframe> keys_;
};

class PlantAnimation {
public:
    // Named motion constants with real physical units.
    static constexpr float kLandmarkSpeedDegPerSec = 18.0f;   // deg/s (3 RPM)
    static constexpr float kBarrierOpenDeg = 80.0f;           // deg
    static constexpr float kBarrierDurationSec = 1.5f;        // s
    static constexpr float kDoorOpenDeg = 75.0f;              // deg
    static constexpr float kDoorCycleSec = 10.0f;             // s
    static constexpr float kDoorMoveSec = 2.0f;               // s
    static constexpr float kRollerDoorOpenMeters = 4.6f;      // m
    static constexpr float kRollerDoorDurationSec = 1.8f;     // s
    static constexpr float kBinLidOpenDeg = 90.0f;            // deg
    static constexpr float kBinLidDurationSec = 1.2f;         // s
    static constexpr float kTruckCycleSec = 26.0f;            // s
    static constexpr float kConveyorSpeedMetersPerSec = 1.2f; // m/s
    static constexpr float kConveyorRollerRadius = 0.16f;     // m
    static constexpr float kDroneSpeedMetersPerSec = 7.0f;    // m/s
    static constexpr float kDroneRotorDegPerSec = 900.0f;     // deg/s
    static constexpr float kSignSwayAmplitudeDeg = 8.0f;      // deg (Bonus #1)
    static constexpr float kSignSwayPeriodSec = 3.2f;         // s   (Bonus #1)

    void init(const citylab::Context& ctx, const SiteLayout& site);
    void reset();
    void update(const citylab::Frame& frame);
    void onKey(int key);

    // Read-only accessors for draw() const.
    float landmarkAngleDeg() const { return landmarkAngleDeg_; }
    float barrierAngleDeg() const { return barrier_.value; }
    float visitorDoorDeg() const { return visitorDoorDeg_; }
    float hallRollerDoorLift() const { return hallRollerLift_; }
    float promenadeBinLidDeg() const { return binLid_.value; }
    float conveyorOffset() const { return conveyorOffset_; }
    float conveyorRollerDeg() const { return conveyorRollerDeg_; }
    float solarTiltDeg() const { return solarTiltDeg_; }
    float signSwayDeg(size_t index) const { return signSwayDeg_[index % signSwayDeg_.size()]; }

    glm::vec3 truckPosition() const { return truckPos_; }
    float truckYawDeg() const { return truckYawDeg_; }
    float truckPitchDeg() const { return truckPitchDeg_; }
    float truckWheelDeg() const { return truckWheelDeg_; }

    const BaleCrane& crane() const { return crane_; }
    const FountainSystem& fountain() const { return fountain_; }
    const BezierPath& dronePath() const { return dronePath_; }
    bool showDronePath() const { return showDronePath_; }
    bool constantSpeedMode() const { return constantSpeedMode_; }

    void drawDrone() const;

private:
    void updateTruckAndBarrier(float dt, double time);

    SiteLayout site_{};
    glm::vec3 craneBase_{-11.0f, 0.0f, -23.0f};

    float landmarkAngleDeg_ = 0.0f;
    BaleCrane crane_;
    EasedScalar barrier_;
    bool barrierManualOverride_ = false;
    bool barrierManualOpen_ = true;

    float visitorDoorDeg_ = 0.0f;

    EasedScalar hallRollerDoor_;
    bool hallRollerOpen_ = false;
    float hallRollerLift_ = 0.0f;

    EasedScalar binLid_;
    bool binLidOpen_ = false;

    glm::vec3 truckPos_{0.0f};
    float truckYawDeg_ = 180.0f;
    float truckPitchDeg_ = 0.0f;
    float truckWheelDeg_ = 0.0f;
    float prevTruckZ_ = 39.0f;

    float conveyorOffset_ = 0.0f;
    float conveyorRollerDeg_ = 0.0f;

    BezierPath dronePath_;
    float droneDistance_ = 0.0f;
    float droneUniformU_ = 0.0f;
    glm::vec3 dronePos_{0.0f};
    float droneYawDeg_ = 0.0f;
    float dronePitchDeg_ = 0.0f;
    float droneRotorDeg_ = 0.0f;
    bool showDronePath_ = false;
    bool constantSpeedMode_ = true;

    FountainSystem fountain_;
    std::array<float, 5> signSwayDeg_{};

    KeyframeTrack solarTrack_;
    float solarTiltDeg_ = 25.0f;
};

}  // namespace team29
