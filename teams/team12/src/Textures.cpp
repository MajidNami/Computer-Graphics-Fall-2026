#include "Textures.h"
#include "Roof.h"

#include <algorithm>
#include <cmath>
#include <glm/gtc/constants.hpp>

namespace team12 {
namespace {

constexpr int size = 256;
constexpr float tau = glm::two_pi<float>();

enum class Pattern { Paving, Turf, Concrete, Roof, Stone, Cloth, Asphalt, Membrane, Cushions, Wood, Lawn };

glm::vec3 pixel(Pattern pattern, int x, int y) {
    const float u = static_cast<float>(x) / size;
    const float v = static_cast<float>(y) / size;
    const unsigned grain = (static_cast<unsigned>(x) * 15731u) ^ (static_cast<unsigned>(y) * 789221u);
    const float noise = static_cast<float>((grain ^ (grain >> 9)) % 127u) / 126.0f - 0.5f;
    const float waves = std::sin(tau * (2 * u + 3 * v)) * std::sin(tau * (u - 4 * v));
    switch (pattern) {
        case Pattern::Paving: {
            const int row = y / 64;
            const int joint = (x + (row % 2) * 32) % 64;
            if (joint <= 1 || y % 64 <= 1) return glm::vec3{0.44f, 0.43f, 0.42f};
            return glm::vec3{0.70f, 0.69f, 0.66f} + (row % 3 - 1) * 0.019f + noise * 0.06f;
        }
        case Pattern::Turf:
            return glm::vec3{0.13f, 0.40f, 0.17f} +
                   glm::vec3{0.28f, 1.0f, 0.36f} * (0.023f * std::sin(tau * 2 * u) + 0.07f * noise);
        case Pattern::Concrete:
            if (x % 128 <= 1 || y <= 1) return glm::vec3{0.5f, 0.50f, 0.48f};
            return glm::vec3{0.72f, 0.71f, 0.68f} + (x < 128 ? 0.012f : -0.012f) +
                   0.024f * waves + 0.052f * noise;
        case Pattern::Roof: {
            const int rib = x % 32;
            const float seam = rib == 0 ? -0.19f : rib < 3 ? 0.16f : 0.0f;
            return glm::vec3{0.56f, 0.60f, 0.64f} + seam + 0.024f * noise;
        }
        case Pattern::Stone:
            return glm::vec3{0.66f, 0.61f, 0.55f} + 0.052f * waves + 0.081f * noise +
                   0.026f * std::sin(tau * (3 * v + 0.20f * std::sin(tau * u)));
        case Pattern::Asphalt:
            return glm::vec3{.247f,.254f,.270f} + noise * .072f + waves * .029f;
        case Pattern::Membrane: {
            const float seam = x < 3 || y < 3 ? -.076f : 0.0f;
            return glm::vec3{.91f,.925f,.94f} + seam + noise*.018f + waves*.012f;
        }
        case Pattern::Cushions: {
            const float edge = std::min({u, 1-u, v, 1-v});
            const float weld = edge < .025f ? .77f : 1.0f;
            return glm::vec3{weld * (.94f + .06f * std::sin(tau * .5f * u) * std::sin(tau * .5f * v))};
        }
        case Pattern::Wood: {
            const float seam = y % 64 < 3 ? -.13f : 0.0f;
            const float grainLine = std::sin(tau * (23*v + .24f*waves));
            return glm::vec3{.53f,.34f,.22f} + seam + grainLine*.024f + noise*.025f;
        }
        case Pattern::Lawn: {
            const float clover = std::pow(std::max(0.f,std::sin(tau*(8*u+3*v))*std::sin(tau*(7*v-2*u))),5.f);
            return glm::vec3{.27f,.36f,.21f} + waves*.025f + noise*.045f
                 + glm::vec3{-.026f,.042f,-.014f}*clover;
        }
        case Pattern::Cloth: {
            const float weave = ((x / 2 + y / 2) % 2 == 0 ? 0.028f : -0.028f);
            const float seam = (x % 64 < 2 || y < 3 || y >= size - 3) ? 0.08f : 0.0f;
            return glm::vec3{.90f + weave + noise * .075f + seam * .8f};
        }
    }
    return {};
}

GLuint makeTexture(citylab::Context& ctx, Pattern pattern, bool repeat = true) {
    std::vector<unsigned char> data(4 * size * size);
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const auto rgb = glm::clamp(pixel(pattern, x, y), 0.0f, 1.0f);
            const int offset = 4 * (y * size + x);
            for (int channel = 0; channel < 3; ++channel) {
                data[offset + channel] = static_cast<unsigned char>(rgb[channel] * 255.0f + 0.5f);
            }
            data[offset + 3] = 255;
        }
    }
    return ctx.createTexture(size, size, data.data(), {repeat, true, false});
}

