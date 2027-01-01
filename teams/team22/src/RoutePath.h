#pragma once
#include "Motion.h"
#include <array>
#include <algorithm>
#include <cmath>
#include <glm/glm.hpp>

namespace team22 {
struct RoutePose {
    glm::vec2 position{}, forward{0,1};
    double traveledMeters = 0;
    bool stopped = false;
    float speed = 0;
    bool braking = false;
    float washSeconds = -1; // nonnegative only while the car is parked under the wash
    float gateAngle = 0;
};

class RoutePath {
public:
    static constexpr int pieces = 10, samples = 96, queueIndex = 8;
    static constexpr float speedMetersPerSecond = 3.f, wheelRadius = .32f;
    static constexpr float rampSeconds = 1.2f, waitSeconds = 3.f, washSeconds = 12.f;
    using Cubic = std::array<glm::vec2, 4>;
    RoutePath();
    RoutePose pose(double seconds) const;
    float length() const { return meters_.back(); }
    double cycleSeconds() const {
        return double(length())/speedMetersPerSecond + 2*rampSeconds + waitSeconds + washSeconds;
    }
    const auto& curves() const { return curves_; }
private:
    std::array<Cubic, pieces> curves_{};
    std::array<float, pieces*samples+1> meters_{};
};

inline glm::vec2 point(const std::array<glm::vec2, 4>& c, float u) {
    const auto a = glm::mix(c[0], c[1], u);
    const auto b = glm::mix(c[1], c[2], u);
    const auto d = glm::mix(c[2], c[3], u);
    return glm::mix(glm::mix(a, b, u), glm::mix(b, d, u), u);
}

inline glm::vec2 tangent(const std::array<glm::vec2, 4>& c, float u) {
    const float v = 1 - u;
    return 3.f * (v*v*(c[1]-c[0]) + 2*u*v*(c[2]-c[1]) + u*u*(c[3]-c[2]));
}

inline RoutePath::RoutePath() {
    // Start beneath the wash; leave through the rear, return along the
    // dedicated wash-side circulation lane, turn before the fuel forecourt, and queue.
    constexpr std::array<glm::vec2, pieces> knots{{
        {-17,-3}, {-17,-8.5f}, {-14.1f,-11.3f}, {-10.4f,-8.6f},
        {-10.4f,-2.5f}, {-10.4f,1.8f}, {-12.7f,4.8f}, {-15.7f,5.1f},
        {-17,4.1f}, {-17,1}
    }};
    for (int i=0;i<pieces;++i) {
        const auto a=knots[(i+pieces-1)%pieces], b=knots[i];
        const auto c=knots[(i+1)%pieces], d=knots[(i+2)%pieces];
        auto out=(c-a)/6.f, in=(d-b)/6.f;
        // Straight tangents at the wash stop and entry keep the car centered.
        if (i==0 || i==queueIndex || i==pieces-1) out.x=0;
        if ((i+1)%pieces==0 || i+1==queueIndex || i+1==pieces-1) in.x=0;
        curves_[i]={b,b+out,c-in,c};
        auto previous=b;
        for(int j=1;j<=samples;++j) {
            const auto next=point(curves_[i],float(j)/samples);
            const int index=i*samples+j;
            meters_[index]=meters_[index-1]+glm::length(next-previous);
            previous=next;
        }
    }
}

inline RoutePose RoutePath::pose(double seconds) const {
    constexpr float rampMeters = speedMetersPerSecond*rampSeconds/2;
    const float queueMeters=meters_[queueIndex*samples];
    const double cycle=cycleSeconds();
    seconds=std::isfinite(seconds)?std::max(0.0,seconds):0.0;
    const float time=float(std::fmod(seconds,cycle));
    const float queueStart=washSeconds+queueMeters/speedMetersPerSecond+rampSeconds;
    const float queueEnd=queueStart+waitSeconds;
    float traveled=0, speed=0, wash=-1, gate=0;
    bool braking=true;
    // Each leg starts and ends with a symmetric constant-acceleration ramp.
    auto leg=[&](float t,float distance) {
        const float duration=distance/speedMetersPerSecond+rampSeconds;
        if(t<rampSeconds) {
            const float u=t/rampSeconds;
            speed=speedMetersPerSecond*u; braking=false;
            return rampMeters*u*u;
        }
        if(t<duration-rampSeconds) {
            speed=speedMetersPerSecond; braking=false;
            return rampMeters+(t-rampSeconds)*speed;
        }
        const float u=std::clamp((duration-t)/rampSeconds,0.f,1.f);
        speed=speedMetersPerSecond*u; braking=true;
        return distance-rampMeters*u*u;
    };
    if(time<washSeconds) {
        wash=time;
        gate=78.f*(1-eased(time/2.2f)); // close after the arriving car clears the arm
    } else if(time<queueStart) {
        traveled=leg(time-washSeconds,queueMeters);
    } else if(time<queueEnd) {
        traveled=queueMeters;
        gate=78.f*eased((time-queueStart)/2.2f);
    } else {
        traveled=queueMeters+leg(time-queueEnd,length()-queueMeters);
        gate=78.f;
    }
    const double totalMeters=std::floor(seconds/cycle)*length()+traveled;
    traveled=std::clamp(traveled,0.f,std::nextafter(length(),0.f));
    const auto it=std::upper_bound(meters_.begin(),meters_.end(),traveled);
    const int j=int(it-meters_.begin())-1, i=j/samples;
    const float fraction=(traveled-meters_[j])/(meters_[j+1]-meters_[j]);
    const float u=(j%samples+fraction)/samples;
    return {point(curves_[i],u),tangent(curves_[i],u),totalMeters,
            speed==0,speed,braking,wash,gate};
}
}
