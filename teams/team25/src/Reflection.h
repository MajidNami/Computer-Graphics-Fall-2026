#pragma once

#include <cmath>

#include <citylab/CityLab.h>

#include "Surface.h"

namespace team25::reflection {

// assets/surroundings.png is a 360 degree picture taken from the middle of the
// mirror field. Its columns are compass angles and its rows are heights.
inline glm::vec2 pictureCoordinate(glm::vec3 direction) {
    return {std::atan2(direction.x, direction.z) / glm::two_pi<float>(),
            0.5f + std::asin(glm::clamp(direction.y, -1.0f, 1.0f)) / glm::pi<float>()};
}

// The reflecting face of one heliostat, 2.45 x 1.85 m, in plot coordinates.
// Each vertex looks up what the eye sees after the bounce: R = I - 2 (I.N) N.
inline void drawFace(surface::Mesh& mesh, const glm::mat4& mirror, glm::vec3 eye) {
    constexpr int columns = 3, rows = 2;
    const glm::vec3 normal(mirror[1]);
    const auto point = [&](float s, float t) {
        return glm::vec3(mirror * glm::vec4((s - 0.5f) * 2.45f, 0.045f, (0.5f - t) * 1.85f, 1.0f));
    };
    const auto lookUp = [&](glm::vec3 p) {
        return pictureCoordinate(glm::reflect(glm::normalize(p - eye), normal));
    };
    const float middle = lookUp(point(0.5f, 0.5f)).x;
    for (int column = 0; column < columns; ++column) {
        glBegin(GL_TRIANGLE_STRIP);
        for (int row = 0; row <= rows; ++row) {
            for (int side = 0; side < 2; ++side) {
                const auto p = point(static_cast<float>(column + side) / columns, static_cast<float>(row) / rows);
                auto uv = lookUp(p);
                uv.x -= std::round(uv.x - middle);  // do not jump across the 360 degree seam
                glTexCoord2fv(glm::value_ptr(uv));
                mesh.vertex(p, normal);
            }
        }
        glEnd();
    }
}

// Yellow: sunlight arriving. Orange: the same light after the bounce. Blue: the mirror normal.
// The bounce uses the real normal of the mirror, so a wrong angle would miss the receiver.
// Call inside glBegin(GL_LINES).
inline void drawRays(const glm::mat4& mirror, glm::vec3 receiver, glm::vec3 sun, bool tracking) {
    const glm::vec3 pivot(mirror[3]), normal(mirror[1]);
    const auto line = [&](glm::vec3 color, glm::vec3 end) {
        glColor3fv(glm::value_ptr(color));
        glVertex3fv(glm::value_ptr(pivot));
        glVertex3fv(glm::value_ptr(end));
    };
    line({0.20f, 0.85f, 1.00f}, pivot + 1.5f * normal);
    if (!tracking) return;
    line({1.00f, 0.95f, 0.20f}, pivot + 2.5f * sun);
    line({1.00f, 0.50f, 0.05f}, pivot + glm::distance(pivot, receiver) * glm::reflect(-sun, normal));
}

}  // namespace team25::reflection
