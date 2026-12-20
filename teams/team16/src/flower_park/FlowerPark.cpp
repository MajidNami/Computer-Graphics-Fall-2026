#include "flower_park/FlowerPark.h"

#include <citylab/CityLab.h>
#include "ScenePalette.h"
#include <array>
#include <algorithm>
#include <cmath>
#include <vector>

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

// Compact flower meshes keep the many planted rows within the drawing budget.
void flower(float x, float z, float height, Color color, float angle, float base = 0.04f) {
    const float top = base + height;
    palette::apply(LEAF);
    glBegin(GL_TRIANGLES);
    glNormal3f(0, 0, 1);
    glVertex3f(x - 0.025f, base, z); glVertex3f(x + 0.025f, base, z);
    glVertex3f(x, top, z);
    glNormal3f(1, 0, 0);
    glVertex3f(x, base, z - 0.025f); glVertex3f(x, base, z + 0.025f);
    glVertex3f(x, top, z);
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
        const float t = angle + 2.0f * PI * float(petal) / 5.0f;
        const float c = std::cos(t), s = std::sin(t);
        glVertex3f(x, top - 0.025f, z);
        glVertex3f(x + 0.15f*c - 0.055f*s, top + 0.035f, z + 0.15f*s + 0.055f*c);
        glVertex3f(x + 0.15f*c + 0.055f*s, top + 0.035f, z + 0.15f*s - 0.055f*c);
    }
    glEnd();
    palette::apply(BLOOMS[2]);
    glBegin(GL_QUADS);
    glNormal3f(0, 1, 0);
    glVertex3f(x - 0.045f, top + 0.015f, z);
    glVertex3f(x, top + 0.015f, z + 0.045f);
    glVertex3f(x + 0.045f, top + 0.015f, z);
    glVertex3f(x, top + 0.015f, z - 0.045f);
    glEnd();
}

