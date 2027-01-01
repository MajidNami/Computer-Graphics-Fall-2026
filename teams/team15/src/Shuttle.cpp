#include "PlazaMotion.h"
#include "Easing.h"

namespace team15 {
namespace {
constexpr float cruiseMetersPerSecond = 6.0f;
constexpr float startRampSeconds = 3.0f;      // eases up to cruise speed after a reset
constexpr float loopCentreXFraction = -0.425f;     // loop lies on the left of the entrance axis
constexpr float loopHalfRunFraction = 0.1375f;     // straight runs reach centre +- x(0.175)
constexpr float loopCentreZFraction = 0.62f;
constexpr float turnRadiusFraction = 0.075f;      // of the plot depth, 7.5 m on TR-1
constexpr float quarterCircleHandle = 0.5522847f; // handle length / radius of a Bezier quarter circle
constexpr float pathHeightMeters = 0.12f;         // just above the paving, for the path guide
constexpr float wheelRadiusMeters = 0.32f;
constexpr float wheelWidthMeters = 0.18f;
constexpr float groundMeters = 0.04f;
constexpr std::array<float, Shuttle::carCount> carBackOffsetMeters{0.0f, 3.7f, 7.0f};
constexpr Color signalRed{0.80f, 0.12f, 0.12f};

// Wheel: a cylinder turned onto its side with a lug so the turning shows.
void wheel(float x, float z, float spinDeg) {
    place(x, wheelRadiusMeters + groundMeters, z - wheelWidthMeters / 2.0f);
    glRotatef(90, 1, 0, 0);
    glRotatef(-spinDeg, 0, 1, 0);  // rolling forwards (+x) turns clockwise about +z
    cylinder(0, 0, 0, wheelRadiusMeters, wheelWidthMeters, asphalt, 8);
    box(wheelRadiusMeters * 0.65f, wheelWidthMeters + 0.02f, 0, 0.12f, 0.02f, 0.12f, yellow);
    endPlace();
}

void tractor(float spinDeg) {
    box(0, 0.45f, 0, 2.8f, 0.28f, 1.3f, navy);
    box(0.85f, 0.85f, 0, 1.0f, 0.55f, 1.2f, yellow);  // bonnet
    box(-0.2f, 1.1f, 0, 1.3f, 0.95f, 1.22f, ivory);   // cab
    box(0.46f, 1.2f, 0, 0.06f, 0.6f, 1.1f, glass);    // windscreen
    box(-0.2f, 1.64f, 0, 1.5f, 0.08f, 1.45f, navy);   // roof
    box(-0.2f, 1.74f, 0, 0.2f, 0.12f, 0.2f, yellow);  // beacon
    for (const float z : {-0.45f, 0.45f}) box(1.4f, 0.8f, z, 0.05f, 0.14f, 0.24f, white);
    box(-1.55f, 0.5f, 0, 0.4f, 0.08f, 0.1f, steel);   // tow bar
    for (const float x : {-0.9f, 0.95f})
        for (const float z : {-0.62f, 0.62f}) wheel(x, z, spinDeg);
}

void cart(float spinDeg, bool covered) {
    box(0, 0.42f, 0, 2.5f, 0.12f, 1.25f, steel);
    box(0, 0.8f, 0, 2.3f, 0.6f, 1.1f, covered ? ivory : wood);
    box(0, 1.14f, 0, 2.4f, 0.07f, 1.2f, covered ? navy : steel);
    box(1.4f, 0.5f, 0, 0.4f, 0.08f, 0.1f, steel);     // tow bar to the car ahead
    for (const float x : {-0.8f, 0.8f})
        for (const float z : {-0.6f, 0.6f}) wheel(x, z, spinDeg);
}

// Report marker: B(0.5) of segment 2 (the first quarter turn), drawn as a small sphere.
constexpr bool showPathMarker = false;
}  // namespace

void Shuttle::init(const Layout& l) {
    // A stadium: two straight runs and four quarter turns, six cubic segments.
    // Every handle has the same length h, so each joint satisfies P3 - P2 = Q1 - Q0 (C1).
    const float x0 = l.x(loopCentreXFraction), xc = l.x(loopHalfRunFraction), zc = l.z(loopCentreZFraction);
    const float r = l.d * turnRadiusFraction, h = quarterCircleHandle * r;
    const float zb = zc - r, zt = zc + r, y = pathHeightMeters;
    using V = glm::vec3;
    path_ = BezierPath(true);
    path_.add({V(x0 - xc, y, zb), V(x0 - xc + h, y, zb), V(x0 + xc - h, y, zb), V(x0 + xc, y, zb)});
    path_.add({V(x0 + xc, y, zb), V(x0 + xc + h, y, zb), V(x0 + xc + r, y, zc - h), V(x0 + xc + r, y, zc)});
    path_.add({V(x0 + xc + r, y, zc), V(x0 + xc + r, y, zc + h), V(x0 + xc + h, y, zt), V(x0 + xc, y, zt)});
    path_.add({V(x0 + xc, y, zt), V(x0 + xc - h, y, zt), V(x0 - xc + h, y, zt), V(x0 - xc, y, zt)});
    path_.add({V(x0 - xc, y, zt), V(x0 - xc - h, y, zt), V(x0 - xc - r, y, zc + h), V(x0 - xc - r, y, zc)});
    path_.add({V(x0 - xc - r, y, zc), V(x0 - xc - r, y, zc - h), V(x0 - xc - h, y, zb), V(x0 - xc, y, zb)});
    path_.buildLengthTable();
    reset();
}

void Shuttle::reset() {
    distanceMeters_ = 0.0f;
    elapsed_ = 0.0;
}

void Shuttle::update(const citylab::Frame& frame) {
    elapsed_ += frame.dt;
    const float ramp = smoothstep(static_cast<float>(elapsed_) / startRampSeconds);
    distanceMeters_ = std::fmod(distanceMeters_ + cruiseMetersPerSecond * ramp * frame.dt, path_.length());
}

void Shuttle::draw() const {
    // Each car has its own spot on the path, a fixed distance behind the tractor,
    // so the train of carts bends round the corners one car after another.
    const float spinDeg = distanceMeters_ / wheelRadiusMeters * kDegPerRad;
    for (int i = 0; i < carCount; ++i) {
        const PathSample s = path_.atDistance(distanceMeters_ - carBackOffsetMeters[static_cast<size_t>(i)]);
        // The model faces +x; rotation about y by a sends +x to (cos a, 0, -sin a).
        const float yaw = std::atan2(-s.tangent.z, s.tangent.x) * kDegPerRad;
        place(s.position.x, groundMeters, s.position.z, yaw);
        if (i == 0) tractor(spinDeg);
        else cart(spinDeg, i == 1);
        endPlace();
    }
    if (showPathMarker) {
        const glm::vec3 p = deCasteljau(path_.segments()[1], 0.5f);
        place(p.x, p.y + 0.3f, p.z);
        color(signalRed);
        citylab::shapes::sphere(0.3f, 12, 8);
        endPlace();
    }
}

}  // namespace team15
