#pragma once

#include <citylab/CityLab.h>

namespace team18 {

// ---------------------------------------------------------------------------
// Stage 1 Animation Constants (real physical units: deg, m, s, m/s)
// ---------------------------------------------------------------------------

// Key-triggered hierarchical bus passenger door & telescopic boarding ramp ('o').
constexpr float kBusDoorClosedDeg = 0.0f;
constexpr float kBusDoorOpenDeg = 90.0f;          // >= 45 deg required
constexpr float kBusDoorMoveDurationSec = 1.80f;  // >= 1.0 s required

constexpr float kBusRampRetractedM = 0.0f;
constexpr float kBusRampExtendedM = 1.10f;        // >= 1.0 m required
constexpr float kBusRampMaxTiltDeg = 8.0f;

// Provisional time-driven boom barrier cycle (replaced by bus-position trigger in Stage 2).
constexpr float kBarrierClosedDeg = 0.0f;
constexpr float kBarrierOpenDeg = 78.0f;
constexpr float kBarrierMoveDurationSec = 1.80f;  // >= 1.0 s required
constexpr float kBarrierCycleSec = 8.0f;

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

struct TerminalAnimState {
    EasedTransition busDoor;
    EasedTransition busRamp;
    bool busDoorToggleRequested = false;
    float busRampTiltDeg = 0.0f;

    float barrierAngleDeg = kBarrierClosedDeg;
    float terminalDoorSlideM = kGlassDoorClosedSlideM;

    float conveyorOffsetM = 0.0f;
    float conveyorRollerDeg = 0.0f;
};

// Restores all Stage 1 animations and timers to their initial state (F8).
void resetAnimations(TerminalAnimState& state);

// Queues a passenger-door & boarding-ramp toggle (processed inside update()).
void requestBusDoorToggle(TerminalAnimState& state);

// Advances all Stage 1 animations strictly using frame.dt and frame.time.
void updateAnimations(TerminalAnimState& state, const citylab::Frame& frame);

}  // namespace team18
