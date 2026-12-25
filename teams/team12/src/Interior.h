#pragma once

#include "Geometry.h"
#include "Celebration.h"

namespace team12 {

struct InteriorSurface {
    Mesh mesh;
    glm::vec3 color;
};

struct StadiumInterior {
    struct LedBoard {
        Mesh frame;
        std::array<Mesh,2> screens;
        Mesh normalText;
        Mesh goalText;
        glm::vec3 color;
    };
    std::vector<LedBoard> boards;
    std::vector<InteriorSurface> banners;
    std::vector<InteriorSurface> flags;
};

StadiumInterior makeStadiumInterior(const StadiumLayout& layout);
void drawStadiumInterior(const StadiumInterior& interior);
void drawInteriorLeds(const StadiumInterior& interior, const StadiumCelebration& celebration);

}  // namespace team12
