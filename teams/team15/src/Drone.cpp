#include "RailMotion.h"

namespace team15 {
namespace {
constexpr float cruiseMetersPerSecond = 5.0f;
constexpr float startRampSeconds = 3.0f;   // eases up to cruise speed after a reset
constexpr float rotorDegPerSecond = 3240.0f;  // 9 turns per second, drawn slowly on purpose
constexpr float armLengthMeters = 1.1f;
constexpr float rotorBladeMeters = 0.85f;
constexpr int armCount = 4;
}  // namespace

void Drone::init(const Layout& l) {
    // Eight points round the platform roof, 9 to 11 m above the ground.
    const float z = l.platformZ();
    const std::vector<glm::vec3> points = {
        {l.x(-0.62f), 9.0f, z - 2.0f}, {l.x(-0.33f), 10.5f, z + 7.0f}, {l.x(0.00f), 9.2f, z + 9.0f},
        {l.x(0.33f), 10.8f, z + 7.0f}, {l.x(0.62f), 9.5f, z - 2.0f},   {l.x(0.35f), 11.0f, z - 11.0f},
        {l.x(0.00f), 9.8f, z - 13.0f}, {l.x(-0.35f), 10.8f, z - 11.0f}};
    path_ = BezierPath::fromCatmullRom(points, true);
    path_.buildLengthTable();
    reset();
}

void Drone::reset() {
    distanceMeters_ = 0.0f;
    rotorDeg_ = 0.0f;
    elapsed_ = 0.0;
}

void Drone::update(const citylab::Frame& frame) {
    elapsed_ += frame.dt;
    const float ramp = smoothstep(static_cast<float>(elapsed_) / startRampSeconds);
    distanceMeters_ = std::fmod(distanceMeters_ + cruiseMetersPerSecond * ramp * frame.dt, path_.length());
    rotorDeg_ = std::fmod(rotorDeg_ + rotorDegPerSecond * frame.dt, 360.0f);
}

void Drone::draw() const {
    const PathSample s = path_.atDistance(distanceMeters_);
    const PathPose pose = poseOnPath(path_, distanceMeters_, cruiseMetersPerSecond);

    place(s.position.x, s.position.y, s.position.z, pose.yawDeg);  // root: placed and turned by the path
    glRotatef(pose.pitchDeg, 0, 0, 1);
    glRotatef(-pose.bankDeg, 1, 0, 0);
    box(0, 0, 0, 0.8f, 0.2f, 0.55f, navy);
    box(0, 0.14f, 0, 0.45f, 0.1f, 0.35f, white);
    box(0.28f, -0.14f, 0, 0.18f, 0.14f, 0.2f, steel);  // camera pod
    box(-0.1f, 0.2f, 0.12f, 0.08f, 0.06f, 0.06f, Color{0.8f, 0.12f, 0.12f});
    box(-0.1f, 0.2f, -0.12f, 0.08f, 0.06f, 0.06f, Color{0.15f, 0.65f, 0.25f});
    for (int i = 0; i < armCount; ++i) {
        place(0, 0, 0, 45.0f + 90.0f * static_cast<float>(i));  // level 2: arm
        box(armLengthMeters / 2.0f, 0, 0, armLengthMeters, 0.06f, 0.08f, steel);
        place(armLengthMeters, 0.07f, 0);                         // level 3: rotor on the arm tip
        cylinder(0, 0, 0, 0.07f, 0.08f, navy, 8);
        glRotatef((i % 2 ? -1.0f : 1.0f) * rotorDeg_, 0, 1, 0);   // neighbours turn opposite ways
        box(0, 0.08f, 0, rotorBladeMeters, 0.015f, 0.09f, white);
        box(0, 0.08f, 0, 0.09f, 0.015f, rotorBladeMeters, white);
        endPlace();
        endPlace();
    }
    endPlace();
}

}  // namespace team15
