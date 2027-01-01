#pragma once

#include <array>

#include <citylab/CityLab.h>

namespace team18 {

// 2D profile point (radius >= 0, height y) for surfaces of revolution.
struct ProfilePoint {
    float r;
    float y;
};

// Optional 4x4 control net for a bicubic Bezier surface patch.
using BezierPatchControlNet = std::array<std::array<glm::vec3, 4>, 4>;

// Numerical C1 verification result at one sample along the shared patch boundary.
struct SurfaceC1Sample {
    float v = 0.0f;
    float posDiff = 0.0f;
    float suDiff = 0.0f;
    float svDiff = 0.0f;
    float normalDot = 1.0f;
    bool passed = false;
};

// Closed, counter-clockwise corrugated wave canopy centred at (0, 0, 0)
// in x and z. Every face uses a normalized cross-product outward normal.
void drawWaveCanopySegment(float width, float depth, float thickness, int numWaves,
                           float uvPerMeter = 0.35f, bool emitNormals = false, float normalLen = 0.40f);

// Closed, counter-clockwise trapezoidal access ramp standing on y = 0.
// Low toe is at z = +depth/2; top landing (y = height) is at z = -depth/2.
// Every face uses a normalized cross-product outward normal.
void drawAccessRamp(float width, float height, float depth,
                    float uvPerMeter = 0.45f, bool emitNormals = false, float normalLen = 0.35f);

// Horizontal counter-clockwise road directional arrow on y = 0 pointing towards -z.
void drawRoadArrow(float shaftWidth, float shaftLength, float headWidth, float headLength,
                   bool emitNormals = false, float normalLen = 0.35f);

// Reusable parametric surface of revolution spun around +Y using explicit Ry(theta).
// Uses smooth vertex normals across shallow profile transitions and crisp flat normals
// across sharp creases (>= 42 deg). Generates seamless wrapped (u, v) texture coords.
// If ringColors is non-null, ringColors[i] colors the band from profile[i] to profile[i + 1].
void drawSurfaceOfRevolution(const ProfilePoint* profile, int count, int slices,
                             float texURepeat = 2.0f, float texVRepeat = 1.0f,
                             const float (*ringColors)[3] = nullptr,
                             bool emitNormals = false, float normalLen = 0.35f);

// Rooftop pressurized water tank built with drawSurfaceOfRevolution (10 pts, 20 slices).
void drawLatheWaterTank(float scale = 1.0f, bool emitNormals = false, float normalLen = 0.25f);

// Sculpted multi-tier Arrival Plaza fountain central column & fluted catch bowl (12 pts, 24 slices).
void drawFountainSculptedCenter(bool emitNormals = false, float normalLen = 0.25f);

// Closed, counter-clockwise 20-face unit icosahedron scaled to radius with exact spherical normals.
void drawSmoothIcoSphere(float radius);

// Closed, counter-clockwise 12-face smooth gyroelongated sphere with exact unit spherical normals.
void drawSmoothLowPolySphere(float radius);

// Analytic bicubic Bezier surface evaluator and partial derivatives Su, Sv (no glMap2f).
glm::vec3 evalBicubicBezier(const BezierPatchControlNet& net, float u, float v);
glm::vec3 evalBicubicBezierDu(const BezierPatchControlNet& net, float u, float v);
glm::vec3 evalBicubicBezierDv(const BezierPatchControlNet& net, float u, float v);
glm::vec3 evalBicubicBezierNormal(const BezierPatchControlNet& net, float u, float v);

// Returns the two C1-continuous bicubic Bezier control nets forming the Welcome Gateway Canopy.
// Patch A spans u in [0,1] (x: -5.4 -> 0.0), Patch B spans u in [0,1] (x: 0.0 -> +5.4).
// Enforces B[0][j] = A[3][j] and B[1][j] = 2*A[3][j] - A[2][j] along the shared boundary.
std::array<BezierPatchControlNet, 2> getWelcomeCanopyPatches();

// Numerically verifies C0, C1 (Su, Sv), and normal continuity across 11 samples on v in [0, 1].
std::array<SurfaceC1Sample, 11> verifyWelcomeCanopyC1(float tolerance = 1e-4f);

// Renders a solid thick bicubic Bezier patch with smooth top/bottom vertex normals,
// cross-product outward fascia edges, and (u, v) surface-parameter texture coords.
// skipMinU / skipMaxU omit the internal fascia along a shared C1 seam.
void drawBicubicBezierPatch(const BezierPatchControlNet& net, int uSegs, int vSegs,
                            float thickness, bool skipMinU, bool skipMaxU,
                            bool emitNormals = false, float normalLen = 0.42f);

// Renders the full dual-patch C1-continuous Welcome Gateway Canopy (minus steel piers).
void drawDualC1BezierCanopy(float thickness, bool emitNormals = false, float normalLen = 0.42f);

}  // namespace team18
