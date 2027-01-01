#include "PhaseThree.h"
#include "ObservatoryVisit.h"

#include <cstdint>
#include <vector>

namespace team01::night {
namespace {

using mesh::box;
using mesh::tint;

constexpr int textureSize = 128;
constexpr float bollardWidth = .24f;
constexpr float bollardHeight = 1.08f;
constexpr float signWidth = 2.50f;
constexpr float signHeight = .65f;
constexpr float signDepth = .115f;
constexpr float signCenterY = 1.46f;
constexpr float signPostWidth = .19f;
constexpr float signPostDepth = .22f;
constexpr float signPostBase = .015f;
constexpr float signPostTop = 1.365f;

float frontWalkHalfWidth(const PlotLayout& p) { return .24f * p.gateWidth; }

glm::vec2 signPosition(const PlotLayout& p) {
    return {frontWalkHalfWidth(p) + 1.93f, p.halfDepth - 2.45f};
}

glm::vec2 bollardPosition(const PlotLayout& p, float side) {
    return {side * (frontWalkHalfWidth(p) + .95f), p.halfDepth - 1.3f};
}


unsigned hash(unsigned x, unsigned y) {
    std::uint32_t h = (x + 271u) * 0x9E3779B1u ^ (y + 599u) * 0x85EBCA77u;
    h ^= h >> 16;
    h *= 0x7FEB352Du;
    return h ^ (h >> 15);
}

float fractional(float x) { return x - std::floor(x); }

Color texel(Pattern pattern, unsigned x, unsigned y) {
    const float noise = static_cast<float>(hash(x, y) & 255) / 255.f - .5f;
    const float u = (x + .5f) / textureSize, v = (y + .5f) / textureSize;
    const float turn = 2.f * mesh::pi;
    switch (pattern) {
    case Pattern::Paving: {
        const unsigned course = y / 32u;
        const unsigned staggered = (x + (course % 2u) * 32u) % textureSize;
        const unsigned joint = std::min(staggered % 64u, y % 32u);
        if (joint == 0) return {.50f,.53f,.56f};
        const float slab = static_cast<float>(hash(staggered / 64u, course) % 20u) / 100.f;
        const float tone = .77f + slab + .075f * noise;
        return {tone, tone * .98f, tone * .93f};
    }
    case Pattern::Bronze: {
        const float brush = static_cast<float>(hash(0, y) % 100u) * .0016f;
        const float patina = .09f * std::sin(turn * (3.f * u + 2.f * v));
        const float bead = fractional(v * 7.f) > .91f ? .12f : 0.f;
        const float gold = .77f + brush + patina + bead + .04f * noise;
        return {gold, .86f * gold, .69f * gold};
    }
    case Pattern::Canopy: {
        const float dx = fractional(u * 18.f) - .5f, dy = fractional(v * 8.f) - .5f;
        const bool inlay = dx * dx + dy * dy < .032f;
        const float rib = .10f * std::cos(turn * v * 8.f);
        return inlay ? Color{.54f,.66f,.66f} : Color{.90f + rib, .83f + rib, .72f + rib};
    }
    case Pattern::Walnut: {
        const float waviness = std::sin(turn * (2.f * u + .08f * std::sin(5.f * turn * v)));
        const float grain = .77f + .11f * std::sin(turn * v * 29.f + 1.8f * waviness)
                            + .065f * std::sin(turn * v * 7.f - 2.f * waviness) + .09f * noise;
        return {grain, grain * .86f, grain * .71f};
    }
    case Pattern::Gate:
    case Pattern::Count: break;
    }
    return {1,1,1};
}

void applyLight(GLenum slot, const Light& light, float power, bool ambient) {
    const GLfloat position[] = {light.position.x, light.position.y, light.position.z, 1};
    const auto setColor = [&](GLenum property, Color value, float gain) {
        const GLfloat rgba[] = {value.r * gain, value.g * gain, value.b * gain, 1};
        glLightfv(slot, property, rgba);
    };
    glLightfv(slot, GL_POSITION, position);
    setColor(GL_AMBIENT, light.ambient, ambient ? power : 0);
    setColor(GL_DIFFUSE, light.diffuse, power);
    setColor(GL_SPECULAR, light.specular, power);
    glLightf(slot, GL_CONSTANT_ATTENUATION, 1);
    glLightf(slot, GL_LINEAR_ATTENUATION, light.linear);
    glLightf(slot, GL_QUADRATIC_ATTENUATION, light.quadratic);
    glLightf(slot, GL_SPOT_CUTOFF, 180);
    glEnable(slot);
}

void strip(float x, float z, float width, float depth, Color color, float dusk) {
    glColor3f(color.r, color.g, color.b);
    const GLfloat emission[] = {color.r * dusk, color.g * dusk, color.b * dusk, 1};
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emission);
    glNormal3f(0, 1, 0);
    glBegin(GL_QUADS);
    glVertex3f(x-width*.5f, .046f, z+depth*.5f);
    glVertex3f(x+width*.5f, .046f, z+depth*.5f);
    glVertex3f(x+width*.5f, .046f, z-depth*.5f);
    glVertex3f(x-width*.5f, .046f, z-depth*.5f);
    glEnd();
}

void lantern(const glm::vec3& place, Color color, float dusk) {
    glPushMatrix();
    glTranslatef(place.x, place.y, place.z);
    const Material lamp{luminous.ambient, luminous.diffuse, luminous.specular, color, 0};
    setMaterial(lamp, dusk);
    box(0, .30f, 0, .23f, .055f, .22f);
    box(0, 1.87f, 0, .49f, .31f, .48f);
    setMaterial(bronzeMetal);
    box(0, 2.04f, 0, .53f, .055f, .52f);
    glPopMatrix();
}

}  // namespace

