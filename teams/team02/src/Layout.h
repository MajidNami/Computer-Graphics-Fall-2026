#pragma once
// Plot layout (derived once from the plot size), bench placement and the
// tree table. State and placement data only; no drawing.

#include "Config.h"

namespace team02 {

struct Layout {
    float halfW = 0.0f;
    float halfD = 0.0f;
    float planX = 0.0f;
    float cafeX = 0.0f;
    float atomX = 0.0f;
    float atomZ = 0.0f;
    float museumX = 0.0f;
    float museumZ = 0.0f;
};

// Reads the plot size and derives every plot-level position from it.
Layout makeLayout(const PlotInfo& plot);

// One bench: position on the plot and the direction it faces (yaw about y).
struct BenchSpec {
    float x, z, yawDeg;
};

// Benches sit beside the walkways, round the atom sculpture and on the plazas.
std::vector<BenchSpec> makeBenches(const Layout& l);

// One tree instance: position on the plot (m) and a scale. The tree geometry
// is defined once (drawTree) and drawn once per entry.
struct TreeSpec {
    float x;
    float z;
    float scale;
};

// Places the rows of kTreeRows (Config.h) and drops every tree that would stand
// on a path, plaza, building, bench, the drone pad or a sprinkler.
std::vector<TreeSpec> makeTrees(const Layout& l, const std::vector<BenchSpec>& benches);

}  // namespace team02
