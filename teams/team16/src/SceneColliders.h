#pragma once

#include <citylab/CityLab.h>
#include "stations/ElevatorLayout.h"

namespace team16::sceneColliders {

inline void box(citylab::Context& ctx, float x, float y, float z,
                float width, float height, float depth) {
    const glm::vec3 half(width / 2.0f, height / 2.0f, depth / 2.0f);
    const glm::vec3 center(x, y, z);
    ctx.addCollider(center - half, center + half);
}

inline void station(citylab::Context& ctx, float x, float z) {
    const bool upper = z < 0.0f;
    // Platform and the glass walls around it.
    box(ctx, x, 7.25f, z, 20.0f, 0.50f, 13.0f);
    box(ctx, x + 8.9f, 10.0f, z, 0.06f, 5.0f, 10.8f);
    // Leave the emergency stair doorway clear on the left wall.
    const float openingZ = upper ? 4.15f : -4.15f;
    const float leftEnd = openingZ - 1.0f;
    const float rightEnd = openingZ + 1.0f;
    box(ctx, x - 8.9f, 10.0f, z + (-5.4f + leftEnd) / 2.0f,
        0.06f, 5.0f, leftEnd + 5.4f);
    box(ctx, x - 8.9f, 10.0f, z + (rightEnd + 5.4f) / 2.0f,
        0.06f, 5.0f, 5.4f - rightEnd);
    box(ctx, x - 8.9f, 11.7f, z + openingZ, 0.06f, 2.6f, 2.0f);
    auto panel = [&](float left, float right, float bottom, float top, float wallZ) {
        box(ctx, x + (left + right) / 2.0f, (bottom + top) / 2.0f,
            z + wallZ, right - left, top - bottom, 0.06f);
    };
    if (upper) {
        panel(-8.9f, 8.9f, 9.38f, 12.5f, -5.4f);
        panel(-8.9f, -8.45f, 7.5f, 9.38f, -5.4f);
        panel(-5.95f, 5.95f, 7.5f, 9.38f, -5.4f);
        panel(8.45f, 8.9f, 7.5f, 9.38f, -5.4f);
    } else {
        panel(-8.9f, -8.45f, 7.5f, 12.5f, 5.4f);
        panel(-5.95f, 5.95f, 7.5f, 12.5f, 5.4f);
        panel(8.45f, 8.9f, 7.5f, 12.5f, 5.4f);
    }
    for (float ex : {-7.2f, 7.2f}) {
        const float shaftZ = z + (upper ? -elevatorLayout::shaftDistance : elevatorLayout::shaftDistance);
        const float bridgeZ = shaftZ + (upper ? elevatorLayout::bridgeOffset : -elevatorLayout::bridgeOffset);
        // Glass along the access bridge, and the shaft's fixed glass panels.
        box(ctx, x + ex, 7.3575f, bridgeZ, 2.5f, 0.275f, elevatorLayout::bridgeDepth);
        for (float side : {-1.18f, 1.18f})
            box(ctx, x + ex + side, 8.44f, bridgeZ, 0.06f, 1.89f, elevatorLayout::bridgeDepth);
        box(ctx, x + ex, 4.75f, shaftZ + 1.25f, 2.5f, 9.5f, 0.06f);
        for (float side : {-1.25f, 1.25f})
            box(ctx, x + ex + side, 4.75f, shaftZ, 0.06f, 9.5f, 2.5f);
        for (float side : {-1.075f, 1.075f})
            box(ctx, x + ex + side, 4.75f, shaftZ - 1.25f, 0.35f, 9.5f, 0.06f);
        if (!upper)
            box(ctx, x + ex, 11.0f, shaftZ + elevatorLayout::stationWall - elevatorLayout::shaftDistance, 2.5f, 3.0f, 0.06f);
    }
}

inline void cafe(citylab::Context& ctx, float x, float z) {
    // The entrance faces -Z and remains open.
    box(ctx, x, 1.88f, z + 4.86f, 12.0f, 3.28f, 0.20f);
    for (float side : {-1.0f, 1.0f}) {
        box(ctx, x + side * 5.88f, 1.79f, z, 0.24f, 3.10f, 9.7f);
        box(ctx, x + side * 3.53f, 0.48f, z - 4.86f, 4.94f, 0.48f, 0.20f);
        box(ctx, x + side * 3.47f, 2.04f, z - 4.86f, 4.70f, 2.54f, 0.04f);
    }
}

inline void shop(citylab::Context& ctx, float x, float z) {
    box(ctx, x, 1.90f, z - 4.85f, 11.8f, 3.35f, 0.20f);
    for (float side : {-1.0f, 1.0f}) {
        box(ctx, x + side * 5.85f, 0.85f, z, 0.20f, 1.25f, 9.7f);
        box(ctx, x + side * 4.0f, 0.85f, z + 4.85f, 3.6f, 1.25f, 0.20f);
    }
}

inline void tickets(citylab::Context& ctx, float x, float z) {
    // The pavilion is rotated by -90 degrees about Y.
    auto rotatedBox = [&](float lx, float y, float lz, float w, float h, float d) {
        box(ctx, x - lz, y, z + lx, d, h, w);
    };
    rotatedBox(0, 1.46f, -1.42f, 4.0f, 2.5f, 0.16f);
    for (float side : {-1.0f, 1.0f})
        rotatedBox(side * 1.93f, 0.69f, 0, 0.14f, 0.96f, 2.85f);
    rotatedBox(0, 0.69f, 1.40f, 3.9f, 0.96f, 0.16f);
}

inline void lakeBridge(citylab::Context& ctx, float x, float z) {
    box(ctx, x, 0.425f, z, 2.35f, 0.11f, 26.0f);
    for (float side : {-1.08f, 1.08f})
        box(ctx, x + side, 1.0f, z, 0.11f, 1.02f, 26.0f);
    // Steps approximate the sloped ends so the walker can get onto the deck.
    for (float side : {-1.0f, 1.0f}) {
        box(ctx, x, 0.12f, z + side * 15.25f, 2.35f, 0.24f, 1.5f);
        box(ctx, x, 0.24f, z + side * 13.75f, 2.35f, 0.48f, 1.5f);
    }
}

} // namespace team16::sceneColliders
