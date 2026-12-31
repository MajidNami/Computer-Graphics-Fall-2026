#include "Geometry.h"

#include <cassert>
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

void addQuad(QuadMesh& mesh, glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d) {
    const auto cross = glm::cross(b-a,c-a);
    if (glm::dot(cross,cross) <= 1e-14f) return;
    const auto normal = glm::normalize(cross);
    mesh.push_back({{{a,normal},{b,normal},{c,normal},{d,normal}}});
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

void StripMesh::endStrip() {
    [[maybe_unused]] const auto begin = ends.empty() ? 0 : ends.back();
    assert(vertices.size() >= begin+3);
    ends.push_back(vertices.size());
}

void addGrid(StripMesh& mesh, glm::vec3 start, glm::vec3 u, glm::vec3 v, float maxSpacing,
             glm::vec2 uvOrigin, glm::vec2 uvSpan) {
    const int columns = static_cast<int>(std::ceil(glm::length(u) / maxSpacing));
    const int rows = static_cast<int>(std::ceil(glm::length(v) / maxSpacing));
    if (columns == 0 || rows == 0) return;
    const auto normal = glm::normalize(glm::cross(u, v));
    const auto vertex = [&](int i, int j) -> SurfaceVertex {
        const glm::vec2 t{static_cast<float>(i) / columns, static_cast<float>(j) / rows};
        return {start + t.x * u + t.y * v, normal, uvOrigin + t * uvSpan};
    };
    assert(mesh.topology == StripTopology::Quads);
    for (int i = 0; i < columns; ++i) {
        for (int j = 0; j <= rows; ++j) {
            mesh.vertices.push_back(vertex(i,j));
            mesh.vertices.push_back(vertex(i+1,j));
        }
        mesh.endStrip();
    }
}

namespace {

void emitVertex(const SurfaceVertex& vertex) {
    glNormal3fv(&vertex.normal.x);
    glTexCoord2fv(&vertex.uv.x);
    glVertex3fv(&vertex.position.x);
}

void drawTriangleNormals(const SurfaceVertex& a, const SurfaceVertex& b, const SurfaceVertex& c) {
    if (a.normal == b.normal && b.normal == c.normal) {
        drawNormal((a.position+b.position+c.position)/3.f,a.normal);
    } else {
        for (const auto* vertex : {&a,&b,&c}) drawNormal(vertex->position,vertex->normal);
    }
}

template<class Draw>
void drawNormalBatch(const Draw& draw) {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glColor3f(.30f,.95f,1.f);
    glBegin(GL_LINES);
    draw();
    glEnd();
    glPopAttrib();
}

}  // namespace

void drawMesh(const Mesh& mesh, const glm::vec3& color) {
    if (showingNormals()) {
        drawNormalBatch([&] {
            for (const auto& face : mesh)
                drawTriangleNormals(face.vertices[0],face.vertices[1],face.vertices[2]);
        });
        return;
    }

    glColor3fv(&color.x);
    glBegin(GL_TRIANGLES);
    for (const auto& face : mesh) {
        for (const auto& vertex : face.vertices) emitVertex(vertex);
    }
    glEnd();
}

void drawMesh(const StripMesh& mesh, const glm::vec3& color) {
    if (mesh.ends.empty()) return;
    const auto triangles = [&](std::size_t begin,std::size_t end,const auto& emit) {
        for (auto i = begin; i+3 < end && mesh.topology == StripTopology::Quads; i += 2) {
            emit(mesh.vertices[i],mesh.vertices[i+1],mesh.vertices[i+3]);
            emit(mesh.vertices[i],mesh.vertices[i+3],mesh.vertices[i+2]);
        }
        if (mesh.topology != StripTopology::Triangles) return;
        for (auto i = begin+2; i < end; ++i) {
            const bool odd = (i-begin)%2 != 0;
            emit(mesh.vertices[i-(odd ? 1 : 2)],mesh.vertices[i-(odd ? 2 : 1)],mesh.vertices[i]);
        }
    };
    std::size_t begin = 0;
    if (showingNormals()) {
        drawNormalBatch([&] {
            for (const auto end : mesh.ends) {
                triangles(begin,end,drawTriangleNormals);
                begin = end;
            }
        });
        return;
    }
    glColor3fv(&color.x);
    bool expand = false;
    for (const auto end : mesh.ends) {
        if (mesh.topology == StripTopology::Quads || !expand) {
            glBegin(mesh.topology == StripTopology::Quads ? GL_QUAD_STRIP : GL_TRIANGLE_STRIP);
            for (auto i = begin; i < end; ++i) emitVertex(mesh.vertices[i]);
        } else {
            // Keep adjacent triangle strips independent on display-list
            // drivers that would otherwise join them with degenerate faces.
            glBegin(GL_TRIANGLES);
            triangles(begin,end,[](const SurfaceVertex& a,const SurfaceVertex& b,const SurfaceVertex& c) {
                emitVertex(a);
                emitVertex(b);
                emitVertex(c);
            });
        }
        glEnd();
        begin = end;
        expand = !expand;
    }
}

void drawMesh(const QuadMesh& mesh, const glm::vec3& color) {
    if (mesh.empty()) return;
    if (showingNormals()) {
        drawNormalBatch([&] {
            for (const auto& face : mesh) {
                drawTriangleNormals(face[0],face[1],face[2]);
                drawTriangleNormals(face[0],face[2],face[3]);
            }
        });
        return;
    }
    glColor3fv(&color.x);
    glBegin(GL_QUADS);
    for (const auto& face : mesh)
        for (const auto corner : {1,2,3,0}) emitVertex(face[corner]);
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
