#pragma once

#include <citylab/CityLab.h>
#include <vector>

namespace team21 {

struct Appearance;

class Exhibit {
public:
    void init(const citylab::Context& ctx);
    void reset();
    void activate();
    void update(float dt);
    void draw() const;

private:
    struct Keyframe {
        float time, lid, lift, yaw;
    };
    std::vector<Keyframe> keys;
    bool holdOpen = false;
    float elapsed = 0;
    Keyframe pose{};
};

void drawCivicBuildings(const Appearance& appearance);
void addCivicColliders(citylab::Context& ctx);

}  // namespace team21
