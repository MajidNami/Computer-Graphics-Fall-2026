#pragma once
// Cafe: building, counter items, aquarium and their animations.

#include "Config.h"
#include "Layout.h"

namespace team02 {

void drawCafe(const Layout& layout, const GLuint* paintings);

// Moving parts, drawn every frame. Solid things first, then the glass and
void drawCafeAnimations(const Layout& layout, float time);

// The four outdoor tables round the big tree (same table and chair geometry).
void drawGardenTables(const Layout& layout);

void addGardenTableColliders(Context& ctx, const Layout& layout);

void addCafeColliders(Context& ctx, const Layout& layout);

void addAquariumCollider(Context& ctx, const Layout& layout);

}  // namespace team02
