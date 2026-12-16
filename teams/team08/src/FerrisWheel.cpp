#include "FerrisWheel.h"

#include <cmath>

#include <citylab/CityLab.h>

#include "Buildings.h"
#include "Parts.h"

namespace team08 {

using namespace citylab;

namespace {
// Where the wheel stands on the roof (roof frame), clear of the dome, the
// skylights (z 1.5..6.5) and the air-conditioning units (z -10.5..-7.5).
constexpr float kBaseX = 16.5f, kBaseZ = -2.5f;
constexpr float kHubY = 9.3f;          // axle height above the roof
constexpr float kRimZ = 0.8f;          // the two rims, at z = -0.8 and +0.8
constexpr float kFrameZ = 1.4f;        // the two A-frames
constexpr float kLegSpread = 4.5f;     // half the A-frame's foot width
constexpr float kCabinHang = 0.56f;    // pivot to cabin roof

constexpr int kGondolaStyles = 4;
const float kGondolaColours[kGondolaStyles][3] = {{0.85f, 0.20f, 0.25f}, {0.95f, 0.70f, 0.15f}, {0.20f, 0.55f, 0.80f},
                                    {0.30f, 0.65f, 0.40f}};

// Level 1 (static): platform, two A-frames and the axle, in the base frame.
void drawBase() {
    glColor3f(0.55f, 0.55f, 0.57f);  // boarding platform
    glPushMatrix();
    glTranslatef(0.0f, 0.15f, 0.0f);
    scaledBox(4.0f, 0.3f, 3.6f);
    glPopMatrix();

    const float legLength = std::sqrt(kLegSpread * kLegSpread + kHubY * kHubY);
    const float legDegrees = std::atan2(kLegSpread, kHubY) * 180.0f / 3.14159265f;
    glColor3f(0.92f, 0.92f, 0.94f);
    for (float z : {-kFrameZ, kFrameZ}) {
        for (float side : {-1.0f, 1.0f}) {  // a leg leans from its foot (side * spread, 0) to the hub
            glPushMatrix();
            glTranslatef(side * kLegSpread * 0.5f, kHubY * 0.5f, z);
            glRotatef(side * legDegrees, 0.0f, 0.0f, 1.0f);
            scaledBox(0.25f, legLength, 0.25f);
            glPopMatrix();
        }
        glPushMatrix();  // cross brace
        glTranslatef(0.0f, 3.0f, z);
        scaledBox(2.0f * kLegSpread * (1.0f - 3.0f / kHubY), 0.18f, 0.18f);
        glPopMatrix();
    }

    glColor3f(0.40f, 0.40f, 0.44f);  // axle along z
    glPushMatrix();
    glTranslatef(0.0f, kHubY, -kFrameZ - 0.2f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);  // the cylinder's +y becomes +z
    shapes::cylinder(0.18f, 2.0f * kFrameZ + 0.4f, 10);
    glPopMatrix();
}

// Level 2: the wheel, in the wheel frame (origin on the axle, turning about z).
void drawWheel() {
    glColor3f(0.95f, 0.95f, 0.97f);
    for (float z : {-kRimZ, kRimZ}) {
        glPushMatrix();  // a rim: the SDK torus lies in the XZ plane; Rx(90) stands it up
        glTranslatef(0.0f, 0.0f, z);
        glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
        shapes::torus(kWheelRadius, 0.1f, 32, 5);
        glPopMatrix();
        for (int k = 0; k < kWheelGondolas; ++k) {  // spokes, hub to rim
            glPushMatrix();
            glRotatef(360.0f * static_cast<float>(k) / kWheelGondolas, 0.0f, 0.0f, 1.0f);
            glTranslatef(kWheelRadius * 0.5f, 0.0f, z);
            scaledBox(kWheelRadius, 0.09f, 0.09f);
            glPopMatrix();
        }
    }
    glColor3f(0.85f, 0.68f, 0.25f);  // hub
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, -kRimZ - 0.1f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    shapes::cylinder(0.45f, 2.0f * kRimZ + 0.2f, 12);
    glPopMatrix();
    glColor3f(0.70f, 0.70f, 0.74f);  // the bar between the rims that carries each gondola
    for (int k = 0; k < kWheelGondolas; ++k) {
        glPushMatrix();
        glRotatef(360.0f * static_cast<float>(k) / kWheelGondolas, 0.0f, 0.0f, 1.0f);
        glTranslatef(kWheelRadius, 0.0f, 0.0f);
        scaledBox(0.12f, 0.12f, 2.0f * kRimZ + 0.1f);
        glPopMatrix();
    }
}

// Level 3: a gondola in its own frame: origin at its pivot, hanging down.
void drawGondola(int k) {
    const float* c = kGondolaColours[k % kGondolaStyles];
    glColor3f(0.35f, 0.35f, 0.38f);  // hanger
    glPushMatrix();
    glTranslatef(0.0f, -0.25f, 0.0f);
    scaledBox(0.08f, 0.5f, 0.08f);
    glPopMatrix();
    glColor3f(c[0], c[1], c[2]);  // roof and cabin
    glPushMatrix();
    glTranslatef(0.0f, -kCabinHang + 0.06f, 0.0f);
    scaledBox(1.5f, 0.12f, 1.4f);
    glTranslatef(0.0f, -0.56f, 0.0f);
    scaledBox(1.4f, 1.0f, 1.3f);
    glColor3f(0.25f, 0.32f, 0.38f);  // window band all round
    glTranslatef(0.0f, 0.18f, 0.0f);
    scaledBox(1.42f, 0.42f, 1.32f);
    glPopMatrix();
}
}  // namespace

void FerrisWheel::init() {
    // The parts are rigid; only the transforms between them move, so the
    // geometry is compiled once and draw() places it with the joint angles.
    base_ = glGenLists(1);
    glNewList(base_, GL_COMPILE);
    drawBase();
    glEndList();
    wheel_ = glGenLists(1);
    glNewList(wheel_, GL_COMPILE);
    drawWheel();
    glEndList();
    gondolas_ = glGenLists(kGondolaStyles);
    for (int k = 0; k < kGondolaStyles; ++k) {
        glNewList(gondolas_ + k, GL_COMPILE);
        drawGondola(k);
        glEndList();
    }
}

void FerrisWheel::update(float dt) {
    theta_ = std::fmod(theta_ + kWheelDegreesPerSecond * dt, 360.0f);
}

void FerrisWheel::draw(const SiteLayout& layout) const {
    glPushMatrix();
    applyMallFrame(layout);                       // the mall frame (phase 1)
    glTranslatef(0.0f, kMallRoofTopY, 0.0f);      // the roof frame
    glTranslatef(kBaseX, 0.0f, kBaseZ);           // level 1: the base on the roof
    glCallList(base_);

    glTranslatef(0.0f, kHubY, 0.0f);              // the axle
    glRotatef(theta_, 0.0f, 0.0f, 1.0f);          // level 2, joint 1: Rz(theta)
    glCallList(wheel_);

    for (int k = 0; k < kWheelGondolas; ++k) {
        const float slot = 360.0f * static_cast<float>(k) / kWheelGondolas;
        glPushMatrix();
        glRotatef(slot, 0.0f, 0.0f, 1.0f);        // to the k-th pivot ...
        glTranslatef(kWheelRadius, 0.0f, 0.0f);   // ... on the rim
        glRotatef(-(theta_ + slot), 0.0f, 0.0f, 1.0f);  // level 3, joint 2: undo the parents' turn
        glCallList(gondolas_ + k % kGondolaStyles);
        glPopMatrix();
    }
    glPopMatrix();
}

}  // namespace team08
