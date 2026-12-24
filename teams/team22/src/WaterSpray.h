#pragma once
#include <array>
#include <random>
#include <cmath>
#include <algorithm>
#include <glm/glm.hpp>

namespace team22 {
class WaterSpray {
public:
    struct Drop { glm::vec3 p, velocity; float age, life; };
    static constexpr int dropCount = 144;
    static constexpr float stepSeconds = 1.f/120;
    static constexpr glm::vec3 gravity{0,-9.81f,0}, wind{.85f,0,.24f};
    const auto& drops() const { return drops_; }
    void reset() {
        random_.seed(2202);
        backlog_ = 0;
        for (auto& d : drops_) emit(d);
        for (int i=0;i<89;++i) step(stepSeconds);
    }
    void update(float dt) {
        if (!std::isfinite(dt) || dt <= 0) return;
        // Bound catch-up work after a suspended or unusually slow frame.
        backlog_ += std::min(dt, .25f);
        while (backlog_ >= stepSeconds) {
            step(stepSeconds);
            backlog_ -= stepSeconds;
        }
    }
    static void integrate(Drop& d, float dt) {
        d.p += d.velocity*dt; // Forward Euler: position uses old velocity.
        d.velocity += (gravity+wind)*dt;
        d.age += dt;
    }
private:
    std::array<Drop, dropCount> drops_{};
    std::mt19937 random_{};
    float backlog_ = 0;
    void emit(Drop& d) {
        const auto sample = [this](float a,float b) {
            return std::uniform_real_distribution<float>(a,b)(random_);
        };
        const float angle = sample(-.18f,.18f), speed = sample(1.25f,2.8f);
        d = {{sample(-.77f,.77f),2.88f,sample(-1.50f,1.50f)},
             {speed*std::sin(angle),-speed*std::cos(angle),sample(-.22f,.22f)},
             0,sample(.51f,.69f)};
    }
    void step(float dt) {
        for (auto& d : drops_) {
            integrate(d,dt);
            const float surface = std::abs(d.p.x)<.72f && std::abs(d.p.z)<.64f ? 1.36f : .84f;
            if (d.age >= d.life || d.p.y <= surface) emit(d);
        }
    }
};
}
