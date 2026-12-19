#pragma once
// Hand-made shapes, modelled vertex by vertex (no shapes:: call).

#include "Config.h"

namespace team02 {

// HAND-MADE SHAPE 1: wedge (right triangular prism, 5 faces).
void drawWedge();

// Base at y = 0, apex at y = radius. The outer shell has a chequer of silver
void drawDomeShell(float radius, bool facesInward);

// HAND-MADE SHAPE 3: hexagonal crystal, 18 faces (6 side quads, 6 point
void drawCrystal();

// HAND-MADE SHAPE 4: fan-shaped stair tread (6 faces). Top face at y = 0,
void drawTread(float innerR, float outerR, float spanDeg, float thickness);

// HAND-MADE SHAPE 5: a long pointed leaf, 6 triangles. It starts at the origin,
void drawLeaf(float length, float width);

// HAND-MADE SHAPE 6: half-cylinder vault along x, with half-disc end walls.
void drawVaultGlass(float halfLength, float radius);

}  // namespace team02
