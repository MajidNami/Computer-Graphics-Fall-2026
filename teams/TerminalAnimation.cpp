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

// Arc-length table for approximately constant physical-speed movement along the Bezier loop.
// Uses kStepsPerSeg = 256 uniform parameter intervals (257 sample points) per Bezier segment
// -> 3,072 intervals (3,073 cumulative samples) across all 12 segments.
struct RouteArcTable {
    static constexpr int kStepsPerSeg = 256;
    static constexpr int kTotalSamples = kBusRouteSegmentCount * kStepsPerSeg;
    std::array<float, kTotalSamples + 1> cumLength{};
    float totalLength = 0.0f;
};

const RouteArcTable& getRouteArcTable() {
    static const RouteArcTable table = []() {
        RouteArcTable t;
        t.cumLength[0] = 0.0f;
        int idx = 0;
        for (int s = 0; s < kBusRouteSegmentCount; ++s) {
            const CubicBezierSegment& seg = kBusRouteSegments[static_cast<std::size_t>(s)];
            glm::vec2 prev = evalBezierPosition(seg, 0.0f);
            for (int step = 1; step <= RouteArcTable::kStepsPerSeg; ++step) {
                const float u = static_cast<float>(step) / static_cast<float>(RouteArcTable::kStepsPerSeg);
                const glm::vec2 curr = evalBezierPosition(seg, u);
                t.cumLength[static_cast<std::size_t>(idx + 1)] =
                    t.cumLength[static_cast<std::size_t>(idx)] + std::hypot(curr.x - prev.x, curr.y - prev.y);
                prev = curr;
                ++idx;
            }
        }
        t.totalLength = t.cumLength[RouteArcTable::kTotalSamples];
        return t;
    }();
    return table;
}

void mapArcLengthToSegment(float arcLengthM, int& outSegIndex, float& outSegT) {
    const RouteArcTable& table = getRouteArcTable();
    if (table.totalLength <= 1e-5f) {
        outSegIndex = 0;
        outSegT = 0.0f;
        return;
    }
    float s = std::fmod(arcLengthM, table.totalLength);
    if (s < 0.0f) {
        s += table.totalLength;
    }
    const auto it = std::upper_bound(table.cumLength.begin() + 1, table.cumLength.end(), s);
    int sampleIdx = static_cast<int>(it - table.cumLength.begin()) - 1;
    sampleIdx = std::clamp(sampleIdx, 0, RouteArcTable::kTotalSamples - 1);

    const float s0 = table.cumLength[static_cast<std::size_t>(sampleIdx)];
    const float s1 = table.cumLength[static_cast<std::size_t>(sampleIdx + 1)];
    const float localFrac = (s1 > s0 + 1e-6f) ? std::clamp((s - s0) / (s1 - s0), 0.0f, 1.0f) : 0.0f;

    outSegIndex = sampleIdx / RouteArcTable::kStepsPerSeg;
    const int stepInSeg = sampleIdx % RouteArcTable::kStepsPerSeg;
    outSegT = (static_cast<float>(stepInSeg) + localFrac) / static_cast<float>(RouteArcTable::kStepsPerSeg);
}

float computeSignedCurvature(const CubicBezierSegment& seg, float t) {
    const glm::vec2 deriv = evalBezierDerivative(seg, t);
    const glm::vec2 second = evalBezierSecondDerivative(seg, t);
    const float speedSq = deriv.x * deriv.x + deriv.y * deriv.y;
    if (speedSq <= 1e-8f) {
        return 0.0f;
    }
    return (deriv.y * second.x - deriv.x * second.y) / (speedSq * std::sqrt(speedSq));
}

glm::vec3 getFountainNozzleOrigin() {
    return {kFountainX, kPlazaY + kFountainNozzleLocalY, kFountainZ};
}

void spawnFountainParticle(std::mt19937& rng, FountainParticle& p, float initialAge) {
    constexpr float kTwoPi = 6.28318530717958647692f;
    std::uniform_real_distribution<float> angleDist(0.0f, kTwoPi);
    std::uniform_real_distribution<float> slopeDist(0.06f, 0.25f);
    std::uniform_real_distribution<float> speedYDist(3.85f, 4.95f);
    std::uniform_real_distribution<float> lifeDist(0.95f, 1.28f);
    std::uniform_real_distribution<float> sizeDist(0.034f, 0.064f);

    const float theta = angleDist(rng);
    const float slope = slopeDist(rng);
    const float vy = speedYDist(rng);
    const float radialSpeed = vy * slope;

    p.pos = getFountainNozzleOrigin();
    p.vel = {radialSpeed * std::cos(theta), vy, radialSpeed * std::sin(theta)};
    p.age = initialAge;
    p.lifetime = lifeDist(rng);
    p.baseSize = sizeDist(rng);
    p.active = true;
}

