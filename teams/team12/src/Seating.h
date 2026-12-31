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
RowSpans seatingSpans(const StadiumLayout& layout, int sector, glm::vec2 radii, float depth);

struct GrandstandSector {
    glm::vec3 origin;
    std::array<StripMesh,2> pans;
    std::array<Mesh,2> risers;
    std::array<QuadMesh,2> lowerWalls;
    QuadMesh fascia;
    Mesh soffit;
    Mesh fasciaWords;
};

struct GrandstandTier {
    float base;
    std::vector<GrandstandSector> sectors;
};

struct SeatingBowl {
    std::array<GrandstandTier,3> grandstand;
    QuadMesh stairs;
    QuadMesh rails;
    QuadMesh viewingBay, viewingMarks;
    std::array<std::array<QuadMesh,8>,2> spectators;
    GLuint seatAtlas = 0;
    GLuint adverts = 0;
};

SeatingBowl makeSeatingBowl(const StadiumLayout& layout, citylab::Context& ctx, GLuint adverts = 0);
void drawSpectators(const SeatingBowl& bowl, bool coarseStrips);
void drawSeatingBowl(const SeatingBowl& bowl, bool coarseStrips);

}  // namespace team12
