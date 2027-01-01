#include "Geometry.h"

#include <cmath>
#include <citylab/CityLab.h>

namespace team12 {
namespace {
thread_local bool normalDisplay = false;
}

bool showingNormals() { return normalDisplay; }
void setShowingNormals(bool enabled) { normalDisplay = enabled; }

void drawNormal(glm::vec3 point, glm::vec3 normal) {
    constexpr float lineLength = 0.26f;
    const auto tip = point + normal * lineLength;
    glVertex3fv(&point.x);
    glVertex3fv(&tip.x);
}


void drawFaceNormal(glm::vec3 point, glm::vec3 normal) {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glColor3f(0.30f, 0.95f, 1.0f);
    glBegin(GL_LINES);
    drawNormal(point, normal);
    glEnd();
    glPopAttrib();
}

ScopedMatrix::ScopedMatrix() { glPushMatrix(); }
ScopedMatrix::~ScopedMatrix() { glPopMatrix(); }

DisplayList::~DisplayList() {
    // CityLab destroys zones before destroying the window and its GL context.
    if (id_ != 0) glDeleteLists(id_, 1);
}

glm::vec2 ovalPoint(const glm::vec2& radii, float angle) {
    return radii * glm::vec2{std::cos(angle), std::sin(angle)};
}

void addTriangle(Mesh& mesh, glm::vec3 a, glm::vec3 b, glm::vec3 c) {
    const auto cross = glm::cross(b - a, c - a);
    if (glm::dot(cross, cross) <= 1e-14f) return;
    const auto normal = glm::normalize(cross);
    addSmoothTriangle(mesh, {a, normal}, {b, normal}, {c, normal});
}

void addSmoothTriangle(Mesh& mesh, SurfaceVertex a, SurfaceVertex b, SurfaceVertex c) {
    mesh.push_back({{a, b, c}});
}

void addQuad(Mesh& mesh, glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d) {
    addTriangle(mesh, a, b, c);
    addTriangle(mesh, a, c, d);
}

void addWedge(Mesh& mesh, const std::array<glm::vec2, 4>& outline, float bottom, float top) {
    float signedArea = 0.0f;
    for (int i = 0; i < 4; ++i) {
        const auto a = outline[i], b = outline[(i + 1) % 4];
        signedArea += a.x * b.y - a.y * b.x;
    }

    std::array<glm::vec3, 4> low{}, high{};
    for (int i = 0; i < 4; ++i) {
        // Clockwise in (x,z) gives a +Y cap in the 3D frame.
        const auto p = outline[signedArea > 0.0f ? 3 - i : i];
        low[i] = {p.x, bottom, p.y};
        high[i] = {p.x, top, p.y};
    }
    addQuad(mesh, high[0], high[1], high[2], high[3]);
    addQuad(mesh, low[3], low[2], low[1], low[0]);
    for (int i = 0; i < 4; ++i) {
        const int next = (i + 1) % 4;
        addQuad(mesh, low[i], low[next], high[next], high[i]);
    }
}

void addGrid(Mesh& mesh, glm::vec3 start, glm::vec3 u, glm::vec3 v, float maxSpacing,
             glm::vec2 uvOrigin, glm::vec2 uvSpan) {
    const int columns = static_cast<int>(std::ceil(glm::length(u) / maxSpacing));
    const int rows = static_cast<int>(std::ceil(glm::length(v) / maxSpacing));
    if (columns == 0 || rows == 0) return;
    const auto normal = glm::normalize(glm::cross(u, v));
    const auto vertex = [&](int i, int j) -> SurfaceVertex {
        const glm::vec2 t{static_cast<float>(i) / columns, static_cast<float>(j) / rows};
        return {start + t.x * u + t.y * v, normal, uvOrigin + t * uvSpan};
    };
    for (int j = 0; j < rows; ++j) {
        for (int i = 0; i < columns; ++i) {
            const auto a = vertex(i, j);
            const auto c = vertex(i + 1, j + 1);
            addSmoothTriangle(mesh, a, vertex(i + 1, j), c);
            addSmoothTriangle(mesh, a, c, vertex(i, j + 1));
        }
    }
}

void drawMesh(const Mesh& mesh, const glm::vec3& color) {
    if (showingNormals()) {
        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
        glDisable(GL_LIGHTING);
        glDisable(GL_TEXTURE_2D);
        glColor3f(0.30f, 0.95f, 1.0f);
        glBegin(GL_LINES);
        for (const auto& face : mesh) {
            const auto& [a, b, c] = face.vertices;
            if (a.normal == b.normal && b.normal == c.normal) {
                drawNormal((a.position + b.position + c.position) / 3.0f, a.normal);
            } else {
                for (const auto& vertex : face.vertices) drawNormal(vertex.position, vertex.normal);
            }
        }
        glEnd();
        glPopAttrib();
        return;
    }

    glColor3fv(&color.x);
    glBegin(GL_TRIANGLES);
    for (const auto& face : mesh) {
        for (const auto& vertex : face.vertices) {
            glNormal3fv(&vertex.normal.x);
            glTexCoord2fv(&vertex.uv.x);
            glVertex3fv(&vertex.position.x);
        }
    }
    glEnd();
}

void drawBox(glm::vec3 center, glm::vec3 size, glm::vec3 color) {
    const ScopedMatrix matrix;
    glTranslatef(center.x, center.y, center.z);
    glColor3f(color.r, color.g, color.b);
    if (showingNormals()) {
        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
        glDisable(GL_LIGHTING);
        glDisable(GL_TEXTURE_2D);
        glColor3f(0.30f, 0.95f, 1.0f);
        glBegin(GL_LINES);
        for (int axis = 0; axis < 3; ++axis) {
            for (float direction : {-1.0f, 1.0f}) {
                glm::vec3 normal{0};
                normal[axis] = direction;
                drawNormal(normal * size * 0.5f, normal);
            }
        }
        glEnd();
        glPopAttrib();
    } else {
        citylab::shapes::box(size.x, size.y, size.z);
    }
}

void drawSteelLines(const std::vector<glm::vec3>& ends, glm::vec3 color) {
    if (showingNormals()) return;
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glLineWidth(1.f);
    glColor3fv(&color.x);
    glBegin(GL_LINES);
    for (const auto& end : ends) glVertex3fv(&end.x);
    glEnd();
    glPopAttrib();
}

void drawUnderbodyShade(float y, glm::vec2 size) {
    if (showingNormals()) return;
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    const auto half = size*.5f;
    glColor4f(.022f,.025f,.033f,.42f);
    glBegin(GL_QUADS);
    glVertex3f(-half.x,y,half.y);
    glVertex3f(half.x,y,half.y);
    glVertex3f(half.x,y,-half.y);
    glVertex3f(-half.x,y,-half.y);
    glEnd();
    glPopAttrib();
}

void drawPad(const Footprint& footprint, float height, const glm::vec3& color, float yawDegrees) {
    if (showingNormals()) {
        drawFaceNormal({footprint.center.x, height, footprint.center.y}, {0, 1, 0});
        return;
    }
    const ScopedMatrix matrix;
    glTranslatef(footprint.center.x, height, footprint.center.y);
    glRotatef(yawDegrees, 0.0f, 1.0f, 0.0f);
    glColor3f(color.r, color.g, color.b);
    citylab::shapes::plane(footprint.size.x, footprint.size.y);
}

}  // namespace team12
