#include "AnimatedProps.h"

#include <cmath>

#include "Palette.h"
#include "Primitives.h"

namespace team14 {

using namespace citylab;

namespace {

constexpr glm::vec3 kCraneRootPos{12.0f, 0.0f, 28.0f};
constexpr float kCraneBaseYawDeg = 75.0f;
constexpr float kPedestalHeight = 2.2f;
constexpr float kTurretPivotY = 0.45f;
constexpr float kBoomLength = 3.8f;

}  // namespace

void drawDiveCamCrane(const CraneState& state) {
    glPushMatrix();
    // Level 0 (Root): fixed deck pedestal.
    glTranslatef(kCraneRootPos.x, kCraneRootPos.y, kCraneRootPos.z);
    glRotatef(kCraneBaseYawDeg, 0.0f, 1.0f, 0.0f);

    setColor(palette::kFrame);
    block(1.3f, 0.25f, 1.3f);
    glPushMatrix();
    glTranslatef(0.0f, 0.25f, 0.0f);
    setColor(palette::kSteel);
    shapes::cylinder(0.24f, kPedestalHeight - 0.25f, 10);
    glPopMatrix();

    // Level 1 (Joint 1): rotating turret pan about +y.
    glPushMatrix();
    glTranslatef(0.0f, kPedestalHeight, 0.0f);
    glRotatef(state.panDeg, 0.0f, 1.0f, 0.0f);

    setColor(palette::kAccentBlue);
    block(0.65f, 0.45f, 0.65f);
    setColor(palette::kSteel);
    blockAt({0.0f, 0.35f, 0.0f}, 0.22f, 0.35f, 0.28f);

    // Level 2 (Joint 2): main jib boom pitching about local +x.
    glPushMatrix();
    glTranslatef(0.0f, kTurretPivotY, 0.0f);
    glRotatef(state.boomPitchDeg, 1.0f, 0.0f, 0.0f);

    // Counterweight behind the pivot (-z) and main boom extending forward (+z).
    setColor(palette::kFrame);
    blockAt({0.0f, -0.10f, -0.85f}, 0.42f, 0.28f, 0.55f);
    setColor(palette::kSteel);
    blockAt({0.0f, -0.06f, 1.4f}, 0.14f, 0.14f, kBoomLength + 1.0f);
    setColor(palette::kAccentTeal);
    blockAt({0.0f, 0.08f, 1.85f}, 0.08f, 0.06f, kBoomLength - 0.4f);

    // Level 3 (Joint 3): broadcast camera head gimbal at the boom tip.
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, kBoomLength);
    glRotatef(state.headPitchDeg, 1.0f, 0.0f, 0.0f);

    setColor(palette::kFrame);
    blockAt({0.0f, -0.18f, 0.0f}, 0.26f, 0.22f, 0.26f);
    setColor(palette::kWhiteWall);
    blockAt({0.0f, -0.20f, 0.18f}, 0.28f, 0.24f, 0.44f);
    setColor(palette::kDarkOpening);
    blockAt({0.0f, -0.16f, 0.44f}, 0.12f, 0.12f, 0.14f);  // lens
    setColor(palette::kCanvasRed);
    blockAt({0.0f, 0.04f, 0.18f}, 0.06f, 0.06f, 0.06f);   // tally light

    glPopMatrix();  // Joint 3
    glPopMatrix();  // Joint 2
    glPopMatrix();  // Joint 1
    glPopMatrix();  // Root
}

void drawPatrolDrone(const DroneState& state) {
    glPushMatrix();
    glTranslatef(state.position.x, state.position.y, state.position.z);
    glRotatef(state.yawDeg, 0.0f, 1.0f, 0.0f);
    glRotatef(state.pitchDeg, 1.0f, 0.0f, 0.0f);
    glRotatef(state.rollDeg, 0.0f, 0.0f, 1.0f);

    // Central fuselage (+z is forward).
    setColor(palette::kWhiteWall);
    block(0.65f, 0.22f, 0.90f);
    setColor(palette::kAccentTeal);
    blockAt({0.0f, 0.22f, 0.05f}, 0.45f, 0.12f, 0.65f);
    setColor(palette::kCanvasRed);  // forward nose indicator
    blockAt({0.0f, 0.06f, 0.48f}, 0.22f, 0.10f, 0.10f);
    setColor(palette::kDarkOpening);  // underbelly camera pod
    blockAt({0.0f, -0.18f, 0.20f}, 0.20f, 0.18f, 0.22f);

    // Four diagonal arms and spinning rotors.
    const float angles[4] = {45.0f, 135.0f, -135.0f, -45.0f};
    for (int i = 0; i < 4; ++i) {
        glPushMatrix();
        glRotatef(angles[i], 0.0f, 1.0f, 0.0f);
        setColor(palette::kFrame);
        blockAt({0.0f, 0.08f, 0.60f}, 0.08f, 0.06f, 0.85f);

        glTranslatef(0.0f, 0.14f, 0.98f);
        setColor(palette::kSteel);
        shapes::cylinder(0.07f, 0.08f, 6);

        glTranslatef(0.0f, 0.09f, 0.0f);
        glRotatef(state.rotorAngleDeg * (i % 2 == 0 ? 1.0f : -1.0f), 0.0f, 1.0f, 0.0f);
        setColor(palette::kCanvasYellow);
        block(0.85f, 0.02f, 0.07f);
        block(0.07f, 0.02f, 0.85f);
        glPopMatrix();
    }

    glPopMatrix();
}

