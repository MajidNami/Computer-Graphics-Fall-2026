// Quadcopter, its landing pad and its joystick console.

#include "Quadcopter.h"
#include "Helpers.h"

namespace team02 {

void Quadcopter::init(const Layout& l) {
    padX_ = kPadFx * l.halfW;
    padZ_ = kPadFz * l.halfD;
    groundY_ = l.roofY;                  // the pad and console stand on the wing roof
    minX_ = kFlightMinFx * l.halfW;
    maxX_ = kFlightMaxFx * l.halfW;
    minZ_ = kFlightMinFz * l.halfD;
    maxZ_ = kFlightMaxFz * l.halfD;
    reset();
}

void Quadcopter::reset() {
    x_.set(padX_);
    z_.set(padZ_);
    height_.set(0.0f);
    power_.set(0.0f);
    flying_ = false;
    rotorDeg_ = pitchDeg_ = rollDeg_ = liftStick_ = 0.0f;
    keys_.clear();
}

void Quadcopter::update(float dt) {
    for (int key : keys_) handle(key);
    keys_.clear();

    // Rotors run while we want to fly, and until the drone has landed.
    const bool onGround = height_.done() && height_.target() == 0.0f;
    const float wantedPower = (flying_ || !onGround) ? 1.0f : 0.0f;
    if (power_.target() != wantedPower) power_.moveTo(wantedPower, kRotorSpinUpSec);

    if (flying_) {
        // Climb only once the rotors are at full speed.
        const bool rotorsReady = power_.done() && power_.target() == 1.0f;
        if ((rotorsReady || !onGround) && height_.target() != kDroneHoverH) {
            height_.moveTo(kDroneHoverH, kDroneClimbSec);
        }
    } else {
        // Descend only once the drone is back above its pad.
        const bool overPad = x_.done() && z_.done();
        if (overPad && height_.target() != 0.0f) height_.moveTo(0.0f, kDroneClimbSec);
    }

    x_.update(dt);
    z_.update(dt);
    height_.update(dt);
    power_.update(dt);
    rotorDeg_ = std::fmod(rotorDeg_ + kRotorSpeedDeg * power_.value() * dt, 360.0f);

    // The body leans into its motion; tilt and sticks follow smoothly.
    const float follow = 1.0f - std::exp(-kResponsePerSec * dt);
    pitchDeg_ += (tiltFor(z_.velocity()) - pitchDeg_) * follow;
    rollDeg_  += (tiltFor(-x_.velocity()) - rollDeg_) * follow;
    const float peakClimb = 1.5f * kDroneHoverH / kDroneClimbSec;
    const float wantedLift = std::max(-1.0f, std::min(1.0f, height_.velocity() / peakClimb));
    liftStick_ += (wantedLift - liftStick_) * follow;
}

// Parts that never move; these go into the scenery display list.
void Quadcopter::drawStatic() const {
    glPushMatrix();
    glTranslatef(padX_, groundY_, padZ_);
    glColor3f(0.25f, 0.27f, 0.31f);
    shapes::cylinder(kPadRadius, kPadHeight, 28, false);
    glTranslatef(0.0f, kPadHeight, 0.0f);
    shapes::disk(kPadRadius, 28);
    glColor3f(0.98f, 0.78f, 0.12f);                  // a big "H"
    boxAt(-0.55f, 0.01f, 0.0f, 0.22f, 0.02f, 1.8f);
    boxAt( 0.55f, 0.01f, 0.0f, 0.22f, 0.02f, 1.8f);
    boxAt( 0.0f,  0.01f, 0.0f, 0.88f, 0.02f, 0.22f);
    glPopMatrix();

    glPushMatrix();                                  // console stand
    glTranslatef(padX_, groundY_, padZ_ + kConsoleDz);
    glColor3f(0.30f, 0.33f, 0.38f);
    boxAt(0.0f, 0.04f, 0.0f, 2.0f * kConsoleHalfW, 0.08f, 2.0f * kConsoleHalfD);
    boxAt(0.0f, kConsoleH * 0.5f, 0.0f, 0.40f, kConsoleH, 0.28f);
    applyPanelFrame();
    glColor3f(0.14f, 0.16f, 0.20f);
    boxAt(0.0f, 0.0f, 0.0f, 2.0f * kConsoleHalfW, 0.10f, 2.0f * kConsoleHalfD);
    glDisable(GL_LIGHTING);
    glColor3f(0.20f, 0.75f, 0.90f);                  // screen
    boxAt(0.0f, 0.06f, -0.14f, 0.34f, 0.02f, 0.22f);
    glEnable(GL_LIGHTING);
    glPopMatrix();
}

// Parts that move; drawn every frame.
void Quadcopter::draw() const {
    drawConsoleControls();

    glPushMatrix();   // level 1: body
    glTranslatef(x_.value(), groundY_ + kPadHeight + kDroneGearH + height_.value(), z_.value());
    glRotatef(pitchDeg_, 1.0f, 0.0f, 0.0f);
    glRotatef(rollDeg_, 0.0f, 0.0f, 1.0f);
    drawBody();
    for (int i = 0; i < 4; ++i) {
        glPushMatrix();   // level 2: arm
        glRotatef(45.0f + 90.0f * i, 0.0f, 1.0f, 0.0f);
        glColor3f(0.20f, 0.22f, 0.26f);
        boxAt(kDroneArmLen * 0.5f, kDroneBodyH * 0.5f, 0.0f,
              kDroneArmLen, kDroneArmT, kDroneArmT);

        glPushMatrix();   // level 3: motor, at the end of the arm
        glTranslatef(kDroneArmLen, kDroneBodyH * 0.5f, 0.0f);
        glColor3f(0.65f, 0.68f, 0.72f);
        shapes::cylinder(kDroneMotorR, kDroneMotorH, 8);

        glPushMatrix();   // level 4: propeller, spinning on the motor axis
        glTranslatef(0.0f, kDroneMotorH + 0.02f, 0.0f);
        const float spinDir = (i % 2 == 0) ? 1.0f : -1.0f;  // neighbours counter-rotate
        glRotatef(spinDir * rotorDeg_, 0.0f, 1.0f, 0.0f);
        if (i < 2) glColor3f(0.95f, 0.35f, 0.12f);
        else       glColor3f(0.08f, 0.09f, 0.11f);
        shapes::box(kDronePropLen, 0.025f, kDronePropW);
        glPopMatrix();

        glPopMatrix();
        glPopMatrix();
    }
    glPopMatrix();
}

void Quadcopter::handle(int key) {
    if (key == kKeyTakeOff) {
        flying_ = !flying_;
        if (!flying_) {   // fly home first; update() starts the descent after that
            const float dist = std::hypot(x_.value() - padX_, z_.value() - padZ_);
            const float sec = std::max(kDroneMoveSec, 1.5f * dist / kDroneReturnSpeed);
            x_.moveTo(padX_, sec);
            z_.moveTo(padZ_, sec);
        }
        return;
    }
    // Steering works only at cruising height, so it cannot fly into anything.
    const bool cruising = flying_ && height_.done() && height_.target() == kDroneHoverH;
    if (!cruising) return;
    switch (key) {
    case kKeyForward: step(z_, -kDroneStep, minZ_, maxZ_); break;
    case kKeyBack:    step(z_,  kDroneStep, minZ_, maxZ_); break;
    case kKeyLeft:    step(x_, -kDroneStep, minX_, maxX_); break;
    case kKeyRight:   step(x_,  kDroneStep, minX_, maxX_); break;
    default: break;
    }
}

void Quadcopter::step(EasedValue& axis, float delta, float lo, float hi) {
    const float target = std::max(lo, std::min(hi, axis.target() + delta));
    if (target != axis.target()) axis.moveTo(target, kDroneMoveSec);
}

float Quadcopter::tiltFor(float speed) {
    return std::max(-kDroneMaxTiltDeg, std::min(kDroneMaxTiltDeg, kDroneTiltPerMps * speed));
}

// Frame of the console's slanted top panel.
void Quadcopter::applyPanelFrame() {
    glTranslatef(0.0f, kConsoleH + 0.10f, 0.0f);
    glRotatef(kConsoleTiltDeg, 1.0f, 0.0f, 0.0f);
}

void Quadcopter::drawBody() const {
    glColor3f(0.92f, 0.93f, 0.95f);
    boxAt(0.0f, kDroneBodyH * 0.5f, 0.0f, kDroneBodyW, kDroneBodyH, kDroneBodyW);
    glColor3f(0.10f, 0.12f, 0.16f);                  // camera, marks the front (-z)
    boxAt(0.0f, -0.07f, -0.20f, 0.16f, 0.14f, 0.16f);
    for (int side = -1; side <= 1; side += 2) {      // landing gear
        boxAt(side * 0.24f, -kDroneGearH * 0.5f, 0.0f, 0.04f, kDroneGearH, 0.04f);
        boxAt(side * 0.24f, -kDroneGearH + 0.02f, 0.0f, 0.05f, 0.04f, 0.70f);
    }
}

// Joysticks pivot about their base: left = climb, right = steering.
void Quadcopter::drawConsoleControls() const {
    glPushMatrix();
    glTranslatef(padX_, groundY_, padZ_ + kConsoleDz);
    applyPanelFrame();
    const float perTilt = kStickMaxDeg / kDroneMaxTiltDeg;
    drawStick(-kStickX, -liftStick_ * kStickMaxDeg, 0.0f);
    drawStick( kStickX, pitchDeg_ * perTilt, rollDeg_ * perTilt);
    glDisable(GL_LIGHTING);
    if (flying_) glColor3f(0.15f, 0.95f, 0.30f);     // status light
    else         glColor3f(0.95f, 0.15f, 0.10f);
    boxAt(0.0f, 0.07f, 0.20f, 0.10f, 0.04f, 0.10f);
    glEnable(GL_LIGHTING);
    glPopMatrix();
}

void Quadcopter::drawStick(float x, float pitchDeg, float rollDeg) {
    glPushMatrix();
    glTranslatef(x, 0.05f, 0.10f);                   // pivot on the panel
    glRotatef(pitchDeg, 1.0f, 0.0f, 0.0f);
    glRotatef(rollDeg, 0.0f, 0.0f, 1.0f);
    glColor3f(0.70f, 0.72f, 0.76f);
    shapes::cylinder(0.025f, kStickLen, 6, false);
    glColor3f(0.95f, 0.35f, 0.12f);
    boxAt(0.0f, kStickLen, 0.0f, 0.09f, 0.09f, 0.09f);
    glPopMatrix();
}

void addConsoleCollider(Context& ctx, const Quadcopter& drone) {
    const float x = drone.padX();
    const float z = drone.padZ() + kConsoleDz;
    const float y = drone.groundY();
    ctx.addCollider({x - kConsoleHalfW, y, z - kConsoleHalfD},
                    {x + kConsoleHalfW, y + kConsoleH + 0.3f, z + kConsoleHalfD});
}

}  // namespace team02
