#pragma once

#include <array>

#include <citylab/Context.h>

namespace team12 {

// Rectangles use (x, z) in metres. Axis-aligned in their owning coordinate system.
struct Footprint {
    glm::vec2 center;
    glm::vec2 size;
};

inline constexpr float ticketOfficeYaw = 90.f;  // Local +Z faces the pedestrian approach (+X).
inline constexpr glm::vec2 ticketOfficeSize{3.4f, 5.2f};
inline constexpr glm::vec2 entranceBillboardSize{5.6f, 0.62f};
inline constexpr glm::vec2 fanShopSize{16.0f, 10.0f};
inline constexpr glm::vec2 operationsCenterSize{12.0f, 8.0f};
inline constexpr glm::vec2 serviceLaneSize{19.0f, 3.2f};

struct LowerTreadGroup {
    int rows;
    float rowDepth;
    float firstRowHeight;
    float risePerRow;
    glm::vec2 firstRowRadii;
};

struct ShellOpening {
    float angle;      // Ellipse parameter, in radians.
    float halfAngle;
    float clearHeight;
};

namespace palette {
inline constexpr glm::vec3 ground{0.30f, 0.38f, 0.26f};
inline constexpr glm::vec3 paving{0.67f, 0.64f, 0.59f};
inline constexpr glm::vec3 facadeRed{0.73f, 0.10f, 0.16f};
inline constexpr glm::vec3 facadeWhite{0.90f, 0.89f, 0.86f};
inline constexpr glm::vec3 turf{0.14f, 0.41f, 0.19f};
inline constexpr glm::vec3 concrete{0.46f, 0.47f, 0.49f};
inline constexpr glm::vec3 steel{0.24f, 0.27f, 0.31f};
}  // namespace palette

namespace vertexBudget {
inline constexpr int shell = 14000;
inline constexpr int roof = 7000;
inline constexpr int landscape = 8000;
inline constexpr int pitch = 6000;
inline constexpr int commercialBuildings = 7000;
inline constexpr int target = 80000;
inline constexpr int limit = 100000;
// Peak full-day feedback count after subtracting the fine bowl, spectators and stair lights.
inline constexpr int measuredOutsideBowl = 68849;
inline constexpr int seating = limit - measuredOutsideBowl;
static_assert(target < limit);
}  // namespace vertexBudget

struct StadiumLayout {
    citylab::PlotInfo plot;
    glm::vec3 stadiumCenter;
    float stadiumYawDegrees;
    glm::vec2 outerSize;
    glm::vec2 innerSize;
    float roofHeight;
    float shellSpringHeight;
    std::array<ShellOpening, 5> shellOpenings;
    glm::vec2 goalClearance;      // Length behind each goal line, and total width.
    float sidelineClearance;

    // Pitch, tunnel, corridors and seats are stadium-local.
    Footprint pitch;
    float pitchYawDegrees;
    Footprint playerTunnel;
    std::array<LowerTreadGroup, 2> lowerTreadGroups;
    glm::vec2 mainEntrance;  // Stadium-local (x, z), on the street-facing shell.
    std::array<Footprint, 4> spectatorCorridors;

    // Buildings and pedestrian routes are plot-local.
    Footprint parking;
    Footprint ticketOffice;
    Footprint entranceBillboard;
    Footprint fanShop;
    Footprint operationsCenter;
    Footprint serviceLane;
    std::array<glm::vec2, 2> turnstiles;
    glm::vec2 directory;
    Footprint monument;
    Footprint gateClearance;
    Footprint entrancePortal;
    Footprint ticketCourt;
    std::array<Footprint, 9> paths;
    Footprint playerRoute;
};

StadiumLayout makeStadiumLayout(const citylab::PlotInfo& plot);

}  // namespace team12
