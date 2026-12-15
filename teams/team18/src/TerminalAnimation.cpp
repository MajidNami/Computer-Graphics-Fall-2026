#include "TerminalAnimation.h"

#include <algorithm>
#include <cmath>

namespace team18 {
namespace {

constexpr float kRadToDeg = 57.29577951308232f;

void updateCycleTarget(EasedTransition& transition, double simTime, double now, double period, double openStart,
                       double closeStart, float closedVal, float openVal, float durationS) {
    const double phase = std::fmod(simTime, period);
    const bool shouldBeOpen = (phase >= openStart && phase < closeStart);
    const float desired = shouldBeOpen ? openVal : closedVal;
    transition.setTarget(desired, now, durationS);
}

}  // namespace

float easeInOut(float u) {
    u = std::clamp(u, 0.0f, 1.0f);
    return u * u * (3.0f - 2.0f * u);
}

void EasedTransition::reset(float initialValue) {
    startValue = initialValue;
    targetValue = initialValue;
    currentValue = initialValue;
    startTime = 0.0;
    duration = 1.0f;
    active = false;
}

void EasedTransition::setTarget(float newTarget, double now, float moveDuration) {
    if (std::fabs(newTarget - targetValue) < 1e-4f &&
        (active || std::fabs(currentValue - newTarget) < 1e-4f)) {
        return;
    }
    // Capture currentValue so reversing mid-motion continues smoothly without jumping.
    startValue = currentValue;
    targetValue = newTarget;
    startTime = now;
    duration = std::max(0.01f, moveDuration);
    active = true;
}

void EasedTransition::update(double now) {
    if (!active) return;
    const float u = static_cast<float>(now - startTime) / duration;
    if (u >= 1.0f) {
        currentValue = targetValue;
        active = false;
    } else if (u <= 0.0f) {
        currentValue = startValue;
    } else {
        const float e = easeInOut(u);
        currentValue = startValue + (targetValue - startValue) * e;
    }
}

void resetAnimations(TerminalAnimationState& state) {
    state.busDoorAngle.reset(0.0f);
    state.boardingRampExt.reset(0.0f);
    state.busDoorOpenRequested = false;
    state.busDoorTogglePending = false;

    state.barrierAngle.reset(kBarrierClosedDeg);
    state.barrierSimTimeS = 0.0;
    state.barrierAutoCycle = true;
    state.barrierManualOpen = false;
    state.barrierManualPending = false;

    state.terminalDoorSlide.reset(kTerminalDoorClosedSlideM);
    state.terminalDoorSimTimeS = 0.0;
    state.terminalDoorAutoCycle = true;
    state.terminalDoorManualOpen = false;
    state.terminalDoorManualPending = false;

    state.conveyorBeltOffsetM = 0.0f;
    state.conveyorRollerAngleDeg = 0.0f;
    state.luggagePosM = kInitialLuggagePosM;
    state.conveyorRunning = true;
}

void handleAnimationKey(TerminalAnimationState& state, int key) {
    switch (key) {
    case 'p':
        state.busDoorOpenRequested = !state.busDoorOpenRequested;
        state.busDoorTogglePending = true;
        break;
    case 'b':
        if (state.barrierAutoCycle) {
            state.barrierAutoCycle = false;
            state.barrierManualOpen = (state.barrierAngle.targetValue < kBarrierOpenDeg * 0.5f);
        } else {
            state.barrierManualOpen = !state.barrierManualOpen;
        }
        state.barrierManualPending = true;
        break;
    case 'g':
        if (state.terminalDoorAutoCycle) {
            state.terminalDoorAutoCycle = false;
            state.terminalDoorManualOpen = (state.terminalDoorSlide.targetValue < kTerminalDoorOpenSlideM * 0.5f);
        } else {
            state.terminalDoorManualOpen = !state.terminalDoorManualOpen;
        }
        state.terminalDoorManualPending = true;
        break;
    case 'c':
        state.conveyorRunning = !state.conveyorRunning;
        break;
    default:
        break;
    }
}

void updateAnimations(TerminalAnimationState& state, const citylab::Frame& frame) {
    const float dt = std::max(0.0f, frame.dt);
    const double now = frame.time;

    // 1. Hierarchical bus passenger door & telescopic boarding ramp (key-triggered easing).
    if (state.busDoorTogglePending) {
        state.busDoorTogglePending = false;
        const float targetDeg = state.busDoorOpenRequested ? kBusDoorOpenDeg : 0.0f;
        const float targetExtM = state.busDoorOpenRequested ? kBoardingRampMaxExtM : 0.0f;
        state.busDoorAngle.setTarget(targetDeg, now, kBusDoorAnimDurationS);
        state.boardingRampExt.setTarget(targetExtM, now, kBoardingRampAnimDurationS);
    }
    state.busDoorAngle.update(now);
    state.boardingRampExt.update(now);

    // 2. Bus-lane boom barrier (Stage 1 provisional time-driven cycle; Stage 2 replaces with bus proximity).
    if (state.barrierAutoCycle) {
        state.barrierSimTimeS += static_cast<double>(dt);
        updateCycleTarget(state.barrierAngle, state.barrierSimTimeS, now, kBarrierCyclePeriodS,
                          kBarrierCycleOpenStartS, kBarrierCycleCloseStartS, kBarrierClosedDeg,
                          kBarrierOpenDeg, kBarrierAnimDurationS);
    } else if (state.barrierManualPending) {
        state.barrierManualPending = false;
        state.barrierAngle.setTarget(state.barrierManualOpen ? kBarrierOpenDeg : kBarrierClosedDeg, now,
                                     kBarrierAnimDurationS);
    }
    state.barrierAngle.update(now);

    // 3. Terminal sliding glass entrance doors (symmetrical +-X).
    if (state.terminalDoorAutoCycle) {
        state.terminalDoorSimTimeS += static_cast<double>(dt);
        updateCycleTarget(state.terminalDoorSlide, state.terminalDoorSimTimeS, now, kTerminalDoorCyclePeriodS,
                          kTerminalDoorCycleOpenStartS, kTerminalDoorCycleCloseStartS,
                          kTerminalDoorClosedSlideM, kTerminalDoorOpenSlideM, kTerminalDoorAnimDurationS);
    } else if (state.terminalDoorManualPending) {
        state.terminalDoorManualPending = false;
        state.terminalDoorSlide.setTarget(
            state.terminalDoorManualOpen ? kTerminalDoorOpenSlideM : kTerminalDoorClosedSlideM, now,
            kTerminalDoorAnimDurationS);
    }
    state.terminalDoorSlide.update(now);

    // 4. Continuous baggage conveyor & synchronized luggage pieces.
    if (state.conveyorRunning && dt > 0.0f) {
        const float stepM = kConveyorSpeedMps * dt;
        state.conveyorBeltOffsetM = std::fmod(state.conveyorBeltOffsetM + stepM, kConveyorLoopPerimeterM);
        const float rollerDegStep = (stepM / kConveyorRollerRadiusM) * kRadToDeg;
        state.conveyorRollerAngleDeg = std::fmod(state.conveyorRollerAngleDeg + rollerDegStep, 360.0f);
        for (float& pos : state.luggagePosM) {
            pos = std::fmod(pos + stepM, kLuggageTrackSpanM);
        }
    }
}

}  // namespace team18
