#pragma once

#include "CampusGeometry.h"
#include "Flight.h"

#include <array>
#include <vector>

namespace team01::night {

using mesh::Color;

struct Material {
    Color ambient, diffuse, specular, emission;
    float shininess;
};

inline constexpr Material stone{{.31f,.30f,.27f}, {.77f,.73f,.64f}, {0,0,0}, {0,0,0}, 0};
inline constexpr Material walnut{{.15f,.085f,.046f}, {.29f,.17f,.09f}, {.34f,.28f,.22f}, {0,0,0}, 12};
inline constexpr Material bronzeMetal{{.20f,.135f,.075f}, {.61f,.39f,.20f}, {.96f,.86f,.80f}, {0,0,0}, 76};
inline constexpr Material enamel{{.08f,.16f,.20f}, {.19f,.44f,.56f}, {.30f,.39f,.45f}, {0,0,0}, 10};
inline constexpr Material luminous{{.15f,.19f,.20f}, {.32f,.46f,.49f}, {0,0,0}, {.20f,.79f,.91f}, 0};

enum class Pattern : unsigned { Paving, Bronze, Canopy, Walnut, Gate, Count };
struct Textures {
    std::array<GLuint, static_cast<unsigned>(Pattern::Count)> ids{};
    GLuint operator[](Pattern texture) const { return ids[static_cast<unsigned>(texture)]; }
};

struct Diagnostics {
    bool normals = false;
    bool flat = false;
    bool noMip = false;
    bool noAmbient = false;
    bool markers = false;
    unsigned spot = 0;
    void key(int key);
};

struct Light {
    glm::vec3 position;
    Color ambient, diffuse, specular;
    float linear, quadratic;
};

inline constexpr float receiverY = .058f;
inline constexpr float pavingTile = 2.f;
inline constexpr float canopyHalfWidth = 3.10f;
inline constexpr float canopyHalfDepth = 3.25f;
inline constexpr int patchGrid = 10;
inline constexpr float lanternHalfSquare = .35f;
inline constexpr float lanternHeight = 2.16f;
inline constexpr float gardenLightHeight = 7.10f;
inline constexpr int profileCount = 8;
inline constexpr int revolutionSlices = 18;
inline constexpr int revolutionSubdivisions = 1;

void setMaterial(const Material& material, float emission = 1.f);
void setLegacyFinish(Color specular, float shininess);
Textures loadTextures(citylab::Context& ctx);
float nightLevel(float daylight);
glm::vec3 carrierPosition(const Flight& flight);
glm::vec3 carrierDirection(const Flight& flight);
glm::vec3 carrierLamp(const Flight& flight);
glm::vec3 canopyOrigin(const PlotLayout& p);
glm::vec3 lanternOrigin(const PlotLayout& p);
Light gardenLight(const PlotLayout& p);
void setLights(const PlotLayout& layout, const citylab::Frame& frame,
               const Flight& flight, const Diagnostics& demo);
void texturedWalk(GLuint texture, float left, float right, float back, float front,
                  float maxCell = 2.5f);
void drawApproach(const PlotLayout& layout, const Textures& textures, bool flat);
void addApproachColliders(citylab::Context& ctx, const PlotLayout& layout);
void addWayfindingColliders(citylab::Context& ctx, const PlotLayout& layout);
void drawWayfinding(const PlotLayout& layout, float dusk, GLuint gateTexture);
void drawCarrierLamp(const Flight& flight, float dusk);
void drawCanopyLighting(const PlotLayout& layout, float dusk);
void drawGlass(const PlotLayout& layout, float dusk);
void drawSurfaceGuides(const PlotLayout& layout, const Diagnostics& demo);
class Shadows {
public:
    explicit Shadows(const PlotLayout& layout);
    void draw(const PlotLayout& layout, const citylab::Frame& frame,
              const Flight& flight, bool marker) const;

private:
    std::vector<glm::vec3> observatory_, planetarium_, canopy_, lantern_;
};

}  // namespace team01::night
