#pragma once

#include "Geometry.h"
#include "Celebration.h"

namespace team12 {

std::array<unsigned, 7> stadiumGlyph(char letter);
glm::vec4 stadiumGlyphRegion(char letter);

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
    GLuint membraneTexture = 0;
    Mesh scoreboard;
    Mesh scoreboardBezel;
    glm::vec3 scoreboardOffset;
    glm::vec2 scoreboardPrint;
    std::vector<glm::vec3> roofCables;
    std::array<Mesh,3> scoreboardCrests;
    Mesh clockText;
    ScoreText teamNames;
    ScoreText timer;
    GLuint scoreFont = 0;
    Mesh goalStrip;
    Mesh floodlightLenses;
    Mesh ribs;
    Mesh openingRing;
    std::vector<glm::vec3> lightBars;
    std::vector<glm::vec3> speakers;
    std::vector<RoofSupport> supports;
    glm::vec3 canopyHinge;
};

StadiumRoof makeStadiumRoof(const StadiumLayout& layout, citylab::Context& ctx,
                           GLuint membraneTexture = 0);
void drawStadiumRoof(const StadiumRoof& roof);
void updateScoreboard(const StadiumRoof& roof, const StadiumCelebration& celebration,
                      ScoreText& score, ScoreText& announcement);
void updateScoreClock(StadiumRoof& roof, int seconds);
void drawScoreboardContent(const StadiumRoof& roof, const ScoreText& score, const ScoreText& announcement, bool active);

class RoofSignLists {
public:
    void compile(const StadiumRoof& roof);
    void draw(const StadiumRoof& roof, float nightLight) const;

private:
    DisplayList floodlightLenses_;
    DisplayList scoreboard_;
};

}  // namespace team12
