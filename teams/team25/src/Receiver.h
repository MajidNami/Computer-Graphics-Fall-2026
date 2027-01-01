#pragma once

#include <array>
#include <cmath>
#include <glm/glm.hpp>

namespace team25::steam {

// Radius and elevation in the tower's local frame, from bottom to top.
constexpr std::array<glm::vec2, 7> kProfile{{
    {1.10f, -1.65f}, {1.68f, -1.38f}, {1.91f, -0.85f}, {1.95f, 0.00f},
    {1.91f, 0.85f}, {1.68f, 1.38f}, {1.10f, 1.65f}
}};
constexpr int kSlices = 24;
struct Sample { glm::vec3 position, normal; };
using RingColumn = std::array<Sample, kProfile.size()>;

inline auto receiverMesh() {
    std::array<RingColumn, kSlices> mesh{};
    for (int i = 0; i < kSlices; ++i) {
        const float angle = 6.28318530718f * i / kSlices;
        const float c = std::cos(angle), s = std::sin(angle);
        for (std::size_t j = 0; j < kProfile.size(); ++j) {
            const auto p = kProfile[j];
            const auto before = j == 0 ? p : kProfile[j - 1];
            const auto after = j + 1 == kProfile.size() ? p : kProfile[j + 1];
            const auto slope = after - before;
            // Angular tangent crossed with the bottom-to-top profile tangent.
            mesh[i][j] = {{p.x * c, p.y, -p.x * s},
                          glm::normalize(glm::vec3(slope.y * c, -slope.x, -slope.y * s))};
        }
    }
    return mesh;
}

}  // namespace team25::steam
