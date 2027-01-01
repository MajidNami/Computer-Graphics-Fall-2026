#include "Surfaces.h"

#include <algorithm>
#include <glm/gtc/constants.hpp>
#include <citylab/Shapes.h>

namespace team12 {
namespace {

constexpr std::array<glm::vec2, 9> basinProfile{{
    {2.26f, 0.08f}, {2.26f, 0.16f}, {2.35f, 0.22f}, {2.44f, 0.50f},
    {2.45f, 0.59f}, {2.39f, 0.65f}, {2.22f, 0.63f}, {2.20f, 0.46f}, {2.20f, 0.10f},
}};

using ControlNet = std::array<std::array<glm::vec3, 4>, 4>;

std::array<float, 4> bernstein(float t) {
    const float s = 1.0f - t;
    return {s * s * s, 3 * s * s * t, 3 * s * t * t, t * t * t};
}

std::array<float, 4> derivative(float t) {
    const float s = 1.0f - t;
    return {-3 * s * s, 3 * s * s - 6 * s * t, 6 * s * t - 3 * t * t, 3 * t * t};
}

SurfaceVertex samplePatch(const ControlNet& net, float u, float v, float textureOffset) {
    const auto bu = bernstein(u), bv = bernstein(v);
    const auto du = derivative(u), dv = derivative(v);
    glm::vec3 p{0}, su{0}, sv{0};
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            p += net[i][j] * (bu[i] * bv[j]);
            su += net[i][j] * (du[i] * bv[j]);
            sv += net[i][j] * (bu[i] * dv[j]);
        }
    }
    return {p, glm::normalize(glm::cross(su, sv)), {textureOffset + 0.5f * u, v}};
}

void appendPatch(Canopy& canopy, const ControlNet& net, float textureOffset) {
    std::array<std::array<SurfaceVertex, canopySteps + 1>, canopySteps + 1> samples{};
    for (int i = 0; i <= canopySteps; ++i) {
        for (int j = 0; j <= canopySteps; ++j) {
            samples[i][j] = samplePatch(net, static_cast<float>(i) / canopySteps,
                                       static_cast<float>(j) / canopySteps, textureOffset);
        }
    }
    for (int i = 0; i < canopySteps; ++i) {
        for (int j = 0; j < canopySteps; ++j) {
            auto a = samples[i][j], b = samples[i + 1][j];
            auto c = samples[i + 1][j + 1], d = samples[i][j + 1];
            addSmoothTriangle(canopy.clothFront, a, b, c);
            addSmoothTriangle(canopy.clothFront, a, c, d);
            for (auto* vertex : {&a, &b, &c, &d}) vertex->normal = -vertex->normal;
            addSmoothTriangle(canopy.clothBack, a, c, b);
            addSmoothTriangle(canopy.clothBack, a, d, c);
        }
    }
}

}  // namespace

Mesh makeFountainBasin() {
    std::array<std::array<SurfaceVertex, basinProfile.size()>, basinSlices + 1> samples{};
    float profileLength = 0.0f;
    for (std::size_t row = 0; row < basinProfile.size(); ++row) {
        const auto p = basinProfile[row];
        const auto previous = basinProfile[row > 0 ? row - 1 : row];
        const auto next = basinProfile[std::min(row + 1, basinProfile.size() - 1)];
        profileLength += glm::length(p - previous);
        const auto tangent = glm::normalize(next - previous);
        for (int col = 0; col < basinSlices; ++col) {
            const auto axis = ovalPoint({1, 1}, glm::two_pi<float>() * col / basinSlices);
            samples[col][row] = {{p.x * axis.x, p.y, p.x * axis.y},
                                 {tangent.y * axis.x, -tangent.x, tangent.y * axis.y},
                                 {10.0f * col / basinSlices, profileLength}};
        }
        samples.back()[row] = samples.front()[row];
        samples.back()[row].uv.x = 10.0f;
    }

    Mesh mesh;
    mesh.reserve(2 * basinSlices * (basinProfile.size() - 1));
    for (int col = 0; col < basinSlices; ++col) {
        for (std::size_t row = 0; row + 1 < basinProfile.size(); ++row) {
            const auto a = samples[col][row], b = samples[col][row + 1];
            const auto c = samples[col + 1][row + 1], d = samples[col + 1][row];
            addSmoothTriangle(mesh, a, b, c);
            addSmoothTriangle(mesh, a, c, d);
        }
    }
    return mesh;
}

Canopy makeEntranceCanopy(glm::vec2 size) {
    constexpr std::array<float, 4> height{3.95f, 4.68f, 5.18f, 5.18f};
    constexpr std::array<float, 4> bow{0.0f, 0.20f, 0.14f, -0.12f};
    const auto half = size * 0.5f;
    ControlNet left{}, right{};
    for (int j = 0; j < 4; ++j) {
        const float z = half.y * (1.0f - 2.0f * j / 3.0f);
        for (int i = 0; i < 4; ++i) {
            left[i][j] = {half.x * (i / 3.0f - 1.0f), height[i] + bow[j], z};
        }
        right[0][j] = left[3][j];
        right[1][j] = 2.0f * left[3][j] - left[2][j];
        right[2][j] = {half.x * 2.0f / 3.0f, height[1] + bow[j], z};
        right[3][j] = {half.x, height[0] + bow[j], z};
    }

    Canopy canopy;
    canopy.clothFront.reserve(4 * canopySteps * canopySteps);
    canopy.clothBack.reserve(4 * canopySteps * canopySteps);
    appendPatch(canopy, left, 0.0f);
    appendPatch(canopy, right, 0.5f);
    canopy.midpoint = samplePatch(left, 0.5f, 0.5f, 0.0f).position;
    return canopy;
}

void drawSurfaceMarker(glm::vec3 position) {
    const ScopedMatrix marker;
    glTranslatef(position.x, position.y, position.z);
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glColor3f(1.0f, 0.22f, 0.62f);
    citylab::shapes::sphere(0.13f, 8, 6);
    glPopAttrib();
}

}  // namespace team12
