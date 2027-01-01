// Pool rings, all periodic: x(t) = c + A sin(2 pi t / T + phi_i), phi_i = i pi / 2
//   bobbing: y(t) = water + A_y sin(...)
//   drifting: x, z around the ring's spot, slower periods
//   rocking: roll and pitch a quarter period behind the bobbing
#include "PoolFloaters.h"

#include "Draw.h"
#include "Motion.h"

namespace team09 {
namespace {

using namespace palette;
namespace shapes = citylab::shapes;

constexpr float kWaterY = -0.22f;          // pool water surface (PoolSpa.cpp)
constexpr float kBobAmplitude = 0.05f;     // m
constexpr float kBobPeriodS = 2.6f;
constexpr float kDriftAmplitude = 0.5f;    // m
constexpr float kDriftPeriodXS = 11.0f;
constexpr float kDriftPeriodZS = 8.0f;
constexpr float kRockDeg = 6.0f;
constexpr float kSpinDegPerS = 6.0f;       // a slow turn on the water
constexpr float kRingRadius = 0.42f, kTubeRadius = 0.16f;

// Spots relative to the pool centre (18 x 8 m); the diving board is at x 0, z -4..-2.
constexpr float kSpot[PoolFloaters::kCount][2] = {{-5.5f, -1.0f}, {-2.5f, 2.0f}, {3.5f, 0.5f}, {6.5f, -1.5f}};
constexpr Color kRingColor[PoolFloaters::kCount] = {kCoral, kGold, kTeal, kCoral};

}  // namespace

void PoolFloaters::init(citylab::Context& ctx) {
    layout_ = makeLayout(ctx.plot());
    reset();
}

void PoolFloaters::reset() { place(0.0f); }

void PoolFloaters::update(const citylab::Frame& frame) { place(frame.time); }

void PoolFloaters::place(float t) {
    for (int i = 0; i < kCount; ++i) {
        const float phase = i * kPi * 0.5f;
        Pose& p = poses_[i];
        p.p = {wave(t, layout_.pool.x + kSpot[i][0], kDriftAmplitude, kDriftPeriodXS, phase),
               wave(t, kWaterY, kBobAmplitude, kBobPeriodS, phase),
               wave(t, layout_.pool.z + kSpot[i][1], kDriftAmplitude * 0.6f, kDriftPeriodZS, phase + 1.0f)};
        p.rollDeg = wave(t, 0.0f, kRockDeg, kBobPeriodS, phase - kPi * 0.5f);
        p.pitchDeg = wave(t, 0.0f, kRockDeg * 0.6f, kBobPeriodS * 1.3f, phase);
        p.yawDeg = kSpinDegPerS * t * (i % 2 ? 1.0f : -1.0f) + 40.0f * i;
    }
}

void PoolFloaters::draw(const citylab::Context& ctx) const {
    (void)ctx;
    for (int i = 0; i < kCount; ++i) {
        const Pose& p = poses_[i];
        glPushMatrix();
        glTranslatef(p.p.x, p.p.y, p.p.z);
        glRotatef(p.yawDeg, 0.0f, 1.0f, 0.0f);
        glRotatef(p.rollDeg, 0.0f, 0.0f, 1.0f);
        glRotatef(p.pitchDeg, 1.0f, 0.0f, 0.0f);
        setColor(kRingColor[i]);
        shapes::torus(kRingRadius, kTubeRadius, 14, 6);
        for (int k = 0; k < 4; ++k) {  // four white bands, like a life ring
            glPushMatrix();
            glRotatef(45.0f + 90.0f * k, 0.0f, 1.0f, 0.0f);
            block(kWhite, kRingRadius, 0.0f, 0.0f, 2.1f * kTubeRadius, 2.1f * kTubeRadius, 0.12f);
            glPopMatrix();
        }
        glPopMatrix();
    }
}

void PoolFloaters::onKey(int key) { (void)key; }

}  // namespace team09
