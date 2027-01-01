// Window-cleaning crane on the back edge of the tower roof. Three joints
// move together, all driven by the crane's own clock:
//   trolley on the rail:  x(t) = A_x sin(2 pi t / T_x + phi)
//   boom turning about y: theta(t) = A_theta sin(2 pi t / T_theta)
//   cable length:         L(t) = L_mid + A_L cos(2 pi t / T_L)
// The basket swings behind the boom tip like a damped pendulum (Euler).
#include "Gondola.h"

#include <algorithm>
#include <cmath>

#include "Dimensions.h"
#include "Draw.h"
#include "Furniture.h"

namespace team09 {
namespace {

using namespace palette;

constexpr float kRailZ = -7.4f;            // rail line on the roof, tower frame (back edge at -8.4)
constexpr float kRailHalf = 6.4f;          // rail length / 2
constexpr float kRoofTop = dim::kRoofY + 0.4f;

constexpr float kTrolleyTravel = 5.0f;     // m either side of the middle
constexpr float kTrolleyPeriodS = 40.0f;
constexpr float kSlewDeg = 25.0f;          // boom swings +-25 degrees (50 in all)
constexpr float kSlewPeriodS = 14.0f;
constexpr float kCableMid = 9.0f;          // m
constexpr float kCableSwing = 7.0f;        // so the cable runs between 2 and 16 m
constexpr float kCablePeriodS = 50.0f;

constexpr float kPivotH = 1.0f;            // boom pivot above the rail
constexpr float kBoomLength = 3.0f;        // reaches past the roof edge, over the back facade
constexpr float kGravity = 9.81f;
constexpr float kSwingDamping = 0.35f;     // 1/s
constexpr float kRampS = 1.0f;             // G: eased stop and start
constexpr float kMaxStep = 1.0f / 60.0f;

float slewRad(float tau) { return glm::radians(kSlewDeg) * std::sin(kTwoPi * tau / kSlewPeriodS); }

// Acceleration of the boom tip (tower frame, x and z), from the analytic
// derivatives of the joints. tip = (x - B sin(theta), -B cos(theta)).
glm::vec2 tipAcceleration(float tau) {
    const float wx = kTwoPi / kTrolleyPeriodS, ws = kTwoPi / kSlewPeriodS;
    const float a = glm::radians(kSlewDeg);
    const float th = a * std::sin(ws * tau), dth = a * ws * std::cos(ws * tau), ddth = -a * ws * ws * std::sin(ws * tau);
    const float ddx = -kTrolleyTravel * wx * wx * std::sin(wx * tau + 0.5f);
    return {ddx - kBoomLength * (std::cos(th) * ddth - std::sin(th) * dth * dth),
            kBoomLength * (std::sin(th) * ddth + std::cos(th) * dth * dth)};
}

void drawRail() {
    for (float x : {-kRailHalf, -kRailHalf * 0.33f, kRailHalf * 0.33f, kRailHalf})
        block(kSteel, x, 0.15f, 0.0f, 0.15f, 0.3f, 0.9f);
    for (float z : {-0.35f, 0.35f}) block(kGold, 0.0f, 0.33f, z, kRailHalf * 2.0f, 0.06f, 0.08f);
}

void drawTrolley() {
    block(kCharcoal, 0.0f, 0.55f, 0.0f, 1.3f, 0.4f, 1.0f);
    for (float x : {-0.45f, 0.45f})
        for (float z : {-0.35f, 0.35f}) block(kSlate, x, 0.40f, z, 0.22f, 0.16f, 0.16f);  // wheels on the rails
    block(kSteel, 0.0f, 0.85f, 0.25f, 0.9f, 0.3f, 0.5f);
    block(kGold, 0.0f, 0.88f, -0.1f, 0.25f, 0.25f, 0.25f);
}

// Boom frame: the pivot, boom pointing to -z.
void drawBoom() {
    block(kWhite, 0.0f, 0.12f, -kBoomLength * 0.5f + 0.2f, 0.22f, 0.22f, kBoomLength + 0.4f);
    block(kGold, 0.0f, 0.24f, -kBoomLength * 0.5f + 0.2f, 0.06f, 0.04f, kBoomLength + 0.3f);
    block(kCharcoal, 0.0f, 0.0f, -kBoomLength, 0.3f, 0.2f, 0.3f);
}

// Basket frame: hanging point (top centre of the basket).
void drawBasket() {
    const float w = 1.9f, d = 0.75f, h = 1.05f;
    block(kSlate, 0.0f, -h, 0.0f, w, 0.08f, d);
    for (float x : {-w * 0.5f, w * 0.5f})
        for (float z : {-d * 0.5f, d * 0.5f}) block(kSteel, x, -h * 0.5f, z, 0.05f, h, 0.05f);
    for (float z : {-d * 0.5f, d * 0.5f}) block(kCoral, 0.0f, -0.05f, z, w, 0.07f, 0.05f);
    for (float x : {-w * 0.5f, w * 0.5f}) block(kCoral, x, -0.05f, 0.0f, 0.05f, 0.07f, d);
    block(kCoral, 0.0f, -h + 0.35f, -d * 0.5f, w, 0.5f, 0.04f);
    block(kSteel, 0.0f, 0.15f, 0.0f, 0.6f, 0.3f, 0.05f);
    glPushMatrix();                                                           // the cleaner, facing the glass (+z)
    glTranslatef(0.3f, -h + 0.04f, 0.0f);
    glScalef(0.9f, 0.9f, 0.9f);
    drawPerson(kTeal);
    glPopMatrix();
}

}  // namespace

void Gondola::init(citylab::Context& ctx) {
    layout_ = makeLayout(ctx.plot());
    reset();
}

void Gondola::reset() {
    tau_ = 0.0f;
    running_ = true;
    rate_.reset(1.0f);
    swingX_ = swingXVel_ = swingZ_ = swingZVel_ = 0.0f;
    pose(tau_);
}

void Gondola::pose(float tau) {
    trolleyX_ = kTrolleyTravel * std::sin(kTwoPi * tau / kTrolleyPeriodS + 0.5f);
    slewDeg_ = glm::degrees(slewRad(tau));
    cable_ = kCableMid + kCableSwing * std::cos(kTwoPi * tau / kCablePeriodS);
}

void Gondola::onKey(int key) {
    if (key != 'g') return;
    running_ = !running_;
    rate_.start(running_ ? 1.0f : 0.0f, kRampS);
}

void Gondola::update(const citylab::Frame& frame) {
    float left = frame.dt;
    while (left > 0.0f) {
        const float dt = std::min(left, kMaxStep);
        left -= dt;
        rate_.update(dt);
        const float r = rate_.value();
        tau_ += r * dt;
        pose(tau_);
        // Pendulum driven by the tip: phi'' = -(g/L) sin(phi) - (a/L) cos(phi) - c phi'.
        const glm::vec2 a = tipAcceleration(tau_) * (r * r);  // the clock runs r x slower
        const float L = cable_;
        const float accX = -(kGravity / L) * std::sin(swingX_) - (a.x / L) * std::cos(swingX_) - kSwingDamping * swingXVel_;
        const float accZ = -(kGravity / L) * std::sin(swingZ_) + (a.y / L) * std::cos(swingZ_) - kSwingDamping * swingZVel_;
        swingX_ += swingXVel_ * dt;
        swingXVel_ += accX * dt;
        swingZ_ += swingZVel_ * dt;
        swingZVel_ += accZ * dt;
    }
}

void Gondola::draw(const citylab::Context& ctx) const {
    (void)ctx;
    glPushMatrix();
    glTranslatef(layout_.tower.x, kRoofTop, layout_.tower.z + kRailZ);  // root: the rail on the roof
    drawRail();
    glTranslatef(trolleyX_, 0.0f, 0.0f);                                 // joint 1: trolley slides along x
    drawTrolley();
    glTranslatef(0.0f, kPivotH, 0.0f);                                   // to the boom pivot
    glRotatef(slewDeg_, 0.0f, 1.0f, 0.0f);                               // joint 2: boom slews about y
    drawBoom();
    glTranslatef(0.0f, 0.0f, -kBoomLength);                              // to the boom tip
    // The pendulum works in tower axes: undo the slew, swing, then turn back.
    glRotatef(-slewDeg_, 0.0f, 1.0f, 0.0f);
    glRotatef(glm::degrees(swingX_), 0.0f, 0.0f, 1.0f);
    glRotatef(glm::degrees(swingZ_), 1.0f, 0.0f, 0.0f);
    glRotatef(slewDeg_, 0.0f, 1.0f, 0.0f);
    block(kCharcoal, 0.0f, -cable_ * 0.5f, 0.0f, 0.03f, cable_, 0.03f);  // joint 3: the cable, L long
    glTranslatef(0.0f, -cable_, 0.0f);                                   // to the end of the cable
    drawBasket();
    glPopMatrix();
}

}  // namespace team09
