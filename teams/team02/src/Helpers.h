#pragma once
// Small drawing helpers shared by every module.

#include "Config.h"

namespace team02 {

// A box centred at (x, y, z).
void boxAt(float x, float y, float z, float w, float h, float d);

// An upright rectangle facing +z, centred at (x, y, z). 4 vertices instead of
void frontQuadAt(float x, float y, float z, float w, float h);

// A flat rectangle on the ground, centred at (x, z).
void flatAt(float x, float y, float z, float w, float d);

// Rotate about the point p (given in the current local frame): T(p) * R * T(-p).
void rotateAboutPoint(float angleDeg, float ax, float ay, float az,
                      float px, float py, float pz);

// Warm unlit LED strip.
void drawLedStrip(float x, float y, float z, float length);

// Ease in and out: slow at u = 0 and u = 1, fastest at u = 0.5.
float easeInOutSine(float u);

// A textured rectangle centred on the origin, facing +z, at depth z.
void drawPictureQuad(GLuint texture, float w, float h, float z, const Rgb& fallback);

}  // namespace team02
