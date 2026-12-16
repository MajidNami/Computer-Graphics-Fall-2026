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

// Hierarchical passenger door, telescopic boarding ramp, wheel roll, and steering parameters.
struct BusDoorAnim {
    float doorAngleDeg = 0.0f;      // Level 2 hinge angle around local +Y (0 = closed, 90 = open)
    float rampExtensionM = 0.0f;    // Level 3 telescopic extension along hinge -Z (metres)
    float rampTiltDeg = 0.0f;       // Level 3 downward ramp pitch around local X (degrees)
    float steeringWheelDeg = 0.0f;  // Cockpit steering wheel rotation around column axis (deg)
    float wheelSpinDeg = 0.0f;      // Wheel rolling angle around local axle +X (deg)
    float frontSteerDeg = 0.0f;     // Front wheel steering yaw around vertical kingpin +Y (deg)
};

// Multi-part coach bus standing on y = 0, facing +z (length 11 m, width 2.8 m).
// Includes 4-level hierarchical passenger door & telescopic boarding ramp on the -x curbside.
void drawCoachBus(const BusPlacement& spec, const BusDoorAnim& doorAnim = {});

// Convenience placement loops driven by data arrays in TerminalTypes.h.
void drawAllReusableAssets(bool includeBuses = true);

}  // namespace team18
