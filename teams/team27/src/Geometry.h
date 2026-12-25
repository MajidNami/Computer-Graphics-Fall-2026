#pragma once
#include <citylab/CityLab.h>
#include <cmath>
#include <initializer_list>

namespace team27 {
using namespace citylab;
using Vec = glm::vec3;

// Matte metal, weathered concrete and painted equipment.
constexpr Vec steel{0.125f, 0.16f, 0.195f};
constexpr Vec graphite{0.225f, 0.27f, 0.315f};
constexpr Vec zinc{0.56f, 0.61f, 0.63f};
constexpr Vec concrete{0.42f, 0.445f, 0.45f};
constexpr Vec marineBlue{0.105f, 0.315f, 0.425f};
constexpr Vec glass{0.23f, 0.445f, 0.525f};
constexpr Vec water{0.075f, 0.335f, 0.385f};
constexpr Vec deepWater{0.055f, 0.26f, 0.305f};
constexpr Vec safetyOrange{0.96f, 0.385f, 0.065f};
constexpr Vec enamel{0.85f, 0.90f, 0.89f};
inline void paint(Vec c) { glColor3f(c.x,c.y,c.z); }

inline void beginAt(Vec p) {
    glPushMatrix();
    glTranslatef(p.x,p.y,p.z);
}

inline void box(Vec c, Vec center, Vec size) {
    beginAt(center);
    paint(c);
    glScalef(size.x,size.y,size.z);
    shapes::box(1,1,1);
    glPopMatrix();
}

inline void drum(Vec c, Vec base, float radius, float height, int sides = 32) {
    beginAt(base);
    paint(c);
    shapes::cylinder(radius,height,sides);
    glPopMatrix();
}

inline void vertex(Vec p) { glVertex3f(p.x,p.y,p.z); }

inline void normal(Vec a, Vec b, Vec c) {
    Vec n = glm::normalize(glm::cross(b-a,c-a));
    glNormal3f(n.x,n.y,n.z);
}

// Rotate (radius, height, 0) by Ry. Both ends of the profile lie on the axis.
inline Vec ringPoint(glm::vec2 p, int i) {
    float angle = glm::radians(i * 10.0f);
    return {p.x*std::cos(angle),p.y,-p.x*std::sin(angle)};
}

inline void vessel(Vec color, std::initializer_list<glm::vec2> profile) {
    paint(color);
    glNormal3f(0,1,0);
    glBegin(GL_TRIANGLES);
    for (auto p = profile.begin(); p+1 != profile.end(); ++p) {
        for (int i=0; i<36; ++i) {
            Vec a=ringPoint(*p,i), b=ringPoint(*p,i+1);
            Vec c=ringPoint(p[1],i+1), d=ringPoint(p[1],i);
            if (p->x > 0) {
                normal(a,b,c);
                vertex(a); vertex(b); vertex(c);
            }
            if (p[1].x > 0) {
                normal(a,c,d);
                vertex(a); vertex(c); vertex(d);
            }
        }
    }
    glEnd();
}

// A weatherproof lid with a pitched top. Cross section runs CCW in (z,y).
inline void lid() {
    const Vec a{-1,0,-1}, b{-1,0,1}, c{-1,0.24f,0}, dx{2,0,0};
    paint(safetyOrange);
    glNormal3f(0,1,0);
    glBegin(GL_TRIANGLES);
    normal(a,b,c);
    vertex(a); vertex(b); vertex(c);
    normal(a+dx,c+dx,b+dx);
    vertex(a+dx); vertex(c+dx); vertex(b+dx);
    glEnd();
    glBegin(GL_QUADS);
    const Vec edge[] = {a,b,c,a};
    for (int i=0; i<3; ++i) {
        Vec u=edge[i], v=edge[i+1];
        normal(u,u+dx,v+dx);
        vertex(u); vertex(u+dx); vertex(v+dx); vertex(v);
    }
    glEnd();
}
}  // namespace team27
