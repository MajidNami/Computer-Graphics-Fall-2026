#pragma once

#include "Geometry.h"

namespace team12 {

struct StadiumShell {
    GLuint plinthTexture = 0;
    GLuint cushionTexture = 0;
    Mesh plinth;
    Mesh walls;
    Mesh portalFrames;
    std::vector<glm::vec3> mullions;
    Mesh redPanels;
    Mesh whitePanels;
    Mesh lightPanels;
};

StadiumShell makeStadiumShell(const StadiumLayout& layout, citylab::Context& ctx,
                             GLuint plinthTexture = 0, GLuint cushionTexture = 0);

class ArchitectureLists {
public:
    void compile(const StadiumShell& shell);
    void draw(const StadiumShell& shell, float nightLight, float celebration, float pulse) const;

private:
    DisplayList base_;
    std::array<DisplayList, 3> panels_;
};

}  // namespace team12
