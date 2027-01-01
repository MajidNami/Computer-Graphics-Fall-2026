#include "Architecture.h"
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
    constexpr glm::vec2 uv[]{{1,.5f},{.5f,1},{0,.5f},{.5f,0}};
    for (int i = 0; i < 4; ++i) {
        const int next = (i + 1) % 4;
        const auto normal = glm::normalize(glm::cross(front[next]-front[i], bulge-front[i]));
        addSmoothTriangle(mesh, {front[i],normal,uv[i]}, {front[next],normal,uv[next]},
                          {bulge,normal,{.5f,.5f}});
    }
}

}  // namespace

StadiumShell makeStadiumShell(const StadiumLayout& layout, citylab::Context& ctx, GLuint plinthTexture, GLuint cushionTexture) {
    StadiumShell shell;
    shell.plinthTexture = plinthTexture;
    shell.cushionTexture = cushionTexture;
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
            auto& panels = row == 0 ? shell.lightPanels :
                ((section + row / 2) % 7 < 5 ? shell.redPanels : shell.whitePanels);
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
    Mesh StadiumShell::*mesh;
    glm::vec3 paint;
    glm::vec3 glow;
};

constexpr std::array<PanelMaterial, 3> panelMaterials{{
    {&StadiumShell::redPanels, palette::facadeRed, {0.76f, 0.012f, 0.035f}},
    {&StadiumShell::whitePanels, palette::facadeWhite, {0.72f, 0.75f, 0.81f}},
    {&StadiumShell::lightPanels, {0.62f, 0.64f, 0.66f}, {0.27f, 0.29f, 0.32f}},
}};

}  // namespace

void ArchitectureLists::compile(const StadiumShell& shell) {
    base_.compile([&] { drawShellBase(shell); });
    for (std::size_t i = 0; i < panelMaterials.size(); ++i) {
        const auto& panel = panelMaterials[i];
        panels_[i].compile([&] { drawTexturedMesh(shell.*panel.mesh, panel.paint, shell.cushionTexture, panel.paint); });
    }
}

void ArchitectureLists::draw(const StadiumShell& shell, float nightLight, float celebration, float pulse) const {
    base_.draw([&] { drawShellBase(shell); });
    const ScopedMaterial finish{semiGloss};
    for (std::size_t i = 0; i < panelMaterials.size(); ++i) {
        const auto& panel = panelMaterials[i];
        const auto red = glm::vec3{.93f,.02f,.10f};
        const auto white = glm::vec3{.94f,.91f,.92f};
        const auto flash = glm::mix(red,white,i == 1 ? 1-pulse : pulse);
        const auto glow = glm::mix(panel.glow,flash,celebration)*nightLight;
        const GLfloat emission[] = {glow.r,glow.g,glow.b,1};
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emission);
        panels_[i].draw([&] { drawTexturedMesh(shell.*panel.mesh, panel.paint, shell.cushionTexture, panel.paint); });
    }
}

}  // namespace team12
