#pragma once
// Planetarium: ring of wall bays, dome, seats and star projector.

#include "Config.h"
#include "Layout.h"

namespace team02 {

// Planetarium
void drawPlanetarium(const Layout& layout);

// Each wall bay is split into three short pieces; the doorway stays open.
void addPlanetariumColliders(Context& ctx, const Layout& layout);

}  // namespace team02
