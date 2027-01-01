#pragma once

#include <array>
#include <random>
#include <glm/glm.hpp>

namespace team13 {

class FountainSpray {
public:
    static constexpr int kDropletCount = 144;
    static constexpr float kNozzleHeightM = 3.42f;
    static constexpr float kPoolSurfaceM = 0.48f;

    void reset();
    void update(float dt);
    void draw() const;

private:
    struct Droplet {
        glm::vec3 position{};
        glm::vec3 velocity{};
        float age = 0;
        float lifetime = 0;
    };

    void emit(Droplet& droplet);
    static void advance(Droplet& droplet, float dt);
    float sample(float low, float high);

    std::array<Droplet, kDropletCount> droplets_{};
    std::mt19937 random_{};
    double accumulatedSeconds_ = 0;
};

} // namespace team13
