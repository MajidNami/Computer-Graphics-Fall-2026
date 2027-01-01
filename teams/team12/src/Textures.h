#pragma once

#include "Geometry.h"

#include <algorithm>
#include <string_view>

namespace team12 {

struct StadiumTextures {
    GLuint paving = 0;
    GLuint turf = 0;
    GLuint concrete = 0;
    GLuint roof = 0;
    GLuint stone = 0;
    GLuint cloth = 0;
    GLuint asphalt = 0;
    GLuint membrane = 0;
    GLuint cushions = 0;
    GLuint wood = 0;
    GLuint adverts = 0;
    GLuint lawn = 0;
};

StadiumTextures makeStadiumTextures(citylab::Context& ctx);
void drawTexturedMesh(const Mesh& mesh, glm::vec3 fallbackColor, GLuint texture, glm::vec3 tint = glm::vec3{1.0f});

void drawTexturedMesh(const StripMesh& mesh, glm::vec3 fallbackColor, GLuint texture, glm::vec3 tint = glm::vec3{1.f});
void drawTexturedMesh(const StripMesh& strips, const Mesh& triangles, glm::vec3 fallbackColor, GLuint texture);
void mapGroundUv(Mesh& mesh, float tileSize);
void drawTiledGround(Footprint area, float y, glm::vec3 color, GLuint texture,
                    float tileSize = 2.0f, float spacing = 200.0f);
void drawTexturedBox(glm::vec3 center, glm::vec3 size, glm::vec3 color, GLuint texture, float tileSize, glm::vec3 tint = glm::vec3{1.0f});
void drawAdvert(const Mesh& mesh, GLuint texture, glm::vec3 color, bool textured = true);
glm::vec2 facadePanelUv(glm::vec2 uv);
glm::vec4 advertRegion(std::string_view text);

template<class Point>
void addAdvertText(Mesh& mesh, const Point& point, std::string_view text,
                   float width, float height, float middle, float depth) {
    const auto uv = advertRegion(text);
    const int spans = std::max(1, static_cast<int>((text.size() + 1) / 2));
    const float bottom = middle - height * .5f, top = middle + height * .5f;
    for (int i = 0; i < spans; ++i) {
        const float s = float(i) / spans, t = float(i + 1) / spans;
        const float a = (s - .5f) * width, b = (t - .5f) * width;
        const auto lowA = point(a, bottom, depth), lowB = point(b, bottom, depth);
        const auto highA = point(a, top, depth), highB = point(b, top, depth);
        const auto n = glm::normalize(glm::cross(lowB - lowA, highA - lowA));
        const float u = glm::mix(uv.x, uv.z, s), v = glm::mix(uv.x, uv.z, t);
        addSmoothTriangle(mesh, {lowA,n,{u,uv.y}}, {lowB,n,{v,uv.y}}, {highB,n,{v,uv.w}});
        addSmoothTriangle(mesh, {lowA,n,{u,uv.y}}, {highB,n,{v,uv.w}}, {highA,n,{u,uv.w}});
    }
}

}  // namespace team12
