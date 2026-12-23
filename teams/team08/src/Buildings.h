#pragma once

#include <citylab/CityLab.h>

#include "CustomShapes.h"
#include "Layout.h"

namespace team08 {

// The three main buildings. Each is drawn in its own frame, placed by its
// Placement in the layout.
void drawMall(const SiteLayout& layout, const RevolvedDome& dome);
void drawFoodCourt(const SiteLayout& layout);
void drawGarage(const SiteLayout& layout);

// The landmark on the mall roof: drum, glass dome (surface of revolution),
// lantern and spire. Origin at the centre of the roof.
void drawDomeLandmark(const RevolvedDome& dome);

// The mall frame: T(mall) . Ry(yaw). The caller pushes and pops the matrix.
// drawMall(), drawMallDoors() and the Ferris wheel all start from it, so
// moving the mall in Layout.cpp moves everything on it, animations included.
void applyMallFrame(const SiteLayout& layout);

// The top of the mall roof slab, in the mall frame (the roof frame's y).
constexpr float kMallRoofSlab = 0.5f;
constexpr float kMallRoofTopY = kMallRoofY + kMallRoofSlab;

// The four glass leaves of the two entrance bays, opened by `openDegrees`
// about their hinges (phase 2: they move, so they are not in the display list).
void drawMallDoors(const SiteLayout& layout, float openDegrees);

// The boom gate on the driveway, its boom lifted by `boomDegrees` about the
// hinge. Drawn every frame; `swappedOrder` is the phase-1 order experiment.
void drawBarrier(const SiteLayout& layout, float boomDegrees, bool swappedOrder);

// Angles of the parts that are turned about a point.
constexpr float kDoorOpenDegrees = 90.0f;   // the entrance leaves, fully open (key G)
constexpr float kBoomOpenDegrees = 80.0f;   // the garage boom, fully lifted
constexpr float kAwningTiltDegrees = 15.0f;

// The food-court awning: size and where it hangs, in the food-court frame.
constexpr float kAwningWidth = kFoodCourtWidth - 1.0f;
constexpr float kAwningThickness = 0.3f;
constexpr float kAwningDepth = 2.2f;
constexpr float kAwningY = 3.4f;

void addBuildingColliders(citylab::Context& ctx, const SiteLayout& layout);

}  // namespace team08
