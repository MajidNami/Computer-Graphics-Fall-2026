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

// HAND-MADE SHAPE 7: butterfly wing, a flat convex outline (7 points) drawn as a
// triangle fan on both sides, with a smaller spot on top. The wing lies in the
// xz-plane, the hinge at the origin, the tip towards +z * side (side = +1 right,
// -1 left), the head of the butterfly towards +x. `length` is hinge to tip (m).
void drawButterflyWing(float length, float side, const Rgb& wing, const Rgb& spot);

}  // namespace team02
