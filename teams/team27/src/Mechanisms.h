#pragma once
#include "Geometry.h"
#include <algorithm>
#include <fstream>
#include <vector>

namespace team27 {
inline float ease(float u) {
    u = std::clamp(u,0.f,1.f);
    return u*u*(3-2*u);
}

// A key press starts a new stroke from the angle currently on screen.
struct ManualCover {
    float angle=-55, start=-55, target=-55, elapsed=0;
    void reverse() {
        start=angle;
        target=target==0 ? -55.f : 0.f;
        elapsed=0;
    }
    void update(float dt) {
        elapsed=std::min(2.f,elapsed+dt);
        angle=start+(target-start)*ease(elapsed/2);
    }
};

class CoverCycle {
    struct Key { float time, angle; };
    std::vector<Key> keys{{0,-55},{2,0},{5,0},{7,-55},{12,-55}};
public:
    void load(const std::string& path) {
        std::ifstream input(path);
        std::vector<Key> cycle;
        Key k{};
        while (input >> k.time) {
            if (!(input >> k.angle) || k.angle < -70 || k.angle > 0) return;
            if (cycle.empty() ? k.time!=0 : k.time-cycle.back().time<1) return;
            cycle.push_back(k);
        }
        if (input.eof() && cycle.size()>=4 && cycle.front().angle==cycle.back().angle)
            keys=cycle;
    }
    float angle(double seconds) const {
        float t=static_cast<float>(std::fmod(seconds,keys.back().time));
        for (size_t i=1; i<keys.size(); ++i) {
            Key a=keys[i-1], b=keys[i];
            if (t<=b.time)
                return a.angle+(b.angle-a.angle)*ease((t-a.time)/(b.time-a.time));
        }
        return keys.front().angle;
    }
};

struct Mechanisms {
    ManualCover middle;
    float automatic=-55, sweep=0, shoulder=10, elbow=-100;
    float needleAngle[5]{};

    void update(double time, float dt, const CoverCycle& cycle) {
        middle.update(dt);
        automatic=cycle.angle(time);
        sweep=static_cast<float>(std::fmod(time*3,360.0));
        // Lift the probe, extend outward, then lower it to the water again.
        float t=static_cast<float>(std::fmod(time,12.0));
        float lift=ease((t-1)/4)-ease((t-7)/4);
        shoulder=10+40*lift;
        elbow=-100+40*lift;
        // Five pressure readings, each one fifth of a cycle behind its neighbour.
        constexpr float period=4, amplitude=48;
        float phase=360.f*static_cast<float>(std::fmod(time,period))/period;
        for (int i=0; i<5; ++i)
            needleAngle[i]=amplitude*std::sin(glm::radians(phase-72*i));
    }
};
}  // namespace team27