void Diagnostics::key(int key) {
    if (key == 'n') normals = !normals;
    if (key == 'j') flat = !flat;
    if (key == 'u') noMip = !noMip;
    if (key == 'i') noAmbient = !noAmbient;
    if (key == 'k') markers = !markers;
    if (key == 'p') spot = (spot + 1) % 4;
}

void setMaterial(const Material& material, float emission) {
    glDisable(GL_COLOR_MATERIAL);
    const auto color = [](GLenum channel, Color value, float gain = 1.f) {
        const GLfloat rgba[] = {value.r * gain, value.g * gain, value.b * gain, 1};
        glMaterialfv(GL_FRONT_AND_BACK, channel, rgba);
    };
    color(GL_AMBIENT, material.ambient);
    color(GL_DIFFUSE, material.diffuse);
    color(GL_SPECULAR, material.specular);
    color(GL_EMISSION, material.emission, emission);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, material.shininess);
    tint({1,1,1});
}

void setLegacyFinish(Color specular, float shininess) {
    const GLfloat value[] = {specular.r, specular.g, specular.b, 1};
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, value);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);
}

Textures loadTextures(citylab::Context& ctx) {
    constexpr std::array<const char*, 4> names{
        "Phase 3 / limestone courses", "Phase 3 / brushed bronze",
        "Phase 3 / copper inlay", "Phase 3 / quarter-sawn walnut"};
    Textures result;
    std::vector<unsigned char> data(textureSize * textureSize * 4);
    for (unsigned p = 0; p < names.size(); ++p) {
        for (unsigned y = 0; y < textureSize; ++y) {
            for (unsigned x = 0; x < textureSize; ++x) {
                const auto rgb = texel(static_cast<Pattern>(p), x, y);
                const auto byte = [](float c) {
                    return static_cast<unsigned char>(std::lround(255 * std::clamp(c, 0.f, 1.f)));
                };
                const auto index = 4 * (y * textureSize + x);
                data[index] = byte(rgb.r);
                data[index+1] = byte(rgb.g);
                data[index+2] = byte(rgb.b);
                data[index+3] = 255;
            }
        }
        result.ids[p] = ctx.createTexture(textureSize, textureSize, data.data(), {p != 2, true, false});
        if (!result.ids[p]) ctx.log(std::string("Texture creation failed: ") + names[p]);
    }
    result.ids[static_cast<unsigned>(Pattern::Gate)] =
        ctx.loadTexture("assets/observatory/gate-en.png",{false,true,false});
    return result;
}

float nightLevel(float daylight) {
    const float x = std::clamp((.55f - daylight) / .40f, 0.f, 1.f);
    return x * x * (3.f - 2.f * x);
}

glm::vec3 carrierPosition(const Flight& flight) {
    const float u = std::min(flight.parameter(), 5.99999f);
    return flight.curves[static_cast<int>(u)].point(u - std::floor(u));
}

glm::vec3 carrierDirection(const Flight& flight) {
    const float u = std::min(flight.parameter(), 5.99999f);
    return glm::normalize(flight.curves[static_cast<int>(u)].tangent(u - std::floor(u)));
}

