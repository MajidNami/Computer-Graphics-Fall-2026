// Physics department in front of the museum (exhibits: PhysicsHall.cpp) and the frame of its roof door.
//
// Hierarchy:  museum frame -> wing frame (centre of the wing's footprint) -> parts.
// Everything is modelled in metres of the museum frame; the museum's root scale is
// applied above, so the wing needs no scale of its own.

#include "Wing.h"
#include "Helpers.h"
#include "Museum.h"

namespace team02 {

namespace {

const float kHalfW = kWingW * 0.5f;
const float kHalfL = kWingL * 0.5f;

// Window with a pale frame and blue glass, origin at its centre, facing +z.
void drawWingWindow() {
    glColor3f(0.86f, 0.88f, 0.92f);
    frontQuadAt(0.0f, 0.0f, 0.06f, kWindowW + 0.2f, kWindowLowH + 0.2f);
    glColor3f(0.16f, 0.36f, 0.56f);
    frontQuadAt(0.0f, 0.0f, 0.09f, kWindowW, kWindowLowH);
}

// Front wall (z = +kHalfL side): a pier each side of the doorway and a beam above it.
void drawFrontWall() {
    const float doorHalf = kWingDoorW * 0.5f;
    const float pierW = kHalfW - doorHalf;
    const float z = kHalfL - kMuseumWallT * 0.5f;
    glColor3f(0.86f, 0.85f, 0.80f);
    for (int side = -1; side <= 1; side += 2) {
        boxAt(side * (doorHalf + pierW * 0.5f), kMuseumWallMidY, z,
              pierW, kMuseumWallH, kMuseumWallT);
    }
    const float beamH = kMuseumFloor2 - (kMuseumBase + kWingDoorH);
    boxAt(0.0f, kMuseumFloor2 - beamH * 0.5f, z, kWingDoorW, beamH, kMuseumWallT);

    // A row of windows each side of the door, one shape placed many times.
    for (int i = 0; i < kFrontCases; ++i) {
        for (int side = -1; side <= 1; side += 2) {
            glPushMatrix();
            glTranslatef(side * (5.7f + i * kWindowPitch), kWindowLowY, kHalfL);
            drawWingWindow();
            glPopMatrix();
        }
    }
}

// Side walls with two windows each.
void drawSideWalls() {
    glColor3f(0.86f, 0.85f, 0.80f);
    for (int side = -1; side <= 1; side += 2) {
        boxAt(side * (kHalfW - kMuseumWallT * 0.5f), kMuseumWallMidY, 0.0f,
              kMuseumWallT, kMuseumWallH, kWingL);
    }
    for (int side = -1; side <= 1; side += 2) {
        for (int i = -1; i <= 1; i += 2) {
            glPushMatrix();
            glTranslatef(side * kHalfW, kWindowLowY, i * 2.0f);
            glRotatef(side * 90.0f, 0.0f, 1.0f, 0.0f);   // the window faces outwards
            drawWingWindow();
            glPopMatrix();
        }
    }
}

// Flat roof, level with the museum's upper floor, and the parapet round its three free edges.
void drawRoof() {
    const float ov = kWingOverhang;
    const float slabY = kMuseumCeil1 + kMuseumSlab2T * 0.5f;
    glColor3f(0.58f, 0.59f, 0.62f);
    boxAt(0.0f, slabY, 0.5f * ov, kWingW + 2.0f * ov, kMuseumSlab2T, kWingL + ov);

    const float xEdge = kHalfW + ov - kParapetT * 0.5f;
    const float zEdge = kHalfL + ov - kParapetT * 0.5f;
    const float parapetY = kMuseumFloor2 + kParapetH * 0.5f;
    glColor3f(0.80f, 0.80f, 0.78f);
    for (int side = -1; side <= 1; side += 2) {
        boxAt(side * xEdge, parapetY, 0.5f * ov, kParapetT, kParapetH, kWingL + ov);
    }
    boxAt(0.0f, parapetY, zEdge, kWingW + 2.0f * ov, kParapetH, kParapetT);

    glColor3f(0.30f, 0.33f, 0.38f);                       // cap rail on top of the parapet
    const float capY = kMuseumFloor2 + kParapetH + 0.03f;
    for (int side = -1; side <= 1; side += 2) {
        boxAt(side * xEdge, capY, 0.5f * ov, kParapetT + 0.1f, 0.06f, kWingL + ov);
    }
    boxAt(0.0f, capY, zEdge, kWingW + 2.0f * ov, 0.06f, kParapetT + 0.1f);
}

}  // namespace

void drawPhysicsWing() {
    glPushMatrix();
    glTranslatef(kWingCx, 0.0f, kWingCz);               // wing frame: centre of its footprint

    // Foundation: same height and colour as the museum's, with the same overhang.
    const float ov = kWingOverhang;
    glColor3f(0.34f, 0.36f, 0.40f);
    boxAt(0.0f, kMuseumBase * 0.5f, 0.5f * ov, kWingW + 2.0f * ov, kMuseumBase, kWingL + 2.0f * ov);

    drawSideWalls();
    drawFrontWall();

    // Hall shell: floor finish and a few light strips under the roof.
    glColor3f(0.82f, 0.80f, 0.76f);
    flatAt(0.0f, kMuseumBase + 0.01f, -0.25f, kWingW - 2.0f * kMuseumWallT, kWingL - kMuseumWallT);
    for (int i = 0; i < kWingLights; ++i) {
        const float x = (i - 0.5f * (kWingLights - 1)) * 11.0f;
        drawLedStrip(x, kMuseumCeil1 - 0.05f, 0.0f, 6.0f);
    }

    drawRoof();
    glPopMatrix();
}

// The bay of the glass wall between two posts is the doorway: jambs, header and threshold.
void drawRoofDoorFrame() {
    glPushMatrix();
    glTranslatef(kRoofDoorX, kMuseumFloor2, kMuseumWallZ);
    glColor3f(0.92f, 0.94f, 0.96f);
    for (int side = -1; side <= 1; side += 2) {
        boxAt(side * (kRoofDoorW * 0.5f + 0.06f), kRoofDoorH * 0.5f, 0.0f, 0.12f, kRoofDoorH, 0.16f);
    }
    boxAt(0.0f, kRoofDoorH + 0.06f, 0.0f, kRoofDoorW + 0.24f, 0.12f, 0.16f);
    glColor3f(0.30f, 0.33f, 0.38f);
    boxAt(0.0f, 0.01f, 0.0f, kRoofDoorW, 0.02f, 0.20f);   // threshold
    glPopMatrix();
}

void addPhysicsWingColliders(Context& ctx, const Layout& layout) {
    const float ov = kWingOverhang;
    const float doorHalf = kWingDoorW * 0.5f;
    const float pierW = kHalfW - doorHalf;
    const float t = kMuseumWallT;
    const float top = kMuseumFloor2;                    // the roof is a walkable surface

    // Floor (a low step up from the grass).
    addMuseumBox(ctx, layout, kWingCx, kWingCz + 0.5f * ov, kHalfW + ov, kHalfL + ov, 0.0f, kMuseumBase);

    // Side walls and the front wall with its doorway.
    for (int side = -1; side <= 1; side += 2) {
        addMuseumBox(ctx, layout, kWingCx + side * (kHalfW - 0.5f * t), kWingCz, 0.5f * t, kHalfL,
                     0.0f, top);
        addMuseumBox(ctx, layout, kWingCx + side * (doorHalf + 0.5f * pierW), kWingCz + kHalfL - 0.5f * t,
                     0.5f * pierW, 0.5f * t, 0.0f, top);
    }
    addMuseumBox(ctx, layout, kWingCx, kWingCz + kHalfL - 0.5f * t, doorHalf, 0.5f * t,
                 0.0f, top, kMuseumBase + kWingDoorH);        // beam above the doorway

    // Roof slab, and the parapet on top of it along the three free edges.
    addMuseumBox(ctx, layout, kWingCx, kWingCz + 0.5f * ov, kHalfW + ov, kHalfL + 0.5f * ov,
                 0.0f, top, kMuseumCeil1);
    const float parapetTop = top + kParapetH;
    for (int side = -1; side <= 1; side += 2) {
        addMuseumBox(ctx, layout, kWingCx + side * (kHalfW + ov - 0.5f * kParapetT), kWingCz + 0.5f * ov,
                     0.5f * kParapetT, kHalfL + 0.5f * ov, 0.0f, parapetTop, top);
    }
    addMuseumBox(ctx, layout, kWingCx, kWingCz + kHalfL + ov - 0.5f * kParapetT, kHalfW + ov,
                 0.5f * kParapetT, 0.0f, parapetTop, top);
}

}  // namespace team02
