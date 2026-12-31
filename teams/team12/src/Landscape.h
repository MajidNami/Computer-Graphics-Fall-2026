#pragma once

#include "Geometry.h"

namespace team12 {

struct LandscapeObject {
    glm::vec2 position;
    float yaw;
    float scale;
    float ground = 0.015f;
};

struct LandscapeTree {
    glm::vec2 position;
    float height;
    float crownWidth;
    float crownBase;
    float trunkDiameter;
    float yaw;
    float ground = .10f;
};

struct PlantingMeshes {
    Mesh walk, edging, mulch, meadow, hedge, shrubs, sedges, red, white;
};

struct StadiumGrounds {
    Footprint plazaApron;
    Footprint entranceBenchBay;
    PlantingMeshes planting;
    std::vector<std::array<glm::vec2,4>> gardens, walkway;
    std::vector<LandscapeObject> pathLights, bins;
    std::vector<LandscapeTree> trees;
    std::vector<LandscapeObject> lamps;
    std::vector<LandscapeObject> benches;
    std::vector<LandscapeObject> bollards;
    Mesh whiteBallPanels;
    Mesh blackBallPanels;
};

StadiumGrounds makeGrounds(const StadiumLayout& layout, citylab::Context& ctx);
void drawLandscapeGround(const StadiumLayout& layout, const StadiumGrounds& grounds, GLuint pavingTexture, GLuint lawnTexture, GLuint concrete);
void drawLandscape(const StadiumLayout& layout, const StadiumGrounds& grounds, GLuint wood, GLuint stone);
void drawLampPool(glm::vec3 center, float radius, float night);
void drawLandscapeLights(const StadiumLayout& layout, const StadiumGrounds& grounds, float night);
void buildFootball(Mesh& whitePanels, Mesh& blackPanels);

}  // namespace team12
