#pragma once

#include "cafe/CoffeeSteam.h"

namespace team16 {

// An articulated arm and its cup, in cafe coordinates.
class Robot {
public:
    Robot(float x, float z);
    void start();
    void update(float dt);
    void reset();
    void draw() const;

private:
    float x_;
    float z_;
    float time_ = 0.0f;
    bool running_ = false;
    bool served_ = false;
    CoffeeSteam steam_;
};

} // namespace team16
