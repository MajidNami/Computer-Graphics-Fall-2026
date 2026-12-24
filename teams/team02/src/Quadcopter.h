#pragma once
// Quadcopter, its landing pad and its joystick console.

#include "Config.h"
#include "Layout.h"
#include "Motion.h"

namespace team02 {

// ---- Quadcopter and its controller -----------------------------------------
//
// Hierarchy:
//   level 1  body        T(position) * Rx(pitch) * Rz(roll)
//   level 2  arm (x4)    Ry(45 + 90 i)
//   level 3  motor       T(arm length, 0, 0)
//   level 4  propeller   T(0, motor height, 0) * Ry(rotor angle)
class Quadcopter {
public:
    void init(const Layout& l);
    void reset();
    // Only remembers the key; the state itself changes in update().
    void press(int key) { keys_.push_back(key); }
    void update(float dt);

    float padX() const { return padX_; }
    float padZ() const { return padZ_; }
    float groundY() const { return groundY_; }   // height of the surface the pad stands on (the wing roof)

    // Parts that never move; these go into the scenery display list.
    void drawStatic() const;
    // Parts that move; drawn every frame.
    void draw() const;

private:
    void handle(int key);
    static void step(EasedValue& axis, float delta, float lo, float hi);
    static float tiltFor(float speed);
    static void applyPanelFrame();
    void drawBody() const;
    void drawConsoleControls() const;
    static void drawStick(float x, float pitchDeg, float rollDeg);

    float padX_ = 0.0f, padZ_ = 0.0f, groundY_ = 0.0f;
    float minX_ = 0.0f, maxX_ = 0.0f, minZ_ = 0.0f, maxZ_ = 0.0f;
    EasedValue x_, z_, height_, power_;
    bool  flying_ = false;
    float rotorDeg_ = 0.0f, pitchDeg_ = 0.0f, rollDeg_ = 0.0f, liftStick_ = 0.0f;
    std::vector<int> keys_;
};

// Console stand: the visitor cannot walk through it.
void addConsoleCollider(Context& ctx, const Quadcopter& drone);

}  // namespace team02
