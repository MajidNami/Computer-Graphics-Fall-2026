#pragma once

#include <citylab/CityLab.h>

namespace team01 {

struct PlotLayout {
    explicit PlotLayout(const citylab::PlotInfo& plot)
        : halfWidth(plot.width * 0.5f),
          halfDepth(plot.depth * 0.5f),
          gateWidth(plot.gateWidth),
          observatoryX(-0.50f * halfWidth),
          observatoryZ(-0.36f * halfDepth),
          planetariumX(0.50f * halfWidth),
          planetariumZ(observatoryZ),
          pavilionZ(-halfDepth + 7.6f),
          sundialX(-0.370f * halfWidth),
          sundialZ(halfDepth - 24.7f),
          courtX(0.55f * halfWidth),
          courtZ(halfDepth - 14.2f) {}

    static constexpr float observatoryRadius = 18.0f;
    static constexpr float observatoryRoofY = 17.2f;
    static constexpr float entranceDepth = 1.9f;
    static constexpr float planetariumHalfWidth = 14.0f;
    static constexpr float planetariumHalfDepth = 16.0f;
    static constexpr float junctionZ = 19.0f;
    static constexpr float courtHalfWidth = 8.6f;
    static constexpr float courtHalfDepth = 6.35f;

    float halfWidth;
    float halfDepth;
    float gateWidth;
    float observatoryX;
    float observatoryZ;
    float planetariumX;
    float planetariumZ;
    float pavilionZ;
    float sundialX;
    float sundialZ;
    float courtX;
    float courtZ;
};

void drawSite(const PlotLayout& layout, GLuint pavingTexture, bool distant);
constexpr int orbitingPlanetMeshCount = 3;
GLuint cacheOrbitingPlanetMeshes();
void drawOrbitingPlanets(const PlotLayout& layout, double seconds, float dusk, GLuint meshes);
void drawCampusGrounds(const PlotLayout& layout, bool distant);
void addCampusColliders(citylab::Context& ctx, const PlotLayout& layout);
void addSiteColliders(citylab::Context& ctx, const PlotLayout& layout);
void drawObservatory();
void drawObservatoryNormals(float time, float shutter);
void addObservatoryColliders(citylab::Context& ctx, const PlotLayout& layout);
struct TransformDemo {
    bool showVertex = false;
    bool swappedOrder = false;
};

void drawPlanetarium();
void drawPlanetariumNormals();
void drawPavilionNormals(float localZ);
float planetariumAisleHeight(float localZ);
bool insidePlanetariumTheater(const glm::vec3& eye);
bool canSeePlanetariumInterior(const glm::vec3& eye);
void drawTheaterInterior();
void drawPlanetariumShade(const TransformDemo& demo);
void addPlanetariumColliders(citylab::Context& ctx, const PlotLayout& layout);

}  // namespace team01
