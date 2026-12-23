#include "lake/Lake.h"

#include <citylab/CityLab.h>
#include "ScenePalette.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace team16 {
namespace {
using namespace citylab;

constexpr float PI = 3.14159265f;
constexpr int SHORE_SEGMENTS = 96;
constexpr float DECK_Y = 0.48f;
constexpr float DECK_HALF_LENGTH = 13.0f;

void boxAt(float x, float y, float z, float w, float h, float d) {
    glPushMatrix();
    glTranslatef(x, y, z);
    shapes::box(w, h, d);
    glPopMatrix();
}

struct ShorePosition { float x, z; };

// Closed Catmull-Rom spline. The east bank has several broad turns and
// shallow bays, while the west bank stays close to the perimeter walkway.
constexpr ShorePosition BANK[] = {
    {22.0f, 0.0f}, {21.0f, 5.0f}, {17.0f, 9.0f}, {10.0f, 11.5f},
    {3.0f, 12.5f}, {-3.0f, 11.5f}, {-6.0f, 9.0f}, {-8.0f, 5.0f},
    {-8.3f, 0.0f}, {-7.5f, -5.0f}, {-5.0f, -9.5f}, {-2.0f, -12.0f},
    {3.0f, -12.5f}, {9.0f, -11.5f}, {15.0f, -9.0f}, {20.0f, -5.0f}
};
constexpr int BANK_POINTS = sizeof(BANK) / sizeof(BANK[0]);

float splineCoordinate(float a, float b, float c, float d, float t) {
    return 0.5f * (2.0f * b + (-a + c) * t
        + (2.0f * a - 5.0f * b + 4.0f * c - d) * t * t
        + (-a + 3.0f * b - 3.0f * c + d) * t * t * t);
}

ShorePosition shorePosition(float angle, float scale) {
    float turn = std::fmod(angle / (2.0f * PI), 1.0f);
    if (turn < 0.0f) turn += 1.0f;
    const float u = turn * BANK_POINTS;
    const int i = static_cast<int>(u) % BANK_POINTS;
    const float t = u - std::floor(u);
    const ShorePosition a = BANK[(i + BANK_POINTS - 1) % BANK_POINTS];
    const ShorePosition b = BANK[i];
    const ShorePosition c = BANK[(i + 1) % BANK_POINTS];
    const ShorePosition d = BANK[(i + 2) % BANK_POINTS];
    return {scale * splineCoordinate(a.x, b.x, c.x, d.x, t),
            scale * splineCoordinate(a.z, b.z, c.z, d.z, t)};
}

void shorePoint(float angle, float scale, float y) {
    const ShorePosition p = shorePosition(angle, scale);
    glVertex3f(p.x, y, p.z);
}

void waterVertex(float angle, float radius) {
    const ShorePosition p = shorePosition(angle, radius * 0.95f);
    const float a = 2.4f * p.x + 1.3f * p.z;
    const float b = 4.5f * p.z - 1.6f * p.x;
    const float c = 7.5f * p.x + 5.2f * p.z;
    const float fade = std::min(1.0f, (1.0f - radius) * 7.0f);
    const float wave = 0.012f * std::sin(a) + 0.009f * std::sin(b)
        + 0.005f * std::sin(c);
    const float dx = fade * (0.0288f * std::cos(a) - 0.0144f * std::cos(b)
                             + 0.0375f * std::cos(c));
    const float dz = fade * (0.0156f * std::cos(a) + 0.0405f * std::cos(b)
                             + 0.0260f * std::cos(c));
    const float normalLength = std::sqrt(1.0f + dx * dx + dz * dz);
    glNormal3f(-dx / normalLength, 1.0f / normalLength, -dz / normalLength);
    const float shallow = radius * radius * radius;
    const float glint = 0.35f * wave * fade;
    glColor3f(0.10f + 0.18f * shallow + glint,
              0.34f + 0.20f * shallow + glint,
              0.42f + 0.13f * shallow + glint);
    glVertex3f(p.x, 0.14f + wave * fade, p.z);
}

void drawWater() {
    constexpr int rings = 24;
    constexpr int slices = 80;
    const float specular[] = {0.35f, 0.45f, 0.48f, 1.0f};
    glPushAttrib(GL_LIGHTING_BIT | GL_CURRENT_BIT);
    glShadeModel(GL_SMOOTH);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 38.0f);
    for (int ringIndex = 0; ringIndex < rings; ++ringIndex) {
        const float inner = static_cast<float>(ringIndex) / rings;
        const float outer = static_cast<float>(ringIndex + 1) / rings;
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= slices; ++i) {
            const float angle = -2.0f * PI * i / slices;
            waterVertex(angle, inner);
            waterVertex(angle, outer);
        }
        glEnd();
    }
    glPopAttrib();
}

