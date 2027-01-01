#pragma once
// Plot layout (derived once from the plot size), bench placement and the
// tree table. State and placement data only; no drawing.

#include "Config.h"

namespace team02 {

struct Layout {
    float halfW = 0.0f;
    float halfD = 0.0f;
    float planX = 0.0f;
    float planZ = 0.0f;
    float cafeX = 0.0f;
    float cafeZ = 0.0f;
    float atomX = 0.0f;
    float atomZ = 0.0f;
    float museumX = 0.0f;
    float museumZ = 0.0f;
    float treeX = 0.0f;
    float treeZ = 0.0f;
    float pathZ = 0.0f;         // z of the two side paths
    // Physics department (front of the museum).
    float roofY = 0.0f;         // height of its roof = the museum's upper floor (m)
    float wingFrontZ = 0.0f;    // z of its front wall
    float roofDoorX = 0.0f;     // door in the glass wall, onto the roof
    float roofDoorZ = 0.0f;
};

// A straight side path from the main walkway to a plaza. It runs along x at
// height z and is kBranchWalkWidth wide; x0 < x1.
struct PathSpec {
    float x0, x1, z;
};

// Side paths to the planetarium and the cafe (mirror images).
std::vector<PathSpec> makePaths(const Layout& l);

// Reads the plot size and derives every plot-level position from it.
Layout makeLayout(const PlotInfo& plot);

// One bench: position on the plot and the direction it faces (yaw about y).
struct BenchSpec {
    float x, z, yawDeg;
};

// Six benches round the atom landmark, mirrored front/back.
std::vector<BenchSpec> makeBenches(const Layout& l);

// One tree instance: position on the plot (m) and a scale. The tree geometry
// is defined once (drawTree) and drawn once per entry.
struct TreeSpec {
    float x;
    float z;
    float scale;
};

}  // namespace team02
