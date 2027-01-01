#pragma once

#include "Lighting.h"
#include "Surfaces.h"

namespace team19 {

struct Structure {
    float x, z, width, height, depth;
    vec3 accent;
};

namespace shadows {
using glm::vec2;
inline float turn(vec2 a, vec2 b, vec2 c) {
    return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
}

// A convex caster projects to one convex silhouette. A single fan prevents
// the repeated darkening that occurs when projecting each box face.
inline std::vector<vec2> hull(std::vector<vec2> pts) {
    std::sort(pts.begin(),pts.end(),[](vec2 a,vec2 b) {
        return a.x==b.x ? a.y<b.y : a.x<b.x;
    });
    std::vector<vec2> result;
    for (int pass=0;pass<2;++pass) {
        auto first=result.size();
        for (auto p : pts) {
            while (result.size()>=first+2 && turn(result[result.size()-2],result.back(),p)<=0)
                result.pop_back();
            result.push_back(p);
        }
        result.pop_back();
        std::reverse(pts.begin(),pts.end());
    }
    return result;
}

inline void clip(std::vector<vec2>& poly, int axis, float sign, float limit) {
    if (poly.empty()) return;
    std::vector<vec2> out;
    vec2 prev=poly.back();
    float a=limit-sign*prev[axis];
    for (auto p : poly) {
        float b=limit-sign*p[axis];
        if ((a>=0)!=(b>=0)) out.push_back(prev+(a/(a-b))*(p-prev));
        if (b>=0) out.push_back(p);
        a=b;
        prev=p;
    }
    poly.swap(out);
}

inline void cast(vec3 center, vec3 size, float yaw, vec3 source, bool point, float alpha) {
    std::vector<vec2> pts;
    const float s=std::sin(yaw/kDegrees), c=std::cos(yaw/kDegrees);
    for (float x : {-size.x/2,size.x/2}) for (float z : {-size.z/2,size.z/2}) {
        for (float y : {0.f,size.y}) {
            vec3 p=center+vec3(c*x+s*z,y,c*z-s*x);
            vec3 toLight=point ? source-p : source;
            if (toLight.y<=0) return;
            vec3 q=p-(p.y/toLight.y)*toLight;
            pts.emplace_back(q.x,q.z);
        }
    }
    auto poly=hull(pts);
    for (float side : {-1.f,1.f}) {
        clip(poly,0,side,39.97f);
        clip(poly,1,side,49.97f);
    }
    glColor4f(0.035f,0.065f,0.12f,alpha);
    glBegin(GL_TRIANGLE_FAN);
    for (auto p : poly) glVertex3f(p.x,0.055f,p.y);
    glEnd();
}

inline void ground(const std::array<Structure,3>& buildings, const Pose& van, vec3 sun, float dark) {
    State state(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    if (sun.y>0.001f) {
        float alpha=0.44f*ease(sun.y/0.18f);
        for (auto& b : buildings)
            cast({b.x,0,b.z},{b.width,b.height,b.depth},0,sun,false,alpha);
        cast(van.position,{2.5f,2.86f,5.55f},van.yaw,sun,false,alpha);
        cast({9.2f,0,32.5f},{1.15f,5.08f,0.77f},0,sun,false,alpha);
    }
    if (dark>0) {
        for (float side : {-1.f,1.f}) {
            cast({side*2.7f,0,-7},{0.5f,1.3f,0.5f},0,kLobby.position,true,0.52f*dark);
            cast({side*4.1f,0,-10.87f},{0.29f,3.25f,0.40f},0,kLobby.position,true,0.38f*dark);
        }
    }
}
} // namespace shadows
} // namespace team19
