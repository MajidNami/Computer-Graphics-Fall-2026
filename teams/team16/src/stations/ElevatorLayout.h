#pragma once

namespace team16::elevatorLayout {
constexpr float shaftDistance = 8.0f;
constexpr float shaftHalfDepth = 1.25f;
constexpr float stationWall = 5.4f;
constexpr float bridgeDepth = shaftDistance - shaftHalfDepth - stationWall;
constexpr float bridgeOffset = shaftHalfDepth + bridgeDepth / 2.0f;
} // namespace team16::elevatorLayout
