#pragma once

#include <citylab/CityLab.h>
#include <cmath>
#include <vector>

namespace team25::surface {

struct Finish {
    float specular;
    float shininess;
};

constexpr Finish kMatte{0.0f, 0.0f};
constexpr Finish kPaint{0.35f, 12.0f};
constexpr Finish kPolished{0.90f, 80.0f};

// Ambient and diffuse follow glColor. Keep highlights local to each assembly.
class Material {
public:
    explicit Material(Finish finish) {
        glPushAttrib(GL_LIGHTING_BIT | GL_CURRENT_BIT);
        const float s = finish.specular;
        const GLfloat highlight[]{s, s, s, 1.0f};
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, highlight);
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, finish.shininess);
    }
    ~Material() { glPopAttrib(); }
    Material(const Material&) = delete;
    Material& operator=(const Material&) = delete;
};

// Capture the actual submitted normals, then draw them under the same model
// transform after glEnd. No storage is allocated in the ordinary drawing mode.
class Mesh {
public:
    explicit Mesh(bool show, glm::vec3 scale = glm::vec3(1.0f)) : show_(show), scale_(scale) {}

    void vertex(glm::vec3 p, glm::vec3 n) {
        glNormal3fv(glm::value_ptr(n));
        glVertex3fv(glm::value_ptr(p));
        if (show_) remember({p, n});
    }

    void quad(glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d) {
        const auto cross = glm::cross(b - a, c - a);
        if (glm::dot(cross, cross) < 1e-14f) return;
        const auto normal = glm::normalize(cross);
        vertex(a, normal);
        vertex(b, normal);
        vertex(c, normal);
        vertex(d, normal);
    }

    void drawNormals(float length) const {
        if (lines_.empty()) return;
        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT);
        glDisable(GL_LIGHTING);
        glDisable(GL_TEXTURE_2D);
        glLineWidth(1.0f);
        glBegin(GL_LINES);
        for (const auto& line : lines_) {
            // Inverse-transpose normal, then undo the scale applied to the line.
            const auto offset = length * glm::normalize(line.normal / scale_) / scale_;
            glColor3f(0.0f, 0.85f, 1.0f);
            glVertex3fv(glm::value_ptr(line.point));
            glColor3f(1.0f, 1.0f, 0.20f);
            glVertex3fv(glm::value_ptr(line.point + offset));
        }
        glEnd();
        glPopAttrib();
    }

private:
    struct Line { glm::vec3 point, normal; };

    // Neighbouring triangles share vertices. Keep one line for equal ones.
    void remember(Line line) {
        for (const auto& old : lines_)
            if (glm::distance(old.point, line.point) < 1e-4f && glm::dot(old.normal, line.normal) > 0.9999f) return;
        lines_.push_back(line);
    }

    bool show_;
    glm::vec3 scale_;
    std::vector<Line> lines_;
};

// Texturing stays on until the end of the enclosing block.
class Textured {
public:
    explicit Textured(GLuint texture) {
        glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT);
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texture);
    }
    ~Textured() { glPopAttrib(); }
    Textured(const Textured&) = delete;
    Textured& operator=(const Textured&) = delete;
};

// A flat rectangle cut into cells of about 1 m by default. OpenGL lights only vertices, so
// a single large quad would miss a pool of light that falls inside it.
// The normal is across x up. One texture tile covers tile.x by tile.y metres.
inline void grid(Mesh& mesh, glm::vec3 corner, glm::vec3 across, glm::vec3 up, glm::vec2 tile,
                 float cell = 1.0f) {
    const float width = glm::length(across), height = glm::length(up);
    const int columns = static_cast<int>(std::ceil(width / cell));
    const int rows = static_cast<int>(std::ceil(height / cell));
    const auto normal = glm::normalize(glm::cross(across, up));
    for (int column = 0; column < columns; ++column) {
        glBegin(GL_TRIANGLE_STRIP);
        for (int row = 0; row <= rows; ++row) {
            const float t = static_cast<float>(row) / rows;
            for (int side = 0; side < 2; ++side) {
                const float s = static_cast<float>(column + side) / columns;
                glTexCoord2f(s * width / tile.x, t * height / tile.y);
                mesh.vertex(corner + s * across + t * up, normal);
            }
        }
        glEnd();
    }
}

}  // namespace team25::surface
