#pragma once
// Cafe: building, counter items, aquarium and their animations.

#include "Config.h"
#include "Layout.h"

namespace team02 {

void drawCafe(const Layout& layout, const GLuint* paintings);

// Moving parts, drawn every frame. Solid things first, then the glass and
void drawCafeAnimations(const Layout& layout, float time);

void addCafeColliders(Context& ctx, const Layout& layout);

void addAquariumCollider(Context& ctx, const Layout& layout);

}  // namespace team02
