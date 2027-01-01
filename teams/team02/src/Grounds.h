#pragma once
// Ground, paths, plazas, trees and benches (plot level).

#include "Config.h"
#include "Layout.h"

namespace team02 {

// Grass over the whole plot with mown stripes, then paths, kerbs and plazas on top of it.
void drawGround(const Layout& layout);

// One tree geometry, many placements (data from makeTrees).
void drawTrees(const std::vector<TreeSpec>& trees);

// One bench geometry, many placements (data from makeBenches).
void drawBenches(const std::vector<BenchSpec>& benches);

void addTreeColliders(Context& ctx, const std::vector<TreeSpec>& trees);

void addBenchColliders(Context& ctx, const std::vector<BenchSpec>& benches);

}  // namespace team02
