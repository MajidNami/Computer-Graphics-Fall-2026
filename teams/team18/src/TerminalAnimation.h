#pragma once

#include <array>
#include <cstdint>
#include <random>

#include <citylab/CityLab.h>

#include "TerminalTypes.h"

namespace team18 {

// ---------------------------------------------------------------------------
// Stage 1 & Stage 2 Animation Constants (real physical units: deg, m, s, m/s)
// ---------------------------------------------------------------------------

constexpr int kBusCount = 2;
constexpr int kBusRouteSegmentCount = 12;

// Bus physical geometry constants matching drawCoachBus() in ReusableAssets.cpp.
constexpr float kBusWheelRadiusM = 0.50f;      // torus major 0.36 + tube 0.14 = 0.50 m
constexpr float kBusWheelbaseM = 6.70f;        // front axle z=+3.40 - rear axle z=-3.30
constexpr float kBusMaxSteerDeg = 36.0f;
constexpr float kBusSteeringRatio = 5.5f;      // calm, realistic steering wheel ratio
constexpr float kBusSpeedMps = 4.60f;          // constant translational speed (~16.56 km/h) along Bezier loop

// Key-triggered hierarchical bus passenger door & telescopic boarding ramp (keys '1', '2').
constexpr float kBusDoorClosedDeg = 0.0f;
constexpr float kBusDoorOpenDeg = 90.0f;          // >= 45 deg required
constexpr float kBusDoorMoveDurationSec = 1.80f;  // >= 1.0 s required

constexpr float kBusRampRetractedM = 0.0f;
constexpr float kBusRampExtendedM = 1.10f;        // >= 1.0 m required
constexpr float kBusRampMaxTiltDeg = 8.0f;

// Bus-position-coordinated boom barrier constants.
constexpr float kBarrierClosedDeg = 0.0f;
constexpr float kBarrierOpenDeg = 78.0f;
constexpr float kBarrierMoveDurationSec = 1.80f;  // >= 1.0 s required

// Automatic symmetric sliding glass entrance/exit doors on main terminal building.
constexpr float kGlassDoorClosedSlideM = 0.0f;
constexpr float kGlassDoorOpenSlideM = 2.15f;
constexpr float kGlassDoorMoveDurationSec = 1.50f;
constexpr float kGlassDoorCycleSec = 7.0f;

// Continuous baggage conveyor & synchronized luggage inside terminal concourse.
constexpr float kConveyorBeltStartX = -9.45f;
constexpr float kConveyorBeltEndX = -4.05f;
constexpr float kConveyorBeltLengthM = kConveyorBeltEndX - kConveyorBeltStartX;  // 5.40 m
constexpr float kConveyorSpeedMps = 0.85f;
constexpr float kConveyorRollerRadiusM = 0.08f;

// Stage 3 decorative fountain particle system constants (fixed-capacity pool, physical units).
constexpr int kFountainPoolSize = 104;  // maintains >= 100 active smooth 12-face droplets (3,744 verts)
constexpr std::uint32_t kFountainSeed = 18062026u;
constexpr glm::vec3 kFountainGravity{0.0f, -9.81f, 0.0f};
constexpr glm::vec3 kFountainWind{0.25f, 0.0f, -0.12f};
constexpr float kFountainDragCoeff = 0.30f;

// Cubic smoothstep easing: u in [0, 1] -> 3u^2 - 2u^3 (zero velocity at endpoints).
float easeInOutCubic(float u);

// Planar (x, z) cubic Bezier segment with 4 control points.
struct CubicBezierSegment {
    glm::vec2 p0;
    glm::vec2 p1;
    glm::vec2 p2;
    glm::vec2 p3;
};

// Closed 12-segment C1-continuous street-aligned circulation loop for Bus 2 around Plot TR-6.
// Dedicated straights stay strictly inside painted road boundary lines (kappa = 0), and
// 2-segment corner turns smoothly ramp curvature 0 -> peak -> 0 without clipping sidewalks.
//   Seg 0:      Front Collector Road straight (+X along z = +41.00)
//   Seg 1..2:   NE intersection turn (Front Collector -> Right Entry Lane)
//   Seg 3:      Right Entry Lane straight (-Z along x = +28.00, passes boom barrier)
//   Seg 4..5:   SE rear apron turn (Right Entry Lane -> Rear Apron)
//   Seg 6:      Rear Apron straight (-X along z = -30.50)
//   Seg 7..8:   SW rear apron turn (Rear Apron -> Left Exit Lane)
//   Seg 9:      Left Exit Lane straight (+Z along x = -30.50)
//   Seg 10..11: NW intersection turn (Left Exit Lane -> Front Collector Road)
constexpr std::array<CubicBezierSegment, kBusRouteSegmentCount> kBusRouteSegments{{
    {{-18.0000f, 41.0000f}, {-15.5000f, 41.0000f}, {14.5600f, 41.0000f}, {16.8000f, 41.0000f}},
    {{16.8000f, 41.0000f}, {19.0400f, 41.0000f}, {22.1760f, 41.0000f}, {25.0880f, 38.0880f}},
    {{25.0880f, 38.0880f}, {28.0000f, 35.1760f}, {28.0000f, 32.0400f}, {28.0000f, 29.8000f}},
    {{28.0000f, 29.8000f}, {28.0000f, 27.5600f}, {28.0000f, -9.5000f}, {28.0000f, -13.0000f}},
    {{28.0000f, -13.0000f}, {28.0000f, -16.5000f}, {28.0000f, -21.4000f}, {23.4500f, -25.9500f}},
    {{23.4500f, -25.9500f}, {18.9000f, -30.5000f}, {14.0000f, -30.5000f}, {10.5000f, -30.5000f}},
    {{10.5000f, -30.5000f}, {7.0000f, -30.5000f}, {-9.5000f, -30.5000f}, {-13.0000f, -30.5000f}},
    {{-13.0000f, -30.5000f}, {-16.5000f, -30.5000f}, {-21.4000f, -30.5000f}, {-25.9500f, -25.9500f}},
    {{-25.9500f, -25.9500f}, {-30.5000f, -21.4000f}, {-30.5000f, -16.5000f}, {-30.5000f, -13.0000f}},
    {{-30.5000f, -13.0000f}, {-30.5000f, -9.5000f}, {-30.5000f, 26.0000f}, {-30.5000f, 28.5000f}},
    {{-30.5000f, 28.5000f}, {-30.5000f, 31.0000f}, {-30.5000f, 34.5000f}, {-27.2500f, 37.7500f}},
    {{-27.2500f, 37.7500f}, {-24.0000f, 41.0000f}, {-20.5000f, 41.0000f}, {-18.0000f, 41.0000f}},
}};

// Manual Bernstein cubic Bezier evaluation and analytic derivatives (no external curve helpers).
glm::vec2 evalBezierPosition(const CubicBezierSegment& seg, float t);
glm::vec2 evalBezierDerivative(const CubicBezierSegment& seg, float t);
glm::vec2 evalBezierSecondDerivative(const CubicBezierSegment& seg, float t);
float computeBezierSegmentLength(const CubicBezierSegment& seg, int steps = 1000);
float computeTotalRouteLength(int stepsPerSegment = 1000);

struct ContinuityCheckResult {
    int fromSegment = 0;
    int toSegment = 0;
    glm::vec2 endPos{0.0f};
    glm::vec2 startPos{0.0f};
    glm::vec2 incomingTangent{0.0f};
    glm::vec2 outgoingTangent{0.0f};
    float posDiff = 0.0f;
    float tangentDiff = 0.0f;
    bool passed = false;
};

std::array<ContinuityCheckResult, kBusRouteSegmentCount> verifyRouteContinuity(float tolerance = 1e-4f);

// Transition descriptor supporting smooth mid-flight reversal without jumps.
struct EasedTransition {
    float startValue = 0.0f;
    float targetValue = 0.0f;
    double startTime = 0.0;
    float duration = 1.80f;
    float currentValue = 0.0f;
    bool targetOpen = false;
    bool active = false;
};

// Independent animation state for a single coach bus (door, ramp, steering wheel).
struct BusDoorRampState {
    EasedTransition door;
    EasedTransition ramp;
    bool toggleRequested = false;
    float rampTiltDeg = 0.0f;
    float steeringWheelDeg = 0.0f;
};

// Fixed-capacity particle slot for the decorative plaza fountain spray.
struct FountainParticle {
    glm::vec3 pos{0.0f};
    glm::vec3 vel{0.0f};
    float age = 0.0f;
    float lifetime = 1.0f;
    float baseSize = 0.045f;
    bool active = false;
};

struct TerminalAnimState {
    std::array<BusDoorRampState, kBusCount> buses{};

