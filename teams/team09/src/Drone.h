#pragma once

#include <citylab/CityLab.h>

#include "CatmullRomPath.h"

namespace team09 {

class Drone {
public:
    static constexpr int kRotors = 4;

    void init(citylab::Context& ctx);
    void setCentre(float plazaZ) { centreZ_ = plazaZ; }
    void update(const citylab::Frame& frame);
    void draw(const citylab::Context& ctx) const;
    void reset();
    void onKey(int key);

    const CatmullRomPath& path() const { return path_; }

private:
    CatmullRomPath path_;
    float centreZ_ = 22.0f;
    float s_ = 0.0f;
    glm::vec3 pos_{0.0f};
    float yawDeg_ = 0.0f;
    float rollDeg_ = 0.0f;
    float pitchDeg_ = 0.0f;
    float rotorDeg_ = 0.0f;
};

}  // namespace team09
