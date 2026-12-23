#pragma once
#include "Motion.h"
#include <glm/glm.hpp>

namespace team22 {
inline float transition(float t,float a,float b) { return eased((t-a)/(b-a)); }
inline float finitePhase(double seconds,float period) {
    return float(std::fmod(std::isfinite(seconds)?std::max(0.0,seconds):0.0,period));
}
// Coordinates are plot-local. A short approach from the charging aisle and
// reverse out of the bay use the same clear lane, without teleportation.
struct EvCycle {
    static constexpr float x=21.f, parkedZ=.35f, approachZ=8.65f, period=55.f;
    float z=approachZ, wheel=0, door=0, charge=27, walkPhase=0, stand=0;
    bool driverVisible=false, connected=false, moving=false;
    glm::vec3 driver{}, grip{}, hand{};
    float yaw=0;
    static EvCycle at(double seconds) {
        const float t=finitePhase(seconds,period);
        EvCycle p;
        const float in=transition(t,0,6), out=transition(t,49,55);
        p.z=glm::mix(approachZ,parkedZ,in*(1-out));
        p.wheel=(approachZ-p.z)/.327f*57.2957795f;
        p.moving=(t<6 || t>49);
        p.door=65.f*(transition(t,6,7.2f)*(1-transition(t,9.3f,10.4f))+
                      transition(t,44.5f,45.5f)*(1-transition(t,47.5f,48.5f)));
        // Driver steps out of the left door and walks around the front, not through the vehicle.
        constexpr glm::vec3 seat{x-.65f,.033f,.62f}, left{x-1.65f,.033f,.62f},
                             leftFront{x-1.65f,.033f,-2.70f}, frontRight{x+1.53f,.033f,-2.70f},
                             charger{x+.97f,.033f,-5.20f}, plug{x+1.48f,.033f,-.99f};
        const auto mixSeg=[&](glm::vec3 a,glm::vec3 b,float start,float end) {
            return glm::mix(a,b,transition(t,start,end));
        };
        p.driverVisible=t>=7.2f && t<47.5f;
        p.stand=transition(t,7.2f,9.3f)*(1-transition(t,45.5f,47.5f));
        if(t<9.3f){p.driver=mixSeg(seat,left,7.2f,9.3f);p.yaw=-90;}
        else if(t<13){p.driver=mixSeg(left,leftFront,10.4f,13);p.yaw=180;}
        else if(t<15.5f){p.driver=mixSeg(leftFront,frontRight,13,15.5f);p.yaw=90;}
        else if(t<18){p.driver=mixSeg(frontRight,charger,15.5f,18);p.yaw=180;}
        else if(t<20){p.driver=charger;p.yaw=-140;}
        else if(t<23.5f){p.driver=mixSeg(charger,plug,20,23.5f);p.yaw=0;}
        else if(t<32){p.driver=plug;p.yaw=-90;}
        else if(t<34.5f){p.driver=mixSeg(plug,charger,32,34.5f);p.yaw=180;}
        else if(t<35.5f){p.driver=charger;p.yaw=-140;}
        else if(t<38.5f){p.driver=mixSeg(charger,frontRight,35.5f,38.5f);p.yaw=0;}
        else if(t<41.5f){p.driver=mixSeg(frontRight,leftFront,38.5f,41.5f);p.yaw=-90;}
        else if(t<44.5f){p.driver=mixSeg(leftFront,left,41.5f,44.5f);p.yaw=0;}
        else {p.driver=mixSeg(left,seat,45.5f,47.5f);p.yaw=90;}
        // Turn smoothly around each path corner instead of snapping the heading.
        struct Heading {float time, angle;};
        constexpr Heading headings[]={{0,-90},{9.5f,-90},{10.4f,-180},{12.7f,-180},
            {13.3f,-270},{15.2f,-270},{15.8f,-180},{17.7f,-180},{18.4f,-140},
            {19.6f,-140},{20.4f,0},{23.1f,0},{23.8f,-90},{31.7f,-90},{32.3f,-180},
            {34.2f,-180},{34.8f,-140},{35.2f,-140},{35.8f,0},{38.2f,0},{38.8f,-90},
            {41.2f,-90},{41.8f,0},{45.f,0},{45.6f,90},{55,90}};
        for(unsigned i=1;i<sizeof(headings)/sizeof(headings[0]);++i) {
            if(t<=headings[i].time) {
                p.yaw=glm::mix(headings[i-1].angle,headings[i].angle,
                               transition(t,headings[i-1].time,headings[i].time));
                break;
            }
        }
        const float carrying=transition(t,19,20)*(1-transition(t,34.5f,35.5f));
        const float inserted=transition(t,23.5f,24.5f)*(1-transition(t,31,32));
        constexpr glm::vec3 dock{x+.51f,1.08f,-5.64f}, port{x+1.08f,.755f,-.99f};
        const glm::vec3 carry=p.driver+glm::vec3{-.30f,.93f,-.19f};
        p.grip=glm::mix(dock,carry,carrying);
        p.grip=glm::mix(p.grip,port,inserted);
        const float reaching=transition(t,18,19)*(1-transition(t,35.5f,36));
        // Hand returns to the side during charging, plug remains seated.
        const float held=reaching*(1-transition(t,24.5f,25.2f)+transition(t,30.2f,31));
        const float r=p.yaw*.01745329252f;
        const glm::vec3 rest=p.driver+glm::vec3{-.27f*std::cos(r)+.02f*std::sin(r),.80f,
                                                .27f*std::sin(r)+.02f*std::cos(r)};
        p.hand=glm::mix(rest,p.grip,held);
        p.connected=t>=24.5f && t<=31.f;
        p.charge=27+53*std::clamp((t-24.5f)/6.5f,0.f,1.f);
        p.walkPhase=std::sin(t*12.f)*.12f;
        if(t<7.2f || (t>9.3f&&t<10.4f) || (t>=18&&t<20) || (t>=23.5f&&t<32) || (t>=34.5f&&t<35.5f) || t>=44.5f) p.walkPhase=0;
        return p;
    }
};
struct TankerCycle {
    static constexpr float x=-27.65f, approachZ=-2.f, stopZ=-21.8f, period=36.f;
    float z=approachZ, gate=0, transfer=0, hose=0, wheel=0;
    bool reversing=false, pumping=false;
    static TankerCycle at(double seconds) {
        const float t=finitePhase(seconds,period);
        TankerCycle p;
        p.z=glm::mix(approachZ,stopZ,transition(t,3,11)*(1-transition(t,26,34)));
        p.gate=78.f*(transition(t,0,2.4f)*(1-transition(t,11,13.4f))+
                     transition(t,23,25.4f)*(1-transition(t,34,36)));
        p.hose=transition(t,13.4f,15.4f)*(1-transition(t,21,23));
        p.transfer=std::clamp((t-15.4f)/5.6f,0.f,1.f);
        p.pumping=t>=15.4f && t<21;
        p.reversing=t>=26 && t<34;
        p.wheel=(approachZ-p.z)/.46f*57.2957795f;
        return p;
    }
};
void drawEvService(const EvCycle& pose);
void drawTankerService(const TankerCycle& pose);
}
