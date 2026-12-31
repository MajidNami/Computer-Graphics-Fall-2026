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
constexpr int facadeRows = 6;
constexpr int cushionSteps = 3;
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

class CushionEnvelope {
public:
    CushionEnvelope(glm::vec2 radii, float springHeight) : radii_(radii), springHeight_(springHeight) {}

    SurfaceVertex sample(float bay, float course) const {
        // Differentiate the complete envelope on both sides of each weld.
        // Shared samples retain exactly the same normals at material boundaries.
        constexpr float delta = .004f;
        const auto around = position(bay+delta,course)-position(bay-delta,course);
        const auto up = position(bay,course+delta)-position(bay,course-delta);
        return {position(bay,course),glm::normalize(glm::cross(up,around))};
    }

private:
    glm::vec3 position(float bay, float course) const {
        const float height = course/facadeRows;
        const float arch = std::sin(glm::pi<float>()*height);
        // Alternate the slant of the welds, tapering to straight roof and plinth joins.
        const float shift = .27f*arch*std::cos(glm::pi<float>()*course);
        const float shifted = bay+shift;
        const float angle = wrap(fullTurn*shifted/facadeBays);
        const float station = std::floor(shifted);
        const auto axisAt = [](float station) {
            return ovalPoint({1,1},wrap(fullTurn*station/facadeBays));
        };
        const auto axis = ovalPoint({1,1},angle);
        const auto chord = glm::mix(axisAt(station),axisAt(station+1),shifted-station);
        const float roundness = glm::smoothstep(0.f,.14f,height)
                              * (1.f-glm::smoothstep(.86f,1.f,height));
        const auto base = radii_*glm::mix(chord,axis,roundness);
        const auto outward = glm::normalize(axis/radii_);
        // Squared sines give the pressure surface zero slope across every weld.
        const float across = std::sin(glm::pi<float>()*(bay-std::floor(bay)));
        const float vertical = std::sin(glm::pi<float>()*(course-std::floor(course)));
        const float pressure = (.39f+.22f*arch)*across*across*vertical*vertical;
        const auto p = base+outward*(pressure+.30f*arch-.19f);
        return {p.x,glm::mix(lowerWallHeight-.02f,springHeight_+.12f,height),p.y};
    }

    glm::vec2 radii_;
    float springHeight_;
};

CushionFinish cushionFinish(int bay, int course) {
    if (course == 0) return CushionFinish::Base;
    return (bay+course/2)%7 < 5 ? CushionFinish::Red : CushionFinish::White;
}

void buildCushions(StadiumShell& shell, glm::vec2 radii, float springHeight) {
    constexpr int columns = facadeBays*cushionSteps;
    constexpr int rows = facadeRows*cushionSteps;
    const CushionEnvelope envelope{radii,springHeight};
    std::vector<SurfaceVertex> samples(columns*(rows+1));
    for (int row = 0; row <= rows; ++row) {
        for (int col = 0; col < columns; ++col) {
            samples[row*columns+col] = envelope.sample(float(col)/cushionSteps,float(row)/cushionSteps);
        }
    }

    static_assert(facadeBays % facadeSectors == 0);
    for (int row = 0; row < facadeRows; ++row) {
        for (int col = 0; col < facadeBays; ++col) {
            const auto finish = static_cast<std::size_t>(cushionFinish(col,row));
            auto& panel = shell.panels[col/(facadeBays/facadeSectors)][finish];
            const auto vertex = [&](int u,int v) {
                const int angular = (col*cushionSteps+u)%columns;
                auto point = samples[(row*cushionSteps+v)*columns+angular];
                point.uv = facadePanelUv({float(u)/cushionSteps,float(v)/cushionSteps});
                return point;
            };
            for (int band = 0; band < cushionSteps; ++band) {
                for (int v = cushionSteps; v >= 0; --v) {
                    panel.vertices.push_back(vertex(band,v));
                    panel.vertices.push_back(vertex(band+1,v));
                }
                panel.endStrip();
            }
        }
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
    std::vector<float> bottom;
    bottom.reserve(breaks.size()-1);
    for (std::size_t i = 1; i < breaks.size(); ++i) {
        const float middle = .5f*(breaks[i-1]+breaks[i]);
        float clearHeight = 0.0f;
        for (const auto& opening : layout.shellOpenings) {
            if (std::abs(std::remainder(middle-opening.angle,fullTurn)) < opening.halfAngle)
                clearHeight = opening.clearHeight;
        }
        bottom.push_back(clearHeight);
    }
    const auto plinthOuter = radii-glm::vec2{.08f};
    const auto plinthInner = radii-glm::vec2{1.f};
    for (std::size_t i = 0; i < bottom.size(); ++i) {
        const float a = breaks[i], b = breaks[i+1];
        const float clearHeight = bottom[i];
        const std::array<glm::vec2,4> outline{ovalPoint(plinthOuter,a),ovalPoint(plinthInner,a),
                                             ovalPoint(plinthInner,b),ovalPoint(plinthOuter,b)};
        const auto at = [&](std::size_t corner,float y) {
            return glm::vec3{outline[corner].x,y,outline[corner].y};
        };
        constexpr float top = lowerWallHeight;
        addQuad(shell.plinth,at(0,top),at(1,top),at(2,top),at(3,top));
        addQuad(shell.plinth,at(3,clearHeight),at(2,clearHeight),at(1,clearHeight),at(0,clearHeight));
        addQuad(shell.plinth,at(1,clearHeight),at(2,clearHeight),at(2,top),at(1,top));
        addQuad(shell.plinth,at(3,clearHeight),at(0,clearHeight),at(0,top),at(3,top));
        // Adjacent wedges share an enclosed interface. At a portal retain
        // just the exposed portion of the jamb below the neighboring lintel.
        const float previous = bottom[(i+bottom.size()-1)%bottom.size()];
        const float next = bottom[(i+1)%bottom.size()];
        if (previous > clearHeight)
            addQuad(shell.plinth,at(0,clearHeight),at(1,clearHeight),at(1,previous),at(0,previous));
        if (next > clearHeight)
            addQuad(shell.plinth,at(2,clearHeight),at(3,clearHeight),at(3,next),at(2,next));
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
    buildCushions(shell,radii,layout.shellSpringHeight);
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