void drawTippingBucket(float angleDeg) {
    // Grounded gantry beside the splash pool (pool spans x=[25,35], z=[6,12]).
    constexpr float kPostX = 35.8f;
    constexpr float kPostZ0 = 8.2f, kPostZ1 = 9.8f;
    constexpr float kGantryHeight = 5.0f;
    constexpr float kPivotX = 34.4f, kPivotY = 4.7f, kPivotZ = 9.0f;

    setColor(palette::kSteel);
    blockAt({kPostX, 0.0f, kPostZ0}, 0.22f, kGantryHeight, 0.22f);
    blockAt({kPostX, 0.0f, kPostZ1}, 0.22f, kGantryHeight, 0.22f);
    blockAt({kPostX, kGantryHeight - 0.12f, kPivotZ}, 0.24f, 0.22f, 2.0f);
    blockAt({(kPostX + kPivotX) * 0.5f, kGantryHeight - 0.10f, kPivotZ}, kPostX - kPivotX + 0.2f, 0.18f, 0.20f);
    blockAt({kPivotX, kPivotY, kPivotZ}, 0.14f, kGantryHeight - kPivotY, 0.14f);  // hanger

    // Trunnion pivot below the bucket rim: p = (0, -0.35, 0) in the bucket's frame.
    const glm::vec3 trunnion{0.0f, -0.35f, 0.0f};
    glPushMatrix();
    glTranslatef(kPivotX, kPivotY, kPivotZ);
    glTranslatef(trunnion.x, trunnion.y, trunnion.z);   // T(p)
    glRotatef(angleDeg, 0.0f, 0.0f, 1.0f);              // R: positive angle tips inward (-x)
    glTranslatef(-trunnion.x, -trunnion.y, -trunnion.z);  // T(-p)

    setColor(palette::kSlide);
    blockAt({0.0f, -0.45f, 0.0f}, 0.85f, 0.10f, 0.85f);  // bucket floor
    setColor(palette::kCanvasYellow);
    blockAt({0.0f, -0.35f, 0.40f}, 0.85f, 0.72f, 0.08f);
    blockAt({0.0f, -0.35f, -0.40f}, 0.85f, 0.72f, 0.08f);
    blockAt({0.40f, -0.35f, 0.0f}, 0.08f, 0.72f, 0.72f);
    blockAt({-0.40f, -0.35f, 0.0f}, 0.08f, 0.72f, 0.72f);
    setColor(palette::kWater);  // water level inside bucket
    blockAt({0.0f, -0.34f, 0.0f}, 0.70f, 0.45f, 0.70f);
    glPopMatrix();
}

void drawHallSlidingDoors(const SiteLayout& site, float openOffset) {
    constexpr float kLeafWidth = 1.95f;
    constexpr float kLeafHeight = dims::kDoorHeight - 0.05f;
    constexpr float kFrame = 0.08f;
    const float facadeZ = dims::kHallDepth * 0.5f - dims::kWallThickness * 0.5f;

    glPushMatrix();
    applyPlacement(site.hall);
    glTranslatef(0.0f, dims::kPodiumHeight, facadeZ);

    for (int side = -1; side <= 1; side += 2) {
        const float cx = static_cast<float>(side) * (kLeafWidth * 0.5f + openOffset);
        glPushMatrix();
        glTranslatef(cx, 0.0f, 0.0f);
        setColor(palette::kFrame);
        blockAt({0.0f, 0.0f, 0.0f}, kLeafWidth, kFrame, kFrame);
        blockAt({0.0f, kLeafHeight - kFrame, 0.0f}, kLeafWidth, kFrame, kFrame);
        blockAt({-(kLeafWidth - kFrame) * 0.5f, 0.0f, 0.0f}, kFrame, kLeafHeight, kFrame);
        blockAt({(kLeafWidth - kFrame) * 0.5f, 0.0f, 0.0f}, kFrame, kLeafHeight, kFrame);
        beginTransparent(palette::kGlass);
        blockAt({0.0f, kFrame, 0.0f}, kLeafWidth - 2.0f * kFrame, kLeafHeight - 2.0f * kFrame, 0.03f);
        endTransparent();
        glPopMatrix();
    }
    glPopMatrix();
}

