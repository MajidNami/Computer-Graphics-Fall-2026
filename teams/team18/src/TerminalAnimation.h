#pragma once

#include <array>

#include <citylab/Zone.h>

namespace team18 {

// Named Stage 1 animation parameters with explicit physical units.
constexpr float kBusDoorOpenDeg = 85.0f;
constexpr float kBusDoorAnimDurationS = 1.40f;
constexpr float kBoardingRampMaxExtM = 1.15f;
constexpr float kBoardingRampAnimDurationS = 1.40f;

constexpr float kBarrierClosedDeg = 0.0f;
constexpr float kBarrierOpenDeg = 75.0f;
constexpr float kBarrierAnimDurationS = 1.40f;
constexpr float kBarrierCyclePeriodS = 8.00f;
constexpr float kBarrierCycleOpenStartS = 2.00f;
constexpr float kBarrierCycleCloseStartS = 6.00f;

constexpr float kTerminalDoorClosedSlideM = 0.0f;
constexpr float kTerminalDoorOpenSlideM = 2.30f;
constexpr float kTerminalDoorAnimDurationS = 1.30f;
constexpr float kTerminalDoorCyclePeriodS = 6.60f;
constexpr float kTerminalDoorCycleOpenStartS = 1.80f;
constexpr float kTerminalDoorCycleCloseStartS = 4.80f;

constexpr float kConveyorRunLengthM = 4.20f;
constexpr float kConveyorRollerRadiusM = 0.115f;
constexpr float kConveyorLoopPerimeterM = 2.0f * kConveyorRunLengthM + 2.0f * 3.14159265f * kConveyorRollerRadiusM;
constexpr float kConveyorSpeedMps = 0.65f;
constexpr int kConveyorSlatCount = 24;
constexpr int kLuggageCount = 3;
constexpr float kLuggageTrackSpanM = 4.20f;
constexpr std::array<float, kLuggageCount> kInitialLuggagePosM = {0.50f, 1.90f, 3.30f};

// Smooth cubic Hermite easing with zero slope at u = 0 and u = 1.
float easeInOut(float u);

// Time-driven transition that captures currentValue when retargeted mid-flight so motion never jumps.
struct EasedTransition {
    float startValue = 0.0f;
    float targetValue = 0.0f;
    float currentValue = 0.0f;
    double startTime = 0.0;
    float duration = 1.0f;
    bool active = false;

    void reset(float initialValue);
    void setTarget(float newTarget, double now, float moveDuration);
    void update(double now);
};

// Complete Stage 1 animation state updated strictly in Zone::update() and read-only in Zone::draw().
struct TerminalAnimationState {
    // Bus Bay 1 hierarchical passenger door & telescopic boarding ramp (key 'p').
    EasedTransition busDoorAngle{};
    EasedTransition boardingRampExt{};
    bool busDoorOpenRequested = false;
    bool busDoorTogglePending = false;

    // Entry-lane boom barrier (provisional Stage 1 time-driven cycle; key 'b' toggles manual override).
    EasedTransition barrierAngle{};
    double barrierSimTimeS = 0.0;
    bool barrierAutoCycle = true;
    bool barrierManualOpen = false;
    bool barrierManualPending = false;

    // Terminal sliding glass entrance doors (automatic cycle; key 'g' toggles manual override).
    EasedTransition terminalDoorSlide{};
    double terminalDoorSimTimeS = 0.0;
    bool terminalDoorAutoCycle = true;
    bool terminalDoorManualOpen = false;
    bool terminalDoorManualPending = false;

    // Interior baggage conveyor and synchronized luggage pieces (key 'c' pauses/resumes).
    float conveyorBeltOffsetM = 0.0f;
    float conveyorRollerAngleDeg = 0.0f;
    std::array<float, kLuggageCount> luggagePosM = kInitialLuggagePosM;
    bool conveyorRunning = true;
};

void resetAnimations(TerminalAnimationState& state);
void handleAnimationKey(TerminalAnimationState& state, int key);
void updateAnimations(TerminalAnimationState& state, const citylab::Frame& frame);

}  // namespace team18
