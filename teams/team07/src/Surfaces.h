#pragma once

#include <cmath>

#include "Geometry.h"

namespace team07::surface {
using V = glm::vec3;
constexpr V white{1.0f};
constexpr V dark{0.085f, 0.096f, 0.11f};
constexpr V steel{0.37f, 0.40f, 0.42f};

// Interior surfaces use baked colour gradients so they stay lit after sunset.
inline void quad(GLuint tex, V p, V u, V v, V low, V high, float repeatX = 1, float repeatY = 1, float s = 0,
                 float t = 0, bool reverse = false) {
    if (tex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, tex);
    }
    const V n = glm::normalize(glm::cross(u, v)) * (reverse ? -1.f : 1.f);
    const auto vertex = [&](V point, V color, float x, float y) {
        glColor3fv(&color.x);
        glTexCoord2f(s + x, t + y);
        glVertex3fv(&point.x);
    };
    glNormal3fv(&n.x);
    glBegin(GL_QUADS);
    vertex(p, low, 0, 0);
    if (reverse)
        vertex(p + v, high, 0, repeatY);
    else
        vertex(p + u, low, repeatX, 0);
    vertex(p + u + v, high, repeatX, repeatY);
    if (reverse)
        vertex(p + u, low, repeatX, 0);
    else
        vertex(p + v, high, 0, repeatY);
    glEnd();
    if (tex) glDisable(GL_TEXTURE_2D);
}

inline void horizontal(GLuint tex, float x, float y, float z, float w, float d, V color, float pitch, bool ceiling = false) {
    quad(tex, {x - w / 2, y, z - d / 2}, {w, 0, 0}, {0, 0, d}, color, color, w / pitch, d / pitch, 0, 0, !ceiling);
}

inline void block(V center, V size, V color, GLuint tex = 0, float pitch = 1.5f) {
    const V a = center - size * 0.5f;
    const V x{size.x, 0, 0}, y{0, size.y, 0}, z{0, 0, size.z};
    quad(tex, a + z, x, y, color * .72f, color * .98f, size.x / pitch, size.y / pitch);
    quad(tex, a, x, y, color * .68f, color * .91f, size.x / pitch, size.y / pitch, 0, 0, true);
    quad(tex, a, z, y, color * .59f, color * .84f, size.z / pitch, size.y / pitch);
    quad(tex, a + x, z, y, color * .64f, color * .88f, size.z / pitch, size.y / pitch, 0, 0, true);
    quad(tex, a + y, x, z, color, color, size.x / pitch, size.z / pitch, 0, 0, true);
    if (a.y > .02f) quad(0, a, x, z, color * .49f, color * .49f);
}

inline void tile(GLuint atlas, int index, V p, V u, V v, V tint = white) {
    quad(atlas, p, u, v, tint, tint, .246f, .121f, (index % 4) * .25f + .002f,
         1 - (index / 4 + 1) * .125f + .002f);
}

inline void pool(V p, float rx, float rz, V color, float alpha, int steps = 48) {
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glNormal3f(0, 1, 0);
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(color.x, color.y, color.z, alpha);
    glVertex3fv(&p.x);
    glColor4f(color.x, color.y, color.z, 0);
    for (int i = 0; i <= steps; i++) {
        const float a = -i * 6.2831853f / steps;
        glVertex3f(p.x + rx * std::cos(a), p.y, p.z + rz * std::sin(a));
    }
    glEnd();
    glPopAttrib();
}

inline void roundPart(V p, float r, float h, V c, float base = 1, int slices = 32, float alpha = 1) {
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= slices; i++) {
        const float a = i * 6.2831853f / slices, x = std::cos(a) * r, z = std::sin(a) * r;
        const V tint = c * (.71f + .22f * std::cos(a + 1.35f));
        const V n = glm::normalize(V{h * std::cos(a), r * (base - 1), h * std::sin(a)});
        glNormal3fv(&n.x);
        glColor4f(tint.x, tint.y, tint.z, alpha);
        glVertex3f(p.x + x * base, p.y, p.z + z * base);
        glVertex3f(p.x + x, p.y + h, p.z + z);
    }
    glEnd();
    glColor4f(c.x, c.y, c.z, alpha);
    glNormal3f(0, 1, 0);
    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(p.x, p.y + h, p.z);
    for (int i = 0; i <= slices; i++)
        glVertex3f(p.x + r * std::cos(6.2831853f * i / slices), p.y + h, p.z - r * std::sin(6.2831853f * i / slices));
    glEnd();
}

}  // namespace team07::surface
