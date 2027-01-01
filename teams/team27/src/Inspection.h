#pragma once
#include "Geometry.h"
#include <algorithm>
#include <array>

namespace team27 {
struct Cubic {
    Vec a,b,c,d;
    // de Casteljau: the last edge also gives B'(u) = 3 (right - left).
    Vec point(float u, Vec* tangent=nullptr) const {
        Vec ab=a+(b-a)*u, bc=b+(c-b)*u, cd=c+(d-c)*u;
        Vec left=ab+(bc-ab)*u, right=bc+(cd-bc)*u;
        if (tangent) *tangent=3.f*(right-left);
        return left+(right-left)*u;
    }
};

class Patrol {
    static constexpr int count=6, samples=100;
    std::array<Cubic,count> curves{};
    std::array<float,count*samples+1> distance{};
    Vec position{};
    float yaw=0, rotor=0;
public:
    bool guides=false;
    Patrol() {
        // Uniform closed Catmull-Rom. Both handles at a knot use the same tangent.
        constexpr Vec knot[count]={{0,10,24},{23,10,14},{23,10,-11},
                                   {0,10,-19},{-23,10,-11},{-23,10,14}};
        for (int i=0; i<count; ++i) {
            Vec prev=knot[(i+count-1)%count], a=knot[i];
            Vec d=knot[(i+1)%count], next=knot[(i+2)%count];
            curves[i]={a,a+(d-prev)/6.f,d-(next-a)/6.f,d};
            Vec last=a;
            for (int j=1; j<=samples; ++j) {
                Vec p=curves[i].point(float(j)/samples);
                int k=i*samples+j;
                distance[k]=distance[k-1]+glm::length(p-last);
                last=p;
            }
        }
    }
    void update(double time) {
        // Invert the cumulative chord lengths to travel at 5 metres/second.
        float s=static_cast<float>(std::fmod(5*time,distance.back()));
        auto end=std::lower_bound(distance.begin()+1,distance.end(),s);
        int k=static_cast<int>(end-distance.begin())-1;
        float fraction=(s-distance[k])/(distance[k+1]-distance[k]);
        float u=(k%samples+fraction)/samples;
        Vec tangent;
        position=curves[k/samples].point(u,&tangent);
        yaw=glm::degrees(std::atan2(tangent.x,tangent.z)); // nose along +z
        rotor=static_cast<float>(std::fmod(time*1440,360.0));
    }
    void drawGuides() const {
        glPushAttrib(GL_ENABLE_BIT | GL_LINE_BIT | GL_POINT_BIT | GL_CURRENT_BIT);
        glDisable(GL_LIGHTING);
        glLineWidth(2);
        for (const Cubic& curve : curves) {
            paint(safetyOrange);
            glBegin(GL_LINE_STRIP);
            vertex(curve.a); vertex(curve.b); vertex(curve.c); vertex(curve.d);
            glEnd();
            glPointSize(8);
            glBegin(GL_POINTS);
            vertex(curve.a); vertex(curve.b); vertex(curve.c);
            glEnd();
            paint({0.18f,1,1});
            glBegin(GL_LINE_STRIP);
            for (int i=0; i<=samples; ++i) vertex(curve.point(float(i)/samples));
            glEnd();
        }
        beginAt(curves[0].point(0.5f));
        paint({1,0.9f,0.05f});
        shapes::sphere(0.48f,12,8);
        glPopMatrix();
        glPopAttrib();
    }
    void draw() const {
        if (guides) drawGuides();
        beginAt(position);
        glRotatef(yaw,0,1,0);
        box(steel,{},{1.1f,0.5f,1.65f});
        box(enamel,{0,0.26f,0},{1.2f,0.22f,1.7f});
        box(safetyOrange,{0,0.04f,0.86f},{1.13f,0.63f,0.32f});
        box(marineBlue,{0,-0.36f,0.65f},{0.5f,0.4f,0.5f});
        box(glass,{0,-0.36f,0.92f},{0.33f,0.28f,0.08f});
        for (float x : {-1.f,1.f}) {
            box(steel,{x*0.49f,-0.54f,0},{0.09f,0.09f,1.6f});
            for (float z : {-1.f,1.f}) {
                box(zinc,{x*0.49f,-0.37f,z*0.5f},{0.08f,0.35f,0.08f});
                beginAt({0,0,z*0.42f});
                glRotatef(-x*z*30,0,1,0);
                box(steel,{x*0.8f,0,0},{1.6f,0.2f,0.21f});
                glTranslatef(x*1.6f,0,0);
                drum(safetyOrange,{},0.23f,0.38f,12);
                glRotatef(x*z*rotor,0,1,0);
                box(graphite,{0,0.43f,0},{1.9f,0.1f,0.14f});
                for (float tip : {-0.9f,0.9f})
                    box(enamel,{tip,0.43f,0},{0.16f,0.11f,0.15f});
                glPopMatrix();
            }
        }
        glPopMatrix();
    }
};
}  // namespace team27
