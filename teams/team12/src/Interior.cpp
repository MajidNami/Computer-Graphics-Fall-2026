#include "Textures.h"
#include "Interior.h"

#include <string_view>
#include <utility>

namespace team12 {
namespace {

constexpr glm::vec3 red{0.86f, 0.02f, 0.18f};
constexpr glm::vec3 deepRed{0.60f, 0.0f, 0.13f};
constexpr glm::vec3 white{1.0f, 1.0f, 1.0f};
constexpr glm::vec3 graphite{0.145f, 0.16f, 0.20f};

struct Advert {
    std::string_view text;
    glm::vec3 background;
};

constexpr Advert allianz{"ALLIANZ", {0.025f, 0.25f, 0.58f}};
constexpr Advert adidas{"ADIDAS", {0.055f, 0.06f, 0.085f}};
constexpr Advert audi{"AUDI", {0.63f, 0.045f, 0.09f}};
constexpr Advert telekom{"TELEKOM", {0.81f, 0.02f, 0.40f}};
constexpr Advert bayern{"FC BAYERN", deepRed};
constexpr Advert mia{"MIA SAN MIA", {0.41f, 0.018f, 0.093f}};

template<class Point>
void patch(Mesh& mesh, const Point& point, float left, float right, float bottom, float top, float depth) {
    addQuad(mesh, point(left, bottom, depth), point(right, bottom, depth),
            point(right, top, depth), point(left, top, depth));
}

void addPitchBoards(StadiumInterior& interior, const StadiumLayout& layout) {
    struct Run {
        glm::vec2 center;
        glm::vec2 inward;
        float length;
        int modules;
        Advert advert;
    };
    const auto half = layout.pitch.size * 0.5f;
    const float scale = half.x / 35.0f;
    const float touchline = half.y + layout.sidelineClearance + 1.7f * scale;
    const float goalLine = half.x + layout.goalClearance.x + 1.4f * scale;
    const std::array<Run, 8> runs{{
        {{-17, touchline}, {0,-1}, 30, 5, allianz}, {{17, touchline}, {0,-1}, 30, 5, adidas},
        {{-26,-touchline}, {0,1}, 12, 2, bayern}, {{26,-touchline}, {0,1}, 12, 2, mia},
        {{goalLine, 10.5f}, {-1,0}, 12, 2, audi}, {{goalLine,-10}, {-1,0}, 11, 2, telekom},
        {{-goalLine,10.5f}, {1,0}, 12, 2, {"", telekom.background}},
        {{-goalLine,-10.5f}, {1,0}, 12, 2, {"", allianz.background}}
    }};
    for (const auto& run : runs) {
        const auto pitchCenter = layout.pitch.center;
        const glm::vec3 center{pitchCenter.x + run.center.x, 0, pitchCenter.y + run.center.y};
        const glm::vec3 inward{run.inward.x, 0, run.inward.y};
        const glm::vec3 right{inward.z, 0, -inward.x};
        const auto point = [&](float u, float y, float d) {
            return center + right * (u * scale) + glm::vec3{0,y,0} + inward * (d - 0.12f*y);
        };
        Mesh frame, text, goal;
        std::array<Mesh,2> screens;
        const float segment = run.length / run.modules;
        // A shared closed chassis carries the individual LED tiles.
        const float a = -run.length * .5f;
        const float b = run.length * .5f;
        patch(frame, point, a, b, 0.02f, 0.84f, 0.0f);
        addQuad(frame, point(b,.02f,-.16f), point(a,.02f,-.16f),
                point(a,.84f,-.16f), point(b,.84f,-.16f));
        addQuad(frame, point(a,.84f,0), point(b,.84f,0), point(b,.84f,-.16f), point(a,.84f,-.16f));
        addQuad(frame, point(a,.02f,0), point(a,.84f,0), point(a,.84f,-.16f), point(a,.02f,-.16f));
        addQuad(frame, point(b,.02f,-.16f), point(b,.84f,-.16f), point(b,.84f,0), point(b,.02f,0));
        addQuad(frame, point(a,.02f,-.16f), point(b,.02f,-.16f), point(b,.02f,0), point(a,.02f,0));
        for (int i = 0; i < run.modules; ++i) {
            const float start = a + i * segment;
            patch(screens[i%2], point, start+.06f, start+segment-.06f, .09f, .78f, .01f);
        }
        if (run.advert.text.empty()) {
            patch(text, point, a+.35f, b-.35f, .21f, .27f, .022f);
            patch(text, point, a+.35f, b-.35f, .57f, .63f, .022f);
        } else {
            addAdvertText(text, point, run.advert.text, .58f * run.advert.text.size(), .50f, .44f, .022f);
        }
        addAdvertText(goal, point, "TOR!", 2.5f, .52f, .44f, .023f);
        interior.boards.push_back({std::move(frame), std::move(screens), std::move(text),
                                   std::move(goal), run.advert.background, !run.advert.text.empty()});
    }
}

}  // namespace

StadiumInterior makeStadiumInterior(const StadiumLayout& layout, GLuint advertAtlas) {
    StadiumInterior interior;
    interior.advertAtlas = advertAtlas;
    addPitchBoards(interior, layout);
    return interior;
}

void drawStadiumInterior(const StadiumInterior& interior) {
    for (const auto& board : interior.boards) drawMesh(board.frame, graphite);
}

void drawInteriorLeds(const StadiumInterior& interior, const StadiumCelebration& celebration, float idlePhase) {
    if (showingNormals()) return;
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    std::size_t index = 0;
    for (const auto& board : interior.boards) {
        const float pulse = celebration.pulse(static_cast<float>(index)/2);
        const auto color = glm::mix(deepRed, red, pulse);
        drawMesh(board.screens[0],glm::mix(board.color,color,celebration.strength()));
        const auto stripe = glm::mix(color,white,.28f+.24f*pulse);
        const float shimmer = .975f + .025f * std::sin(idlePhase - .67f * index);
        drawMesh(board.screens[1],glm::mix(board.color*shimmer,stripe,celebration.strength()));
        drawAdvert(celebration.active() ? board.goalText : board.normalText, interior.advertAtlas,
                   white, celebration.active() || board.normalTextured);
        ++index;
    }
    glPopAttrib();
}

}  // namespace team12
