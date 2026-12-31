#pragma once

#include <vector>

#include "StadiumLayout.h"
#include <citylab/OpenGL.h>

namespace team12 {

inline constexpr float previewMarkingHeight = 0.23f;

class ScopedMatrix {
public:
    ScopedMatrix();
    ~ScopedMatrix();
    ScopedMatrix(const ScopedMatrix&) = delete;
    ScopedMatrix& operator=(const ScopedMatrix&) = delete;
};

bool showingNormals();
void setShowingNormals(bool enabled);

class DisplayList {
public:
    DisplayList() = default;
    ~DisplayList();
    DisplayList(const DisplayList&) = delete;
    DisplayList& operator=(const DisplayList&) = delete;

    template <class Draw>
    void compile(const Draw& draw) {
        id_ = glGenLists(1);
        if (id_ == 0) return;
        glNewList(id_, GL_COMPILE);
        draw();
        glEndList();
    }

    template <class Draw>
    void draw(const Draw& fallback) const {
        if (id_ != 0 && !showingNormals()) glCallList(id_);
        else fallback();
    }

private:
    GLuint id_ = 0;
};

struct SurfaceVertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 uv{};
};

struct Triangle {
    std::array<SurfaceVertex, 3> vertices;
};

using Mesh = std::vector<Triangle>;
using QuadMesh = std::vector<std::array<SurfaceVertex,4>>;

enum class StripTopology { Triangles, Quads };

struct StripMesh {
    StripMesh() = default;
    explicit StripMesh(StripTopology type) : topology(type) {}
    StripTopology topology = StripTopology::Triangles;
    std::vector<SurfaceVertex> vertices;
    std::vector<std::size_t> ends;

    void endStrip();
    std::size_t triangleVertices() const { return 3*(vertices.size()-2*ends.size()); }
};

glm::vec2 ovalPoint(const glm::vec2& radii, float angle);
void addTriangle(Mesh& mesh, glm::vec3 a, glm::vec3 b, glm::vec3 c);
void addSmoothTriangle(Mesh& mesh, SurfaceVertex a, SurfaceVertex b, SurfaceVertex c);
void drawNormal(glm::vec3 point, glm::vec3 normal);
void drawFaceNormal(glm::vec3 point, glm::vec3 normal);
void addQuad(Mesh& mesh, glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d);
void addQuad(QuadMesh& mesh, glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d);
void addWedge(Mesh& mesh, const std::array<glm::vec2, 4>& outline, float bottom, float top);
void addGrid(StripMesh& mesh, glm::vec3 start, glm::vec3 u, glm::vec3 v, float maxSpacing,
             glm::vec2 uvOrigin = {}, glm::vec2 uvSpan = {1, 1});
void drawMesh(const Mesh& mesh, const glm::vec3& color);
void drawMesh(const StripMesh& mesh, const glm::vec3& color);
void drawMesh(const QuadMesh& mesh, const glm::vec3& color);
void drawBox(glm::vec3 center, glm::vec3 size, glm::vec3 color);
void drawSteelLines(const std::vector<glm::vec3>& ends, glm::vec3 color);
void drawUnderbodyShade(float y, glm::vec2 size);
void drawPad(const Footprint& footprint, float height, const glm::vec3& color, float yawDegrees = 0.0f);

}  // namespace team12
