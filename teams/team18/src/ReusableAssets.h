#pragma once

#include "TerminalTypes.h"

namespace team18 {

// Multi-part Y-shaped canopy column standing on y = 0 (height = 4.6 m).
void drawPlatformColumn(float radialScale);

// Multi-part modern transit street/plaza lamp standing on y = 0.
void drawTransitLamp();

void drawRecursiveTree(int depth = 4);

// Multi-part stylized tree with planter curb, trunk, and 3 foliage clusters.
void drawStylizedTree();

// Multi-part modern waiting bench with stone legs, wooden slats, and backrest.
void drawWaitingBenchUnit();

struct BusDoorPose {
    float doorAngleDeg = 0.0f;
    float rampExtensionM = 0.0f;
};

// Multi-part coach bus standing on y = 0, facing +z (length 11 m, width 2.8 m).
// Includes 5-level passenger door & telescopic boarding ramp hierarchy on the -x curb side.
void drawCoachBus(const BusPlacement& spec, const BusDoorPose& doorPose = {});

// Convenience placement loops for static reusable assets (platform columns, lamps, trees, benches).
void drawAllReusableAssets();

// Draws all buses dynamically so animated passenger doors and boarding ramps update each frame.
void drawAllBuses(const BusDoorPose& bay1DoorPose);

}  // namespace team18
