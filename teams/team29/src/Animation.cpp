#include "Animation.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

#include "Fixtures.h"
#include "Palette.h"
#include "Primitives.h"

namespace team29 {

using namespace citylab;

namespace {

constexpr float kPi = 3.14159265358979f;
constexpr float kTruckWheelRadius = 0.52f;  // matches Fixtures.cpp

// Smooth elevation of the truck over the weighbridge steel deck and its 1.4 m ramps.
float weighbridgeElevation(float z, const Rect& bridge) {
    constexpr float kDeckHeight = 0.20f;
    constexpr float kRampLen = 1.4f;
    if (z >= bridge.z0 && z <= bridge.z1) return kDeckHeight;
    if (z > bridge.z1 && z < bridge.z1 + kRampLen) {
        return kDeckHeight * (1.0f - (z - bridge.z1) / kRampLen);
    }
    if (z < bridge.z0 && z > bridge.z0 - kRampLen) {
        return kDeckHeight * (1.0f - (bridge.z0 - z) / kRampLen);
    }
    return 0.0f;
}

}  // namespace

float smoothstep(float u) {
    const float t = std::clamp(u, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

void EasedScalar::setImmediate(float v) {
    value = v;
    start = v;
    target = v;
    elapsed = duration;
    active = false;
}

void EasedScalar::setTarget(float newTarget, float newDuration) {
    if (std::fabs(newTarget - target) < 1e-4f && active) return;
    // Start cleanly from the current position so mid-motion key presses never jump.
    start = value;
    target = newTarget;
    elapsed = 0.0f;
    duration = std::max(0.05f, newDuration);
    active = true;
}

void EasedScalar::update(float dt) {
    if (!active) return;
    elapsed += std::max(0.0f, dt);
    const float u = std::clamp(elapsed / duration, 0.0f, 1.0f);
    value = start + (target - start) * smoothstep(u);
    if (u >= 1.0f) {
        value = target;
        active = false;
    }
}

bool KeyframeTrack::loadFromFile(const std::string& path) {
    keys_.clear();
    std::ifstream in(path);
    if (!in.is_open()) return false;

    std::string line;
    while (std::getline(in, line)) {
        const size_t hash = line.find('#');
        if (hash != std::string::npos) line.erase(hash);
        std::istringstream iss(line);
        Keyframe kf;
        if (iss >> kf.time >> kf.value) {
            keys_.push_back(kf);
        }
    }
    std::sort(keys_.begin(), keys_.end(), [](const Keyframe& a, const Keyframe& b) { return a.time < b.time; });
    return keys_.size() >= 2;
}

float KeyframeTrack::evaluate(double time) const {
    if (keys_.empty()) return 25.0f;
    if (keys_.size() == 1) return keys_[0].value;

    const float tStart = keys_.front().time;
    const float tEnd = keys_.back().time;
    const float span = tEnd - tStart;
    if (span <= 1e-5f) return keys_.front().value;

    float t = std::fmod(static_cast<float>(time) - tStart, span);
    if (t < 0.0f) t += span;
    t += tStart;

    for (size_t i = 0; i + 1 < keys_.size(); ++i) {
        if (t <= keys_[i + 1].time) {
            const float segSpan = keys_[i + 1].time - keys_[i].time;
            const float u = segSpan > 1e-5f ? (t - keys_[i].time) / segSpan : 0.0f;
            return keys_[i].value + (keys_[i + 1].value - keys_[i].value) * smoothstep(u);
        }
    }
    return keys_.back().value;
}

void PlantAnimation::init(const Context& ctx, const SiteLayout& site) {
    site_ = site;
    craneBase_ = {-11.0f, 0.0f, -23.0f};

    // 6 closed Catmull-Rom waypoints over the Recycling Plant (~195 m total).
    // All pairwise differences (K_{i+1} - K_{i-1}) are multiples of 6, giving
    // exact integer cubic Bezier control points at every C1 joint.
    const std::vector<glm::vec3> waypoints = {
        {  0.0f, 10.0f,  32.0f},  // K0: Plaza Recycling Landmark (visible from gate)
        {-24.0f, 10.0f,  14.0f},  // K1: Visitor Centre solar roof
        {-24.0f, 16.0f, -22.0f},  // K2: Industrial Bale Yard & Crane
        {  6.0f, 16.0f, -34.0f},  // K3: Sorting Hall sawtooth roof
        { 30.0f, 16.0f, -10.0f},  // K4: East Service Road & Hall front
        { 24.0f, 10.0f,  20.0f},  // K5: Citizens' Drop-off Deck & Weighbridge
    };
    dronePath_ = BezierPath::fromClosedCatmullRom(waypoints);

    // Bonus #4: Load solar panel keyframes from file in team folder.
    const std::string kfPath = ctx.assetPath("assets/solar_keyframes.txt");
    if (!solarTrack_.loadFromFile(kfPath)) {
        ctx.log("warning: could not read assets/solar_keyframes.txt, using default tilt");
    } else {
        ctx.log("loaded " + std::to_string(solarTrack_.size()) + " solar keyframes from assets/solar_keyframes.txt");
    }

    reset();
}

void PlantAnimation::reset() {
    landmarkAngleDeg_ = 0.0f;
    crane_.reset(craneBase_);

    barrierManualOverride_ = false;
    barrierManualOpen_ = true;
    barrier_.setImmediate(0.0f);

    visitorDoorDeg_ = 0.0f;

    hallRollerOpen_ = false;
    hallRollerDoor_.setImmediate(0.0f);
    hallRollerLift_ = 0.0f;

    binLidOpen_ = false;
    binLid_.setImmediate(0.0f);

    const float laneX = site_.gatehouse.weighbridge.center().x;
    prevTruckZ_ = 39.0f;
    truckPos_ = {laneX, 0.0f, prevTruckZ_};
    truckYawDeg_ = 180.0f;
    truckPitchDeg_ = 0.0f;
    truckWheelDeg_ = 0.0f;

    conveyorOffset_ = 0.0f;
    conveyorRollerDeg_ = 0.0f;

    droneDistance_ = 0.0f;
    droneUniformU_ = 0.0f;
    showDronePath_ = false;
    constantSpeedMode_ = true;
    droneRotorDeg_ = 0.0f;
    glm::vec3 tangent{0.0f, 0.0f, 1.0f};
    dronePath_.sampleByDistance(0.0f, dronePos_, tangent);
    droneYawDeg_ = glm::degrees(std::atan2(tangent.x, tangent.z));
    dronePitchDeg_ = glm::degrees(std::asin(std::clamp(-tangent.y, -1.0f, 1.0f)));

    fountain_.reset(site_.landmark);

    signSwayDeg_.fill(0.0f);
    solarTiltDeg_ = solarTrack_.evaluate(0.0);
}

void PlantAnimation::onKey(int key) {
    if (key == 'b') {
        barrierManualOverride_ = true;
        barrierManualOpen_ = !barrierManualOpen_;
        barrier_.setTarget(barrierManualOpen_ ? kBarrierOpenDeg : 0.0f, kBarrierDurationSec);
    } else if (key == 'l') {
        binLidOpen_ = !binLidOpen_;
        binLid_.setTarget(binLidOpen_ ? kBinLidOpenDeg : 0.0f, kBinLidDurationSec);
    } else if (key == 'o') {
        hallRollerOpen_ = !hallRollerOpen_;
        hallRollerDoor_.setTarget(hallRollerOpen_ ? 1.0f : 0.0f, kRollerDoorDurationSec);
    } else if (key == 'p') {
        showDronePath_ = !showDronePath_;
    } else if (key == 'v') {
        constantSpeedMode_ = !constantSpeedMode_;
    }
}

void PlantAnimation::updateTruckAndBarrier(float dt, double time) {
    // Truck moves smoothly along the truck lane (x = 13.25):
    //   0.0..1.6 s   waits at entry sensor (z = 39, front bumper at 34.4) while barrier opens
    //   1.6..7.6 s   drives through open barrier (z = 28.5) onto weighbridge (z = 15)
    //   7.6..10.6 s  stands on weighbridge steel deck to be weighed (barrier closes behind it)
    //   10.6..14.6 s rolls forward to northern yard junction (z = 1.5)
    //   14.6..16.6 s brief staging pause
    //   16.6..23.6 s reverses smoothly to entry (barrier pre-opens before rear bumper arrives)
    //   23.6..26.0 s barrier closes cleanly, matching t = 0 state with zero seam.
    constexpr float zEntry = 39.0f;
    constexpr float zWeigh = 15.0f;
    constexpr float zNorth = 1.5f;

    const float t = std::fmod(static_cast<float>(time), kTruckCycleSec);
    float z = zEntry;
    bool barrierShouldOpen = false;

    if (t < 1.6f) {
        z = zEntry;
        barrierShouldOpen = true;  // opens fully (1.5 s) before the truck starts moving
    } else if (t < 7.6f) {
        z = zEntry + (zWeigh - zEntry) * smoothstep((t - 1.6f) / 6.0f);
        barrierShouldOpen = (z > 21.5f);  // closes once rear bumper (z + 4.8) clears z = 26.3
    } else if (t < 10.6f) {
        z = zWeigh;
        barrierShouldOpen = false;
    } else if (t < 14.6f) {
        z = zWeigh + (zNorth - zWeigh) * smoothstep((t - 10.6f) / 4.0f);
        barrierShouldOpen = false;
    } else if (t < 16.6f) {
        z = zNorth;
        barrierShouldOpen = false;
    } else if (t < 23.6f) {
        z = zNorth + (zEntry - zNorth) * smoothstep((t - 16.6f) / 7.0f);
        // Pre-open 1.5 s before rear bumper (z + 4.8) reaches barrier at z = 28.5
        barrierShouldOpen = (t >= 18.8f);
    } else {
        z = zEntry;
        barrierShouldOpen = false;  // closes during 23.6..25.1 s -> 0 deg at t = 26.0
    }

    float dz = z - prevTruckZ_;
    if (std::fabs(dz) > 10.0f) dz = 0.0f;  // guard against large clock jumps
    prevTruckZ_ = z;

    // Compute front and rear axle elevations over the weighbridge ramps so the
    // truck pitches naturally as its front and rear axles climb the 0.20 m deck.
    constexpr float kFrontAxleOffset = 3.1f;  // ahead of origin (towards -z when yaw = 180)
    constexpr float kRearBogieOffset = 2.15f; // behind origin (towards +z when yaw = 180)
    const float yFront = weighbridgeElevation(z - kFrontAxleOffset, site_.gatehouse.weighbridge);
    const float yRear = weighbridgeElevation(z + kRearBogieOffset, site_.gatehouse.weighbridge);

    const float laneX = site_.gatehouse.weighbridge.center().x;
    truckPos_ = {laneX, 0.5f * (yFront + yRear), z};
    truckYawDeg_ = 180.0f;  // cab faces -z (into the plant)
    truckPitchDeg_ = -glm::degrees(std::atan2(yFront - yRear, kFrontAxleOffset + kRearBogieOffset));

    // Coordination Pair #1: truck wheels roll strictly in proportion to linear displacement.
    const float forwardDist = -dz;
    truckWheelDeg_ = std::fmod(truckWheelDeg_ + glm::degrees(forwardDist / kTruckWheelRadius), 360.0f);

    // Coordination Pair #2: barrier opens completely before the truck arrives
    // and closes after it clears (unless manually controlled by key 'b').
    if (!barrierManualOverride_) {
        const float desired = barrierShouldOpen ? kBarrierOpenDeg : 0.0f;
        if (std::fabs(barrier_.target - desired) > 1e-3f) {
            barrier_.setTarget(desired, kBarrierDurationSec);
        }
    }
    barrier_.update(dt);
}

void PlantAnimation::update(const Frame& frame) {
    const float dt = std::max(0.0f, frame.dt);
    const double t = frame.time;

    // 1. Plaza Landmark rotating recycling arrows (visible from gate)
    landmarkAngleDeg_ = std::fmod(static_cast<float>(t) * kLandmarkSpeedDegPerSec, 360.0f);

    // 2. Section 2: Hierarchical 3-joint bale crane
    crane_.update(t);

    // 3. Section 3 (time-cyclic): Visitor Centre double glass doors with smoothstep
    const float doorT = std::fmod(static_cast<float>(t), kDoorCycleSec);
    if (doorT < 1.5f) {
        visitorDoorDeg_ = 0.0f;
    } else if (doorT < 1.5f + kDoorMoveSec) {
        visitorDoorDeg_ = kDoorOpenDeg * smoothstep((doorT - 1.5f) / kDoorMoveSec);
    } else if (doorT < 6.0f) {
        visitorDoorDeg_ = kDoorOpenDeg;
    } else if (doorT < 6.0f + kDoorMoveSec) {
        visitorDoorDeg_ = kDoorOpenDeg * (1.0f - smoothstep((doorT - 6.0f) / kDoorMoveSec));
    } else {
        visitorDoorDeg_ = 0.0f;
    }

    // 3b. Sorting Hall roller door #2 (key 'o') with Animation Principle: Anticipation
    hallRollerDoor_.update(dt);
    {
        const float p = hallRollerDoor_.value;
        // Brief 0.08 m settling anticipation dip near the start of opening
        const float anticipation = -0.08f * std::sin(kPi * std::clamp(p * 4.0f, 0.0f, 1.0f)) * (1.0f - p);
        hallRollerLift_ = std::max(0.0f, p * kRollerDoorOpenMeters + anticipation);
    }

    // 3c. Promenade recycling bin lids (key 'l', smoothstep off-center hinge)
    binLid_.update(dt);

    // 4. Truck & Weighbridge Barrier coordination
    updateTruckAndBarrier(dt, t);

    // 5. Sorting Hall infeed conveyor belt + coordinated end rollers (Coordination Pair #3)
    conveyorOffset_ = std::fmod(conveyorOffset_ + kConveyorSpeedMetersPerSec * dt, 1.3f);
    conveyorRollerDeg_ = std::fmod(
        conveyorRollerDeg_ - glm::degrees((kConveyorSpeedMetersPerSec * dt) / kConveyorRollerRadius), 360.0f);

    // 6. Section 4 + Bonus #2 + Bonus #3: Environmental Inspection Drone on C1 Catmull-Rom->Bezier loop
    droneDistance_ = std::fmod(droneDistance_ + kDroneSpeedMetersPerSec * dt, std::max(1.0f, dronePath_.totalLength()));
    const float loopPeriod = std::max(1.0f, dronePath_.totalLength()) / kDroneSpeedMetersPerSec;
    droneUniformU_ = std::fmod(droneUniformU_ + dt / loopPeriod, 1.0f);

    glm::vec3 tangent{0.0f, 0.0f, 1.0f};
    if (constantSpeedMode_) {
        dronePath_.sampleByDistance(droneDistance_, dronePos_, tangent);
    } else {
        dronePath_.sampleByUniformT(droneUniformU_, dronePos_, tangent);
    }
    droneYawDeg_ = glm::degrees(std::atan2(tangent.x, tangent.z));
    dronePitchDeg_ = glm::degrees(std::asin(std::clamp(-tangent.y, -1.0f, 1.0f)));
    droneRotorDeg_ = std::fmod(droneRotorDeg_ + kDroneRotorDegPerSec * dt, 360.0f);

    // 7. Section 5: Recycled-water eco-fountain particle system (180 particles)
    fountain_.update(dt);

    // 8. Bonus #1: Periodic sinusoidal wind sway on the 5 drop-off stream signs (5 distinct phases)
    for (size_t i = 0; i < signSwayDeg_.size(); ++i) {
        const float phi = (2.0f * kPi * static_cast<float>(i)) / static_cast<float>(signSwayDeg_.size());
        signSwayDeg_[i] = kSignSwayAmplitudeDeg * std::sin(2.0f * kPi * static_cast<float>(t) / kSignSwayPeriodSec + phi);
    }

    // 9. Bonus #4: File-driven solar panel keyframes
    solarTiltDeg_ = solarTrack_.evaluate(t);
}

void PlantAnimation::drawDrone() const {
    // Environmental inspection quadrotor facing +z in its local frame, aligned
    // to the Bezier curve tangent via yaw (about y) and pitch (about x).
    glPushMatrix();
    glTranslatef(dronePos_.x, dronePos_.y, dronePos_.z);
    glRotatef(droneYawDeg_, 0.0f, 1.0f, 0.0f);
    glRotatef(dronePitchDeg_, 1.0f, 0.0f, 0.0f);

    // Central fuselage
    paint(palette::kCabWhite);
    prim::block(0.85f, 0.30f, 1.15f);
    paint(palette::kRecycleGreen);
    glPushMatrix();
    glTranslatef(0.0f, 0.16f, -0.05f);
    prim::block(0.70f, 0.10f, 0.90f);
    glPopMatrix();

    // Forward optical/air-quality sensor nose (clearly marks the front +z)
    paint(palette::kSafetyYellow);
    glPushMatrix();
    glTranslatef(0.0f, -0.08f, 0.66f);
    prim::block(0.32f, 0.22f, 0.24f);
    glPopMatrix();
    paint(palette::kGlass);
    glPushMatrix();
    glTranslatef(0.0f, -0.08f, 0.79f);
    prim::block(0.20f, 0.14f, 0.04f);
    glPopMatrix();

    // Four diagonal rotor arms + spinning twin-blade rotors
    for (const float sx : {-1.0f, 1.0f}) {
        for (const float sz : {-1.0f, 1.0f}) {
            glPushMatrix();
            paint(palette::kSteelDark);
            glTranslatef(sx * 0.65f, 0.04f, sz * 0.65f);
            prim::block(0.75f, 0.07f, 0.10f);

            // Motor pod & spinning blades at arm tip
            glTranslatef(sx * 0.28f, 0.08f, sz * 0.12f);
            paint(palette::kSafetyYellow);
            shapes::cylinder(0.09f, 0.14f, 8);

            glTranslatef(0.0f, 0.15f, 0.0f);
            glRotatef(sx * sz * droneRotorDeg_, 0.0f, 1.0f, 0.0f);
            paint(palette::kRubber);
            prim::block(0.72f, 0.02f, 0.08f);
            prim::block(0.08f, 0.02f, 0.72f);
            glPopMatrix();
        }
    }

    glPopMatrix();
}

}  // namespace team29
