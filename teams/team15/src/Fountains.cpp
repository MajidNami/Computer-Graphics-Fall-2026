#include "PlazaMotion.h"

namespace team15 {
namespace {
constexpr float xFraction = 0.35f;        // fountains stand at +-x(0.35), off the entrance axis
constexpr float zFraction = 0.62f;        // inside the shuttle loop
constexpr float basinRadiusMeters = 3.3f;
constexpr float waterRadiusMeters = 3.0f;
constexpr float waterLevelMeters = 0.42f;
constexpr float rimHeightMeters = 0.5f;
constexpr float columnHeightMeters = 1.0f;
constexpr int basinSlices = 14;
constexpr Color water{0.38f, 0.65f, 0.78f};

glm::vec3 nozzle(const Layout& l, float side) {
    return glm::vec3(side * l.x(xFraction), columnHeightMeters + 0.15f, l.z(zFraction));
}
}  // namespace

void drawFountainBasins(const Layout& l) {
    for (const float side : {-1.0f, 1.0f}) {
        const glm::vec3 n = nozzle(l, side);
        place(n.x, 0.04f, n.z);
        cylinder(0, 0, 0, basinRadiusMeters, 0.3f, paving, basinSlices);
        cylinder(0, 0, 0, waterRadiusMeters, waterLevelMeters - 0.04f, water, basinSlices);
        place(0, rimHeightMeters - 0.04f, 0);
        color(ivory);
        citylab::shapes::torus(basinRadiusMeters - 0.2f, 0.2f, basinSlices, 5);
        endPlace();
        cylinder(0, 0, 0, 0.25f, columnHeightMeters - 0.04f, steel, 10);
        cylinder(0, columnHeightMeters - 0.04f, 0, 0.12f, 0.2f, navy, 10);
        endPlace();
    }
}

std::array<EmitterConfig, 2> fountainEmitters(const Layout& l) {
    std::array<EmitterConfig, 2> out;
    int index = 0;
    for (const float side : {-1.0f, 1.0f}) {
        EmitterConfig& c = out[static_cast<size_t>(index++)];
        c.position = nozzle(l, side) + glm::vec3(0.0f, 0.1f, 0.0f);
        c.axis = glm::vec3(0.0f, 1.0f, 0.0f);
        c.emitRadiusMeters = 0.06f;
        c.coneHalfAngleDeg = 12.0f;
        c.speedMin = 5.4f;
        c.speedMax = 7.0f;
        c.lifeMin = 1.0f;
        c.lifeMax = 2.4f;
        c.sizeStart = 0.13f;  // droplets shrink and turn deeper blue as they age
        c.sizeEnd = 0.06f;
        c.colorStart = {0.84f, 0.94f, 1.0f};
        c.colorEnd = {0.45f, 0.70f, 0.95f};
        c.dragPerSecond = 0.25f;
        c.windInfluence = 0.6f;
        c.spawnPerSecond = 95.0f;
        c.capacity = 170;
        c.killBelowY = waterLevelMeters;  // a droplet that reaches the water is gone
        c.soft = false;
    }
    return out;
}

}  // namespace team15