constexpr int atlasWidth = 512;
constexpr int atlasHeight = 1024;
constexpr int rowHeight = 32;
constexpr int glyphScale = 4;
constexpr int panelSize = 512;
constexpr int panelInset = 16;
constexpr int panelAtlasY = atlasHeight-panelSize;
constexpr std::array<std::string_view, 13> messages{{
    "ALLIANZ", "ADIDAS", "AUDI", "TELEKOM", "FC BAYERN", "MIA SAN MIA", "TOR!", "GOAL!",
    "S@DKURVE M@NCHEN", "SEIT 1900", "ROT UND WEISS", "NUR DER FCB", "FCB",
}};

GLuint makeAdvertAtlas(citylab::Context& ctx) {
    std::vector<unsigned char> pixels(atlasWidth * atlasHeight * 4, 255);
    for (std::size_t i = 3; i < pixels.size(); i += 4) pixels[i] = 0;
    for (std::size_t k = 0; k < messages.size(); ++k) {
        const auto message = messages[k];
        for (std::size_t i = 0; i < message.size(); ++i) {
            const auto rows = stadiumGlyph(message[i]);
            for (int y = 0; y < 7; ++y) for (int x = 0; x < 5; ++x) {
                if (!(rows[y] & (16u >> x))) continue;
                for (int dy = 0; dy < glyphScale; ++dy) for (int dx = 0; dx < glyphScale; ++dx) {
                    const auto px = 2 + (6*i + x)*glyphScale + dx;
                    const auto py = k*rowHeight + 2 + (6-y)*glyphScale + dy;
                    pixels[(py*atlasWidth + px)*4 + 3] = 255;
                }
            }
        }
    }
    // Keep the original sign texels and give the facade its own half of the
    // existing atlas. Copying the tile edges into the gutter protects mipmaps.
    static_assert(messages.size()*rowHeight <= panelAtlasY);
    const float span = panelSize-2*panelInset-1.f;
    for (int y = 0; y < panelSize; ++y) {
        for (int x = 0; x < panelSize; ++x) {
            const auto uv = glm::clamp((glm::vec2{x,y}-float(panelInset))/span,0.f,1.f);
            const float edge = std::min({uv.x,uv.y,1.f-uv.x,1.f-uv.y});
            const float weld = glm::mix(.48f,1.f,glm::smoothstep(.002f,.018f,edge));
            const float bead = 1.f-glm::smoothstep(.001f,.006f,std::abs(edge-.020f));
            const auto fromCrown = (uv-glm::vec2{.49f,.55f})*2.f;
            const float crown = std::exp(-1.05f*glm::dot(fromCrown,fromCrown));
            // Seed the grain in tile space so the edge gutter repeats exactly.
            const auto texel = glm::uvec2(uv*span+.5f);
            const unsigned hash = (texel.x*15731u)^(texel.y*789221u);
            const float grain = float((hash^(hash>>9))%127u)/126.f-.5f;
            const float luminance = glm::clamp(weld*(.90f+.066f*crown+.022f*grain)
                                                + .036f*bead,0.f,1.f);
            const auto shade = static_cast<unsigned char>(255.f*luminance+.5f);
            const auto offset = 4*((panelAtlasY+y)*atlasWidth+x);
            pixels[offset] = pixels[offset+1] = pixels[offset+2] = shade;
            pixels[offset+3] = 255;
        }
    }
    return ctx.createTexture(atlasWidth, atlasHeight, pixels.data(), {false, true, false});
}

}  // namespace

glm::vec2 facadePanelUv(glm::vec2 uv) {
    constexpr float span = panelSize-2*panelInset-1.f;
    return (glm::vec2{panelInset+.5f,panelAtlasY+panelInset+.5f}+uv*span)
        / glm::vec2{atlasWidth,atlasHeight};
}

StadiumTextures makeStadiumTextures(citylab::Context& ctx) {
    return {makeTexture(ctx, Pattern::Paving), makeTexture(ctx, Pattern::Turf),
            makeTexture(ctx, Pattern::Concrete), makeTexture(ctx, Pattern::Roof),
            makeTexture(ctx, Pattern::Stone), makeTexture(ctx, Pattern::Cloth, false),
            makeTexture(ctx, Pattern::Asphalt), makeTexture(ctx, Pattern::Membrane),
            makeTexture(ctx, Pattern::Cushions), makeTexture(ctx, Pattern::Wood), makeAdvertAtlas(ctx),
            makeTexture(ctx, Pattern::Lawn)};
}

