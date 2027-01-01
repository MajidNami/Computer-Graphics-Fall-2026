// Lobby lift doors, a 12 s cycle from frame.time:
//   closed 4 s, opening 2 s, open 4 s, closing 2 s (smoothstep).
// The second lift runs half a cycle behind the first.
#include "LiftDoors.h"

#include <cmath>

#include "Dimensions.h"
#include "Draw.h"
#include "Motion.h"

namespace team09 {
namespace {

using namespace palette;

constexpr float kClosedS = 4.0f;
constexpr float kMoveS = 2.0f;   // opening or closing
constexpr float kOpenS = 4.0f;
constexpr float kCycleS = kClosedS + kMoveS + kOpenS + kMoveS;
constexpr float kLiftOffsetS[2] = {0.0f, kCycleS * 0.5f};
constexpr float kLeafW = dim::kLiftOpenHalf;           // each leaf covers half the opening
constexpr float kLeafTravel = dim::kLiftSurroundHalf - kLeafW;  // stops under the side panel

// How open a lift is at a time in its cycle (0 closed, 1 open).
float cycleOpenness(float t) {
    t = std::fmod(t, kCycleS);
    if (t < kClosedS) return 0.0f;
    t -= kClosedS;
    if (t < kMoveS) return smoothstep(t / kMoveS);
    t -= kMoveS;
    if (t < kOpenS) return 1.0f;
    t -= kOpenS;
    return 1.0f - smoothstep(t / kMoveS);
}

}  // namespace

void LiftDoors::init(citylab::Context& ctx) {
    layout_ = makeLayout(ctx.plot());
    reset();
}

void LiftDoors::reset() { open_[0] = open_[1] = 0.0f; }

void LiftDoors::update(const citylab::Frame& frame) {
    for (int i = 0; i < 2; ++i) open_[i] = cycleOpenness(frame.time + kLiftOffsetS[i]);
}

void LiftDoors::draw(const citylab::Context& ctx) const {
    (void)ctx;
    for (int i = 0; i < 2; ++i) {
        glPushMatrix();
        glTranslatef(layout_.tower.x + dim::kLiftX[i], 0.0f, layout_.tower.z + dim::kLiftZ);  // lift frame
        const float slide = kLeafTravel * open_[i];
        for (float side : {-1.0f, 1.0f}) {  // two leaves slide apart along x
            const float x = side * (kLeafW * 0.5f + slide);
            block(kSteel, x, 0.08f + dim::kLiftDoorH * 0.5f, 0.0f, kLeafW, dim::kLiftDoorH, 0.04f);
            block(kCharcoal, side * (slide + 0.01f), 0.08f + dim::kLiftDoorH * 0.5f, 0.022f, 0.02f, dim::kLiftDoorH, 0.01f);  // leaf edge
        }
        glPopMatrix();
    }
}

void LiftDoors::onKey(int key) { (void)key; }

}  // namespace team09
