#pragma once
// Science museum: shell, ground-floor exhibits, spiral stair and colliders.

#include "Config.h"
#include "Layout.h"

namespace team02 {

// Science museum (local frame: origin at the centre of the footprint)
void drawMuseum(const Layout& layout, const GLuint* signTextures);

// Axis-aligned box around a rectangle turned by yawDeg (museum frame).
void addMuseumBox(Context& ctx, const Layout& layout, float cx, float cz, float hx, float hz, float
                  yawDeg, float height, float bottom = 0.0f);

void addMuseumColliders(Context& ctx, const Layout& layout);

// Each tread gets three small thin boxes along its middle. Their rise
void addStairColliders(Context& ctx, const Layout& layout);

}  // namespace team02