glm::vec3 carrierLamp(const Flight& flight) {
    return carrierPosition(flight) + carrierDirection(flight) * .90f + glm::vec3(0,.52f,0);
}

glm::vec3 canopyOrigin(const PlotLayout& p) {
    return {p.planetariumX, 0, p.planetariumZ + 21.60f};
}

glm::vec3 lanternOrigin(const PlotLayout& p) {
    return {-9.65f, .04f, p.halfDepth - 11.6f};
}

Light gardenLight(const PlotLayout& p) {
    return {{-12.4f, gardenLightHeight, p.halfDepth - 9.5f},
            {.11f,.058f,.024f},{1.0f,.65f,.30f},{1.0f,.83f,.52f},.036f,.012f};
}

void setLights(const PlotLayout& p, const citylab::Frame& frame,
               const Flight& flight, const Diagnostics& demo) {
    const float dusk = nightLevel(frame.daylight);
    if (dusk <= 0.f) return;
    applyLight(GL_LIGHT1, gardenLight(p), dusk, !demo.noAmbient);
    const Light facadeLight{{p.observatoryX + .5f, 8.6f, p.observatoryZ + observatory::receptionFront + 3.2f},
        {.105f,.080f,.044f},{.93f,.74f,.48f},{1.f,.9f,.72f},.018f,.0065f};
    applyLight(GL_LIGHT2, facadeLight, dusk, !demo.noAmbient);
    const auto canopy = canopyOrigin(p);
    const Light planetarium{{canopy.x, 3.70f, canopy.z + .7f},
        {.06f,.11f,.15f},{.35f,.78f,1.f},{.60f,.84f,1.f},.046f,.024f};
    applyLight(GL_LIGHT3, planetarium, dusk, !demo.noAmbient);
    const Light moving{carrierLamp(flight), {.042f,.08f,.082f},
        {.37f,.90f,.83f},{.64f,.96f,.91f},.032f,.012f};
    applyLight(GL_LIGHT4, moving, dusk, !demo.noAmbient);

    const float cutoff = demo.spot == 1 ? 64.f : 39.f;
    const float exponent = demo.spot == 3 ? 18.f : 3.5f;
    const glm::vec3 direction = glm::normalize(glm::vec3(demo.spot == 2 ? .82f : 0.f,-1.f,-.29f));
    glLightfv(GL_LIGHT3, GL_SPOT_DIRECTION, &direction.x);
    glLightf(GL_LIGHT3, GL_SPOT_CUTOFF, cutoff);
    glLightf(GL_LIGHT3, GL_SPOT_EXPONENT, exponent);
}

void texturedWalk(GLuint texture, float left, float right, float back, float front, float maxCell) {
    const int columns = static_cast<int>(std::ceil((right - left) / maxCell));
    const int rows = static_cast<int>(std::ceil((front - back) / maxCell));
    glBindTexture(GL_TEXTURE_2D, texture);
    if (texture) glEnable(GL_TEXTURE_2D);
    glNormal3f(0, 1, 0);
    for (int row = 0; row < rows; ++row) {
        const float low = glm::mix(back, front, static_cast<float>(row) / rows);
        const float high = glm::mix(back, front, static_cast<float>(row + 1) / rows);
        glBegin(GL_QUAD_STRIP);
        for (int column = 0; column <= columns; ++column) {
            const float x = glm::mix(left, right, static_cast<float>(column) / columns);
            glTexCoord2f(x / pavingTile, low / pavingTile);
            glVertex3f(x, .04f, low);
            glTexCoord2f(x / pavingTile, high / pavingTile);
            glVertex3f(x, .04f, high);
        }
        glEnd();
    }
    glDisable(GL_TEXTURE_2D);
}

void addWayfindingColliders(citylab::Context& ctx, const PlotLayout& p) {
    for (float side : {-1.f,1.f}) {
        const auto pos = bollardPosition(p,side);
        mesh::collider(ctx,pos.x,pos.y,bollardWidth,bollardWidth,bollardHeight);
    }
    const auto sign = signPosition(p);
    mesh::collider(ctx,sign.x,sign.y,signPostWidth,signPostDepth,signPostTop,signPostBase);
    mesh::collider(ctx,sign.x,sign.y,signWidth,signDepth,
                   signCenterY + signHeight*.5f,signCenterY - signHeight*.5f);
}

