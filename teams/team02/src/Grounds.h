#pragma once
// Ground, paths, plazas, trees and benches (plot level).

#include "Config.h"
#include "Layout.h"

namespace team02 {

// Grass over the whole plot, then paths and plazas on top of it.
void drawGround(const Layout& layout);

// One tree geometry, many placements (data in kTrees).
void drawTrees(const Layout& layout);

// One bench geometry, many placements (data from makeBenches).
void drawBenches(const std::vector<BenchSpec>& benches);

void addTreeColliders(Context& ctx, const Layout& layout);

void addBenchColliders(Context& ctx, const std::vector<BenchSpec>& benches);

}  // namespace team02
