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

// Reusable compiled OpenGL display lists shared across all coach bus instances.
// Every dynamic transform (bus pose, wheel roll, front steer, steering wheel, door hinge, ramp)
// remains outside the display lists so all Phase 2 animations and livery colors stay intact.
struct BusDisplayLists {
    GLuint staticSkirt = 0;    // lower chassis skirt (uses caller color)
    GLuint staticBody = 0;     // cabin & front cowl panels (uses caller color)
    GLuint staticNeutral = 0;  // opaque frame, windows, cockpit (except wheel), lights, axle
    GLuint staticGlass = 0;    // translucent windshield & driver-side cab glass
    GLuint wheelAssembly = 0;  // tire torus, rim, hub, cross-spokes (reused 8x/frame)
    GLuint steeringWheel = 0;  // grip rim, alignment band, hub, spokes (reused 2x/frame)
    GLuint doorFrame = 0;      // passenger door hinge post & frame rails (reused 2x/frame)
    GLuint doorSkirt = 0;      // lower painted door skirt (uses caller color)
    GLuint doorGlass = 0;      // translucent passenger door glass (reused 2x/frame)
    GLuint rampThreshold = 0;  // fixed threshold deck inside door hinge (reused 2x/frame)
    GLuint rampLeaf = 0;       // telescopic ramp deck, curbs, tactile lip (reused 2x/frame)
};

// Compiles reusable static bus sub-assemblies during Zone::init().
BusDisplayLists buildBusDisplayLists();

// Multi-part coach bus standing on y = 0, facing +z (length 11 m, width 2.8 m).
// Includes 4-level hierarchical passenger door & telescopic boarding ramp on the -x curbside.
void drawCoachBus(const BusPlacement& spec, const BusDoorAnim& doorAnim = {},
                  const BusDisplayLists* lists = nullptr, float daylight = 1.0f);

// Convenience placement loops driven by data arrays in TerminalTypes.h.
void drawAllReusableAssets(bool includeBuses = true);

}  // namespace team18
