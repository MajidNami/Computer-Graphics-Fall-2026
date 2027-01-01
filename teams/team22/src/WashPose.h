#pragma once
#include "Motion.h"
#include <array>
#include <cmath>

namespace team22 {
struct WashPose {
    static constexpr float pi = 3.14159265358979323846f;
    static constexpr float fanPeriodSeconds=4.f, brushDegreesPerSecond=180.f;
    float shoulder=0, elbow=0, brush=0, lift=0;
    bool spraying=false, drying=false;
    std::array<float,4> fans{};
    static WashPose at(double washSeconds,float lift) {
        WashPose p;
        p.lift=lift;
        const bool present=washSeconds>=0;
        const float t=present?float(washSeconds):0.f;
        p.spraying=present && t<8.5f;
        p.drying=present && t>=8.5f && t<12.f;
        // Lower from a high travel-safe pose, sweep across the roof, then lift.
        const float engagement=present?eased(t/1.5f)*(1-eased((t-7.f)/1.5f)):0;
        const float sweep=.5f-.5f*std::cos(2*pi*std::max(0.f,t-1.5f)/4.5f);
        const float targetX=.48f*(1-engagement)+(-1.04f+1.63f*sweep)*engagement;
        const float targetY=2.86f*(1-engagement)+2.35f*engagement;
        // Planar two-link IK; negative elbow solution keeps the brush below the roof.
        const float dx=targetX+2.51f,dy=targetY-2.79f;
        constexpr float a=1.82f,b=1.38f;
        const float e=-std::acos(std::clamp((dx*dx+dy*dy-a*a-b*b)/(2*a*b),-1.f,1.f));
        const float s=std::atan2(dy,dx)-std::atan2(b*std::sin(e),a+b*std::cos(e));
        p.shoulder=s*180/pi; p.elbow=e*180/pi;
        p.brush=std::fmod(std::min(t,8.5f)*brushDegreesPerSecond,360.f);
        const float fanPhase=std::max(0.f,t-8.5f)*2*pi/fanPeriodSeconds;
        const float fanWeight=p.drying?eased((t-8.5f)/.5f)*(1-eased((t-11.5f)/.5f)):0.f;
        for(int i=0;i<4;++i) p.fans[i]=fanWeight*23.f*std::sin(fanPhase+i*pi/2);
        return p;
    }
};
}
