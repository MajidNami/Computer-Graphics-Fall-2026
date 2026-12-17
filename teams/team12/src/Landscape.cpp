#include "Landscape.h"
#include "Plaza.h"

#include <algorithm>
#include <cmath>
#include <citylab/CityLab.h>
#include <glm/gtc/constants.hpp>

namespace team12 {
namespace {

constexpr glm::vec3 lawn{0.24f, 0.36f, 0.22f};
constexpr glm::vec3 foliage{0.17f, 0.31f, 0.19f};
constexpr glm::vec3 wood{0.37f, 0.22f, 0.13f};
constexpr glm::vec3 ivory{0.93f, 0.91f, 0.83f};

glm::vec3 truncate(glm::vec3 from, glm::vec3 toward) {
    return (from * 2.0f + toward) / 3.0f;
}

template<std::size_t N>
void addBallPanel(Mesh& mesh, std::array<glm::vec3, N> corners) {
    glm::vec3 center{};
    for (const auto corner : corners) {
        center += corner;
    }
    center /= static_cast<float>(N);
    if (glm::dot(glm::cross(corners[1] - corners[0], corners[2] - corners[0]), center) < 0.0f) {
        std::reverse(corners.begin(), corners.end());
    }
    for (std::size_t i = 1; i + 1 < N; ++i) {
        addTriangle(mesh, corners[0], corners[i], corners[i + 1]);
    }
}

}  // namespace

void buildFootball(Mesh& whitePanels, Mesh& blackPanels) {
    const float golden = (1.0f + std::sqrt(5.0f)) * 0.5f;
    const std::array<glm::vec3, 12> corners{{
        {0,-1,-golden}, {0,-1,golden}, {0,1,-golden}, {0,1,golden},
        {-1,-golden,0}, {-1,golden,0}, {1,-golden,0}, {1,golden,0},
        {-golden,0,-1}, {golden,0,-1}, {-golden,0,1}, {golden,0,1},
    }};
    const auto adjacent = [&](int a, int b) {
        const auto delta = corners[a] - corners[b];
        return std::abs(glm::dot(delta, delta) - 4.0f) < 0.001f;
    };
    for (int a = 0; a < 12; ++a) {
        std::array<glm::vec3, 5> pentagon{};
        std::size_t count = 0;
        for (int b = 0; b < 12; ++b) {
            if (adjacent(a, b)) pentagon[count++] = truncate(corners[a], corners[b]);
        }
        const auto axis = glm::normalize(corners[a]);
        const auto right = glm::normalize(pentagon[0] - axis * glm::dot(axis, pentagon[0]));
        const auto up = glm::cross(axis, right);
        const auto angle = [&](glm::vec3 v) { return std::atan2(glm::dot(v, up), glm::dot(v, right)); };
        std::sort(pentagon.begin(), pentagon.end(),
            [&](glm::vec3 lhs, glm::vec3 rhs) { return angle(lhs) < angle(rhs); });
        addBallPanel(blackPanels, pentagon);

        for (int b = a + 1; b < 12; ++b) {
            if (!adjacent(a, b)) continue;
            for (int c = b + 1; c < 12; ++c) {
                if (!adjacent(a, c) || !adjacent(b, c)) continue;
                const auto x = corners[a], y = corners[b], z = corners[c];
                addBallPanel(whitePanels, std::array<glm::vec3, 6>{
                    truncate(x, y), truncate(y, x), truncate(y, z),
                    truncate(z, y), truncate(z, x), truncate(x, z)});
            }
        }
    }
}

namespace {

void drawMonument(const StadiumLayout& layout, const StadiumGrounds& grounds) {
    const ScopedMatrix monument;
    glTranslatef(layout.monument.center.x, 0.02f, layout.monument.center.y);
    const float scale = layout.monument.size.x / 5.0f;
    glScalef(scale, 1.0f, scale);
    drawBox({0,0.16f,0}, {4.6f,0.32f,4.6f}, palette::concrete);
    drawBox({0,0.40f,0}, {3.9f,0.19f,3.9f}, palette::steel);
    drawBox({0,1.70f,0}, {1.85f,2.43f,1.85f}, palette::facadeRed);
    drawBox({0,2.98f,0}, {2.2f,0.18f,2.2f}, ivory);
    drawBox({0,1.30f,0.94f}, {1.55f,0.50f,0.08f}, palette::steel);
    const ScopedMatrix ball;
    glTranslatef(0.0f, 4.19f, 0.0f);
    glRotatef(18.0f, 0.0f, 0.0f, 1.0f);
    glScalef(0.75f, 0.75f, 0.75f);
    drawMesh(grounds.whiteBallPanels, ivory);
    drawMesh(grounds.blackBallPanels, {0.08f, 0.09f, 0.10f});
}

void drawTree(const LandscapeTree& tree) {
    const ScopedMatrix frame;
    glTranslatef(tree.position.x,.10f,tree.position.y);
    glRotatef(tree.yaw,0,1,0);

    const float trunkRadius = tree.trunkDiameter * .5f;
    const float trunkTop = tree.crownBase + .23f;
    const float crownRadius = tree.crownWidth * .5f;
    const float crownHeight = tree.height - tree.crownBase;
    const glm::vec3 leader{.08f*crownRadius,tree.height,-.15f*crownRadius};

    // The tapered trunk continues into the crown. The irregular shoulders
    // and narrower lower ring give the foliage a branching, upright profile.
    Mesh trunk, shaded, sunny;
    std::array<glm::vec3,3> crownBase;
    for (int i = 0; i < 3; ++i) {
        const float angle = glm::two_pi<float>()*i/3.0f;
        const auto a = ovalPoint({1,1},angle);
        const auto b = ovalPoint({1,1},angle+glm::two_pi<float>()/3.0f);
        addQuad(trunk,{a.x*trunkRadius,0,a.y*trunkRadius},
                {a.x*trunkRadius*.64f,trunkTop,a.y*trunkRadius*.64f},
                {b.x*trunkRadius*.64f,trunkTop,b.y*trunkRadius*.64f},
                {b.x*trunkRadius,0,b.y*trunkRadius});
        const auto base = ovalPoint({.47f*crownRadius,.41f*crownRadius},angle+glm::pi<float>()/6.0f);
        crownBase[i] = {base.x,tree.crownBase+((i == 1) ? .13f : 0),base.y};
    }
    constexpr std::array<float,6> widths{.96f,.86f,1.0f,.89f,.92f,.85f};
    constexpr std::array<float,6> levels{.44f,.53f,.46f,.58f,.48f,.52f};
    std::array<glm::vec3,6> shoulder;
    for (std::size_t i = 0; i < shoulder.size(); ++i) {
        const auto p = ovalPoint({crownRadius,crownRadius*.87f},glm::two_pi<float>()*i/shoulder.size());
        shoulder[i] = {p.x*widths[i],tree.crownBase+crownHeight*levels[i],p.y*widths[i]};
    }
    for (std::size_t i = 0; i < shoulder.size(); ++i) {
        const std::size_t next = (i+1)%shoulder.size();
        auto& sides = i < 3 ? shaded : sunny;
        addTriangle(sides,crownBase[i/2],shoulder[i],shoulder[next]);
        if (i/2 != next/2) addTriangle(sides,crownBase[i/2],shoulder[next],crownBase[next/2]);
        addTriangle(sides,shoulder[i],leader,shoulder[next]);
    }
    addTriangle(shaded,crownBase[0],crownBase[1],crownBase[2]);
    drawMesh(trunk,wood);
    drawMesh(shaded,foliage);
    drawMesh(sunny,{.24f,.40f,.25f});
}

void drawLamp() {
    drawBox({0,0.11f,0}, {0.42f,0.22f,0.42f}, palette::steel);
    drawBox({0,1.49f,0}, {0.13f,2.65f,0.13f}, palette::steel);
    drawBox({0,2.86f,0.22f}, {0.26f,0.14f,0.58f}, palette::steel);
    drawBox({0,2.76f,0.36f}, {0.20f,0.07f,0.26f}, ivory);
}

void drawBollard() {
    drawBox({0,0.07f,0}, {0.30f,0.14f,0.30f}, palette::steel);
    drawBox({0,0.43f,0}, {0.17f,0.70f,0.17f}, palette::concrete);
    drawBox({0,0.77f,0}, {0.19f,0.09f,0.19f}, palette::facadeRed);
}

void drawObjects(const std::vector<LandscapeObject>& objects, void (*draw)()) {
    for (const auto& object : objects) {
        const ScopedMatrix matrix;
        glTranslatef(object.position.x, object.ground, object.position.y);
        glRotatef(object.yaw, 0.0f, 1.0f, 0.0f);
        glScalef(object.scale, object.scale, object.scale);
        draw();
    }
}

}  // namespace

StadiumGrounds makeGrounds(const StadiumLayout& layout, citylab::Context& ctx) {
    StadiumGrounds grounds;
    const float scale = layout.outerSize.x / 112.0f;
    const auto apron = layout.paths[1];
    grounds.plazaApron = {{apron.center.x, apron.center.y + 0.85f * apron.size.y},
                          {apron.size.x * 0.82f, apron.size.y * 0.68f}};
    const auto garden = [&](glm::vec2 center, glm::vec2 size) {
        grounds.gardens.push_back({center * scale, size * scale});
    };
    garden({-18,-46.5f}, {117,4});
    garden({-77,0}, {4,89});
    garden({76,0}, {5,91});
    garden({-50,39}, {51,15});
    garden({28,44}, {17,9});
    garden({34,-35}, {12,12});
    garden({-64,-36}, {11,6});
    garden({-68,28}, {9,5});
    // The eastern lawn stops short of the parking drive's west curb.
    garden({59.8f,4}, {14.4f,17});

    struct TreeSize { float height, width, base, trunk; };
    constexpr TreeSize decorative[]{
        {3.8f,1.75f,1.54f,.19f}, {4.25f,1.95f,1.77f,.22f}, {4.6f,2.18f,1.86f,.24f},
    };
    constexpr TreeSize perimeter[]{
        {5.4f,2.25f,2.23f,.27f}, {6.1f,2.63f,2.48f,.32f}, {5.75f,2.46f,2.34f,.29f},
    };
    const auto plant = [&](glm::vec2 center, const TreeSize (&sizes)[3]) {
        const auto index = grounds.trees.size();
        const auto& size = sizes[index%3];
        grounds.trees.push_back({center*scale,size.height*scale,size.width*scale,
                                  size.base*scale,size.trunk*scale,static_cast<float>((index*53)%360)});
    };
    for (const float x : {-71.0f,-51.0f,-31.0f,-11.0f,9.0f,29.0f}) {
        plant({x,-46.3f},perimeter);
    }
    for (const float z : {-33.0f,-17.0f,-1.0f,15.0f,30.0f}) {
        plant({-77.0f,z},perimeter);
        plant({76.0f,z},perimeter);
    }
    for (const glm::vec2 position : {glm::vec2{-66,40}, {-54,40}, {-43,40}, {-33,42},
                                    {34,44}, {36,-35.7f}, {-65,-36}, {-68,28}, {55,2}, {64.8f,6}}) {
        plant(position,decorative);
    }
    for (const float x : {-24.0f,-12.0f,18.0f,23.0f,35.0f,48.0f,60.0f}) {
        grounds.lamps.push_back({glm::vec2{x,38.8f} * scale, 180.0f, (x < 0 ? 1.0f : 0.88f) * scale});
    }
    for (const float z : {-18.0f,-3.0f,13.0f,27.0f}) {
        grounds.lamps.push_back({glm::vec2{45.8f,z} * scale, -90.0f, 0.92f * scale});
    }
    for (const float x : {-28.0f,21.0f,31.0f,51.0f}) {
        grounds.benches.push_back({glm::vec2{x,39.9f} * scale, x < 0 ? 150.0f : 180.0f, scale});
    }
    const glm::vec2 benchPosition{-16.05f*scale,40.2f*scale};
    const float promenadeEdge = apron.center.y + apron.size.y*.5f;
    const float bayEnd = benchPosition.y + 1.20f*scale;
    grounds.entranceBenchBay = {{benchPosition.x,(promenadeEdge+bayEnd)*.5f},
                                 {2.7f*scale,bayEnd-promenadeEdge}};
    constexpr float benchPavingHeight = .121f;
    grounds.benches.push_back({benchPosition,180.0f,scale,benchPavingHeight});
    ctx.addCollider({benchPosition.x-.90f*scale,benchPavingHeight,benchPosition.y-.27f*scale},
                    {benchPosition.x+.90f*scale,benchPavingHeight+.98f*scale,benchPosition.y+.27f*scale});
    for (const float x : {-17.0f, -14.0f, -11.0f, 19.0f, 22.0f, 25.0f, 31.0f}) {
        grounds.bollards.push_back({glm::vec2{x,42.2f} * scale, x < 0.0f ? 0.0f : 20.0f,
                                    (x < 0.0f ? 0.92f : 1.0f) * scale});
    }
    const auto monument = layout.monument.center;
    const auto half = layout.monument.size * 0.46f;
    ctx.addCollider({monument.x - half.x, 0.0f, monument.y - half.y},
                    {monument.x + half.x, 3.0f, monument.y + half.y});
    buildFootball(grounds.whiteBallPanels, grounds.blackBallPanels);
    return grounds;
}

void drawLandscape(const StadiumLayout& layout, const StadiumGrounds& grounds) {
    drawPad({{0.0f,0.0f}, {layout.plot.width, layout.plot.depth}}, 0.010f, palette::ground);
    for (const auto& garden : grounds.gardens) {
        drawPaving({garden.center,garden.size+glm::vec2{.34f}}, .092f, plazaPalette::metal);
        drawPaving(garden, .10f, lawn);
    }
    for (std::size_t i = 0; i < layout.paths.size(); ++i) {
        drawPaving(layout.paths[i], .12f + .0006f * static_cast<float>(i),
                   i == 5 ? glm::vec3{.53f,.55f,.58f} : glm::vec3{.68f,.70f,.71f});
    }
    drawPad(layout.playerRoute, 0.12f, palette::concrete);
    drawPad(grounds.plazaApron, 0.09f, {0.53f,0.51f,0.48f});
    drawPaving(grounds.entranceBenchBay, .121f, {.68f,.70f,.71f});
    for (const auto& tree : grounds.trees) drawTree(tree);
    drawObjects(grounds.lamps, drawLamp);
    drawObjects(grounds.benches, drawPlazaBench);
    drawObjects(grounds.bollards, drawBollard);
    const float scale = layout.outerSize.x/112.0f;
    const auto bikeCourt = layout.fanShop.center + glm::vec2{-4.8f,10.8f}*scale;
    drawPaving({bikeCourt,glm::vec2{6.5f,1.9f}*scale},.12f,palette::paving);
    for (float x : {-2.25f,-.75f,.75f,2.25f}) {
        const ScopedMatrix hoop;
        glTranslatef(bikeCourt.x+x*scale,.12f,bikeCourt.y);
        for (float z : {-.31f,.31f}) drawBox({0,.31f,z},{.06f,.62f,.06f},plazaPalette::metal);
        drawBox({0,.62f,0},{.065f,.07f,.67f},plazaPalette::metal);
    }
    drawMonument(layout, grounds);
}

}  // namespace team12