void warmWood(int variation) {
    const float shade = 0.88f + 0.06f * (variation % 3);
    const palette::Color color = palette::terracotta;
    glColor3f(color.r * shade, color.g * shade, color.b * shade);
}

void ring(float inner, float outer, float innerY, float outerY) {
    glBegin(GL_QUAD_STRIP);
    glNormal3f(0.0f, 1.0f, 0.0f);
    for (int i = 0; i <= SHORE_SEGMENTS; ++i) {
        const float angle = -2.0f * PI * i / SHORE_SEGMENTS;
        shorePoint(angle, inner, innerY);
        shorePoint(angle, outer, outerY);
    }
    glEnd();
}

void ramp(float side) {
    constexpr float length = 3.0f;
    const float rise = DECK_Y - 0.06f;
    const float tilt = std::atan2(rise, length) * 180.0f / PI;
    glPushMatrix();
    glTranslatef(0.0f, (DECK_Y + 0.06f) / 2.0f - 0.06f,
                 side * (DECK_HALF_LENGTH + length / 2.0f));
    glRotatef(side * tilt, 1.0f, 0.0f, 0.0f);
    warmWood(1);
    shapes::box(2.35f, 0.12f, std::sqrt(length * length + rise * rise));
    glPopMatrix();
}

constexpr float FISH_START[] = {0.2f, 2.4f, 4.7f, 1.1f, 3.5f, 5.7f, 0.8f, 3.8f};

struct SwimRoute { float x, z, radiusX, radiusZ; };
constexpr SwimRoute FISH_ROUTES[] = {
    {8.0f, -3.0f, 4.5f, 5.5f}, {12.0f, 2.0f, 4.0f, 4.0f},
    {7.0f, 3.0f, 3.5f, 4.5f}, {14.0f, -4.0f, 4.5f, 3.5f},
    {5.0f, -4.0f, 2.5f, 4.0f}, {10.0f, -1.0f, 5.5f, 6.0f},
    {-4.4f, -3.0f, 1.5f, 4.0f}, {-4.1f, 3.0f, 1.4f, 3.5f}
};

struct FishSection { float z, width, height; };
constexpr FishSection BODY[] = {
    {-0.36f, 0.025f, 0.025f}, {-0.27f, 0.065f, 0.065f},
    {-0.16f, 0.115f, 0.090f}, {-0.02f, 0.145f, 0.105f},
    {0.12f, 0.140f, 0.100f}, {0.24f, 0.110f, 0.080f},
    {0.33f, 0.070f, 0.055f}, {0.37f, 0.015f, 0.020f}
};
constexpr int BODY_SIDES = 10;

void fishVertex(int section, int side, int pattern) {
    const FishSection& part = BODY[section];
    const float a = 2.0f * PI * (side % BODY_SIDES) / BODY_SIDES;
    const float cx = std::cos(a), cy = std::sin(a);
    const float patch = std::sin(section * 1.73f + pattern * 1.31f)
        + 0.62f * std::cos(a * 2.0f + section * 0.78f);
    if (patch > 0.15f) glColor3f(0.82f, 0.13f, 0.065f);
    else glColor3f(0.94f, 0.91f, 0.82f);
    glNormal3f(cx, cy, 0.0f);
    glVertex3f(part.width * cx, part.height * cy, part.z);
}

