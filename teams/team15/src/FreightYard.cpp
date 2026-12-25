#include "FreightYard.h"

namespace team15 {
namespace {
constexpr float holdBeforeSeconds = 5.0f;   // train waits at its start
constexpr float shuntSeconds = 7.0f;        // eased drive to the crane (and back)
constexpr float approachMeters = 24.0f;     // start position is this far from the crane
constexpr float padOffsetMeters = 4.8f;     // pad is this far behind the siding
constexpr float deckTopMeters = 1.2f;       // wagon deck and pad share one height
constexpr float containerLength = 6.1f, containerHeight = 2.6f, containerWidth = 2.4f;
constexpr float spreaderUpMeters = 6.3f;    // spreader height with the cable all in
constexpr float spreaderToContainerMeters = 1.4f;
constexpr float wheelRadiusMeters = 0.42f;
constexpr float wheelWidthMeters = 0.14f;
constexpr float gaugeHalfMeters = 0.72f;    // rails at +-0.72 m (standard gauge 1.435 m)
constexpr float locoOffsetMeters = 9.6f;    // locomotive centre in the wagon frame
constexpr float craneLegX = 3.9f, craneHeight = 6.9f;
constexpr float craneSpanBackMeters = 10.0f;  // distance between the two crane frames in z
constexpr float sleeperSpacingMeters = 1.9f;
constexpr Color gravel{0.50f, 0.50f, 0.47f};
constexpr Color ballast{0.38f, 0.37f, 0.35f};
constexpr Color rail{0.55f, 0.57f, 0.60f};
constexpr Color craneYellow{0.95f, 0.75f, 0.14f};
constexpr Color boxRed{0.72f, 0.16f, 0.14f};

Color darker(Color c) { return {c.r * 0.78f, c.g * 0.78f, c.b * 0.78f}; }

void wheel(float x, float z, float spinDeg) {
    place(x, Layout::railTop + wheelRadiusMeters, z - wheelWidthMeters / 2.0f);
    glRotatef(90, 1, 0, 0);
    glRotatef(-spinDeg, 0, 1, 0);  // rolling forwards (+x) turns clockwise about +z
    cylinder(0, 0, 0, wheelRadiusMeters, wheelWidthMeters, asphalt, 8);
    box(wheelRadiusMeters * 0.6f, wheelWidthMeters + 0.02f, 0, 0.12f, 0.02f, 0.12f, yellow);
    endPlace();
}
}  // namespace

void drawContainer(Color body) {
    box(0, 0, 0, containerLength, containerHeight, containerWidth, body);
    for (const float side : {-1.0f, 1.0f})
        for (const float x : {-1.5f, 1.5f})  // ribs of the corrugated side
            box(x, 0, side * (containerWidth / 2.0f + 0.02f), 0.14f, containerHeight - 0.1f, 0.05f, darker(body));
}

void FreightYard::init(const Layout& l, citylab::Context& ctx) {
    sidingZ_ = l.z(-0.84f);
    padZ_ = sidingZ_ - padOffsetMeters;
    craneX_ = l.x(-0.45f);
    xMin_ = l.x(-0.82f);
    xMax_ = l.x(-0.05f);
    xStart_ = craneX_ + approachMeters;
    keysFromFile_ = keys_.loadFile(ctx.assetPath("assets/crane_keyframes.txt"));
    if (!keysFromFile_) keys_.useDefaults();
    reset();
}

float FreightYard::periodSeconds() const {
    return holdBeforeSeconds + shuntSeconds + keys_.durationSeconds() + shuntSeconds;
}

FreightYard::State FreightYard::evaluate(double timeSeconds) const {
    const float period = periodSeconds();
    const int cycle = static_cast<int>(std::floor(timeSeconds / period));
    const float tc = static_cast<float>(timeSeconds - static_cast<double>(cycle) * period);
    const bool odd = cycle % 2 != 0;  // odd runs bring the container back to the wagon
    const float craneStart = holdBeforeSeconds + shuntSeconds;
    const float craneEnd = craneStart + keys_.durationSeconds();

    float f = 0.0f;  // 0 = train at its start, 1 = wagon under the crane
    if (tc >= holdBeforeSeconds && tc < craneStart) f = smoothstep((tc - holdBeforeSeconds) / shuntSeconds);
    else if (tc >= craneStart && tc < craneEnd) f = 1.0f;
    else if (tc >= craneEnd && tc < craneEnd + shuntSeconds) f = 1.0f - smoothstep((tc - craneEnd) / shuntSeconds);

    State s;
    s.trainX = xStart_ + (craneX_ - xStart_) * f;
    s.rolledMeters = xStart_ - s.trainX;
    const bool working = tc >= craneStart && tc < craneEnd;
    const float local = tc - craneStart;
    s.crane = keys_.at(working ? local : 0.0f);
    if (odd) s.crane.trolley = 1.0f - s.crane.trolley;  // mirror: pad -> wagon

    const ContainerAt origin = odd ? ContainerAt::Pad : ContainerAt::Wagon;
    const ContainerAt target = odd ? ContainerAt::Wagon : ContainerAt::Pad;
    if (tc < craneStart) s.where = origin;
    else if (tc >= craneEnd) s.where = target;
    else if (local < keys_.gripStartSeconds()) s.where = origin;
    else if (local < keys_.gripEndSeconds()) s.where = ContainerAt::Hook;
    else s.where = target;

    const float centreY = deckTopMeters + containerHeight / 2.0f;
    switch (s.where) {
    case ContainerAt::Wagon: s.containerPos = glm::vec3(s.trainX, centreY, sidingZ_); break;
    case ContainerAt::Pad: s.containerPos = glm::vec3(craneX_, centreY, padZ_); break;
    case ContainerAt::Hook: {
        const float z = sidingZ_ + (padZ_ - sidingZ_) * s.crane.trolley;
        const float spreaderY = spreaderUpMeters - s.crane.hoistMeters;
        s.containerPos = glm::vec3(craneX_, spreaderY - spreaderToContainerMeters, z);
        break;
    }
    }
    return s;
}

void FreightYard::drawTrack() const {
    const float length = xMax_ - xMin_, centre = (xMax_ + xMin_) / 2.0f;
    plane(centre, 0.026f, sidingZ_ - 2.4f, length + 6.0f, 10.0f, gravel);
    plane(centre, 0.03f, sidingZ_, length, 3.2f, ballast);
    for (float x = xMin_ + 0.8f; x < xMax_; x += sleeperSpacingMeters)
        box(x, 0.13f, sidingZ_, 0.26f, 0.2f, 2.5f, wood);
    for (const float side : {-1.0f, 1.0f}) box(centre, 0.29f, sidingZ_ + side * gaugeHalfMeters, length, 0.12f, 0.1f, rail);
    // Buffer stop at the dead end.
    box(xMin_ + 0.4f, 0.8f, sidingZ_, 0.5f, 1.2f, 2.2f, navy);
    for (const float side : {-1.0f, 1.0f}) box(xMin_ + 0.95f, 0.8f, sidingZ_ + side * gaugeHalfMeters, 0.35f, 0.25f, 0.25f, steel);
}

void FreightYard::drawStacks() const {
    // The ground pad the crane sets the container on, and a few parked containers.
    box(craneX_, deckTopMeters / 2.0f, padZ_, containerLength + 1.0f, deckTopMeters, containerWidth + 0.8f, paving);
    struct Parked { float dx, level; Color c; };
    const Parked parked[] = {{-8.6f, 0, {0.15f, 0.32f, 0.62f}}, {-8.6f, 1, {0.17f, 0.45f, 0.30f}},
                             {8.6f, 0, {0.60f, 0.62f, 0.62f}},  {15.2f, 0, {0.90f, 0.50f, 0.12f}},
                             {15.2f, 1, white}};
    for (const Parked& p : parked) {
        place(craneX_ + p.dx, containerHeight / 2.0f + p.level * containerHeight, padZ_);
        drawContainer(p.c);
        endPlace();
    }
}

void FreightYard::drawCrane(const State& s) const {
    const float zNear = sidingZ_ + 3.4f, zFar = zNear - craneSpanBackMeters, zMid = (zNear + zFar) / 2.0f;
    // Level 1: the portal frame (legs, end beams and two girders along z).
    for (const float x : {-craneLegX, craneLegX})
        for (const float z : {zNear, zFar}) box(craneX_ + x, craneHeight / 2.0f, z, 0.5f, craneHeight, 0.5f, craneYellow);
    for (const float z : {zNear, zFar}) box(craneX_, craneHeight, z, 2.0f * craneLegX + 0.5f, 0.5f, 0.5f, craneYellow);
    for (const float x : {-craneLegX, craneLegX}) box(craneX_ + x, craneHeight + 0.3f, zMid, 0.45f, 0.5f, craneSpanBackMeters + 0.5f, craneYellow);
    // Level 2: the trolley rolls along the girders (joint 1, along z).
    const float trolleyZ = sidingZ_ + (padZ_ - sidingZ_) * s.crane.trolley;
    place(craneX_, craneHeight + 0.85f, trolleyZ);
    box(0, 0, 0, 2.0f * craneLegX + 0.6f, 0.5f, 1.3f, navy);
    box(0, 0.4f, 0, 1.0f, 0.3f, 0.9f, white);  // hoist drum housing
    // Level 3: the spreader hangs on four cables (joint 2, up and down).
    const float spreaderY = spreaderUpMeters - s.crane.hoistMeters;
    const float cableTop = craneHeight + 0.6f, cableBottom = spreaderY + 0.1f;
    for (const float dx : {-2.5f, 2.5f})
        for (const float dz : {-0.9f, 0.9f})
            box(dx, (cableTop + cableBottom) / 2.0f - (craneHeight + 0.85f), dz, 0.05f, cableTop - cableBottom, 0.05f, steel);
    box(0, spreaderY - (craneHeight + 0.85f), 0, containerLength, 0.2f, containerWidth, navy);
    endPlace();
}

void FreightYard::drawTrain(const State& s) const {
    const float spin = s.rolledMeters / wheelRadiusMeters * kDegPerRad;
    place(s.trainX, 0, sidingZ_, 180.0f);  // model front is +x; the train drives towards -x
    // Flat wagon.
    box(0, 1.1f, 0, 10.0f, 0.2f, 2.7f, wood);
    for (const float x : {-4.9f, 4.9f})
        for (const float z : {-1.3f, 1.3f}) box(x, 1.45f, z, 0.1f, 0.5f, 0.1f, steel);
    for (const float x : {-3.6f, 3.6f})
        for (const float z : {-gaugeHalfMeters, gaugeHalfMeters}) wheel(x, z, spin);
    box(5.3f, 1.05f, 0, 0.6f, 0.15f, 0.3f, steel);  // coupler to the locomotive
    // Locomotive.
    place(locoOffsetMeters, 0, 0);
    box(0, 1.25f, 0, 8.0f, 0.5f, 2.7f, steel);
    box(-0.7f, 2.4f, 0, 6.2f, 1.8f, 2.7f, yellow);
    box(-0.7f, 2.2f, 0, 6.22f, 0.25f, 2.72f, navy);
    box(2.7f, 2.75f, 0, 2.6f, 2.5f, 2.7f, navy);
    box(4.02f, 3.0f, 0, 0.06f, 0.9f, 2.2f, glass);
    box(2.7f, 4.05f, 0, 2.8f, 0.12f, 2.9f, white);
    for (const float z : {-0.8f, 0.8f}) box(4.03f, 1.7f, z, 0.05f, 0.25f, 0.35f, white);  // headlights
    cylinder(-2.0f, 3.3f, 0, 0.2f, 0.5f, steel, 8);
    box(-4.3f, 1.05f, 0, 0.6f, 0.15f, 0.3f, steel);
    for (const float x : {-3.2f, -2.0f, 2.0f, 3.2f})
        for (const float z : {-gaugeHalfMeters, gaugeHalfMeters}) wheel(x, z, spin);
    endPlace();
    endPlace();
}

void FreightYard::draw() const {
    drawTrack();
    drawStacks();
    drawCrane(state_);
    drawTrain(state_);
    place(state_.containerPos.x, state_.containerPos.y, state_.containerPos.z);
    drawContainer(boxRed);
    endPlace();
}

}  // namespace team15
