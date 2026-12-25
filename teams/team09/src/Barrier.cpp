// Entrance barrier: the arm turns 75 degrees about its hinge in 1.5 s.
// Opening has a small dip first (anticipation), both parts eased.
// Pressing B mid-move restarts from the current angle, so it never jumps.
#include "Barrier.h"

#include <cmath>

#include "Draw.h"

namespace team09 {
namespace {

using namespace palette;

constexpr float kMoveS = 1.5f;              // a full 75 degree move
constexpr float kMinMoveS = 0.4f;           // a short reversal still takes this long
constexpr float kDip = 0.06f;               // anticipation: 6 % of the travel (about 4.5 degrees)
constexpr float kArmLength = 8.0f;
constexpr float kPostHeight = 1.0f;
constexpr Color kRed{0.82f, 0.15f, 0.13f};

void drawPost() {
    block(kCharcoal, 0.0f, kPostHeight * 0.5f, 0.0f, 0.35f, kPostHeight, 0.35f);
    block(kGold, 0.0f, kPostHeight + 0.05f, 0.0f, 0.4f, 0.1f, 0.4f);
}

// The arm in its own frame: centred at the origin, lying along x.
void drawArm() {
    const int stripes = 5;
    const float half = kArmLength * 0.5f, stripe = kArmLength / stripes;
    for (int i = 0; i < stripes; ++i)
        block(i % 2 == 0 ? kRed : kWhite, -half + stripe * (i + 0.5f), 0.0f, 0.0f, stripe, 0.12f, 0.10f);
    block(kCharcoal, -half - 0.30f, -0.09f, 0.0f, 0.60f, 0.30f, 0.20f);  // counterweight behind the hinge
}

}  // namespace

void Barrier::init(citylab::Context& ctx) {
    (void)ctx;
    reset();
}

void Barrier::reset() {
    arm_.reset(kOpenDeg);  // the hotel starts open
    wantOpen_ = true;
    closePending_ = false;
}

void Barrier::moveTo(bool open) {
    wantOpen_ = open;
    const float to = open ? kOpenDeg : kClosedDeg;
    const float share = std::fabs(to - arm_.value()) / (kOpenDeg - kClosedDeg);
    const bool fromRest = !arm_.active() && arm_.value() < kClosedDeg + 1.0f;
    arm_.start(to, std::max(kMoveS * share, kMinMoveS), open && fromRest ? kDip : 0.0f);
}

void Barrier::onKey(int key) {
    if (key != 'b') return;
    if (wantOpen_ && held_) {  // the shuttle is under the arm: close as soon as it has passed
        closePending_ = !closePending_;
        return;
    }
    closePending_ = false;
    moveTo(!wantOpen_);
}

void Barrier::update(const citylab::Frame& frame) {
    if (closePending_ && !held_) {
        closePending_ = false;
        moveTo(false);
    }
    arm_.update(frame.dt);
}

void Barrier::draw(const citylab::Context& ctx) const {
    (void)ctx;
    const float half = kArmLength * 0.5f;
    glPushMatrix();
    glTranslatef(spot_.x, 0.0f, spot_.z);
    glRotatef(spot_.yawDeg, 0.0f, 1.0f, 0.0f);         // the arm points along local +x
    drawPost();
    // Rotate about the hinge, not the arm's centre:
    //   M = T(c) . T(p) . Rz(angle) . T(-p)
    // c = centre of the closed arm, p = (-half, 0, 0) = hinge relative to c.
    glTranslatef(half, kPostHeight + 0.1f, 0.0f);      // T(c)
    glTranslatef(-half, 0.0f, 0.0f);                   // T(p)
    glRotatef(arm_.value(), 0.0f, 0.0f, 1.0f);         // R
    glTranslatef(half, 0.0f, 0.0f);                    // T(-p)
    drawArm();
    glPopMatrix();
}

}  // namespace team09