void stepParticleEuler(FountainParticle& p, float stepDt) {
    // Explicit Euler with gravity, gentle breeze/wind, and linear aerodynamic drag:
    //   a(t) = g + wind - k_drag * v(t)
    //   v(t + dt) = v(t) + a(t) * dt
    //   x(t + dt) = x(t) + v(t) * dt
    const glm::vec3 acc = kFountainGravity + kFountainWind - kFountainDragCoeff * p.vel;
    const glm::vec3 prevVel = p.vel;
    p.vel += acc * stepDt;
    p.pos += prevVel * stepDt;
    p.age += stepDt;
}

void advanceParticle(std::mt19937& rng, FountainParticle& p, float dt) {
    if (!p.active || dt <= 0.0f) {
        return;
    }
    constexpr float kWaterSurfaceY = kPlazaY + kFountainWaterLocalY;  // 0.455 m
    const int subSteps = (dt <= 0.105f) ? 1 : std::max(2, static_cast<int>(std::ceil(dt / 0.05f)));
    const float subDt = dt / static_cast<float>(subSteps);
    for (int s = 0; s < subSteps; ++s) {
        stepParticleEuler(p, subDt);
        // Recycle immediately upon lifetime expiration OR collision with the fountain water surface.
        if (p.age >= p.lifetime || p.pos.y <= kWaterSurfaceY) {
            spawnFountainParticle(rng, p, 0.0f);
        }
    }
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

    // Start Bus 2 on Segment 0 (Front Collector Road straight facing +X, visible from gate).
    state.busSegmentIndex = 0;
    state.busSegmentT = 0.0f;
    state.busArcLengthM = 0.0f;
    const CubicBezierSegment& startSeg = kBusRouteSegments[static_cast<std::size_t>(state.busSegmentIndex)];
    const glm::vec2 startPos = evalBezierPosition(startSeg, 0.0f);
    const glm::vec2 startDeriv = evalBezierDerivative(startSeg, 0.0f);
    state.busPos = {startPos.x, kAsphaltY, startPos.y};
    state.busYawDeg = std::atan2(startDeriv.x, startDeriv.y) * (180.0f / kPi);
    state.busTravelledM = 0.0f;
    state.busWheelSpinDeg = 0.0f;
    state.busFrontSteerDeg = 0.0f;
    state.showBezierPath = false;
    state.showNormals = false;

    state.barrier = EasedTransition{};
    state.barrier.duration = kBarrierMoveDurationSec;
    state.barrier.currentValue = kBarrierClosedDeg;
    state.barrier.targetValue = kBarrierClosedDeg;
    state.barrierAngleDeg = kBarrierClosedDeg;

    state.terminalDoorSlideM = kGlassDoorClosedSlideM;
    state.conveyorOffsetM = 0.0f;
    state.conveyorRollerDeg = 0.0f;

    // Reset fixed-capacity fountain particle pool and PRNG deterministically, staggering initial ages
    // so >= 100 particles form a full continuous fountain plume immediately after F8 reset.
    constexpr float kWaterSurfaceY = kPlazaY + kFountainWaterLocalY;
    state.particleRng.seed(kFountainSeed);
    for (int i = 0; i < kFountainPoolSize; ++i) {
        FountainParticle& p = state.particles[static_cast<std::size_t>(i)];
        spawnFountainParticle(state.particleRng, p, 0.0f);
        const float targetAge =
            ((static_cast<float>(i) + 0.5f) / static_cast<float>(kFountainPoolSize)) * 0.92f * p.lifetime;
        const int preSteps = std::max(1, static_cast<int>(std::ceil(targetAge / 0.02f)));
        const float preDt = targetAge / static_cast<float>(preSteps);
        for (int s = 0; s < preSteps; ++s) {
            stepParticleEuler(p, preDt);
            if (p.age >= p.lifetime || p.pos.y <= kWaterSurfaceY) {
                spawnFountainParticle(state.particleRng, p, 0.0f);
            }
        }
    }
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

void toggleNormalVisualization(TerminalAnimState& state) {
    state.showNormals = !state.showNormals;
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

    // 2. Stage 2 Moving Bus along the 12-segment street-aligned C1 cubic Bezier loop.
    //    Advances at constant translational speed kBusSpeedMps along the cumulative arc-length table.
    const RouteArcTable& arcTable = getRouteArcTable();
    if (dt > 0.0f && arcTable.totalLength > 1e-5f) {
        const float ds = kBusSpeedMps * dt;
        state.busArcLengthM = std::fmod(state.busArcLengthM + ds, arcTable.totalLength);
        state.busTravelledM += ds;
        mapArcLengthToSegment(state.busArcLengthM, state.busSegmentIndex, state.busSegmentT);
    }

    const CubicBezierSegment& activeSeg =
        kBusRouteSegments[static_cast<std::size_t>(state.busSegmentIndex)];
    const glm::vec2 posXZ = evalBezierPosition(activeSeg, state.busSegmentT);
    const glm::vec2 derivXZ = evalBezierDerivative(activeSeg, state.busSegmentT);
    const float signedCurvature = computeSignedCurvature(activeSeg, state.busSegmentT);

    state.busPos = {posXZ.x, kAsphaltY, posXZ.y};

    // Bus local +Z is forward, so Ry(yaw) maps (0,0,1) -> (sin(yaw), 0, cos(yaw)) => yaw = atan2(dx, dz).
    const float speedSq = derivXZ.x * derivXZ.x + derivXZ.y * derivXZ.y;
    float targetSteerDeg = 0.0f;
    if (speedSq > 1e-8f) {
        state.busYawDeg = std::atan2(derivXZ.x, derivXZ.y) * (180.0f / kPi);
        const float steerRad = std::atan(kBusWheelbaseM * signedCurvature);
        const float steerDeg = steerRad * (180.0f / kPi);
        targetSteerDeg = std::clamp(steerDeg, -kBusMaxSteerDeg, kBusMaxSteerDeg);
    }

    // Track curvature smoothly across C1/G2 curves so road wheels and cockpit wheel return
    // gently to 0 deg right as each corner transition ends.
    const float steerAlpha = 1.0f - std::exp(-dt * 12.0f);
    state.busFrontSteerDeg += (targetSteerDeg - state.busFrontSteerDeg) * steerAlpha;
    state.buses[1].steeringWheelDeg = state.busFrontSteerDeg * kBusSteeringRatio;

    // Synchronize wheel spin angle (around bus-local +X axle) strictly with travelled path distance.
    state.busWheelSpinDeg = std::fmod((state.busTravelledM / kBusWheelRadiusM) * (180.0f / kPi), 360.0f);

    // 3. Bus-position-coordinated boom barrier at (26.2, 0.02, 14.0) on Right Entry Lane.
    //    Opens before the bus enters Segment 3 / reaches z = 14 and closes once rear bumper clears.
    const bool busInBarrierZone = (state.busSegmentIndex == 2 && state.busSegmentT >= 0.45f) ||
                                  (state.busSegmentIndex == 3 && state.busPos.z >= 6.45f);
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

    // 6. Stage 3 decorative fountain particle pool Euler integration & continuous respawning.
    for (auto& p : state.particles) {
        advanceParticle(state.particleRng, p, dt);
    }
}

void drawBezierRouteOverlay() {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT);
    glDisable(GL_LIGHTING);

    // 1. Sampled closed C1 cubic Bezier curve
    constexpr int kSamplesPerSegment = 16;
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

    // 3. Control point markers: bright green spheres at junctions, orange spheres at tangent handles
    for (const auto& seg : kBusRouteSegments) {
        setColor({0.22f, 0.90f, 0.36f});
        glPushMatrix();
        glTranslatef(seg.p0.x, 0.45f, seg.p0.y);
        citylab::shapes::sphere(0.32f, 6, 4);
        glPopMatrix();

        setColor(kTransitOrange);
        for (const glm::vec2& handle : {seg.p1, seg.p2}) {
            glPushMatrix();
            glTranslatef(handle.x, 0.35f, handle.y);
            citylab::shapes::sphere(0.20f, 6, 4);
            glPopMatrix();
        }
    }

    // TEMPORARY: De Casteljau verification sphere at Segment 1 midpoint t = 0.5: (20.692, 0.25, 40.636).
    // Remove this block after capturing report/bezier_verification.png.
    setColor({0.96f, 0.14f, 0.48f});
    glPushMatrix();
    glTranslatef(20.692f, 0.25f, 40.636f);
    citylab::shapes::sphere(0.28f, 12, 8);
    glPopMatrix();
}