void drawWayfinding(const PlotLayout& p, float dusk, GLuint gateTexture) {
    glPushAttrib(GL_LIGHTING_BIT | GL_CURRENT_BIT | GL_ENABLE_BIT | GL_TEXTURE_BIT);
    constexpr Color warm{.82f,.42f,.17f};
    constexpr Color ice{.16f,.63f,.83f};
    constexpr Color soft{.22f,.33f,.39f};
    const float halfLane = frontWalkHalfWidth(p);
    for (float side : {-1.f, 1.f}) {
        for (float z = PlotLayout::junctionZ + 3.f; z < p.halfDepth - 1.f; z += 3.f)
            strip(side * (halfLane - .43f), z, .095f, 1.17f, soft, dusk * .84f);
        const float x = side < 0 ? p.observatoryX : p.planetariumX;
        const auto color = side < 0 ? warm : ice;
        for (float offset = .8f; offset < std::abs(x); offset += 2.2f)
            strip(side * offset, PlotLayout::junctionZ + .83f, .87f, .093f, color, dusk * .63f);
        for (float z = 2.f; z < PlotLayout::junctionZ - 2.f; z += 2.25f) {
            strip(x + side * 1.45f, z, .095f, .86f, color, dusk * .69f);
        }
    }

    setMaterial(bronzeMetal);
    for (float side : {-1.f,1.f}) {
        const auto pos = bollardPosition(p,side);
        box(pos.x,bollardHeight*.5f,pos.y,bollardWidth,bollardHeight,bollardWidth);
    }
    setMaterial(luminous, dusk);
    for (float side : {-1.f,1.f}) {
        const auto pos = bollardPosition(p,side);
        box(pos.x,.96f,pos.y+.124f,.13f,.19f,.014f);
    }
    lantern(lanternOrigin(p), {1.f,.59f,.24f}, dusk);
    auto mirrored = lanternOrigin(p);
    mirrored.x = -mirrored.x;
    lantern(mirrored, {.30f,.77f,.94f}, dusk);

    for (float side : {-1.f,1.f}) {
        const Material entry{luminous.ambient, luminous.diffuse, {0,0,0},
                             side < 0 ? Color{1,.53f,.18f} : Color{.24f,.75f,1.f}, 0};
        const float x = side < 0 ? p.observatoryX : p.planetariumX;
        const float z = side < 0 ? p.observatoryZ + observatory::receptionFront + .30f : p.planetariumZ + 16.20f;
        setMaterial(entry, dusk);
        const float frameHalf = side < 0.f ? 2.69f : 2.18f;
        for (float dx : {-frameHalf,frameHalf}) box(x+dx,1.79f,z,.095f,3.54f,.12f);
        box(x,3.56f,z,2.f*frameHalf+.06f,.09f,.12f);
    }

    if (gateTexture) {
        const auto pos = signPosition(p);
        const float postX = pos.x, postZ = pos.y;
        setMaterial(enamel);
        box(postX,(signPostTop+signPostBase)*.5f,postZ,signPostWidth,signPostTop-signPostBase,signPostDepth);
        box(postX,signCenterY,postZ,signWidth,signHeight,signDepth);
        const Material face{{.52f,.52f,.50f},{.70f,.71f,.64f},{0,0,0},{.35f,.42f,.43f},0};
        setMaterial(face,dusk);
        glBindTexture(GL_TEXTURE_2D,gateTexture);
        glEnable(GL_TEXTURE_2D);
        glNormal3f(0,0,1);
        glBegin(GL_QUADS);
        glTexCoord2f(0,0); glVertex3f(postX-1.19f,1.162f,postZ+.059f);
        glTexCoord2f(1,0); glVertex3f(postX+1.19f,1.162f,postZ+.059f);
        glTexCoord2f(1,1); glVertex3f(postX+1.19f,1.758f,postZ+.059f);
        glTexCoord2f(0,1); glVertex3f(postX-1.19f,1.758f,postZ+.059f);
        glEnd();
        glDisable(GL_TEXTURE_2D);
    }

    glPopAttrib();
}

void drawCarrierLamp(const Flight& flight, float dusk) {
    glPushAttrib(GL_LIGHTING_BIT | GL_CURRENT_BIT);
    // One jewel on the front of the phase-two rail carrier marks its light source.
    setMaterial(luminous, dusk);
    const auto lamp = carrierLamp(flight);
    box(lamp.x, lamp.y, lamp.z, .28f, .16f, .28f);
    glPopAttrib();
}

}  // namespace team01::night
