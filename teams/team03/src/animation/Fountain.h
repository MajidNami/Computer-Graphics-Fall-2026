#pragma once

#include "scene/Landscaping.h"

#include <array>
#include <random>

namespace team03 {

struct WaterDroplet {
    Vec3 position;
    Vec3 velocity;
    float age;
    float lifetime;
    float radius;
};

inline constexpr Vec3 FountainAcceleration{0.38f, -9.81f, 0.10f};

void advanceDropletEuler(WaterDroplet& particle, float seconds);

class FountainParticles {
public:
    static constexpr std::size_t Capacity = 128;
    void reset();
    void update(float seconds);
    const std::array<WaterDroplet, Capacity>& live() const { return particles_; }

private:
    WaterDroplet emit();
    std::array<WaterDroplet, Capacity> particles_{};
    std::mt19937 random_{};
    double remainderSeconds_ = 0.0;
};

class Fountain {
public:
    void init(const SceneLayout& layout, citylab::Context& context, std::vector<GardenBed>& gardens);
    void update(float seconds) { particles_.update(seconds); }
    void reset() { particles_.reset(); }
    void drawStatic() const;
    void drawDynamic() const;

private:
    Vec3 center_{};
    FountainParticles particles_{};
};

}  // namespace team03