void drawFloatingBuoys(const SiteLayout& site, float timeSec) {
    constexpr float kTwoPi = 6.28318530718f;
    constexpr float kWaterY = -0.25f;
    struct BuoySpec {
        float dx, dz, amp, period, phase;
        bool red;
    };
    const BuoySpec buoys[6] = {
        {-5.5f, -2.0f, 0.08f, 2.2f, 0.0f, true},
        {-2.0f, 1.8f, 0.09f, 2.5f, 1.1f, false},
        {1.5f, -1.6f, 0.07f, 2.0f, 2.2f, true},
        {5.2f, 2.1f, 0.10f, 2.7f, 3.3f, false},
        {-4.2f, 2.4f, 0.08f, 2.4f, 4.4f, false},
        {4.5f, -2.2f, 0.09f, 2.1f, 5.2f, true},
    };

    for (const BuoySpec& b : buoys) {
        const float arg = kTwoPi * timeSec / b.period + b.phase;
        const float y = kWaterY + b.amp * std::sin(arg);
        const float tilt = 6.0f * std::cos(arg);
        glPushMatrix();
        glTranslatef(site.leisurePool.center.x + b.dx, y, site.leisurePool.center.z + b.dz);
        glRotatef(tilt, 1.0f, 0.0f, 0.6f);
        setColor(b.red ? palette::kCanvasRed : palette::kCanvasYellow);
        shapes::torus(0.40f, 0.13f, 8, 5);
        glPopMatrix();
    }
}

void drawSpringboardDive(const SiteLayout& site, const DiveKeyframe& dive) {
    constexpr float kBoardBaseY = 3.0f;
    constexpr float kFulcrumZ = 2.8f;
    constexpr float kBoardLength = 2.8f;

    glPushMatrix();
    applyPlacement(site.divingTower);
    glTranslatef(0.0f, kBoardBaseY, kFulcrumZ);

    // Fulcrum block and roller sitting flush on the 3 m platform.
    setColor(palette::kFrame);
    blockAt({0.0f, 0.0f, 0.15f}, 0.65f, 0.12f, 0.35f);
    blockAt({0.0f, 0.0f, 1.00f}, 0.65f, 0.14f, 0.16f);

    // Springboard flexing about its rear anchor.
    glPushMatrix();
    glTranslatef(0.0f, 0.12f, 0.0f);
    glRotatef(dive.bendDeg, 1.0f, 0.0f, 0.0f);
    setColor(palette::kAccentBlue);
    blockAt({0.0f, 0.0f, kBoardLength * 0.5f}, 0.55f, 0.06f, kBoardLength);
    setColor(palette::kCanvasWhite);
    blockAt({0.0f, 0.06f, kBoardLength - 0.25f}, 0.55f, 0.02f, 0.45f);
    glPopMatrix();

    // Stylized diver positioned relative to the board tip, with squash & stretch.
    glPushMatrix();
    glTranslatef(0.0f, 0.18f + dive.diverY, kBoardLength - 0.2f + dive.diverZ);
    glRotatef(dive.diverPitchDeg, 1.0f, 0.0f, 0.0f);
    glScalef(dive.scaleXZ, dive.scaleY, dive.scaleXZ);

    setColor(palette::kAccentTeal);  // torso
    blockAt({0.0f, 0.45f, 0.0f}, 0.34f, 0.55f, 0.22f);
    setColor(palette::kCanvasYellow);  // swim cap / head
    glPushMatrix();
    glTranslatef(0.0f, 1.16f, 0.0f);
    shapes::sphere(0.14f, 8, 5);
    glPopMatrix();
    setColor(palette::kDoor);  // legs
    blockAt({-0.09f, 0.0f, 0.0f}, 0.12f, 0.45f, 0.12f);
    blockAt({0.09f, 0.0f, 0.0f}, 0.12f, 0.45f, 0.12f);
    setColor(palette::kDoor);  // arms raised
    blockAt({-0.23f, 0.72f, 0.0f}, 0.09f, 0.48f, 0.09f);
    blockAt({0.23f, 0.72f, 0.0f}, 0.09f, 0.48f, 0.09f);
    glPopMatrix();

    glPopMatrix();
}

}  // namespace team14
