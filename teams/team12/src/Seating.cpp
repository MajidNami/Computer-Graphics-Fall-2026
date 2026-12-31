#include "Seating.h"

#include <algorithm>
#include <cmath>
#include <glm/gtc/constants.hpp>

namespace team12 {

std::size_t spectatorOpeningIndex(int aisle) {
    // The shell and corridor arrays run south, north, east, west.
    constexpr std::array<std::size_t,seatingSectors> indices{2,0,3,1};
    return indices[aisle%seatingSectors];
}

RowSpans seatingSpans(const StadiumLayout& layout, int sector, glm::vec2 radii, float depth) {
    const auto inner = radii - glm::vec2{depth * 0.5f};
    const auto outer = radii + glm::vec2{depth * 0.5f};
    const auto corridorWidth = [&](int aisle) {
        const auto size = layout.spectatorCorridors[spectatorOpeningIndex(aisle)].size;
        return std::min(size.x, size.y) * 0.5f + stairOverlap;
    };
    const bool alongX = sector % 2 == 0;
    const float quarter = glm::half_pi<float>();
    const float start = sector * quarter + std::asin(corridorWidth(sector) / (alongX ? inner.y : inner.x));
    const float end = (sector + 1) * quarter - std::asin(corridorWidth(sector + 1) / (alongX ? inner.x : inner.y));
    RowSpans spans{{{start, end}, {}}};
    if (sector == seatingSectors - 1) {
        const auto& tunnel = layout.playerTunnel;
        const float halfWidth = tunnel.size.y * 0.5f + 0.12f;
        const float low = glm::two_pi<float>() + std::asin((tunnel.center.y - halfWidth) / inner.y);
        const float high = glm::two_pi<float>() + std::asin((tunnel.center.y + halfWidth) / outer.y);
        spans = {{{start, std::min(end, low)}, {std::max(start, high), end}}};
    }
    return spans;
}

}  // namespace team12