void drawKoi(float phase, int pattern) {
    for (int section = 0; section < 7; ++section) {
        glBegin(GL_QUAD_STRIP);
        for (int side = 0; side <= BODY_SIDES; ++side) {
            fishVertex(section, side, pattern);
            fishVertex(section + 1, side, pattern);
        }
        glEnd();
    }

    // The tail pivots at the narrow end of the body.
    //T(p), R, T(-p)
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, -0.34f);
    glRotatef(24.0f * std::sin(phase * 12.0f), 0.0f, 1.0f, 0.0f);
    glColor3f(0.88f, 0.25f, 0.12f);
    glBegin(GL_TRIANGLES);
    glNormal3f(1.0f, 0.0f, 0.0f);
    glVertex3f(0, 0, 0); glVertex3f(0, 0.15f, -0.25f); glVertex3f(0, 0, -0.16f);
    glVertex3f(0, 0, 0); glVertex3f(0, 0, -0.16f); glVertex3f(0, -0.15f, -0.25f);
    glEnd();
    glPopMatrix();

    // Dorsal and pectoral fins.
    glColor3f(0.89f, 0.72f, 0.53f);
    glBegin(GL_TRIANGLES);
    glNormal3f(1, 0, 0);
    glVertex3f(0, 0.09f, 0.13f); glVertex3f(0, 0.19f, -0.08f);
    glVertex3f(0, 0.08f, -0.21f);
    for (float side : {-1.0f, 1.0f}) {
        glNormal3f(0, 1, 0);
        glVertex3f(side * 0.10f, 0.0f, 0.14f);
        glVertex3f(side * 0.27f, -0.02f, -0.02f);
        glVertex3f(side * 0.11f, 0.0f, -0.06f);
    }
    glEnd();
    glColor3f(0.12f, 0.10f, 0.08f);
    for (float side : {-1.0f, 1.0f}) {
        glPushMatrix();
        glTranslatef(side * 0.075f, 0.025f, 0.285f);
        shapes::sphere(0.022f, 6, 4);
        glPopMatrix();
    }
}

} // namespace

Lake::Lake(float x, float z) : x_(x), z_(z) { reset(); }

void Lake::reset() {
    for (int i = 0; i < FISH_COUNT; ++i) swimPhases_[i] = FISH_START[i];
}

void Lake::update(float dt) {
    for (int i = 0; i < FISH_COUNT; ++i) {
        swimPhases_[i] = std::fmod(swimPhases_[i] + std::max(dt, 0.0f)
            * (0.32f + 0.025f * i), 2.0f * PI);
    }
}

void Lake::drawFish() const {
    glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT);
    glDisable(GL_CULL_FACE);
    glPushMatrix();
    glTranslatef(x_, 0.0f, z_);
    for (int i = 0; i < FISH_COUNT; ++i) {
        const float phase = swimPhases_[i];
        const SwimRoute& route = FISH_ROUTES[i];
        const float x = route.x + route.radiusX * std::cos(phase);
        const float z = route.z + route.radiusZ * std::sin(phase);
        const float dx = -route.radiusX * std::sin(phase);
        const float dz = route.radiusZ * std::cos(phase);
        glPushMatrix();
        glTranslatef(x, 0.17f + 0.009f * std::sin(phase * 6.0f), z);
        glRotatef(std::atan2(dx, dz) * 180.0f / PI, 0.0f, 1.0f, 0.0f);
        const float size = 0.78f + 0.055f * i;
        glScalef(size, size, size);
        drawKoi(phase, i);
        glPopMatrix();
    }
    glPopMatrix();
    glPopAttrib();
}

