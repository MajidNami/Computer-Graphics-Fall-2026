#pragma once

#include "Geometry.h"

namespace team12 {

inline constexpr int seatingSectors = 4;
inline constexpr float seatHeight = 0.42f;
inline constexpr float stairOverlap = 0.05f;

struct RowSpan {
    float start;
    float end;
};

using RowSpans = std::array<RowSpan, 2>;
std::size_t spectatorOpeningIndex(int aisle);
RowSpans seatingSpans(const StadiumLayout& layout, int sector, glm::vec2 radii, float depth);

struct GrandstandSector {
    glm::vec3 origin;
    std::array<Mesh,2> strips;
    std::array<Mesh,2> lowerWalls;
    Mesh fascia;
    Mesh soffit;
    Mesh fasciaWords;
};

struct GrandstandTier {
    float base;
    std::vector<GrandstandSector> sectors;
};

struct SeatingBowl {
    std::array<GrandstandTier,3> grandstand;
    Mesh stairs;
    std::vector<std::array<glm::vec3,4>> railFaces;
    Mesh stairNosings;
    Mesh treadLights;
    std::array<std::array<Mesh,8>,2> spectators;
    GLuint seatAtlas = 0;
    GLuint adverts = 0;
};

SeatingBowl makeSeatingBowl(const StadiumLayout& layout, citylab::Context& ctx, GLuint adverts = 0);
void registerSpectatorCirculation(const StadiumLayout& layout, citylab::Context& ctx);
void drawSpectatorCirculation(const StadiumLayout& layout, GLuint paving);
void drawSpectatorSigns(const StadiumLayout& layout, GLuint wayfinding);
void drawTreadLights(const SeatingBowl& bowl);
void drawSpectators(const SeatingBowl& bowl, bool coarseStrips);
void drawSeatingBowl(const SeatingBowl& bowl, bool coarseStrips);

}  // namespace team12
