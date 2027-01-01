// Fountain spray: a fixed pool of water drops, moved with Euler's method.
#pragma once

#include <array>
#include <random>

#include <citylab/CityLab.h>

#include "Wind.h"

namespace team09 {

class Particles {
public:
    static constexpr int kCount = 240;  // fixed; a dead drop is reused

    void init(citylab::Context& ctx);
    void setSource(const glm::vec3& nozzle) { nozzle_ = nozzle; }  // tip of the fountain (plot frame)
    void setWind(const Wind* wind) { wind_ = wind; }

    void setPressure(float pressure) { pressure_ = pressure; }
    void update(const citylab::Frame& frame);
    void draw(const citylab::Context& ctx) const;  // transparent: call after the opaque geometry
    void reset();
    void onKey(int key);

    int alive() const;

private:
    struct Drop {
        glm::vec3 p{0.0f}, v{0.0f};
        float age = 0.0f, life = 0.0f;
        bool alive = false;
    };

    void step(float dt);            // one Euler step for every drop, then emission
    void emit(Drop& d);             // a new drop at the nozzle with random speed, direction and life
    bool landed(const Drop& d) const;  // fell into a bowl of the fountain or onto the ground

    std::array<Drop, kCount> drops_{};
    std::mt19937 rng_;
    float toEmit_ = 0.0f;           // emission carried over between frames
    glm::vec3 nozzle_{0.0f, 6.8f, 22.0f};
    const Wind* wind_ = nullptr;
    float pressure_ = 1.0f;
};

}  // namespace team09
