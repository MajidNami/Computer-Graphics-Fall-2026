#pragma once
#include "Geometry.h"
#include <array>
#include <random>

namespace team27 {
// Coordinates relative to the centre of the first filter bed.
class Backwash {
    struct Drop {
        Vec position, velocity;
        float age, life;
    };
    std::array<Drop,320> drops{};
    std::mt19937 random{27};
    double remainder=0;
    static constexpr float step=0.01f;

    static Vec nozzle(int i) { return {-8.1f+4*(i%5),2.42f,0}; }
    float range(float low, float high) {
        return std::uniform_real_distribution<float>(low,high)(random);
    }
    void emit(Drop& d, int i) {
        float angle=glm::radians(range(13,22));
        float azimuth=glm::radians(range(-12,12)+(i%2 ? 180 : 0));
        Vec direction{std::sin(angle)*std::sin(azimuth),std::cos(angle),
                      std::sin(angle)*std::cos(azimuth)};
        d={nozzle(i),direction*range(4.5f,5.6f),0,range(1.05f,1.35f)};
    }
    void advance(Drop& d, int i) {
        Vec acceleration=Vec{0.25f,-9.81f,0}-0.35f*d.velocity;
        d.position+=step*d.velocity;
        d.velocity+=step*acceleration;
        d.age+=step;
        if (d.age>=d.life || d.position.y<=1.06f) emit(d,i);
    }
public:
    void reset() {
        random.seed(27);
        remainder=0;
        for (int i=0; i<int(drops.size()); ++i) {
            emit(drops[i],i);
            // Stagger the initial ages so the spray is already continuous on F8.
            for (int j=0; j<i%100; ++j) advance(drops[i],i);
        }
    }
    void update(float dt) {
        remainder+=dt;
        while (remainder>=step) {
            for (int i=0; i<int(drops.size()); ++i) advance(drops[i],i);
            remainder-=step;
        }
    }
    void draw() const {
        for (int i=0; i<5; ++i)
            drum(zinc,nozzle(i)-Vec{0,0.2f,0},0.14f,0.2f,10);
        glBegin(GL_TRIANGLES);
        for (const Drop& d : drops) {
            float age=d.age/d.life;
            paint(Vec{0.34f,0.83f,1}*(1-age)+enamel*age);
            float r=0.085f-0.045f*age;
            Vec p=d.position, dy{0,1.5f*r,0}, dx{r,0,0}, dz{0,0,r};
            Vec ring[]={p+dx,p-dz,p-dx,p+dz,p+dx};
            for (int j=0; j<4; ++j) {
                Vec a=ring[j], b=ring[j+1];
                normal(a,b,p+dy);
                vertex(a); vertex(b); vertex(p+dy);
                normal(b,a,p-dy);
                vertex(b); vertex(a); vertex(p-dy);
            }
        }
        glEnd();
    }
};
}  // namespace team27
