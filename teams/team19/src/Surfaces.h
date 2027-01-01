#pragma once

#include <array>
#include <vector>
#include <citylab/CityLab.h>
#include "Motion.h"

namespace team19 {

struct SurfacePoint {
    vec3 p, n;
    glm::vec2 uv;
};

inline void vertex(vec3 p) { glVertex3f(p.x, p.y, p.z); }
inline void normal(vec3 n) { glNormal3f(n.x, n.y, n.z); }

// Store line segments until after glEnd. Hard edges can have several
// different normals at a single position, one for each incident face.
struct NormalLines {
    bool visible = false;
    std::vector<vec3> lines;

    void add(vec3 p, vec3 n, float length) {
        if (!visible) return;
        lines.push_back(p);
        lines.push_back(p + length*n);
    }

    void flush() {
        if (lines.empty()) return;
        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT);
        glDisable(GL_LIGHTING);
        glDisable(GL_TEXTURE_2D);
        glColor3f(1,0.12f,0.55f);
        glLineWidth(1.6f);
        glBegin(GL_LINES);
        for (auto p : lines) vertex(p);
        glEnd();
        glPopAttrib();
        lines.clear();
    }
};

struct Grid {
    int rows, cols;
    std::vector<SurfacePoint> samples;
    Grid(int m, int n) : rows(m), cols(n), samples((m+1)*(n+1)) {}
    SurfacePoint& at(int i, int j) { return samples[i*(cols+1)+j]; }

    void draw(bool flat, NormalLines& debug) const {
        glBegin(GL_TRIANGLES);
        auto triangle = [&](int a, int b, int c) {
            if (flat) normal(glm::normalize(glm::cross(samples[b].p-samples[a].p,
                                                      samples[c].p-samples[a].p)));
            for (int k : {a,b,c}) {
                const auto& s = samples[k];
                if (!flat) normal(s.n);
                glTexCoord2f(s.uv.x,s.uv.y);
                vertex(s.p);
            }
        };
        for (int i=0; i<rows; ++i) for (int j=0; j<cols; ++j) {
            int a = i*(cols+1)+j, b = a+cols+1;
            triangle(a,b,b+1);
            triangle(a,b+1,a+1);
        }
        glEnd();
        if (debug.visible) {
            for (const auto& s : samples) debug.add(s.p,s.n,0.32f);
            debug.flush();
        }
    }
};

// Traverse the turned stone basin from foot to lip to inner wall.
// d(profile) cross d(azimuth) points outwards. The last ring column
// duplicates column zero exactly, with a different U for the UV seam.
inline Grid basinMesh() {
    constexpr std::array<glm::vec2,10> profile{{
        {2.86f,0.04f},{3.04f,0.12f},{3.10f,0.22f},{3.06f,0.35f},{2.96f,0.47f},
        {2.94f,0.57f},{2.87f,0.64f},{2.72f,0.64f},{2.63f,0.56f},{2.59f,0.42f}
    }};
    constexpr int steps = 40;
    Grid g(int(profile.size())-1, steps);
    float arc = 0;
    for (int i=0; i<=g.rows; ++i) {
        if (i) arc += glm::length(profile[i]-profile[i-1]);
        auto tangent = glm::normalize(profile[std::min(i+1,g.rows)]-profile[std::max(i-1,0)]);
        for (int j=0; j<=steps; ++j) {
            float angle = 2*kPi*(j%steps)/steps, c = std::cos(angle), s = std::sin(angle);
            g.at(i,j) = {{profile[i].x*c,profile[i].y,profile[i].x*s},
                         {tangent.y*c,-tangent.x,tangent.y*s},
                         {20.f*j/steps,arc/0.9f}};
        }
    }
    return g;
}

inline std::array<float,4> basis(float t) {
    float q = 1-t;
    return {q*q*q,3*t*q*q,3*t*t*q,t*t*t};
}
inline std::array<float,4> derivative(float t) {
    float q = 1-t;
    return {-3*q*q,3*q*q-6*t*q,6*t*q-3*t*t,3*t*t};
}

// u goes from wall to street. v runs left to right. Columns 2,3,4
// have identical heights and equal spacing, matching both derivatives.
inline SurfacePoint roofPoint(int patch, float u, float v) {
    constexpr float heights[] = {3,3,4.4f,4.4f,4.4f,3,3};
    constexpr float rise[] = {0,0.3f,-0.25f,0};
    const auto bu=basis(u), bv=basis(v), du=derivative(u), dv=derivative(v);
    vec3 p(0), su(0), sv(0);
    for (int i=0;i<4;++i) for (int j=0;j<4;++j) {
        int col = 3*patch+j;
        const vec3 control{2.f*col-6,heights[col]+rise[i],5.f*i/3};
        p += bu[i]*bv[j]*control;
        su += du[i]*bv[j]*control;
        sv += bu[i]*dv[j]*control;
    }
    return {p,glm::normalize(glm::cross(su,sv)),{3*(patch+v),2.5f*u}};
}

inline Grid roofMesh(int patch) {
    Grid g(12,12);
    for (int i=0;i<=g.rows;++i) for (int j=0;j<=g.cols;++j)
        g.at(i,j) = roofPoint(patch,float(i)/g.rows,float(j)/g.cols);
    return g;
}

} // namespace team19
