#include "PlazaMotion.h"
#include "Easing.h"

namespace team15 {
namespace {
constexpr float xFraction = 0.93f;          // sprinklers stand in the front corners, clear of the tower path
constexpr float headDegPerSecond = 45.0f;    // one turn in 8 s
constexpr float elevationDeg = 32.0f;
constexpr float headHeightMeters = 0.55f;
constexpr float groundMeters = 0.05f;
constexpr Color brass{0.72f, 0.58f, 0.20f};
constexpr Color water{0.38f, 0.65f, 0.78f};

glm::vec3 jet(float headDeg) {
    const float a = headDeg / kDegPerRad, e = elevationDeg / kDegPerRad;
    // Rotation about y by a sends +x to (cos a, 0, -sin a).
    return glm::vec3(std::cos(a) * std::cos(e), std::sin(e), -std::sin(a) * std::cos(e));
}
}  // namespace

void Sprinklers::init(const Layout& l) {
    int i = 0;
    for (const float side : {-1.0f, 1.0f})
        for (const float zf : {0.55f, 0.80f}) base_[static_cast<size_t>(i++)] = glm::vec3(side * l.x(xFraction), 0.0f, l.z(zf));
    reset();
}

namespace {
// Head angle of sprinkler i at a time; the heads start 60 degrees apart.
float headAt(int i, double timeSeconds) {
    const float d = std::fmod(headDegPerSecond * static_cast<float>(timeSeconds) + 60.0f * static_cast<float>(i), 360.0f);
    return d < 0.0f ? d + 360.0f : d;
}
}  // namespace

void Sprinklers::update(const citylab::Frame& frame) {
    lastTime_ = frame.time;
    for (int i = 0; i < count; ++i) headDeg_[static_cast<size_t>(i)] = headAt(i, frame.time);
}

glm::vec3 Sprinklers::axisAtTime(int i, double timeSeconds) const { return jet(headAt(i, timeSeconds)); }

EmitterConfig Sprinklers::emitter(int i) const {
    EmitterConfig c;
    c.position = base_[static_cast<size_t>(i)] + glm::vec3(0.0f, headHeightMeters + groundMeters, 0.0f);
    c.axis = jet(0.0f);
    c.emitRadiusMeters = 0.02f;
    c.coneHalfAngleDeg = 3.5f;
    c.speedMin = 5.4f;
    c.speedMax = 6.4f;
    c.lifeMin = 0.9f;
    c.lifeMax = 1.4f;
    c.sizeStart = 0.07f;
    c.sizeEnd = 0.04f;
    c.colorStart = {0.88f, 0.96f, 1.0f};
    c.colorEnd = {0.55f, 0.78f, 0.95f};
    c.dragPerSecond = 0.2f;
    c.windInfluence = 0.5f;
    c.spawnPerSecond = 48.0f;
    c.capacity = 70;
    c.killBelowY = groundMeters;  // a drop that reaches the grass is gone
    return c;
}

void Sprinklers::draw() const {
    for (int i = 0; i < count; ++i) {
        const glm::vec3& b = base_[static_cast<size_t>(i)];
        place(b.x, groundMeters, b.z);
        cylinder(0, 0, 0, 0.16f, 0.12f, steel, 8);   // level 1: fixed body
        cylinder(0, 0.12f, 0, 0.07f, headHeightMeters - 0.12f, brass, 8);
        place(0, headHeightMeters, 0);                // level 2: head turns about y
        glRotatef(headDeg_[static_cast<size_t>(i)], 0, 1, 0);
        cylinder(0, -0.05f, 0, 0.1f, 0.1f, brass, 8);
        place(0, 0, 0);                               // level 3: nozzle tilted up
        glRotatef(elevationDeg, 0, 0, 1);
        box(0.14f, 0, 0, 0.3f, 0.07f, 0.07f, navy);
        endPlace();
        endPlace();
        endPlace();
    }
}

std::array<EmitterConfig, 4> leafEmitters(const Layout& l) {
    std::array<EmitterConfig, 4> out;
    int i = 0;
    for (const float side : {-1.0f, 1.0f})
        for (const float zf : {0.50f, 0.82f}) {
            EmitterConfig& c = out[static_cast<size_t>(i++)];
            c.position = glm::vec3(side * l.x(0.70f), 6.0f, l.z(zf));  // the tree crowns of Ground.cpp
            c.axis = glm::vec3(0.0f, -1.0f, 0.0f);
            c.emitRadiusMeters = 2.2f;
            c.coneHalfAngleDeg = 40.0f;
            c.speedMin = 0.1f;
            c.speedMax = 0.6f;
            c.lifeMin = 3.0f;
            c.lifeMax = 6.0f;
            c.sizeStart = 0.09f;  // small, then darker as the leaf dries
            c.sizeEnd = 0.07f;
            c.colorStart = {0.78f, 0.58f, 0.14f};
            c.colorEnd = {0.50f, 0.30f, 0.10f};
            c.dragPerSecond = 3.0f;  // a leaf falls slowly: terminal speed about g / drag
            c.windInfluence = 0.35f;
            c.spawnPerSecond = 3.5f;
            c.capacity = 24;
            c.killBelowY = 0.05f;
        }
    return out;
}

}  // namespace team15
