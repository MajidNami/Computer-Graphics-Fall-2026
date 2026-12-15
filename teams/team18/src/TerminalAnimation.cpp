#include "TerminalAnimation.h"

#include <algorithm>
#include <cmath>

namespace team18 {
namespace {

constexpr float kPi = 3.14159265358979323846f;

void beginTransitionToggle(EasedTransition& tr, double nowSec, float closedVal, float openVal,
                           float fullDurationSec) {
    tr.targetOpen = !tr.targetOpen;
    const float nextTarget = tr.targetOpen ? openVal : closedVal;
    const float fullSpan = std::fabs(openVal - closedVal);
    const float remainingSpan = std::fabs(nextTarget - tr.currentValue);
    const float fraction = (fullSpan > 1e-5f) ? std::clamp(remainingSpan / fullSpan, 0.0f, 1.0f) : 1.0f;

    // Capture currentValue as the new startValue so mid-motion reversal never jumps.
    tr.startValue = tr.currentValue;
    tr.targetValue = nextTarget;
    tr.startTime = nowSec;
    tr.duration = std::max(1.0f, fullDurationSec * fraction);  // Always >= 1.0 s
    tr.active = true;
}

void evaluateTransition(EasedTransition& tr, double nowSec) {
    if (!tr.active) {
        return;
    }
    const float elapsed = static_cast<float>(nowSec - tr.startTime);
    const float u = (tr.duration > 1e-5f) ? std::clamp(elapsed / tr.duration, 0.0f, 1.0f) : 1.0f;
    const float s = easeInOutCubic(u);
    tr.currentValue = tr.startValue + (tr.targetValue - tr.startValue) * s;
    if (u >= 1.0f) {
        tr.currentValue = tr.targetValue;
        tr.active = false;
    }
}

// Evaluates a symmetric open-hold-close cycle using easeInOutCubic.
float evaluateHoldCycle(double timeSec, float cycleSec, float openStartSec, float moveDurationSec,
                        float closeStartSec, float closedVal, float openVal) {
    const float t = static_cast<float>(std::fmod(std::max(0.0, timeSec), static_cast<double>(cycleSec)));
    if (t < openStartSec) {
        return closedVal;
    }
    if (t < openStartSec + moveDurationSec) {
        const float u = (t - openStartSec) / moveDurationSec;
        return closedVal + (openVal - closedVal) * easeInOutCubic(u);
    }
    if (t < closeStartSec) {
        return openVal;
    }
    if (t < closeStartSec + moveDurationSec) {
        const float u = (t - closeStartSec) / moveDurationSec;
        return openVal + (closedVal - openVal) * easeInOutCubic(u);
    }
    return closedVal;
}

}  // namespace

float easeInOutCubic(float u) {
    u = std::clamp(u, 0.0f, 1.0f);
    return u * u * (3.0f - 2.0f * u);
}

void resetAnimations(TerminalAnimState& state) {
    state.busDoor = EasedTransition{};
    state.busDoor.duration = kBusDoorMoveDurationSec;
    state.busDoor.currentValue = kBusDoorClosedDeg;
    state.busDoor.targetValue = kBusDoorClosedDeg;

    state.busRamp = EasedTransition{};
    state.busRamp.duration = kBusDoorMoveDurationSec;
    state.busRamp.currentValue = kBusRampRetractedM;
    state.busRamp.targetValue = kBusRampRetractedM;

    state.busDoorToggleRequested = false;
    state.busRampTiltDeg = 0.0f;

    state.barrierAngleDeg = kBarrierClosedDeg;
    state.terminalDoorSlideM = kGlassDoorClosedSlideM;
    state.conveyorOffsetM = 0.0f;
    state.conveyorRollerDeg = 0.0f;
}

void requestBusDoorToggle(TerminalAnimState& state) {
    state.busDoorToggleRequested = true;
}

void updateAnimations(TerminalAnimState& state, const citylab::Frame& frame) {
    // 1. Key-triggered hierarchical bus passenger door & telescopic boarding ramp.
    if (state.busDoorToggleRequested) {
        state.busDoorToggleRequested = false;
        beginTransitionToggle(state.busDoor, frame.time, kBusDoorClosedDeg, kBusDoorOpenDeg,
                              kBusDoorMoveDurationSec);
        beginTransitionToggle(state.busRamp, frame.time, kBusRampRetractedM, kBusRampExtendedM,
                              kBusDoorMoveDurationSec);
    }
    evaluateTransition(state.busDoor, frame.time);
    evaluateTransition(state.busRamp, frame.time);

    const float rampFraction =
        (kBusRampExtendedM > 1e-5f) ? std::clamp(state.busRamp.currentValue / kBusRampExtendedM, 0.0f, 1.0f) : 0.0f;
    state.busRampTiltDeg = kBusRampMaxTiltDeg * rampFraction;

    // 2. Provisional time-driven boom barrier cycle (t = 2.0..3.8s opening, 5.6..7.4s closing).
    state.barrierAngleDeg = evaluateHoldCycle(frame.time, kBarrierCycleSec, 2.0f, kBarrierMoveDurationSec, 5.6f,
                                              kBarrierClosedDeg, kBarrierOpenDeg);

    // 3. Automatic symmetric sliding glass terminal doors (t = 1.2..2.7s opening, 4.8..6.3s closing).
    state.terminalDoorSlideM = evaluateHoldCycle(frame.time, kGlassDoorCycleSec, 1.2f, kGlassDoorMoveDurationSec,
                                                 4.8f, kGlassDoorClosedSlideM, kGlassDoorOpenSlideM);

    // 4. Continuous baggage conveyor belt & synchronized roller rotation.
    const float dt = std::max(0.0f, frame.dt);
    state.conveyorOffsetM = std::fmod(state.conveyorOffsetM + kConveyorSpeedMps * dt, kConveyorBeltLengthM);
    const float circumference = 2.0f * kPi * kConveyorRollerRadiusM;
    state.conveyorRollerDeg = std::fmod(state.conveyorRollerDeg - (kConveyorSpeedMps * dt / circumference) * 360.0f,
                                        360.0f);
    if (state.conveyorRollerDeg < 0.0f) {
        state.conveyorRollerDeg += 360.0f;
    }
}

}  // namespace team18
