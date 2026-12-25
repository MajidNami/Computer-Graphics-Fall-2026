#pragma once

#include "Types.h"

namespace team03::drawing {

void setColor(const Color& color);

void applyTransform(const Transform& transform);

enum BoxFace : unsigned {
    BoxFront = 1u << 0,
    BoxBack = 1u << 1,
    BoxRight = 1u << 2,
    BoxLeft = 1u << 3,
    BoxTop = 1u << 4,
    BoxBottom = 1u << 5,
};

void drawBox(const Transform& transform, const Color& color, unsigned coveredFaces = 0);

unsigned boxFacesCoveredBy(const Transform& box, const Transform& neighbor);

// Test opaque blocks in the same local coordinate system before recording the list.
template <typename Parts>
void drawBoxGroup(const Parts& parts) {
    for (const auto& part : parts) {
        unsigned coveredFaces = 0;
        for (const auto& neighbor : parts) {
            if (&part != &neighbor) {
                coveredFaces |= boxFacesCoveredBy(part.transform, neighbor.transform);
            }
        }
        drawBox(part.transform, part.color, coveredFaces);
    }
}

void drawSphere(float radius, int slices, int stacks);

}  // namespace team03::drawing
