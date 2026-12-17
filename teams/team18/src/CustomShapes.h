#pragma once

namespace team18 {

// Closed, counter-clockwise corrugated wave canopy centred at (0, 0, 0)
// in x and z. With numWaves >= 3, produces >= 26 closed quad faces.
void drawWaveCanopySegment(float width, float depth, float thickness, int numWaves);

// Closed, counter-clockwise trapezoidal access ramp standing on y = 0.
// Low toe is at z = +depth/2; top landing (y = height) is at z = -depth/2.
void drawAccessRamp(float width, float height, float depth);

// Horizontal counter-clockwise road directional arrow on y = 0 pointing towards -z.
void drawRoadArrow(float shaftWidth, float shaftLength, float headWidth, float headLength);

void drawLatheWaterTank(float scale = 1.0f);

// Closed, counter-clockwise 20-face unit icosahedron scaled to radius with exact spherical normals.
void drawSmoothIcoSphere(float radius);

// Closed, counter-clockwise 12-face smooth gyroelongated sphere with exact unit spherical normals.
void drawSmoothLowPolySphere(float radius);

}  // namespace team18