void Lake::addWaterColliders(citylab::Context& ctx) const {
    // Sample the same shoreline spline used by the water. Thin boxes follow
    // its outline while leaving the bridge deck clear.
    constexpr int samples = SHORE_SEGMENTS * 2;
    constexpr float rowDepth = 0.5f;
    std::array<ShorePosition, samples> outline{};
    float minZ = 0.0f, maxZ = 0.0f;
    for (int i = 0; i < samples; ++i) {
        outline[i] = shorePosition(2.0f * PI * i / samples, 0.98f);
        minZ = std::min(minZ, outline[i].z);
        maxZ = std::max(maxZ, outline[i].z);
    }
    for (float z0 = minZ; z0 < maxZ; z0 += rowDepth) {
        const float z1 = std::min(z0 + rowDepth, maxZ);
        const float mid = (z0 + z1) * 0.5f;
        std::vector<float> crossings;
        for (int i = 0; i < samples; ++i) {
            const ShorePosition a = outline[i], b = outline[(i + 1) % samples];
            if ((a.z > mid) != (b.z > mid))
                crossings.push_back(a.x + (mid - a.z) * (b.x - a.x) / (b.z - a.z));
        }
        std::sort(crossings.begin(), crossings.end());
        auto add = [&](float left, float right) {
            if (right <= left) return;
            ctx.addCollider(glm::vec3(x_ + left, -0.1f, z_ + z0),
                            glm::vec3(x_ + right, 40.0f, z_ + z1));
        };
        for (std::size_t i = 0; i + 1 < crossings.size(); i += 2) {
            add(crossings[i], std::min(crossings[i + 1], -1.22f));
            add(std::max(crossings[i], 1.22f), crossings[i + 1]);
        }
    }
}

void Lake::drawShore() const {
    // A sloping shore covers the terrain at the water's edge.
    palette::apply(palette::stone);
    ring(0.94f, 1.05f, 0.15f, 0.025f);
    drawWater();


}

void Lake::drawBridge() const {
    warmWood(0);
    for (float x : {-0.88f, 0.88f}) {
        boxAt(x, DECK_Y - 0.17f, 0.0f, 0.18f, 0.22f, 2.0f * DECK_HALF_LENGTH);
        for (float z : {-10.0f, -5.0f, 0.0f, 5.0f, 10.0f})
            boxAt(x, 0.13f, z, 0.22f, 0.60f, 0.22f);
    }
    constexpr int planks = 52;
    constexpr float plankDepth = 2.0f * DECK_HALF_LENGTH / planks;
    for (int i = 0; i < planks; ++i) {
        warmWood((i * 7 + i / 3) % 3);
        boxAt(0.0f, DECK_Y - 0.055f,
              -DECK_HALF_LENGTH + (i + 0.5f) * plankDepth,
              2.35f, 0.11f, plankDepth - 0.012f);
    }
    warmWood(0);
    for (float x : {-1.08f, 1.08f}) {
        for (int i = 0; i <= 13; ++i) {
            const float z = -DECK_HALF_LENGTH + i * (2.0f * DECK_HALF_LENGTH / 13);
            boxAt(x, DECK_Y + 0.50f, z, 0.09f, 1.0f, 0.09f);
        }
        boxAt(x, DECK_Y + 0.98f, 0.0f, 0.11f, 0.10f, 2.0f * DECK_HALF_LENGTH);
        boxAt(x, DECK_Y + 0.48f, 0.0f, 0.07f, 0.07f, 2.0f * DECK_HALF_LENGTH);
    }
    ramp(-1.0f);
    ramp(1.0f);
}

void Lake::draw() const {
    glPushAttrib(GL_CURRENT_BIT | GL_LINE_BIT | GL_ENABLE_BIT | GL_LIGHTING_BIT);
    glPushMatrix();
    glTranslatef(x_, 0.0f, z_);
    drawShore();
    drawBridge();
    glPopMatrix();
    glPopAttrib();
}

} // namespace team16