void drawFountainParticles(const TerminalAnimState& state, float daylight) {
    // Render all active droplets in a single batched GL_TRIANGLES call using a low-poly
    // 12-face smooth gyroelongated unit sphere (8 unit vertices, 12 faces = 36 verts/droplet
    // => 104 * 36 = 3,744 verts total) with exact unit spherical normals for smooth shading.
    struct UnitVec3 {
        float x;
        float y;
        float z;
    };
    constexpr float kY = 1.0f / 3.0f;
    // sqrt(8) / 3 = 0.9428090415820634f; split along 0/120/240 deg and 60/180/300 deg
    constexpr float kR = 0.9428090415820634f;
    constexpr float kHalfR = 0.4714045207910317f;       // kR * cos(60 deg)
    constexpr float kSin60R = 0.8164965809277260f;      // kR * sin(60 deg)

    static constexpr std::array<UnitVec3, 8> kDropVerts{{
        {   0.0f,  1.0f,      0.0f},   // 0: north pole
        {     kR,    kY,      0.0f},   // 1: upper 0 deg
        {-kHalfR,    kY, -kSin60R},   // 2: upper 120 deg
        {-kHalfR,    kY,  kSin60R},   // 3: upper 240 deg
        { kHalfR,   -kY, -kSin60R},   // 4: lower 60 deg
        {    -kR,   -kY,      0.0f},   // 5: lower 180 deg
        { kHalfR,   -kY,  kSin60R},   // 6: lower 300 deg
        {   0.0f, -1.0f,      0.0f},   // 7: south pole
    }};
    static constexpr std::array<std::array<int, 3>, 12> kDropFaces{{
        {{0, 1, 2}}, {{0, 2, 3}}, {{0, 3, 1}},
        {{1, 4, 2}}, {{4, 5, 2}}, {{2, 5, 3}},
        {{5, 6, 3}}, {{3, 6, 1}}, {{6, 4, 1}},
        {{7, 5, 4}}, {{7, 6, 5}}, {{7, 4, 6}},
    }};

    const float nightFactor = computeNightFactor(daylight);
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_LIGHTING_BIT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    applyMaterialSpec(kMatTile);
    if (nightFactor > 0.01f) {
        setEmissionRgb(0.10f * nightFactor, 0.24f * nightFactor, 0.34f * nightFactor);
    }

    glBegin(GL_TRIANGLES);
    for (const auto& p : state.particles) {
        if (!p.active || p.lifetime <= 1e-5f) {
            continue;
        }
        const float u = std::clamp(p.age / p.lifetime, 0.0f, 1.0f);

        // Age-dependent droplet radius: compact jet -> round plume bead -> finer mist
        const float sizeScale =
            (u < 0.35f) ? (0.68f + 0.56f * (u / 0.35f)) : (1.24f - 0.54f * ((u - 0.35f) / 0.65f));
        const float radius = p.baseSize * sizeScale;

        // Age-dependent color (bright aerated white-cyan -> translucent sky blue) & alpha fade
        float r = 0.88f;
        float g = 0.96f;
        float b = 1.00f;
        if (u < 0.40f) {
            const float k = u / 0.40f;
            r = 0.88f + (0.58f - 0.88f) * k;
            g = 0.96f + (0.84f - 0.96f) * k;
            b = 1.00f + (0.98f - 1.00f) * k;
        } else {
            const float k = (u - 0.40f) / 0.60f;
            r = 0.58f + (0.36f - 0.58f) * k;
            g = 0.84f + (0.72f - 0.84f) * k;
            b = 0.98f + (0.95f - 0.98f) * k;
        }

        float alpha = 0.92f;
        if (u < 0.08f) {
            alpha = 0.50f + 0.42f * (u / 0.08f);
        } else if (u < 0.75f) {
            alpha = 0.92f - 0.17f * ((u - 0.08f) / 0.67f);
        } else {
            alpha = 0.75f * (1.0f - (u - 0.75f) / 0.25f) + 0.06f * ((u - 0.75f) / 0.25f);
        }
        glColor4f(r, g, b, alpha);

        const float cx = p.pos.x;
        const float cy = p.pos.y;
        const float cz = p.pos.z;

        for (const auto& face : kDropFaces) {
            for (int corner = 0; corner < 3; ++corner) {
                const UnitVec3& n = kDropVerts[static_cast<std::size_t>(face[static_cast<std::size_t>(corner)])];
                glNormal3f(n.x, n.y, n.z);
                glVertex3f(cx + radius * n.x, cy + radius * n.y, cz + radius * n.z);
            }
        }
    }
    glEnd();

    glDepthMask(GL_TRUE);
    glPopAttrib();
}

}  // namespace team18
