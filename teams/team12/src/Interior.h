#pragma once

#include "Geometry.h"
#include "Celebration.h"

namespace team12 {

struct StadiumInterior {
    struct LedBoard {
        Mesh frame;
        std::array<Mesh,2> screens;
        Mesh normalText;
        Mesh goalText;
        glm::vec3 color;
        bool normalTextured = true;
    };
    GLuint advertAtlas = 0;
    std::vector<LedBoard> boards;
};

StadiumInterior makeStadiumInterior(const StadiumLayout& layout, GLuint advertAtlas);
void drawStadiumInterior(const StadiumInterior& interior);
void drawInteriorLeds(const StadiumInterior& interior, const StadiumCelebration& celebration, float idlePhase);

}  // namespace team12
