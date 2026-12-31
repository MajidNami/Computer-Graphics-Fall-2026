#pragma once

#include "Geometry.h"

namespace team12 {

inline constexpr std::size_t facadeSectors = 24;
enum class CushionFinish { Red, White, Base, Count };

template<class Part>
using FacadeSectors = std::array<std::array<Part,static_cast<std::size_t>(CushionFinish::Count)>,facadeSectors>;

struct FacadeWave;

struct StadiumShell {
    GLuint plinthTexture = 0;
    GLuint panelAtlas = 0;
    Mesh plinth;
    QuadMesh walls;
    Mesh portalFrames;
    std::vector<glm::vec3> mullions;
    FacadeSectors<StripMesh> panels;
};

StadiumShell makeStadiumShell(const StadiumLayout& layout, citylab::Context& ctx,
                             GLuint plinthTexture = 0, GLuint panelAtlas = 0);

class ArchitectureLists {
public:
    void compile(const StadiumShell& shell);
    void draw(const StadiumShell& shell, float nightLight, const FacadeWave& wave) const;

private:
    DisplayList base_;
    FacadeSectors<DisplayList> panels_;
};

}  // namespace team12
