#include "Architecture.h"
#include "Celebration.h"
#include "Materials.h"
#include "Textures.h"

#include <algorithm>
#include <cmath>
#include <glm/gtc/constants.hpp>

namespace team12 {
namespace {

constexpr int facadeBays = 48;
constexpr int facadeRows = 4;
constexpr int backingSlices = 48;
constexpr float fullTurn = glm::two_pi<float>();
constexpr float lowerWallHeight = 4.4f;
constexpr float facadeInset = 0.72f;

float wrap(float angle) {
    return angle - fullTurn * std::floor(angle / fullTurn);
}

void addBand(Mesh& mesh, glm::vec2 outer, glm::vec2 inner, float a, float b, float low, float high) {
    addWedge(mesh, {ovalPoint(outer, a), ovalPoint(inner, a),
                    ovalPoint(inner, b), ovalPoint(outer, b)}, low, high);
}

void addCushion(Mesh& mesh, glm::vec2 center, glm::vec2 tangent, glm::vec2 outward,
                float y, float halfWidth, float halfHeight) {
    const auto point = [&](float x, float h, float depth) {
        const auto p = center + tangent * x + outward * depth;
        return glm::vec3{p.x, y + h, p.y};
    };
    const std::array<glm::vec3, 4> front{point(halfWidth, 0.0f, 0.04f),
        point(0.0f, halfHeight, 0.04f), point(-halfWidth, 0.0f, 0.04f),
        point(0.0f, -halfHeight, 0.04f)};
    const auto bulge = point(0.0f, 0.0f, 0.54f);
    // The four diamond edges map to the four welds of the square texture tile.
    const std::array<glm::vec2,4> uv{facadePanelUv({1,0}),facadePanelUv({1,1}),
                                    facadePanelUv({0,1}),facadePanelUv({0,0})};
    const auto crown = facadePanelUv({.5f,.5f});
    for (int i = 0; i < 4; ++i) {
        const int next = (i + 1) % 4;
        const auto normal = glm::normalize(glm::cross(front[next]-front[i], bulge-front[i]));
        addSmoothTriangle(mesh, {front[i],normal,uv[i]}, {front[next],normal,uv[next]},
                          {bulge,normal,crown});
    }
}

}  // namespace

StadiumShell makeStadiumShell(const StadiumLayout& layout, citylab::Context& ctx, GLuint plinthTexture, GLuint panelAtlas) {
    StadiumShell shell;
    shell.plinthTexture = plinthTexture;
    shell.panelAtlas = panelAtlas;
    const auto radii = layout.outerSize * 0.5f;
    const auto facade = radii - glm::vec2{facadeInset};
    const float bay = fullTurn / facadeBays;
    std::vector<float> breaks{0.0f, fullTurn};
    for (int i = 1; i < facadeBays; ++i) {
        breaks.push_back(i * bay);
    }
    for (const auto& opening : layout.shellOpenings) {
        breaks.push_back(wrap(opening.angle - opening.halfAngle));
        breaks.push_back(wrap(opening.angle + opening.halfAngle));
        const auto trimOuter = radii;
        const auto trimInner = radii - glm::vec2{1.08f};
        constexpr float jambAngle = 0.012f;
        const float left = opening.angle - opening.halfAngle;
        const float right = opening.angle + opening.halfAngle;
        addBand(shell.portalFrames, trimOuter, trimInner, left - jambAngle, left, 0.0f, opening.clearHeight);
        addBand(shell.portalFrames, trimOuter, trimInner, right, right + jambAngle, 0.0f, opening.clearHeight);
    }
    std::sort(breaks.begin(), breaks.end());
    for (std::size_t i = 1; i < breaks.size(); ++i) {
        const float a = breaks[i - 1], b = breaks[i];
        const float middle = (a + b) * 0.5f;
        float clearHeight = 0.0f;
        for (const auto& opening : layout.shellOpenings) {
            if (std::abs(std::remainder(middle - opening.angle, fullTurn)) < opening.halfAngle) {
                clearHeight = opening.clearHeight;
            }
        }
        addBand(shell.plinth, radii - glm::vec2{0.08f}, radii - glm::vec2{1.0f},
                a, b, clearHeight, lowerWallHeight);
        if (clearHeight == 0.0f) {
            const auto p = ovalPoint(radii - glm::vec2{0.55f}, a);
            const auto q = ovalPoint(radii - glm::vec2{0.55f}, b);
            const glm::vec2 origin{layout.stadiumCenter.x, layout.stadiumCenter.z};
            const auto lo = origin + glm::min(p, q) - glm::vec2{0.20f};
            const auto hi = origin + glm::max(p, q) + glm::vec2{0.20f};
            ctx.addCollider({lo.x, 0.0f, lo.y}, {hi.x, lowerWallHeight, hi.y});
        }
    }

    for (auto& triangle : shell.plinth) {
        const auto angle = [](glm::vec3 p) { return std::atan2(p.z, p.x); };
        const float origin = angle(triangle.vertices.front().position);
        for (auto& vertex : triangle.vertices) {
            const float along = origin + std::remainder(angle(vertex.position) - origin, fullTurn);
            vertex.uv = {along * radii.x / 3.0f, vertex.position.y / 3.0f};
        }
    }

    // The upper backing is a single closed ring. Portal cuts end at the plinth.
    // Match the sloping roof underside at both wall faces on the same 48 rays.
    const float roofRun = radii.x - (layout.innerSize.x * .5f + 2.2f);
    const float slope = (layout.roofHeight - .50f - layout.shellSpringHeight) / roofRun;
    const auto wallRise = [&](float inset) {
        return glm::vec3{0,layout.shellSpringHeight - lowerWallHeight + inset * slope,0};
    };
    for (int i = 0; i < backingSlices; ++i) {
        const float a = fullTurn * i / backingSlices;
        const float b = fullTurn * ((i + 1) % backingSlices) / backingSlices;
        const auto outer = facade - glm::vec2{0.23f};
        const auto inner = facade - glm::vec2{0.42f};
        const auto point = [](glm::vec2 radii, float angle, float y) {
            const auto p = ovalPoint(radii, angle);
            return glm::vec3{p.x, y, p.y};
        };
        const float lo = lowerWallHeight;
        const auto oa = point(outer, a, lo), ob = point(outer, b, lo);
        const auto ia = point(inner, a, lo), ib = point(inner, b, lo);
        const auto outerUp = wallRise(radii.x - outer.x);
        const auto innerUp = wallRise(radii.x - inner.x);
        addQuad(shell.walls, ob, oa, oa + outerUp, ob + outerUp);
        addQuad(shell.walls, ia, ib, ib + innerUp, ia + innerUp);
        if (i % 2 == 0) {
            // Mount on the inside of the actual flat bay, clear of the cushion panels.
            const auto inward = glm::normalize(glm::cross(ib - ia, innerUp));
            const auto foot = (ia + ib) * .5f + inward * .05f;
            shell.mullions.push_back(foot);
            shell.mullions.push_back(foot + glm::vec3{0,layout.shellSpringHeight + .20f - lo,0});
        }
    }
    const float rowHeight = (layout.shellSpringHeight - lowerWallHeight) / facadeRows;
    for (int row = 0; row < facadeRows; ++row) {
        for (int section = 0; section < facadeBays; ++section) {
            const float angle = (section + (row % 2) * 0.5f) * bay;
            const glm::vec2 tangent = glm::normalize(glm::vec2{-facade.x * std::sin(angle), facade.y * std::cos(angle)});
            const glm::vec2 outward{tangent.y, -tangent.x};
            // Positive local X crossed with up points outward.
            const float halfWidth = glm::length(ovalPoint(facade, angle - bay * 0.5f) -
                                                ovalPoint(facade, angle + bay * 0.5f)) * 0.46f;
            const float height = lowerWallHeight + (row + 0.5f) * rowHeight;
            const auto finish = row == 0 ? CushionFinish::Base :
                ((section + row / 2) % 7 < 5 ? CushionFinish::Red : CushionFinish::White);
            static_assert(facadeBays % facadeSectors == 0);
            const auto sector = section/(facadeBays/facadeSectors);
            auto& panels = shell.panels[sector][static_cast<std::size_t>(finish)];
            addCushion(panels, ovalPoint(facade, angle), -tangent, outward, height,
                       halfWidth, rowHeight * (row == 0 || row == facadeRows - 1 ? 0.47f : 0.63f));
        }
    }
    return shell;
}

namespace {

void drawShellBase(const StadiumShell& shell) {
    drawMesh(shell.walls, palette::steel);
    drawTexturedMesh(shell.plinth, palette::concrete, shell.plinthTexture);
    drawMesh(shell.portalFrames, {0.74f, 0.74f, 0.75f});
    drawSteelLines(shell.mullions,{.25f,.29f,.33f});
}

struct PanelMaterial {
    glm::vec3 paint;
    glm::vec3 night;
    float crest;
};

constexpr std::array<PanelMaterial,static_cast<std::size_t>(CushionFinish::Count)> panelMaterials{{
    {{.65f,.036f,.077f}, {.64f,.023f,.061f}, .72f},
    {{.78f,.79f,.81f}, {.35f,.285f,.270f}, .92f},
    {{.56f,.59f,.61f}, {.43f,.029f,.058f}, .46f},
}};

}  // namespace

void ArchitectureLists::compile(const StadiumShell& shell) {
    base_.compile([&] { drawShellBase(shell); });
    for (std::size_t sector = 0; sector < panels_.size(); ++sector) {
        for (std::size_t finish = 0; finish < panelMaterials.size(); ++finish) {
            panels_[sector][finish].compile([&] {
                drawMesh(shell.panels[sector][finish],panelMaterials[finish].paint);
            });
        }
    }
}

void ArchitectureLists::draw(const StadiumShell& shell, float nightLight, const FacadeWave& wave) const {
    base_.draw([&] { drawShellBase(shell); });
    const ScopedMaterial finish{semiGloss};
    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT | GL_CURRENT_BIT);
    if (shell.panelAtlas && !showingNormals()) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D,shell.panelAtlas);
        glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);
    }
    const float head = glm::half_pi<float>()+fullTurn*wave.turns;
    for (std::size_t sector = 0; sector < panels_.size(); ++sector) {
        const float azimuth = fullTurn*(sector+.5f)/panels_.size();
        const float wash = .94f+.055f*std::sin(azimuth)+.035f*std::cos(2.f*azimuth+.5f);
        const float relative = azimuth-head;
        const float crest = glm::smoothstep(.76f,.99f,std::cos(relative))*wave.strength;
        const float wake = glm::smoothstep(.32f,.92f,std::cos(relative+.62f))*wave.strength;
        for (std::size_t i = 0; i < panelMaterials.size(); ++i) {
            const auto& panel = panelMaterials[i];
            const auto red = glm::mix(panel.night,glm::vec3{.79f,.034f,.073f},.45f*wake);
            const auto glow = glm::mix(red,glm::vec3{.63f,.50f,.46f},crest*panel.crest)*(nightLight*wash);
            if (nightLight > 0.f && !showingNormals()) {
                const GLfloat emission[] = {glow.r,glow.g,glow.b,1};
                glMaterialfv(GL_FRONT_AND_BACK,GL_EMISSION,emission);
            }
            panels_[sector][i].draw([&] { drawMesh(shell.panels[sector][i],panel.paint); });
        }
    }
    glPopAttrib();
}

}  // namespace team12
