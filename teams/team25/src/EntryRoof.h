#pragma once

#include <array>

#include "Surface.h"

namespace team25::entry {

// Control points P[i][j] in the canopy frame: i goes along +x, j goes along -z.
// The raised inner points make the arch.
using Patch = std::array<std::array<glm::vec3, 4>, 4>;

constexpr Patch kLeft{{
    {{{-6.7f, 5.35f, 3.0f}, {-6.7f, 5.35f, 1.0f}, {-6.7f, 5.35f, -1.0f}, {-6.7f, 5.35f, -3.0f}}},
    {{{-4.4f, 5.70f, 3.0f}, {-4.4f, 6.30f, 1.0f}, {-4.4f, 6.30f, -1.0f}, {-4.4f, 5.70f, -3.0f}}},
    {{{-2.2f, 5.90f, 3.0f}, {-2.2f, 6.70f, 1.0f}, {-2.2f, 6.70f, -1.0f}, {-2.2f, 5.90f, -3.0f}}},
    {{{0.0f, 5.90f, 3.0f}, {0.0f, 6.70f, 1.0f}, {0.0f, 6.70f, -1.0f}, {0.0f, 5.90f, -3.0f}}},
}};

// The right patch starts where the left one ends. Its second row is not free:
// C1 continuity needs B[1][j] - B[0][j] = A[3][j] - A[2][j] for all four j.
inline Patch rightPatch() {
    Patch b{};
    for (int j = 0; j < 4; ++j) {
        b[0][j] = kLeft[3][j];
        b[1][j] = 2.0f * kLeft[3][j] - kLeft[2][j];
        b[2][j] = kLeft[1][j] * glm::vec3(-1.0f, 1.0f, 1.0f);
        b[3][j] = kLeft[0][j] * glm::vec3(-1.0f, 1.0f, 1.0f);
    }
    return b;
}

constexpr int kCells = 10;
constexpr glm::vec2 kRepeat{3.0f, 3.0f};  // whole numbers, so the weave also meets at the seam
// The middle of the left patch, worked out by hand with the weights (1, 3, 3, 1) / 8 on each axis.
constexpr glm::vec3 kMidpoint{-3.3125f, 6.225f, 0.0f};

using Weights = std::array<float, 4>;

// Cubic Bernstein weights and their derivatives.
inline Weights bernstein(float t) {
    const float s = 1.0f - t;
    return {s * s * s, 3.0f * t * s * s, 3.0f * t * t * s, t * t * t};
}
inline Weights bernsteinSlope(float t) {
    const float s = 1.0f - t;
    return {-3.0f * s * s, 3.0f * s * (1.0f - 3.0f * t), 3.0f * t * (2.0f - 3.0f * t), 3.0f * t * t};
}

inline glm::vec3 blend(const Patch& patch, const Weights& u, const Weights& v) {
    glm::vec3 sum(0.0f);
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) sum += u[i] * v[j] * patch[i][j];
    return sum;
}

struct Sample { glm::vec3 position, normal; };

inline Sample sample(const Patch& patch, float u, float v) {
    const auto alongU = blend(patch, bernsteinSlope(u), bernstein(v));
    const auto alongV = blend(patch, bernstein(u), bernsteinSlope(v));
    return {blend(patch, bernstein(u), bernstein(v)), glm::normalize(glm::cross(alongU, alongV))};
}

// The top and the underside share positions. Culling shows only the side that
// faces the viewer, and each side has its own outward normal.
inline void drawPatch(const Patch& patch, bool normals) {
    surface::Mesh top(normals), underside(false);
    glPushAttrib(GL_ENABLE_BIT);
    glEnable(GL_CULL_FACE);
    for (float side : {1.0f, -1.0f}) {
        for (int i = 0; i < kCells; ++i) {
            glBegin(GL_TRIANGLE_STRIP);
            for (int j = 0; j <= kCells; ++j) {
                for (int k = 0; k < 2; ++k) {
                    // Swapping the two columns reverses the winding of the underside.
                    const float u = static_cast<float>(i + (side > 0.0f ? k : 1 - k)) / kCells;
                    const float v = static_cast<float>(j) / kCells;
                    const auto point = sample(patch, u, v);
                    glTexCoord2f(kRepeat.x * u, kRepeat.y * v);
                    (side > 0.0f ? top : underside).vertex(point.position, side * point.normal);
                }
            }
            glEnd();
        }
    }
    glPopAttrib();
    top.drawNormals(0.35f);
}

inline void drawRoof(bool normals) {
    drawPatch(kLeft, normals);
    drawPatch(rightPatch(), normals);
}

}  // namespace team25::entry
