#include "TerminalAnimation.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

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

void resetBusState(BusDoorRampState& bus) {
    bus.door = EasedTransition{};
    bus.door.duration = kBusDoorMoveDurationSec;
    bus.door.currentValue = kBusDoorClosedDeg;
    bus.door.targetValue = kBusDoorClosedDeg;

    bus.ramp = EasedTransition{};
    bus.ramp.duration = kBusDoorMoveDurationSec;
    bus.ramp.currentValue = kBusRampRetractedM;
    bus.ramp.targetValue = kBusRampRetractedM;

    bus.toggleRequested = false;
    bus.rampTiltDeg = 0.0f;
    bus.steeringWheelDeg = 0.0f;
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

glm::vec2 evalBezierPosition(const CubicBezierSegment& seg, float t) {
    const float tc = std::clamp(t, 0.0f, 1.0f);
    const float u = 1.0f - tc;
    const float u2 = u * u;
    const float t2 = tc * tc;
    const float b0 = u2 * u;
    const float b1 = 3.0f * u2 * tc;
    const float b2 = 3.0f * u * t2;
    const float b3 = t2 * tc;
    return seg.p0 * b0 + seg.p1 * b1 + seg.p2 * b2 + seg.p3 * b3;
}

glm::vec2 evalBezierDerivative(const CubicBezierSegment& seg, float t) {
    const float tc = std::clamp(t, 0.0f, 1.0f);
    const float u = 1.0f - tc;
    const glm::vec2 d0 = seg.p1 - seg.p0;
    const glm::vec2 d1 = seg.p2 - seg.p1;
    const glm::vec2 d2 = seg.p3 - seg.p2;
    return 3.0f * (u * u * d0 + 2.0f * u * tc * d1 + tc * tc * d2);
}

glm::vec2 evalBezierSecondDerivative(const CubicBezierSegment& seg, float t) {
    const float tc = std::clamp(t, 0.0f, 1.0f);
    const float u = 1.0f - tc;
    const glm::vec2 dd0 = seg.p2 - 2.0f * seg.p1 + seg.p0;
    const glm::vec2 dd1 = seg.p3 - 2.0f * seg.p2 + seg.p1;
    return 6.0f * (u * dd0 + tc * dd1);
}

float computeBezierSegmentLength(const CubicBezierSegment& seg, int steps) {
    const int n = std::max(1, steps);
    float total = 0.0f;
    glm::vec2 prev = evalBezierPosition(seg, 0.0f);
    for (int i = 1; i <= n; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(n);
        const glm::vec2 curr = evalBezierPosition(seg, t);
        total += std::hypot(curr.x - prev.x, curr.y - prev.y);
        prev = curr;
    }
    return total;
}

float computeTotalRouteLength(int stepsPerSegment) {
    float total = 0.0f;
    for (const auto& seg : kBusRouteSegments) {
        total += computeBezierSegmentLength(seg, stepsPerSegment);
    }
    return total;
}

std::array<ContinuityCheckResult, kBusRouteSegmentCount> verifyRouteContinuity(float tolerance) {
    std::array<ContinuityCheckResult, kBusRouteSegmentCount> results{};
    for (int i = 0; i < kBusRouteSegmentCount; ++i) {
        const int nextIdx = (i + 1) % kBusRouteSegmentCount;
        const CubicBezierSegment& curr = kBusRouteSegments[static_cast<std::size_t>(i)];
        const CubicBezierSegment& next = kBusRouteSegments[static_cast<std::size_t>(nextIdx)];

        ContinuityCheckResult r{};
        r.fromSegment = i;
        r.toSegment = nextIdx;
        r.endPos = evalBezierPosition(curr, 1.0f);
        r.startPos = evalBezierPosition(next, 0.0f);
        r.incomingTangent = evalBezierDerivative(curr, 1.0f);
        r.outgoingTangent = evalBezierDerivative(next, 0.0f);
        r.posDiff = std::hypot(r.endPos.x - r.startPos.x, r.endPos.y - r.startPos.y);
        r.tangentDiff = std::hypot(r.incomingTangent.x - r.outgoingTangent.x,
                                   r.incomingTangent.y - r.outgoingTangent.y);
        r.passed = (r.posDiff <= tolerance) && (r.tangentDiff <= tolerance);
        results[static_cast<std::size_t>(i)] = r;
    }
    return results;
}

void resetAnimations(TerminalAnimState& state) {
    for (auto& bus : state.buses) {
        resetBusState(bus);
    }

    // Start Bus 2 at Segment 3, t = 0 on the Front Collector Road facing +X (visible from gate).
    state.busSegmentIndex = 3;
    state.busSegmentT = 0.0f;
    const CubicBezierSegment& startSeg = kBusRouteSegments[static_cast<std::size_t>(state.busSegmentIndex)];
    const glm::vec2 startPos = evalBezierPosition(startSeg, 0.0f);
    const glm::vec2 startDeriv = evalBezierDerivative(startSeg, 0.0f);
    state.busPos = {startPos.x, kAsphaltY, startPos.y};
    state.busYawDeg = std::atan2(startDeriv.x, startDeriv.y) * (180.0f / kPi);
    state.busTravelledM = 0.0f;
    state.busWheelSpinDeg = 0.0f;
    state.busFrontSteerDeg = 0.0f;
    state.showBezierPath = false;

    state.barrier = EasedTransition{};
    state.barrier.duration = kBarrierMoveDurationSec;
    state.barrier.currentValue = kBarrierClosedDeg;
    state.barrier.targetValue = kBarrierClosedDeg;
    state.barrierAngleDeg = kBarrierClosedDeg;

    state.terminalDoorSlideM = kGlassDoorClosedSlideM;
    state.conveyorOffsetM = 0.0f;
    state.conveyorRollerDeg = 0.0f;
}

void requestBusDoorToggle(TerminalAnimState& state, int busIndex) {
    if (busIndex < 0 || busIndex >= kBusCount) {
        return;
    }
    state.buses[static_cast<std::size_t>(busIndex)].toggleRequested = true;
}

void toggleBezierVisualization(TerminalAnimState& state) {
    state.showBezierPath = !state.showBezierPath;
}

void updateAnimations(TerminalAnimState& state, const citylab::Frame& frame) {
    const float dt = std::max(0.0f, frame.dt);

    // 1. Key-triggered hierarchical bus passenger door & telescopic boarding ramp per bus.
    for (auto& bus : state.buses) {
        if (bus.toggleRequested) {
            bus.toggleRequested = false;
            beginTransitionToggle(bus.door, frame.time, kBusDoorClosedDeg, kBusDoorOpenDeg,
                                  kBusDoorMoveDurationSec);
            beginTransitionToggle(bus.ramp, frame.time, kBusRampRetractedM, kBusRampExtendedM,
                                  kBusDoorMoveDurationSec);
        }
        evaluateTransition(bus.door, frame.time);
        evaluateTransition(bus.ramp, frame.time);

        const float rampFraction =
            (kBusRampExtendedM > 1e-5f) ? std::clamp(bus.ramp.currentValue / kBusRampExtendedM, 0.0f, 1.0f) : 0.0f;
        bus.rampTiltDeg = kBusRampMaxTiltDeg * rampFraction;
    }

    // 2. Stage 2 Moving Bus along the 4-segment closed C1 cubic Bezier route.
    //    Sub-step large dt values so accumulated arc distance & barrier crossing stay accurate.
    if (dt > 0.0f) {
        const int subSteps = std::max(1, static_cast<int>(std::ceil(dt / 0.05f)));
        const float subDt = dt / static_cast<float>(subSteps);
        const float stepT = subDt / kBusSegmentDurationSec;
        glm::vec2 prevXZ{state.busPos.x, state.busPos.z};

        for (int s = 0; s < subSteps; ++s) {
            state.busSegmentT += stepT;
            while (state.busSegmentT >= 1.0f) {
                state.busSegmentT -= 1.0f;
                state.busSegmentIndex = (state.busSegmentIndex + 1) % kBusRouteSegmentCount;
            }
            const CubicBezierSegment& seg =
                kBusRouteSegments[static_cast<std::size_t>(state.busSegmentIndex)];
            const glm::vec2 currXZ = evalBezierPosition(seg, state.busSegmentT);
            state.busTravelledM += std::hypot(currXZ.x - prevXZ.x, currXZ.y - prevXZ.y);
            prevXZ = currXZ;
        }
    }

    const CubicBezierSegment& activeSeg =
        kBusRouteSegments[static_cast<std::size_t>(state.busSegmentIndex)];
    const glm::vec2 posXZ = evalBezierPosition(activeSeg, state.busSegmentT);
    const glm::vec2 derivXZ = evalBezierDerivative(activeSeg, state.busSegmentT);
    const glm::vec2 secondXZ = evalBezierSecondDerivative(activeSeg, state.busSegmentT);

    state.busPos = {posXZ.x, kAsphaltY, posXZ.y};

    // Bus local +Z is forward, so Ry(yaw) maps (0,0,1) -> (sin(yaw), 0, cos(yaw)) => yaw = atan2(dx, dz).
    const float speedSq = derivXZ.x * derivXZ.x + derivXZ.y * derivXZ.y;
    float targetSteerDeg = 0.0f;
    if (speedSq > 1e-8f) {
        state.busYawDeg = std::atan2(derivXZ.x, derivXZ.y) * (180.0f / kPi);
        const float speed = std::sqrt(speedSq);
        const float signedCurvature = (derivXZ.y * secondXZ.x - derivXZ.x * secondXZ.y) / (speedSq * speed);
        const float steerRad = std::atan(kBusWheelbaseM * signedCurvature);
        targetSteerDeg = std::clamp(steerRad * (180.0f / kPi), -kBusMaxSteerDeg, kBusMaxSteerDeg);
    }

    // Smooth power-steering actuator tracks analytic curvature continuously across C1 junctions.
    const float steerAlpha = 1.0f - std::exp(-dt * 7.5f);
    state.busFrontSteerDeg += (targetSteerDeg - state.busFrontSteerDeg) * steerAlpha;
    state.buses[1].steeringWheelDeg = state.busFrontSteerDeg * kBusSteeringRatio;

    // Synchronize wheel spin angle (around bus-local +X axle) strictly with travelled path distance.
    state.busWheelSpinDeg = std::fmod((state.busTravelledM / kBusWheelRadiusM) * (180.0f / kPi), 360.0f);

    // 3. Bus-position-coordinated boom barrier at (26.2, 0.02, 14.0) on Right Entry Lane.
    //    Opens before the bus reaches z = 14 and stays open until rear bumper clears z = 14.
    const bool busInBarrierZone = (state.busSegmentIndex == 3 && state.busSegmentT >= 0.65f) ||
                                  (state.busSegmentIndex == 0 && state.busPos.z >= 6.45f);
    if (busInBarrierZone != state.barrier.targetOpen) {
        beginTransitionToggle(state.barrier, frame.time, kBarrierClosedDeg, kBarrierOpenDeg,
                              kBarrierMoveDurationSec);
    }
    evaluateTransition(state.barrier, frame.time);
    state.barrierAngleDeg = state.barrier.currentValue;

    // 4. Automatic symmetric sliding glass terminal doors (t = 1.2..2.7s opening, 4.8..6.3s closing).
    state.terminalDoorSlideM = evaluateHoldCycle(frame.time, kGlassDoorCycleSec, 1.2f, kGlassDoorMoveDurationSec,
                                                 4.8f, kGlassDoorClosedSlideM, kGlassDoorOpenSlideM);

    // 5. Continuous baggage conveyor belt & synchronized roller rotation.
    state.conveyorOffsetM = std::fmod(state.conveyorOffsetM + kConveyorSpeedMps * dt, kConveyorBeltLengthM);
    const float circumference = 2.0f * kPi * kConveyorRollerRadiusM;
    state.conveyorRollerDeg = std::fmod(state.conveyorRollerDeg - (kConveyorSpeedMps * dt / circumference) * 360.0f,
                                        360.0f);
    if (state.conveyorRollerDeg < 0.0f) {
        state.conveyorRollerDeg += 360.0f;
    }
}

void drawBezierRouteOverlay() {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT);
    glDisable(GL_LIGHTING);

    // 1. Sampled closed C1 cubic Bezier curve
    constexpr int kSamplesPerSegment = 32;
    const float curveY = kMarkingY + 0.22f;
    glLineWidth(2.5f);
    glColor3f(0.15f, 0.88f, 1.00f);
    glBegin(GL_LINE_LOOP);
    for (const auto& seg : kBusRouteSegments) {
        for (int i = 0; i < kSamplesPerSegment; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(kSamplesPerSegment);
            const glm::vec2 p = evalBezierPosition(seg, t);
            glVertex3f(p.x, curveY, p.y);
        }
    }
    glEnd();

    // 2. Control polygon segments connecting P0 -> P1 -> P2 -> P3
    const float polyY = kMarkingY + 0.16f;
    glLineWidth(1.5f);
    setColor(kTransitOrange);
    glBegin(GL_LINES);
    for (const auto& seg : kBusRouteSegments) {
        glVertex3f(seg.p0.x, polyY, seg.p0.y);
        glVertex3f(seg.p1.x, polyY, seg.p1.y);
        glVertex3f(seg.p1.x, polyY, seg.p1.y);
        glVertex3f(seg.p2.x, polyY, seg.p2.y);
        glVertex3f(seg.p2.x, polyY, seg.p2.y);
        glVertex3f(seg.p3.x, polyY, seg.p3.y);
    }
    glEnd();

    glLineWidth(1.0f);
    glPopAttrib();

    // 3. Control point markers: bright green spheres at C1 junctions, orange spheres at tangent handles
    for (const auto& seg : kBusRouteSegments) {
        setColor({0.22f, 0.90f, 0.36f});
        glPushMatrix();
        glTranslatef(seg.p0.x, 0.45f, seg.p0.y);
        citylab::shapes::sphere(0.36f, 8, 6);
        glPopMatrix();

        setColor(kTransitOrange);
        for (const glm::vec2& handle : {seg.p1, seg.p2}) {
            glPushMatrix();
            glTranslatef(handle.x, 0.35f, handle.y);
            citylab::shapes::sphere(0.24f, 8, 6);
            glPopMatrix();
        }
    }
}

}  // namespace team18
