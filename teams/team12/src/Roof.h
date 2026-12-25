#pragma once

#include "Geometry.h"
#include "Celebration.h"

namespace team12 {

std::array<unsigned, 7> stadiumGlyph(char letter);

struct RoofSupport {
    glm::vec3 columnTop;
    glm::vec3 beamCenter;
    float beamLength;
    float yaw;
    float pitch;
};

struct ScoreGlyph {
    std::array<glm::vec3,4> corners;
    glm::vec2 atlasCell;
};

using ScoreText = std::vector<ScoreGlyph>;

struct StadiumRoof {
    Mesh membrane;
    Mesh fascia;
    Mesh liner;
    Mesh banners;
    Mesh lettering;
    Mesh scoreboard;
    glm::vec2 scoreboardPrint;
    Mesh clockText;
    ScoreText teamNames;
    ScoreText timer;
    GLuint scoreFont = 0;
    Mesh goalStrip;
    Mesh trusses;
    Mesh roofRing;
    Mesh lampHousings;
    Mesh lampFaces;
    std::array<glm::vec3, 6> bannerFixtures;
    std::vector<RoofSupport> supports;
    glm::vec3 canopyHinge;
};

StadiumRoof makeStadiumRoof(const StadiumLayout& layout, citylab::Context& ctx);
void drawStadiumRoof(const StadiumRoof& roof);
void updateScoreboard(const StadiumRoof& roof, const StadiumCelebration& celebration,
                      ScoreText& score, ScoreText& announcement);
void drawScoreboardContent(const StadiumRoof& roof, const ScoreText& score, const ScoreText& announcement, bool active);

class RoofSignLists {
public:
    void compile(const StadiumRoof& roof);
    void draw(const StadiumRoof& roof, float nightLight, const StadiumCelebration& celebration) const;

private:
    DisplayList fixtures_;
    DisplayList lampFaces_;
    DisplayList banners_;
    DisplayList lettering_;
    DisplayList scoreboard_;
};

}  // namespace team12
