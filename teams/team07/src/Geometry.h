#pragma once

#include <citylab/CityLab.h>

namespace team07 {

class ModelMatrix {
public:
    ModelMatrix() { glPushMatrix(); }
    ~ModelMatrix() { glPopMatrix(); }
    ModelMatrix(const ModelMatrix&) = delete;
    ModelMatrix& operator=(const ModelMatrix&) = delete;
};

struct Block {
    glm::vec3 center;
    glm::vec3 size;
};

inline void addBlockCollider(citylab::Context& ctx, const glm::vec3& origin, const Block& block,
                             const glm::vec3& scale = glm::vec3(1.0f)) {
    const glm::vec3 center = origin + scale * block.center;
    const glm::vec3 half = scale * block.size / 2.0f;
    ctx.addCollider(center - half, center + half);
}

inline void drawBlock(const Block& block, const glm::vec3& color) {
    const ModelMatrix part;
    glTranslatef(block.center.x, block.center.y, block.center.z);
    glScalef(block.size.x, block.size.y, block.size.z);
    glColor3fv(&color.x);
    citylab::shapes::box(1.0f, 1.0f, 1.0f);
}

inline void drawPaving(const glm::vec3& position, const glm::vec2& size, const glm::vec3& color) {
    const ModelMatrix part;
    glTranslatef(position.x, position.y, position.z);
    glColor3fv(&color.x);
    citylab::shapes::plane(size.x, size.y);
}

inline void marker(glm::vec3 p, float radius = .1f) {
    const ModelMatrix part;
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glColor3f(1, .06f, .48f);
    glTranslatef(p.x, p.y, p.z);
    citylab::shapes::sphere(radius, 12, 8);
    glPopAttrib();
}

inline void normalLine(glm::vec3 p, glm::vec3 n) {
    const glm::vec3 end = p + .29f * n;
    glVertex3fv(&p.x);
    glVertex3fv(&end.x);
}

struct Finish {
    float specular, shininess;
};
inline constexpr Finish matte{0, 0}, satin{.38f, 14}, polished{.94f, 88};
inline constexpr glm::vec3 kAmber{1.f, .59f, .19f}, kAqua{.12f, .82f, 1.f};

inline void material(Finish f, glm::vec3 glow = {}) {
    const glm::vec4 specular(f.specular, f.specular, f.specular, 1), emission(glow, 1);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, &specular.x);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, f.shininess);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, &emission.x);
}

}  // namespace team07
