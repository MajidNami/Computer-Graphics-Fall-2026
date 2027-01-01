#include "RailMotion.h"

namespace team15 {
namespace {
// Locomotive centre in the train frame (Railway.cpp: place(-31,0,0) before car(true,...)).
constexpr float locomotiveOffsetMeters = -31.0f;
constexpr float stackOffsetMeters = 5.5f;   // towards the rear of the locomotive
constexpr float roofTopMeters = 4.31f;      // top of the roof slab in Railway.cpp::car
constexpr float stackHeightMeters = 0.55f;
constexpr float stackRadiusMeters = 0.22f;

glm::vec3 stackBase(const Layout& l) {
    return glm::vec3(l.trainX() + locomotiveOffsetMeters + stackOffsetMeters, roofTopMeters, l.trackZ());
}
}  // namespace

void drawExhaustStack(const Layout& l) {
    const glm::vec3 b = stackBase(l);
    cylinder(b.x, b.y, b.z, stackRadiusMeters, stackHeightMeters, steel, 10);
    cylinder(b.x, b.y + stackHeightMeters, b.z, stackRadiusMeters * 1.25f, 0.08f, navy, 10);
}

EmitterConfig steamEmitter(const Layout& l) {
    EmitterConfig c;
    c.position = stackBase(l) + glm::vec3(0.0f, stackHeightMeters + 0.1f, 0.0f);
    c.axis = glm::vec3(0.0f, 1.0f, 0.0f);
    c.emitRadiusMeters = 0.15f;
    c.coneHalfAngleDeg = 18.0f;
    c.speedMin = 1.2f;
    c.speedMax = 2.0f;
    c.lifeMin = 3.5f;
    c.lifeMax = 5.5f;
    c.sizeStart = 0.18f;  // puffs grow ...
    c.sizeEnd = 0.95f;
    c.colorStart = {0.97f, 0.97f, 0.97f};  // ... turn grey ...
    c.colorEnd = {0.62f, 0.64f, 0.66f};
    c.alphaStart = 0.55f;  // ... and fade out
    c.alphaEnd = 0.0f;
    c.buoyancy = 10.4f;  // hot air: a little more than gravity, so the net push is upward
    c.dragPerSecond = 0.9f;
    c.windInfluence = 1.0f;
    c.spawnPerSecond = 24.0f;
    c.capacity = 130;
    c.soft = true;
    return c;
}

}  // namespace team15
