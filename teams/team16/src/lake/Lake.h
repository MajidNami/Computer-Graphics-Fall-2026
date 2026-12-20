#pragma once

#include <array>

namespace team16 {

class Lake {
public:
    Lake(float x, float z);
    void update(float dt);
    void reset();
    void draw() const;
    void drawFish() const;

private:
    float x_;
    float z_;
    static constexpr int FISH_COUNT = 8;
    std::array<float, FISH_COUNT> swimPhases_{};

    void drawShore() const;
    void drawBridge() const;
};

} // namespace team16
