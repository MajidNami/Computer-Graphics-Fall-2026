// Door geometry and the proximity doors of the planetarium and museum.

#include "Doors.h"
#include "Helpers.h"

namespace team02 {

namespace {

// Frame of one sliding glass leaf; origin at its bottom centre. handleSide
// (-1 or 1) is the edge that meets the other leaf.
void drawSlidingFrame(float w, float h, int handleSide) {
    glColor3f(0.75f, 0.78f, 0.82f);
    for (int side = -1; side <= 1; side += 2) {                 // stiles
        boxAt(side * (w - kSlideFrameW) * 0.5f, h * 0.5f, 0.0f,
              kSlideFrameW, h, kSlideFrameD);
    }
    for (float y : {kSlideFrameW * 0.5f, h - kSlideFrameW * 0.5f}) {   // rails
        boxAt(0.0f, y, 0.0f, w - 2.0f * kSlideFrameW, kSlideFrameW, kSlideFrameD);
    }
    glColor3f(0.20f, 0.22f, 0.26f);
    boxAt(handleSide * (w * 0.5f - 0.22f), 1.1f, 0.05f, 0.05f, 0.6f, 0.04f);
}

}  // namespace

// Two glass door leaves, each modelled closed and swung open outwards (+z)
// about its outer edge. Origin: bottom centre of the doorway (xy-plane).
// The caller sets the colour.
void drawDoorLeaves(float doorWidth, float doorHeight, float openDeg) {
    const float leafW = doorWidth * 0.5f;
    for (int side = -1; side <= 1; side += 2) {
        const float centreX = side * leafW * 0.5f;   // closed leaf centre
        const float hingeX  = side * leafW * 0.5f;   // p: outer edge, leaf frame

        glPushMatrix();
        glTranslatef(centreX, doorHeight * 0.5f, 0.0f);
        rotateAboutPoint(side * openDeg, 0.0f, 1.0f, 0.0f, hingeX, 0.0f, 0.0f);
        shapes::box(leafW, doorHeight, 0.06f);
        glPopMatrix();
    }
}

// Hinged pair: each leaf swings outwards about its outer edge, using
// T(p) * R * T(-p) inside drawDoorLeaves (see rotateAboutPoint).
void drawPlanetariumDoors(const Layout& layout, const DoorMotion& door) {
    glColor3f(0.45f, 0.72f, 0.92f);
    glPushMatrix();
    glTranslatef(layout.planX, kFloorY, layout.planZ);
    glRotatef(kFaceGateDeg, 0.0f, 1.0f, 0.0f);          // same turn as the building
    glTranslatef(0.0f, 0.0f, kWallRadius);              // to the doorway in bay 0
    drawDoorLeaves(2.0f * kPlanDoorHalfWidth, kPlanDoorHeight,
                   kPlanDoorOpenDeg * door.open());
    glPopMatrix();
}

// Hinged pair in the glass wall of the upper floor; same leaves as the planetarium,
// at the museum's scale, swinging out (+z) onto the wing roof.
void drawRoofDoor(const Layout& layout, const DoorMotion& door) {
    glColor3f(0.55f, 0.82f, 1.0f);
    glPushMatrix();
    glTranslatef(layout.roofDoorX, layout.roofY, layout.roofDoorZ);
    glScalef(kMuseumScale, kMuseumScale, kMuseumScale);
    drawDoorLeaves(kRoofDoorW, kRoofDoorH, kRoofDoorOpenDeg * door.open());
    glPopMatrix();
}

// Sliding pair: each leaf translates sideways, away from the centre.
void drawMuseumDoors(const Layout& layout, const DoorMotion& door) {
    const float leafW = kMuseumDoorW * 0.5f;
    const float slide = kSlideTravel * door.open();

    glPushMatrix();
    glTranslatef(layout.museumX, kMuseumBase * kMuseumScale, layout.museumZ + kSlideZ * kMuseumScale);
    glScalef(kMuseumScale, kMuseumScale, kMuseumScale);

    // Solid parts first: metal frame and handle of both leaves.
    for (int side = -1; side <= 1; side += 2) {
        glPushMatrix();
        glTranslatef(side * (leafW * 0.5f + slide), 0.0f, 0.0f);
        drawSlidingFrame(leafW, kMuseumDoorH, -side);
        glPopMatrix();
    }

    // Then the see-through panes.
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glColor4f(0.55f, 0.82f, 1.0f, 0.30f);
    for (int side = -1; side <= 1; side += 2) {
        boxAt(side * (leafW * 0.5f + slide), kMuseumDoorH * 0.5f, 0.0f,
              leafW - 2.0f * kSlideFrameW, kMuseumDoorH - 2.0f * kSlideFrameW, 0.02f);
    }
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    glPopMatrix();
}

}  // namespace team02