    // Stage 2 moving bus route state (drives Bus 2 root, wheels, steering, and barrier).
    int busSegmentIndex = 0;
    float busSegmentT = 0.0f;
    float busArcLengthM = 0.0f;
    glm::vec3 busPos{-18.0f, kAsphaltY, 41.0f};
    float busYawDeg = 90.0f;
    float busTravelledM = 0.0f;
    float busWheelSpinDeg = 0.0f;
    float busFrontSteerDeg = 0.0f;
    bool showBezierPath = false;
    bool showNormals = false;

    // Bus-position-triggered boom barrier state.
    EasedTransition barrier{};
    float barrierAngleDeg = kBarrierClosedDeg;

    float terminalDoorSlideM = kGlassDoorClosedSlideM;
    float conveyorOffsetM = 0.0f;
    float conveyorRollerDeg = 0.0f;

    // Stage 3 decorative fountain fixed-capacity particle pool & deterministic PRNG.
    std::array<FountainParticle, kFountainPoolSize> particles{};
    std::mt19937 particleRng{kFountainSeed};
};

// Restores all Stage 1, Stage 2, and Stage 3 animations and particles to their initial state (F8).
void resetAnimations(TerminalAnimState& state);

// Queues a passenger-door & boarding-ramp toggle for busIndex (0 = Bus 1, 1 = Bus 2).
void requestBusDoorToggle(TerminalAnimState& state, int busIndex);

// Toggles display of the cubic Bezier path, control points, and control polygon (key 'b').
void toggleBezierVisualization(TerminalAnimState& state);

// Toggles display of vertex/face normal vectors on custom shapes and curved surfaces (key 'n').
void toggleNormalVisualization(TerminalAnimState& state);

// Advances all Stage 1, Stage 2, and Stage 3 animations strictly using frame.dt and frame.time.
void updateAnimations(TerminalAnimState& state, const citylab::Frame& frame);

// Draws the cubic Bezier curve, control polygon, and control points in plot space when enabled.
void drawBezierRouteOverlay();

// Renders active fountain spray droplets from read-only animation state in plot coordinates.
void drawFountainParticles(const TerminalAnimState& state, float daylight = 1.0f);

}  // namespace team18
