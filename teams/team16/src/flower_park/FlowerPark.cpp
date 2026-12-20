#include "flower_park/FlowerPark.h"

#include <citylab/CityLab.h>
#include "ScenePalette.h"
#include <array>
#include <cmath>

namespace team16 {
namespace {
using namespace citylab;
using palette::Color;
constexpr float PI = 3.14159265359f;
constexpr float PARK_X = 20.0f;
constexpr float PARK_Z = -6.0f;
constexpr float PARK_RADIUS = 7.4f;
constexpr float COBBLE_METRES = 4.0f;
constexpr std::array<Color, 6> BLOOMS{{
    {0.91f, 0.29f, 0.43f}, {0.64f, 0.34f, 0.83f},
    {0.99f, 0.73f, 0.22f}, {0.36f, 0.58f, 0.92f},
    {0.99f, 0.87f, 0.82f}, {0.95f, 0.46f, 0.22f}
}};
constexpr Color SOIL{0.31f, 0.22f, 0.16f};
constexpr Color LEAF{0.25f, 0.46f, 0.24f};

void ellipse(float x, float y, float z, float a, float b, float angle, Color color, int segments) {
    palette::apply(color);
    const float c = std::cos(angle), s = std::sin(angle);
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0, 1, 0);
    glVertex3f(x, y, z);
    for (int i = 0; i <= segments; ++i) {
        const float t = -2.0f * PI * float(i) / float(segments);
        const float u = a * std::cos(t), v = b * std::sin(t);
        glVertex3f(x + u * c - v * s, y, z + u * s + v * c);
    }
    glEnd();
}

// Low-poly stems, leaves and five petals keep the beds inexpensive to draw.
void flower(float x, float z, float height, Color color, float angle) {
    constexpr float base = 0.04f;
    const float top = base + height;
    palette::apply(LEAF);
    glBegin(GL_QUADS);
    glNormal3f(0, 0, 1);
    glVertex3f(x - 0.018f, base, z); glVertex3f(x + 0.018f, base, z);
    glVertex3f(x + 0.018f, top, z); glVertex3f(x - 0.018f, top, z);
    glNormal3f(1, 0, 0);
    glVertex3f(x, base, z - 0.018f); glVertex3f(x, base, z + 0.018f);
    glVertex3f(x, top, z + 0.018f); glVertex3f(x, top, z - 0.018f);
    glEnd();
    glBegin(GL_TRIANGLES);
    glNormal3f(0, 1, 0);
    for (int side : {-1, 1}) {
        glVertex3f(x, base + height * 0.30f, z);
        glVertex3f(x + side * 0.19f, base + height * 0.66f, z + 0.045f);
        glVertex3f(x + side * 0.07f, base + height * 0.55f, z - 0.055f);
    }
    glEnd();
    palette::apply(color);
    glBegin(GL_TRIANGLES);
    glNormal3f(0, 1, 0);
    for (int petal = 0; petal < 5; ++petal) {
        const float t = angle + 2.0f * PI * petal / 5.0f;
        const float c = std::cos(t), s = std::sin(t);
        const float tx = x + 0.15f * c, tz = z + 0.15f * s;
        const float lx = x + 0.085f * c - 0.065f * s;
        const float lz = z + 0.085f * s + 0.065f * c;
        const float rx = x + 0.085f * c + 0.065f * s;
        const float rz = z + 0.085f * s - 0.065f * c;
        glVertex3f(x, top - 0.025f, z); glVertex3f(lx, top, lz); glVertex3f(tx, top + 0.04f, tz);
        glVertex3f(x, top - 0.025f, z); glVertex3f(tx, top + 0.04f, tz); glVertex3f(rx, top, rz);
    }
    glEnd();
    ellipse(x, top + 0.012f, z, 0.052f, 0.052f, 0, BLOOMS[2], 6);
}

// A ring of edging, with an opening on the east side for the entrance.
void edging(float radius, float width, Color color) {
    palette::apply(color);
    const float gap = std::asin(1.05f / radius);
    glBegin(GL_QUAD_STRIP);
    glNormal3f(0, 1, 0);
    for (int i = 0; i <= 96; ++i) {
        const float a = gap + (2.0f * PI - 2.0f * gap) * float(i) / 96.0f;
        const float c = std::cos(a), s = std::sin(a);
        glVertex3f(PARK_X + (radius - width / 2) * c, 0.065f,
                   PARK_Z + (radius - width / 2) * s);
        glVertex3f(PARK_X + (radius + width / 2) * c, 0.065f,
                   PARK_Z + (radius + width / 2) * s);
    }
    glEnd();
}

void cobbleVertex(float x, float z) {
    glTexCoord2f(x / COBBLE_METRES, z / COBBLE_METRES);
    glVertex3f(x, 0.05f, z);
}

void entrancePath(GLuint cobblestone) {
    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT | GL_CURRENT_BIT);
    if (cobblestone != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, cobblestone);
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        glColor3f(1, 1, 1);
    } else {
        glDisable(GL_TEXTURE_2D);
        palette::apply(palette::stone);
    }
    glNormal3f(0, 1, 0);
    // The branch meets the promenade at x = 30.
    glBegin(GL_QUADS);
    cobbleVertex(PARK_X, PARK_Z + 0.95f); cobbleVertex(30.0f, PARK_Z + 0.95f);
    cobbleVertex(30.0f, PARK_Z - 0.95f); cobbleVertex(PARK_X, PARK_Z - 0.95f);
    glEnd();
    // A circular cobbled clearing at the center.
    glBegin(GL_TRIANGLE_FAN);
    cobbleVertex(PARK_X, PARK_Z);
    for (int i = 0; i <= 48; ++i) {
        const float a = -2.0f * PI * float(i) / 48.0f;
        cobbleVertex(PARK_X + 1.45f * std::cos(a), PARK_Z + 1.45f * std::sin(a));
    }
    glEnd();
    glPopAttrib();
}
} // namespace

void FlowerPark::draw(GLuint cobblestone) const {
    glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT | GL_LIGHTING_BIT);
    glDisable(GL_TEXTURE_2D);
    // Natural soil beneath every flower ring.
    ellipse(PARK_X, 0.035f, PARK_Z, PARK_RADIUS, PARK_RADIUS, 0, SOIL, 96);
    edging(PARK_RADIUS - 0.08f, 0.16f, palette::stone);
    // Fill the spaces between the original rings with staggered rows.
    constexpr std::array<float, 7> radii{{
        2.15f, 2.90f, 3.65f, 4.40f, 5.15f, 5.90f, 6.65f
    }};
    constexpr std::array<int, 7> colors{{0, 0, 1, 1, 2, 2, 3}};
    for (int ring = 0; ring < int(radii.size()); ++ring) {
        const float radius = radii[ring];
        const float gap = std::asin(1.20f / radius);
        const float arc = 2.0f * PI - 2.0f * gap;
        const int count = int(radius * arc / 0.32f);
        const Color color = BLOOMS[colors[ring]];
        for (int i = 0; i <= count; ++i) {
            const float stagger = (ring % 2 == 0) ? 0.0f : 0.5f;
            const float a = gap + arc * (float(i) + stagger) / (float(count) + 1.0f);
            const float r = radius + 0.045f * std::sin(float(i) * 2.4f);
            flower(PARK_X + r * std::cos(a), PARK_Z + r * std::sin(a),
                   0.34f + 0.035f * float((i + ring) % 4), color, a + float(i));
        }
    }
    entrancePath(cobblestone);
    glPopAttrib();
}

} // namespace team16
