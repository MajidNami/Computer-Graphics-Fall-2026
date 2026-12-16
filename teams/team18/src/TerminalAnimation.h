#pragma once

#include <array>

#include <citylab/CityLab.h>

#include "TerminalTypes.h"

namespace team18 {

// ---------------------------------------------------------------------------
// Stage 1 & Stage 2 Animation Constants (real physical units: deg, m, s, m/s)
// ---------------------------------------------------------------------------

constexpr int kBusCount = 2;
constexpr int kBusRouteSegmentCount = 4;

// Bus physical geometry constants matching drawCoachBus() in ReusableAssets.cpp.
constexpr float kBusWheelRadiusM = 0.50f;    // torus major 0.36 + tube 0.14 = 0.50 m
constexpr float kBusWheelbaseM = 6.70f;      // front axle z=+3.40 - rear axle z=-3.30
constexpr float kBusMaxSteerDeg = 34.0f;
constexpr float kBusSteeringRatio = 10.0f;   // cockpit steering wheel deg per 1 deg road wheel
constexpr float kBusSegmentDurationSec = 7.50f;  // 30.0 s full loop across 4 equal-time segments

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

// Cubic smoothstep easing: u in [0, 1] -> 3u^2 - 2u^3 (zero velocity at endpoints).
float easeInOutCubic(float u);

// Planar (x, z) cubic Bezier segment with 4 control points.
struct CubicBezierSegment {
    glm::vec2 p0;
    glm::vec2 p1;
    glm::vec2 p2;
    glm::vec2 p3;
};

// Closed 4-segment C1-continuous circulation loop for Bus 2 around Plot TR-6.
// Segment 0: Right Entry Lane -> Boom Barrier -> NE Corner -> Rear Apron
// Segment 1: Rear Apron -> NW Corner -> Left Exit Lane
// Segment 2: Left Exit Lane -> SW Corner -> Front Collector Road
// Segment 3: Front Collector Road (start point visible from gate) -> SE Corner -> Entry
constexpr std::array<CubicBezierSegment, kBusRouteSegmentCount> kBusRouteSegments{{
    {{27.50f, 22.00f}, {27.50f, 3.25f}, {27.50f, -30.00f}, {10.00f, -30.00f}},
    {{10.00f, -30.00f}, {-7.50f, -30.00f}, {-29.50f, -30.00f}, {-29.50f, -12.00f}},
    {{-29.50f, -12.00f}, {-29.50f, 6.00f}, {-29.50f, 40.75f}, {-11.00f, 40.75f}},
    {{-11.00f, 40.75f}, {7.50f, 40.75f}, {27.50f, 40.75f}, {27.50f, 22.00f}},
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

struct TerminalAnimState {
    std::array<BusDoorRampState, kBusCount> buses{};

    // Stage 2 moving bus route state (drives Bus 2 root, wheels, steering, and barrier).
    int busSegmentIndex = 3;
    float busSegmentT = 0.0f;
    glm::vec3 busPos{-11.0f, kAsphaltY, 40.75f};
    float busYawDeg = 90.0f;
    float busTravelledM = 0.0f;
    float busWheelSpinDeg = 0.0f;
    float busFrontSteerDeg = 0.0f;
    bool showBezierPath = false;

    // Bus-position-triggered boom barrier state.
    EasedTransition barrier{};
    float barrierAngleDeg = kBarrierClosedDeg;

    float terminalDoorSlideM = kGlassDoorClosedSlideM;
    float conveyorOffsetM = 0.0f;
    float conveyorRollerDeg = 0.0f;
};

// Restores all Stage 1 & Stage 2 animations and toggles to their initial state (F8).
void resetAnimations(TerminalAnimState& state);

// Queues a passenger-door & boarding-ramp toggle for busIndex (0 = Bus 1, 1 = Bus 2).
void requestBusDoorToggle(TerminalAnimState& state, int busIndex);

// Toggles display of the cubic Bezier path, control points, and control polygon (key 'b').
void toggleBezierVisualization(TerminalAnimState& state);

// Advances all Stage 1 & Stage 2 animations strictly using frame.dt and frame.time.
void updateAnimations(TerminalAnimState& state, const citylab::Frame& frame);

// Draws the cubic Bezier curve, control polygon, and control points in plot space when enabled.
void drawBezierRouteOverlay();

}  // namespace team18
