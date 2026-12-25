#pragma once
#include "Motion.h"
#include <glm/glm.hpp>

namespace team22 {
// All positions are relative to the dispenser in metres; the nozzle grip is
// the common anchor for the hand, nozzle and hose, so they cannot drift apart.
struct RefuelPose {
    glm::vec3 body{}, hand{}, grip{};
    float yaw=90, nozzleYaw=0, nozzleTilt=0, liters=0, stride=0;
    bool pumping=false;
    static constexpr float cycleSeconds=20.f;
    static RefuelPose at(double seconds) {
        const double time=std::isfinite(seconds)?std::max(0.0,seconds):0.0;
        const float t=float(std::fmod(time,cycleSeconds));
        const int cycle=int(std::fmod(std::floor(time/cycleSeconds),3.0));
        const float target=36.f+6.f*cycle;
        constexpr glm::vec3 dock{-.66f,1.10f,.13f}, withdrawn{-.94f,1.10f,.13f};
        constexpr glm::vec3 atPump{-1.18f,.024f,-.115f}, atCar{-1.50f,.024f,1.34f};
        constexpr glm::vec3 ready{-1.86f,.86f,1.095f}, inserted{-2.05f,.856f,1.095f};
        const auto blend=[](float t,float a,float b){return eased((t-a)/(b-a));};
        // Walk between the pump and car while keeping to the car side of the bollard.
        const float walk=blend(t,3.2f,5.2f)*(1-blend(t,15.2f,17.2f));
        RefuelPose p;
        p.body=glm::mix(atPump,atCar,walk);
        p.body.x-=.33f*std::sin(3.14159265f*walk);
        p.yaw=t<15.2f ? 90-180*walk : -270+180*walk;
        const float step=std::sin(3.14159265f*2.f*4.f*walk);
        p.stride=.11f*step*std::sin(3.14159265f*walk);
        const float release=blend(t,2.5f,3.2f)*(1-blend(t,17.2f,17.9f));
        const float insert=blend(t,5.2f,6.f)*(1-blend(t,14.f,15.2f));
        p.grip=glm::mix(dock,withdrawn,release);
        p.grip=glm::mix(p.grip,ready,walk);
        const float angle=p.yaw*3.14159265f/180.f;
        const glm::vec3 carried=p.body+glm::vec3{-.245f*std::cos(angle)+.40f*std::sin(angle),.90f,
                                                 .245f*std::sin(angle)+.40f*std::cos(angle)};
        p.grip=glm::mix(p.grip,carried,std::sin(3.14159265f*walk));
        p.grip=glm::mix(p.grip,inserted,insert);
        p.nozzleTilt=-90.f*(1-release);
        // Keep the spout pointed toward the vehicle during insertion.
        p.nozzleYaw=t<15.2f ? 180.f*(1-walk) : -180.f*(1-walk);
        const float pull=blend(t,1.1f,2.5f)*(1-blend(t,17.9f,19.f));
        const float rad=p.yaw*3.14159265f/180.f;
        const glm::vec3 rest=p.body+glm::vec3{-.27f*std::cos(rad)+.06f*std::sin(rad),.78f,
                                              .27f*std::sin(rad)+.06f*std::cos(rad)};
        p.hand=glm::mix(rest,p.grip,pull);
        p.pumping=t>=6.f && t<14.f;
        // Meter only increases while the spout is seated; retain the final reading
        // until the next simulated transaction starts.
        p.liters=target*std::clamp((t-6.f)/8.f,0.f,1.f);
        return p;
    }
};
}