namespace {

template<class Draw>
void drawTextured(glm::vec3 fallbackColor, GLuint texture, glm::vec3 tint, const Draw& draw) {
    if (texture == 0 || showingNormals()) {
        draw(fallbackColor);
        return;
    }
    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT | GL_CURRENT_BIT);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    draw(tint);
    glPopAttrib();
}

}  // namespace

void drawTexturedMesh(const Mesh& mesh, glm::vec3 fallbackColor, GLuint texture, glm::vec3 tint) {
    drawTextured(fallbackColor,texture,tint,[&](glm::vec3 color) { drawMesh(mesh,color); });
}

void drawTexturedMesh(const StripMesh& mesh, glm::vec3 fallbackColor, GLuint texture, glm::vec3 tint) {
    drawTextured(fallbackColor,texture,tint,[&](glm::vec3 color) { drawMesh(mesh,color); });
}

void drawTexturedMesh(const StripMesh& strips, const Mesh& triangles, glm::vec3 fallbackColor, GLuint texture) {
    drawTextured(fallbackColor,texture,glm::vec3{1.f},[&](glm::vec3 color) {
        drawMesh(strips,color);
        drawMesh(triangles,color);
    });
}

void mapGroundUv(Mesh& mesh, float tileSize) {
    for (auto& face : mesh) for (auto& vertex : face.vertices) {
        vertex.uv = glm::vec2{vertex.position.x, -vertex.position.z} / tileSize;
    }
}

void drawTiledGround(Footprint area, float y, glm::vec3 color, GLuint texture, float tileSize, float spacing) {
    StripMesh mesh{StripTopology::Quads};
    const auto corner = area.center + glm::vec2{-area.size.x, area.size.y} * .5f;
    addGrid(mesh, {corner.x,y,corner.y}, {area.size.x,0,0}, {0,0,-area.size.y}, spacing,
            {corner.x/tileSize,-corner.y/tileSize}, area.size/tileSize);
    drawTexturedMesh(mesh, color, texture);
}

void drawTexturedBox(glm::vec3 center, glm::vec3 size, glm::vec3 color, GLuint texture, float tileSize, glm::vec3 tint) {
    if (!texture) {
        drawBox(center, size, color);
        return;
    }
    const auto lo = center - size*.5f, hi = center + size*.5f;
    Mesh mesh;
    const glm::vec3 x{size.x,0,0}, y{0,size.y,0}, z{0,0,size.z};
    const auto face = [&](glm::vec3 p, glm::vec3 u, glm::vec3 v) {
        if (glm::length(u) == 0.f || glm::length(v) == 0.f) return;
        const auto normal = glm::normalize(glm::cross(u,v));
        const float width = glm::length(u)/tileSize, height = glm::length(v)/tileSize;
        const SurfaceVertex a{p,normal,{}}, b{p+u,normal,{width,0}},
                            c{p+u+v,normal,{width,height}}, d{p+v,normal,{0,height}};
        addSmoothTriangle(mesh,a,b,c);
        addSmoothTriangle(mesh,a,c,d);
    };
    face(lo, z, y);
    face({hi.x,lo.y,hi.z}, -z, y);
    face({lo.x,lo.y,hi.z}, x, y);
    face({hi.x,lo.y,lo.z}, -x, y);
    face({lo.x,hi.y,hi.z}, x, -z);
    face(lo, x, z);
    drawTexturedMesh(mesh, color, texture, tint);
}

glm::vec4 advertRegion(std::string_view text) {
    const float row = static_cast<float>(std::find(messages.begin(), messages.end(), text) - messages.begin());
    return {2.0f/atlasWidth, (row * rowHeight + 2)/atlasHeight,
            (2 + (6 * text.size() - 1) * glyphScale)/float(atlasWidth),
            (row * rowHeight + 2 + 7*glyphScale)/atlasHeight};
}

void drawAdvert(const Mesh& mesh, GLuint texture, glm::vec3 color, bool textured) {
    if (mesh.empty() || showingNormals()) return;
    if (!textured) {
        drawMesh(mesh, color);
        return;
    }
    if (!texture) return;
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT);
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, .35f);
    drawTexturedMesh(mesh, color, texture, color);
    glPopAttrib();
}

}  // namespace team12
