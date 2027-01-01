#include "CampusGeometry.h"
#include "Constellations.h"
#include "Flight.h"

namespace team01 {
using namespace mesh;
namespace {
void vertex(glm::vec3 v) {
    glVertex3f(v.x, v.y, v.z);
}
void markers(glm::vec3 p, float radius, int slices = 6, int stacks = 3) {
    glPushMatrix();
    glTranslatef(p.x, p.y, p.z);
    citylab::shapes::sphere(radius, slices, stacks);
    glPopMatrix();
}
void drawControlPoint(glm::vec3 p) {
    constexpr float r = .14f;
    constexpr glm::vec3 corners[] = {{r,0,0}, {0,0,r}, {-r,0,0}, {0,0,-r}};
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < 4; ++i) {
        const auto a = p + corners[i], b = p + corners[(i + 1) % 4];
        vertex(p + glm::vec3{0,r,0});
        vertex(b);
        vertex(a);
        vertex(p - glm::vec3{0,r,0});
        vertex(a);
        vertex(b);
    }
    glEnd();
}
}  // namespace
void drawCourtInstrument(const PlotLayout& p) {
    glPushMatrix();
    glTranslatef(p.courtX, 0, p.courtZ + 4.4f);
    // A flush eye-shaped medallion identifies the intended viewpoint.
    tint(navy);
    disk(0, .135f, 0, .48f, 32);
    tint(bronze);
    ring(.44f, .48f, .14f, 32);
    for (float side : {-1.f, 1.f}) {
        for (int segment = 0; segment < 10; ++segment) {
            float a = segment / 10.f, b = (segment + 1) / 10.f;
            stroke(.62f*(a-.5f), side*.12f*std::sin(pi*a),
                   .62f*(b-.5f), side*.12f*std::sin(pi*b), .145f, .023f);
        }
        // Open sight with two gilt corner brackets; keep the middle walkable.
        const float x = side*.73f;
        tint(bronze);
        box(x, .92f, -1.65f, .035f, 1.60f, .035f);
        box(x-side*.078f, 1.72f, -1.65f, .19f, .042f, .042f);
    }
    tint(teal);
    disk(0,.15f,0,.084f,16);
    const auto& swan = constellations.back();
    for (int i = 0; i < swan.count; ++i) {
        float depth = 3.0f + .56f * i;
        auto s = swan.stars[i];
        glm::vec3 point{s.x * .32f * depth, 1.7f + s.y * .21f * depth, -depth};
        tint(bronze);
        box(point.x, point.y * .5f, point.z, .022f, point.y, .022f);
        // Each star sits in its own dark enamel bezel.
        tint(navy);
        markers(point, .028f * depth);
        glColor3f(.98f, .80f, .40f);
        markers(point + glm::vec3(0, 0, .020f * depth), .020f * depth);
    }
    // Floating fragments meet in projection only from the floor mark.
    for (int i = 0; i < swan.linkCount; ++i) {
        const auto edge = swan.links[i];
        for (int half = 0; half < 2; ++half) {
            float depth = 3.f + .56f * (half ? edge.y : edge.x);
            auto a = glm::mix(swan.stars[edge.x], swan.stars[edge.y], half ? .52f : .03f);
            auto b = glm::mix(swan.stars[edge.x], swan.stars[edge.y], half ? .97f : .48f);
            auto normal = glm::normalize(glm::vec2{-(b.y - a.y), b.x - a.x}) * .012f;
            glColor3f(.88f, .65f, .30f);
            glBegin(GL_QUADS);
            glNormal3f(0, 0, 1);
            for (auto q : {a - normal, b - normal, b + normal, a + normal})
                glVertex3f(q.x * .32f * depth, 1.7f + q.y * .21f * depth, -depth);
            glEnd();
        }
    }
    glPopMatrix();
}
void drawRail(const Flight& f) {
    tint(bronze);
    for (const auto& c : f.curves) {
        glBegin(GL_QUAD_STRIP);
        glNormal3f(0, 1, 0);
        for (int i = 0; i <= 24; ++i) {
            float t = i / 24.f;
            auto p = c.point(t), v = glm::normalize(c.tangent(t));
            glm::vec3 side{v.z * .07f, 0, -v.x * .07f};
            vertex(p + side);
            vertex(p - side);
        }
        glEnd();
        box(c.a.x, c.a.y * .5f, c.a.z, .085f, c.a.y, .085f);
    }
}
void drawFlight(const Flight& f) {
    float u = std::min(f.parameter(), 5.99999f);
    auto& curve = f.curves[static_cast<int>(u)];
    float t = u - static_cast<int>(u);
    auto p = curve.point(t), v = curve.tangent(t);
    glPushMatrix();
    glTranslatef(p.x, p.y, p.z);
    glRotatef(std::atan2(v.x, v.z) * 180.f / pi, 0, 1, 0);
    tint(navy);
    box(0, .35f, 0, .68f, .60f, 1.6f);
    tint(bronze);
    box(0, .45f, .81f, .46f, .28f, .12f);
    tint(teal);
    box(0, .67f, 0, .53f, .07f, 1.44f);
    glPopMatrix();
    if (f.guides) {
        glPushAttrib(GL_LIGHTING_BIT);
        glDisable(GL_LIGHTING);
        for (const auto& c : f.curves) {
            glColor3f(.28f, .95f, .95f);
            glBegin(GL_LINE_STRIP);
            for (int i = 0; i <= 32; ++i) vertex(c.point(i / 32.f) + glm::vec3(0, .12f, 0));
            glEnd();
            tint(bronze);
            glBegin(GL_LINE_STRIP);
            for (auto q : {c.a, c.b, c.c, c.d}) vertex(q + glm::vec3(0, .18f, 0));
            glEnd();
            for (auto q : {c.a, c.b, c.c}) drawControlPoint(q);
        }
        glColor3f(1, .54f, .18f);
        markers(f.curves[0].point(.5f), .21f, 8, 4);
        glPopAttrib();
    }
}
void drawDust(const Flight& f) {
    // Replace the right-hand satellite on the gallery's rear exhibit counter.
    glPushMatrix();
    glTranslatef(9.8f, 1.63f, -8.42f);
    glRotatef(-31, 0, 1, 0);
    tint(navy);
    box(0, .35f, -.19f, 2.12f, .85f, .08f);
    tint(bronze);
    box(0, -.055f, 0, 2.14f, .11f, .48f);
    glTranslatef(-.68f, .25f, 0);
    tint(limestone);
    markers({0, 0, 0}, .17f);
    glPushAttrib(GL_LIGHTING_BIT);
    glDisable(GL_LIGHTING);
    glBegin(GL_TRIANGLES);
    glNormal3f(0,0,1);
    for (const auto& d : f.dust) {
        float u = d.age / d.life, r = .019f - .012f * u;
        glColor3f(.97f - .51f * u, .81f - .25f * u, .59f + .24f * u);
        vertex(d.position + glm::vec3(-r, -r, 0));
        vertex(d.position + glm::vec3(r, -r, 0));
        vertex(d.position + glm::vec3(0, r, 0));
    }
    glEnd();
    glPopAttrib();
    glPopMatrix();
}
}  // namespace team01
