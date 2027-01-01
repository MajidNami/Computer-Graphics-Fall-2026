#pragma once

#include <array>
#include <random>

namespace team16 {

// Positions are in cafe coordinates. Expired particles are reused.
class CoffeeSteam {
public:
    void update(float dt, float x, float y, float z, bool emitting);
    void reset();
    void draw() const;

private:
    struct Particle {
        float x = 0, y = 0, z = 0;
        float vx = 0, vy = 0, vz = 0;
        float age = 0, lifetime = 0;
        bool active = false;
    };

    static constexpr int COUNT = 128;
    std::array<Particle, COUNT> particles_{};
    std::mt19937 random_{42};
    bool emitting_ = false;

    float randomRange(float low, float high);
    void spawn(Particle& p, float x, float y, float z);
    static void integrate(Particle& p, float dt);
};

} // namespace team16
