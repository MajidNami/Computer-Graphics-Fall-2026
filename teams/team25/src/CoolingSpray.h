#pragma once

#include <array>
#include <random>

#include <glm/vec3.hpp>

namespace citylab { class Context; }

namespace team25 {

class CoolingSpray {
public:
    void init(citylab::Context& ctx);
    void reset();
    void update(float dt);
    void drawFixture() const;
    void drawParticles() const;

private:
    struct Particle {
        glm::vec3 position;
        glm::vec3 velocity;
        float age;
        float lifetime;
    };

    void respawn(Particle& particle);
    void step(float dt);

    glm::vec3 basin_{0.0f};
    std::array<Particle, 128> particles_{};
    std::mt19937 random_{};
};

}  // namespace team25