// Smaller flowers for the five-row borders.
void borderFlower(float x, float z, float height, Color color, float angle) {
    constexpr float base = 0.095f;
    const float top = base + height;
    palette::apply(LEAF);
    glBegin(GL_TRIANGLES);
    glNormal3f(0, 0, 1);
    glVertex3f(x - 0.025f, base, z); glVertex3f(x + 0.025f, base, z);
    glVertex3f(x, top, z);
    palette::apply(color);
    glNormal3f(0, 1, 0);
    for (int p = 0; p < 4; ++p) {
        const float a = angle + p * PI / 2.0f;
        const float c = std::cos(a), s = std::sin(a);
        glVertex3f(x, top - 0.025f, z);
        glVertex3f(x + 0.14f*c - 0.06f*s, top + 0.025f, z + 0.14f*s + 0.06f*c);
        glVertex3f(x + 0.14f*c + 0.06f*s, top + 0.025f, z + 0.14f*s - 0.06f*c);
    }
    glEnd();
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
struct Point { float x, z; };
using Route = std::vector<Point>;
constexpr float spacing = 0.65f;
void line(Route& route, Point end) {
        const Point start = route.back();
        const float dx = end.x - start.x, dz = end.z - start.z;
        const int steps = int(std::ceil(std::sqrt(dx*dx + dz*dz) / spacing));
        for (int i = 1; i <= steps; ++i) {
            const float t = float(i) / float(steps);
            route.push_back({start.x + dx*t, start.z + dz*t});
        }
}
void arc(Route& route, float cx, float cz, float radius,
                  float start, float end, float mirror) {
        const int steps = int(std::ceil(radius * std::abs(end-start) / spacing));
        for (int i = 1; i <= steps; ++i) {
            const float a = start + (end-start) * float(i) / float(steps);
            route.push_back({mirror * (cx + radius * std::cos(a)),
                             cz + radius * std::sin(a)});
        }
}

template<class Visitor>
void visitBorderRoutes(Visitor visit) {
    for (float side : {-1.0f, 1.0f}) {
        // Follow the rear bend, straight promenade and waiting-area bend.
        Route route{{side * 6.0f, -48.3f}};
        line(route, {side * 27.0f, -48.3f});
        arc(route, 27, -42.75f, 5.55f, -PI/2, 0, side);
        if (side < 0) {
            // The lake bridge has no ground for planting.
            line(route, {-32.55f, -19.5f});
            visit(route, 1);
            route = {{-32.55f, 9.5f}};
        }
        line(route, {side * 32.55f, 35.0f});
        arc(route, 28, 35, 4.55f, 0, PI/2, side);
        line(route, {side * 12.6f, 39.55f});
        visit(route, side < 0 ? 2 : 0);
    }
    // Continue the rear flower border across the joined elevator approaches.
    Route rear{{-6.0f, -48.3f}};
    line(rear, {6.0f, -48.3f});
    visit(rear, 1);
 }

void solidBedBox(Context& ctx, float x0, float x1, float z0, float z1) {
    if (x1 <= x0 || z1 <= z0) return;
    // A tall invisible blocker also prevents jumping onto the bed.
    ctx.addCollider({x0, 0.0f, z0}, {x1, 40.0f, z1});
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

void FlowerPark::addColliders(Context& ctx) const {
    // Approximate the circular bed with narrow strips, leaving the central
    // clearing and the east-facing cobbled entrance open.
    constexpr int slices = 24;
    for (int i = 0; i < slices; ++i) {
        const float z0 = -PARK_RADIUS + 2.0f * PARK_RADIUS * float(i) / slices;
        const float z1 = -PARK_RADIUS + 2.0f * PARK_RADIUS * float(i+1) / slices;
        const float farZ = std::max(std::abs(z0), std::abs(z1));
        const float nearZ = (z0 <= 0 && z1 >= 0) ? 0.0f
            : std::min(std::abs(z0), std::abs(z1));
        const float outer = std::sqrt(std::max(0.0f, PARK_RADIUS*PARK_RADIUS - farZ*farZ));
        const float inner = std::sqrt(std::max(0.0f, 1.45f*1.45f - nearZ*nearZ));
        solidBedBox(ctx, PARK_X - outer, PARK_X - inner, PARK_Z + z0, PARK_Z + z1);
        if (z0 > 0.95f || z1 < -0.95f)
            solidBedBox(ctx, PARK_X + inner, PARK_X + outer, PARK_Z + z0, PARK_Z + z1);
    }
}

void PathFlowerBeds::addColliders(Context& ctx) const {
    visitBorderRoutes([&](const Route& route, int) {
        // Simplify straight runs and bends before registering boxes. CityLab
        // admits at most 400 colliders per zone.
        Route simplified{route.front()};
        auto simplify = [&](auto&& self, std::size_t first, std::size_t last) -> void {
            const Point a = route[first], b = route[last];
            const float dx = b.x-a.x, dz = b.z-a.z, len2 = dx*dx + dz*dz;
            float worst = 0.0f;
            std::size_t split = first;
            for (std::size_t i = first+1; i < last; ++i) {
                const float t = len2 > 0 ? std::clamp(
                    ((route[i].x-a.x)*dx + (route[i].z-a.z)*dz) / len2, 0.0f, 1.0f) : 0;
                const float ex = route[i].x - (a.x+t*dx), ez = route[i].z - (a.z+t*dz);
                const float d2 = ex*ex + ez*ez;
                if (d2 > worst) { worst = d2; split = i; }
            }
            if (worst > 0.12f*0.12f && split > first) {
                self(self, first, split);
                self(self, split, last);
            } else {
                simplified.push_back(b);
            }
        };
        simplify(simplify, 0, route.size()-1);
        for (std::size_t i = 1; i < simplified.size(); ++i) {
            const Point a = simplified[i-1], b = simplified[i];
            const float dx = b.x-a.x, dz = b.z-a.z;
            const float length = std::sqrt(dx*dx + dz*dz);
            if (length < 0.0001f) continue;
            const float nx = -dz/length, nz = dx/length;
            const int bands = (std::abs(dx) < 0.001f || std::abs(dz) < 0.001f) ? 1 : 2;
            for (int band = 0; band < bands; ++band) {
                const float l = -1.30f + 2.60f * float(band) / float(bands);
                const float r = -1.30f + 2.60f * float(band+1) / float(bands);
                const float x0 = std::min({a.x+nx*l, a.x+nx*r, b.x+nx*l, b.x+nx*r});
                const float x1 = std::max({a.x+nx*l, a.x+nx*r, b.x+nx*l, b.x+nx*r});
                const float z0 = std::min({a.z+nz*l, a.z+nz*r, b.z+nz*l, b.z+nz*r});
                const float z1 = std::max({a.z+nz*l, a.z+nz*r, b.z+nz*l, b.z+nz*r});
                solidBedBox(ctx, x0, x1, z0, z1);
            }
        }
    });
    // Match the two elliptical entrance beds.
    for (float x : {-3.4f, 3.4f})
        solidBedBox(ctx, x-0.95f, x+0.95f, 46.0f-2.3f, 46.0f+2.3f);
}

void PathFlowerBeds::draw() const {
    auto plantBorder = [](const Route& route, int seed) {
        std::vector<Point> normals;
        normals.reserve(route.size());
        for (std::size_t i = 0; i < route.size(); ++i) {
            const Point before = route[i == 0 ? 0 : i-1];
            const Point after = route[i+1 == route.size() ? i : i+1];
            const float dx = after.x - before.x, dz = after.z - before.z;
            const float length = std::sqrt(dx*dx + dz*dz);
            normals.push_back({-dz / length, dx / length});
        }
        auto strip = [&](float left, float right, float y, Color color) {
            palette::apply(color);
            glBegin(GL_QUAD_STRIP);
            glNormal3f(0, 1, 0);
            for (std::size_t i = 0; i < route.size(); ++i) {
                for (float offset : {left, right})
                    glVertex3f(route[i].x + normals[i].x * offset, y,
                               route[i].z + normals[i].z * offset);
            }
            glEnd();
        };
        strip(-1.30f, 1.30f, 0.065f, palette::stone);
        strip(-1.17f, 1.17f, 0.09f, SOIL);
        for (std::size_t i = 0; i < route.size(); ++i) {
            for (int row = 0; row < 5; ++row) {
                const float offset = (float(row) - 2.0f) * 0.45f;
                const std::size_t next = i+1 < route.size() ? i+1 : i;
                const float stagger = (row % 2) * 0.45f;
                const float x = route[i].x + (route[next].x-route[i].x)*stagger
                    + normals[i].x * offset;
                const float z = route[i].z + (route[next].z-route[i].z)*stagger
                    + normals[i].z * offset;
                const Color color = BLOOMS[(seed + int(i / 7) + row / 2) % BLOOMS.size()];
                borderFlower(x, z, 0.28f + 0.035f * float((i + row) % 4),
                             color, float(i + row));
            }
        }
    };
    glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT | GL_LIGHTING_BIT);
    glDisable(GL_TEXTURE_2D);
    visitBorderRoutes(plantBorder);
    // Keep the two original entrance beds.
    for (float x : {-3.4f, 3.4f}) {
        ellipse(x, 0.065f, 46, 0.95f, 2.3f, 0, palette::stone, 24);
        ellipse(x, 0.09f, 46, 0.82f, 2.15f, 0, SOIL, 24);
        for (int r = 0; r < 7; ++r) for (int c = 0; c < 3; ++c)
            flower(x + (c-1)*0.43f, 46 + (r-3)*0.55f, 0.30f,
                   BLOOMS[(r/2 + c) % BLOOMS.size()], float(r+c), 0.095f);
    }
    glPopAttrib();
}

} // namespace team16
