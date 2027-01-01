#pragma once

#include "Motion.h"
#include "Towers.h"

namespace team07 {
inline constexpr glm::vec3 fountain{-12, 0, 17};
inline constexpr glm::vec3 lantern{-5.4f, 5.6f, 13};
inline constexpr glm::vec3 bannerPosts[] = {lantern, {5.4f, 5.6f, 13}, {-7.8f, 5.6f, 30}, {7.8f, 5.6f, 30}};

struct Views {
    bool normals{}, path{}, flat{}, markers{}, noAmbient{}, noMips{}, swapped{};
    int spot{};
};

void addGardenColliders(citylab::Context& ctx);
void drawGarden(const citylab::PlotInfo& plot, const Finishes& f, const glm::vec3& aircraft, bool distant);
void drawFountain(const Motion& motion, const Views& views, float night);
void drawCanopy(const Finishes& finishes, const Views& views, float night);
void drawCourier(const Motion& motion, const Views& views, float night);
void illuminate(const Motion& motion, const Views& views, const std::array<Tower, 2>& towers, float night);
void drawShadows(const citylab::Context& ctx, const std::array<Tower, 2>& towers, const glm::vec3& aircraft,
                 const Motion& motion, const Views& views, float night);
void drawPromenade(const Motion& m, float night);

}  // namespace team07
