#pragma once

#include <array>
#include <random>

#include "Geometry.h"

namespace team12 {

class ParticleFountain {
public:
    void init(const StadiumLayout& layout, citylab::Context& ctx);
    void reset();
    void update(float dt, bool goal);
    void draw(glm::vec3 observer) const;

private:
    struct Droplet {
        glm::vec3 position{};
        glm::vec3 velocity{};
        float age = 0.0f;
        float lifetime = 0.0f;
    };

    void emit(Droplet& droplet);
    void integrate(Droplet& droplet, float dt) const;
    void drawBasin() const;

    static constexpr std::size_t dropletCount = 160;
    std::array<Droplet, dropletCount> droplets_{};
    std::mt19937 random_;
    glm::vec3 center_{};
    float scale_ = 1.0f;
    double pendingSeconds_ = 0.0;
    float celebrationSeconds_ = 0.0f;
    DisplayList basinList_;
    Mesh bowl_;
    Mesh rim_;
};

}  // namespace team12
