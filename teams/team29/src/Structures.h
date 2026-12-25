#pragma once

// The drawing function of every structure. Each one reads its spec from the
// SiteLayout and draws in the plot frame; none of them keeps any state.

#include <array>

#include "Primitives.h"
#include "SiteLayout.h"

namespace team29 {

// Grounds.cpp
void drawGrounds(const SiteLayout& site);
void drawFence(const SiteLayout& site);
void drawGarden(const GardenSpec& garden);

// Buildings.cpp (static geometry for display list + dynamic animated parts)
void drawSortingHall(const SortingHallSpec& hall);
void drawHallRollerDoor(const SortingHallSpec& hall, float liftMeters);
void drawConveyor(const SortingHallSpec& hall);
void drawConveyorMoving(const SortingHallSpec& hall, float beltOffset, float rollerAngleDeg);
void drawVisitorCenter(const VisitorCenterSpec& center);
void drawVisitorCenterMoving(const VisitorCenterSpec& center, float doorOpenDeg, float solarTiltDeg);
void drawBaleShed(const BaleShedSpec& shed);
void drawSilo(const glm::vec3& base, const prim::RevolvedMesh& shell);
void drawSiloPipes(const std::vector<glm::vec3>& silos, const SortingHallSpec& hall);

// Yard.cpp (static geometry + dynamic animated parts)
void drawGatehouse(const GatehouseSpec& gatehouse);
void drawBarrierArm(const GatehouseSpec& gatehouse, float armRaiseDeg);
void drawDropOff(const DropOffSpec& dropOff, const std::vector<StreamPlacement>& skips);
void drawDropOffSigns(const DropOffSpec& dropOff, const std::vector<StreamPlacement>& skips,
                      const std::array<float, 5>& swayDeg);
void drawLandmark(const glm::vec3& base);
void drawLandmarkArrows(const glm::vec3& base, float angleDeg);

// The silo's outline, turned about its axis by prim::revolve().
std::vector<glm::vec2> siloProfile();
inline constexpr float kSiloRadius = 2.4f;
inline constexpr float kSiloHeight = 14.1f;
inline constexpr int kSiloSlices = 24;

}  // namespace team29
