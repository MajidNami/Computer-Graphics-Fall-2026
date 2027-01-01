#include "Plaza.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace team07 {
namespace {
using V = glm::vec3;
using Polygon = std::vector<V>;
// shortcut: shadows land on the flat plaza, split receivers if terrain height changes.
constexpr float receiver = .044f;

void light(GLenum id, V p, V tint, float intensity, float falloff, bool ambient) {
    const glm::vec4 position(p, 1), diffuse(tint * intensity, 1), specular(tint * (.86f * intensity), 1);
    const glm::vec4 bounce(tint * (ambient ? .19f * intensity : 0.f), 1);
    glEnable(id);
    glLightfv(id, GL_POSITION, &position.x);
    glLightfv(id, GL_AMBIENT, &bounce.x);
    glLightfv(id, GL_DIFFUSE, &diffuse.x);
    glLightfv(id, GL_SPECULAR, &specular.x);
    glLightf(id, GL_CONSTANT_ATTENUATION, 1);
    glLightf(id, GL_LINEAR_ATTENUATION, 0);
    glLightf(id, GL_QUADRATIC_ATTENUATION, falloff);
}

// Clip on the CPU as the checker measures geometry before the city's clip planes.
void shadow(Polygon shape, const citylab::PlotInfo& plot, V source, bool point, float opacity) {
    for (V& p : shape) {
        const V ray = point ? source - p : source;
        p -= ray * ((p.y - receiver) / ray.y);
    }
    const float w = plot.width * .5f, d = plot.depth * .5f;
    Polygon output;
    for (const V& plane : {V{1, 0, w}, V{-1, 0, w}, V{0, 1, d}, V{0, -1, kPlazaFront}}) {
        if (shape.empty()) return;
        output.clear();
        const auto distance = [&](V p) { return plane.x * p.x + plane.y * p.z + plane.z; };
        V a = shape.back();
        float da = distance(a);
        for (V b : shape) {
            const float db = distance(b);
            if ((da < 0) != (db < 0)) output.push_back(glm::mix(a, b, da / (da - db)));
            if (db >= 0) output.push_back(b);
            a = b;
            da = db;
        }
        shape.swap(output);
    }
    glColor4f(.014f, .026f, .058f, opacity);
    glBegin(GL_TRIANGLE_FAN);
    for (V p : shape) glVertex3f(p.x, receiver, p.z);
    glEnd();
}

void towerShadow(const Tower& tower, const citylab::PlotInfo& plot, V sun, float opacity, bool mark) {
    const float x = tower.position.x, z = tower.position.z, r = kTowerHalfWidth;
    const float h = roofHeight(tower.north);
    const V corners[] = {{x - r, h, z + r}, {x + r, h, z + r}, {x + r, h, z - r}, {x - r, h, z - r}};
    shadow({corners[0], corners[1], corners[2], corners[3]}, plot, sun, false, opacity);
    const V down{0, h - receiver, 0};
    // Only the two sun-facing walls fill the gap between roof shadow and footprint.
    for (int i : {sun.x > 0 ? 1 : 3, sun.z > 0 ? 0 : 2}) {
        const V a = corners[i], b = corners[(i + 1) % 4];
        shadow({a, b, b - down, a - down}, plot, sun, false, opacity);
    }
    if (mark) {
        const V p = corners[1] - sun * ((h - receiver) / sun.y);
        if (std::abs(p.x) < plot.width / 2 - .4f && p.z < kPlazaFront - .4f && p.z > -plot.depth / 2 + .4f)
            marker(p, .33f);
    }
}
}  // namespace

void illuminate(const Motion& m, const Views& views, const std::array<Tower, 2>& towers, float night) {
    if (night <= 0) return;
    const bool ambient = !views.noAmbient;
    light(GL_LIGHT1, lantern, {1, .70f, .37f}, 2.3f * night, .036f, ambient);
    for (const auto& tower : towers) {
        const V p{tower.position.x, 2.78f, tower.position.z + kTowerHalfWidth + 2.33f};
        light(tower.north ? GL_LIGHT2 : GL_LIGHT3, p, tower.north ? V{.40f, .81f, 1} : V{1, .68f, .34f},
              1.8f * night, .07f, ambient);
    }
    light(GL_LIGHT4, m.courier, {.22f, .76f, 1}, 4.3f * night, .017f, ambient);
    const V direction{views.spot == 1 ? .46f : 0, -1, 0};
    glLightfv(GL_LIGHT4, GL_SPOT_DIRECTION, &direction.x);
    glLightf(GL_LIGHT4, GL_SPOT_CUTOFF, views.spot == 2 ? 14.f : 29.f);
    glLightf(GL_LIGHT4, GL_SPOT_EXPONENT, views.spot == 3 ? 64.f : 5.f);
}

void drawShadows(const citylab::Context& ctx, const std::array<Tower, 2>& towers, const V& aircraft,
                 const Motion& m, const Views& views, float night) {
    const auto& plot = ctx.plot();
    const V sun = ctx.frame().sunDirection;
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glNormal3f(0, 1, 0);
    if (sun.y > .001f) {
        const float opacity = .43f * std::min(1.f, sun.y * 6);
        for (const auto& t : towers) towerShadow(t, plot, sun, opacity, views.markers);
        const V body{aircraft.x, 2.3f, aircraft.z};
        shadow({body + V{0, 0, 8.35f}, body + V{1.43f, 0, 4.63f}, body + V{1.46f, 0, -4.18f},
                body + V{0, 0, -8.92f}, body + V{-1.46f, 0, -4.18f}, body + V{-1.43f, 0, 4.63f}}, plot, sun, false, opacity);
        const V right = glm::normalize(glm::cross(V{0, 1, 0}, m.direction));
        const V up = glm::cross(m.direction, right);
        for (float s : {-1.f, 1.f}) {
            shadow({body + V{s * 1.46f, 0, 1.35f}, body + V{s * 8.07f, 0, -2.99f},
                    body + V{s * 8.07f, 0, -4.67f}, body + V{s * 1.46f, 0, -2.61f}}, plot, sun, false, opacity);
            shadow({m.courier + 2.2f * m.direction, m.courier + 1.84f * s * right + .38f * up - 1.66f * m.direction,
                    m.courier - m.direction}, plot, sun, false, opacity);
        }
    }
    if (night > 0) {
        // The bench beside the lantern projects its seat and back onto the terrace.
        for (float x : {-8.f, -10.8f}) {
            shadow({{x - .32f, .5f, 9.7f}, {x + .32f, .5f, 9.7f}, {x + .32f, .5f, 12.3f},
                    {x - .32f, .5f, 12.3f}}, plot, lantern, true, .58f * night);
            shadow({{x - .32f, .5f, 9.7f}, {x - .43f, 1, 9.7f}, {x - .43f, 1, 12.3f},
                    {x - .32f, .5f, 12.3f}}, plot, lantern, true, .58f * night);
        }
    }
    glPopAttrib();
}
}  // namespace team07
