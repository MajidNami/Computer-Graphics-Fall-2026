#pragma once

#include <array>
#include <istream>
#include <random>

#include "Geometry.h"

namespace team07 {

struct Cubic {
    glm::vec3 a, b, c, d;
    glm::vec3 point(float u) const;
    glm::vec3 tangent(float u) const;
};

struct Drop {
    glm::vec3 p, velocity;
    float age, life;
};

struct Motion {
    static constexpr int segments = 6, samples = 64;
    std::array<Cubic, segments> route;
    std::array<float, segments * samples + 1> distance{};
    std::array<glm::vec2, 5> stops{};
    std::array<Drop, 256> drops{};
    glm::vec3 courier{}, direction{};
    float yaw{}, wing{}, tip{}, lift{}, shutter{};
    std::array<float, 4> sway{};
    bool open = true;

    bool init(std::istream& input);
    void reset();
    void update(const citylab::Frame& frame);
    void drawRoute() const;

private:
    std::minstd_rand random;
    double remainder{};
    float from{}, elapsed{};
    bool opening{};
    void emit(Drop& drop);
    void spray(float dt);
    void fly(double seconds);
};

}  // namespace team07
