// Planetarium: ring of wall bays, dome, seats and star projector.

#include "Planetarium.h"
#include "Helpers.h"
#include "HandMade.h"

namespace team02 {

namespace {

void drawWallRing();
void drawPlanetariumEntrance();
void drawDome();
void drawInterior();
void drawSeats();

// One planetarium wall bay in its own frame: origin at the centre of the
// panel, +z pointing out of the building, +x along the wall.
// Level 3 of the hierarchy: panel, two windows, fin (4 parts).
void drawWallBay(int bay) {

    // Chrome panel (unit box, non-uniform scale).
    const float tone = (bay % 2 == 0) ? 0.72f : 0.66f;
    glColor3f(tone, tone + 0.03f, tone + 0.07f);
    glPushMatrix();
    glScalef(kBayWidth, kWallHeight, kWallThickness);
    shapes::box(1.0f, 1.0f, 1.0f);
    glPopMatrix();

    // Two tall blue glass windows on the outer face.
    glColor3f(0.08f, 0.26f, 0.52f);
    for (int side = -1; side <= 1; side += 2) {
        glPushMatrix();
        glTranslatef(side * kBayWidth * 0.21f, 0.0f, kWallThickness * 0.5f + 0.01f);
        glScalef(kBayWidth * 0.2f, kWallHeight * 0.76f, 0.04f);
        shapes::box(1.0f, 1.0f, 1.0f);
        glPopMatrix();
    }

    // Bright vertical fin on the +x edge; hides the notch between bays.
    glColor3f(0.88f, 0.90f, 0.94f);
    boxAt(kBayWidth * 0.5f, 0.0f, 0.0f, 0.26f, kWallHeight, kWallThickness + 0.16f);
}

// One reclining seat. Origin on the floor, front faces +z.
void drawSeat() {
    const float pedestalH = 0.30f;
    const float cushionH  = 0.16f;
    const float backW     = 0.90f;
    const float backH     = 0.85f;
    const float backT     = 0.14f;

    // Pedestal and cushion.
    glColor3f(0.16f, 0.18f, 0.24f);
    shapes::cylinder(0.16f, pedestalH, 4, false);

    glColor3f(0.10f, 0.22f, 0.45f);
    boxAt(0.0f, pedestalH + cushionH * 0.5f, 0.0f, 0.90f, cushionH, 0.85f);

    // Backrest, reclined about the bottom edge it is hinged on.
    glColor3f(0.12f, 0.30f, 0.58f);
    glPushMatrix();
    glTranslatef(0.0f, pedestalH + cushionH * 0.5f + backH * 0.5f, -0.40f);
    rotateAboutPoint(-18.0f, 1.0f, 0.0f, 0.0f, 0.0f, -backH * 0.5f, 0.0f);
    shapes::box(backW, backH, backT);
    glPopMatrix();
}

// A ball covered with small glowing-blue lenses (projector).
void drawLensBall(float radius) {
    glColor3f(0.30f, 0.34f, 0.42f);
    shapes::sphere(radius, 6, 4);

    const float polarDeg[] = {40.0f, 90.0f, 140.0f};
    const int   lensesPerRing = 6;

    glColor3f(0.35f, 0.80f, 1.0f);
    for (float polar : polarDeg) {
        for (int k = 0; k < lensesPerRing; ++k) {
            glPushMatrix();
            glRotatef(k * (360.0f / lensesPerRing), 0.0f, 1.0f, 0.0f);
            glRotatef(polar, 0.0f, 0.0f, 1.0f);
            glTranslatef(0.0f, radius - 0.03f, 0.0f);
            shapes::cylinder(0.05f, 0.10f, 4, false);
            glTranslatef(0.0f, 0.10f, 0.0f);       // outer cap only; the other is inside the ball
            shapes::disk(0.05f, 4);
            glPopMatrix();
        }
    }
}

// Star projector: base, column and a tilted arm with a lens ball at each end.
void drawProjector() {
    const float columnH = 1.45f;
    const float armHalf = 0.80f;

    glColor3f(0.20f, 0.23f, 0.29f);
    shapes::cylinder(0.85f, 0.25f, 24, false);   // open below: it stands on the floor
    glPushMatrix();
    glTranslatef(0.0f, 0.25f, 0.0f);
    shapes::disk(0.85f, 24);
    glPopMatrix();

    glColor3f(0.38f, 0.42f, 0.49f);
    shapes::cylinder(0.30f, columnH, 16);

    glPushMatrix();
    glTranslatef(0.0f, columnH, 0.0f);
    glRotatef(22.0f, 0.0f, 0.0f, 1.0f);       // tilt about z

    glColor3f(0.55f, 0.59f, 0.66f);
    glPushMatrix();
    glTranslatef(0.0f, -armHalf, 0.0f);
    shapes::cylinder(0.09f, 2.0f * armHalf, 10);
    glPopMatrix();

    for (int end = -1; end <= 1; end += 2) {
        glPushMatrix();
        glTranslatef(0.0f, end * armHalf, 0.0f);
        drawLensBall(0.42f);
        glPopMatrix();
    }
    glPopMatrix();
}

// Stars spread evenly over the inner dome. Origin: dome base centre.
// Unlit points, drawn in two passes: dim small stars, then bright big ones.
void drawStars() {
    const float starRadius = kInnerDomeRadius - 0.15f;

    glDisable(GL_LIGHTING);
    for (int pass = 0; pass < 2; ++pass) {
        const bool bright = (pass == 1);
        glPointSize(bright ? 4.0f : 2.0f);
        if (bright) glColor3f(1.0f, 0.95f, 0.80f);
        else        glColor3f(0.75f, 0.85f, 1.0f);

        glBegin(GL_POINTS);
        for (int i = 0; i < kStarCount; ++i) {
            if ((i % 9 == 0) != bright) continue;
            const float h = (i + 0.5f) / kStarCount;
            const float ringR = std::sqrt(1.0f - h * h);
            const float a = i * kGoldenAngle;
            glVertex3f(starRadius * ringR * std::cos(a),
                       starRadius * h,
                       starRadius * ringR * std::sin(a));
        }
        glEnd();
    }
    glPointSize(1.0f);
    glEnable(GL_LIGHTING);
}

// Glowing dots on both sides of the aisle. Origin: interior floor.
void drawAisleLights() {
    glDisable(GL_LIGHTING);
    glColor3f(0.25f, 0.85f, 1.0f);
    for (int i = 0; i < kAisleLightCount; ++i) {
        for (int side = -1; side <= 1; side += 2) {
            glPushMatrix();
            glTranslatef(side * 1.2f, 0.07f, 1.5f + i * 1.0f);
            shapes::sphere(0.07f, 4, 2);
            glPopMatrix();
        }
    }
    glEnable(GL_LIGHTING);
}

// One bay per 30 degrees, entrance bay skipped.
void drawWallRing() {
    for (int bay = 1; bay < kBayCount; ++bay) {
        glPushMatrix();
        glRotatef(bay * kBayStepDeg, 0.0f, 1.0f, 0.0f);
        glTranslatef(0.0f, kFloorY + kWallHeight * 0.5f, kWallRadius);
        drawWallBay(bay);
        glPopMatrix();
    }
}

// Pillars, lintel, open glass doors and a wedge canopy.
void drawPlanetariumEntrance() {
    const float pillarX = kPlanDoorHalfWidth + 0.2f;
    const float wallMidY = kFloorY + kWallHeight * 0.5f;

    glColor3f(0.88f, 0.90f, 0.94f);
    for (int side = -1; side <= 1; side += 2) {
        boxAt(side * pillarX, wallMidY, kWallRadius, 0.4f, kWallHeight, kWallThickness);
    }
    boxAt(0.0f, kWallTop - 0.175f, kWallRadius, 2.0f * pillarX + 0.4f, 0.35f, kWallThickness);

    // Cantilevered canopy: the hand-made wedge, stretched by a
    // non-uniform scale (width, thickness 0.5, depth 2.6).
    const float canopyWidth  = 2.0f * pillarX + 1.0f;
    const float canopyDepth  = 2.6f;
    const float canopyFrontZ = kWallRadius + 0.4f + canopyDepth;
    glColor3f(0.78f, 0.82f, 0.88f);
    glPushMatrix();
    glTranslatef(0.0f, kWallTop - 0.40f, kWallRadius + 0.4f + canopyDepth * 0.5f);
    glScalef(canopyWidth, 0.5f, canopyDepth);
    drawWedge();
    glPopMatrix();

    // Two slim supports under the front corners (they reach the ground).
    glColor3f(0.82f, 0.85f, 0.90f);
    for (int side = -1; side <= 1; side += 2) {
        glPushMatrix();
        glTranslatef(side * (canopyWidth * 0.5f - 0.3f), 0.03f, canopyFrontZ - 0.1f);
        shapes::cylinder(0.07f, kWallTop - 0.40f - 0.03f, 10);
        glPopMatrix();
    }
}

// Outer shell, inner screen and a small crown.
void drawDome() {
    glPushMatrix();
    glTranslatef(0.0f, kWallTop, 0.0f);

    drawDomeShell(kDomeRadius, false);
    drawDomeShell(kInnerDomeRadius, true);
    drawStars();

    // Crown: mast with a ball on top.
    glColor3f(0.85f, 0.88f, 0.92f);
    glTranslatef(0.0f, kDomeRadius - 0.1f, 0.0f);
    shapes::cylinder(0.12f, 1.5f, 12);
    glTranslatef(0.0f, 1.5f, 0.0f);
    shapes::sphere(0.22f, 10, 8);

    glPopMatrix();
}

// Floor, seats and projector. The origin is moved onto the floor.
void drawInterior() {
    glPushMatrix();
    glTranslatef(0.0f, kFloorY + kInteriorFloorLift, 0.0f);

    glColor3f(0.10f, 0.11f, 0.16f);
    shapes::disk(kInteriorFloorRadius, 48);

    drawSeats();
    drawProjector();
    drawAisleLights();

    glPopMatrix();
}

// One seat geometry, placed on concentric arcs (angle measured from +z).
void drawSeats() {
    for (const SeatRow& row : kSeatRows) {
        for (int i = 0; i < row.count; ++i) {
            const float t = (row.count > 1)
                ? static_cast<float>(i) / (row.count - 1) : 0.5f;
            const float angleDeg =
                kSeatArcStartDeg + t * (kSeatArcEndDeg - kSeatArcStartDeg);
            const float rad = angleDeg * kDegToRad;

            glPushMatrix();
            glTranslatef(row.radius * std::sin(rad), 0.0f,
                         row.radius * std::cos(rad));
            // A seat's front is +z; turn it to face the room centre.
            glRotatef(angleDeg + 180.0f, 0.0f, 1.0f, 0.0f);
            drawSeat();
            glPopMatrix();
        }
    }
}

}  // namespace

// Planetarium
//
// Hierarchy (part 6):
// entrance towards the gate (+z)
//   level 2  wall bay            Ry(bay angle) * T(0, y, R)      (11 bays)
//   level 3  panel, 2 windows, fin                               (44 parts)
// Move or rotate only the level-1 transform and everything follows.
void drawPlanetarium(const Layout& layout) {
    glPushMatrix();
    glTranslatef(layout.planX, 0.0f, layout.planZ);
    glRotatef(kFaceGateDeg, 0.0f, 1.0f, 0.0f);   // entrance towards the gate (+z)

    // Foundation.
    glColor3f(0.30f, 0.33f, 0.37f);
    shapes::cylinder(kFoundationRadius, kFloorY, 48, false);   // open below: it stands on the floor
    glPushMatrix();
    glTranslatef(0.0f, kFloorY, 0.0f);
    shapes::disk(kFoundationRadius, 48);
    glPopMatrix();

    drawWallRing();
    drawPlanetariumEntrance();
    drawDome();
    drawInterior();

    glPopMatrix();
}

// Each wall bay is split into three short pieces; the doorway stays open.
void addPlanetariumColliders(Context& ctx, const Layout& layout) {
    // Computed in the planetarium's own frame, then placed and scaled by `add`.
    const float cx0 = 0.0f;
    const float cz0 = 0.0f;
    const auto add = [&](const glm::vec3& lo, const glm::vec3& hi) {
        addScaledCollider(ctx, layout.planX, layout.planZ, 1.0f, kFaceGateDeg, lo, hi);
    };

    for (int bay = 1; bay < kBayCount; ++bay) {
        const float angle = bay * kBayStepDeg * kDegToRad;
        const float s = std::sin(angle);
        const float c = std::cos(angle);

        for (int piece = -1; piece <= 1; ++piece) {
            // Offset along the wall tangent (c, -s).
            const float along = piece * kBayWidth / 3.0f;
            const float cx = cx0 + kWallRadius * s + along * c;
            const float cz = cz0 + kWallRadius * c - along * s;

            // Half extents of the axis-aligned box around the piece.
            const float hx = std::fabs(c) * kBayWidth / 6.0f
                           + std::fabs(s) * kWallThickness * 0.5f;
            const float hz = std::fabs(s) * kBayWidth / 6.0f
                           + std::fabs(c) * kWallThickness * 0.5f;

            add({cx - hx, 0.0f, cz - hz},
                            {cx + hx, kWallTop, cz + hz});
        }
    }

    // Door pillars.
    for (int side = -1; side <= 1; side += 2) {
        const float px = cx0 + side * (kPlanDoorHalfWidth + 0.2f);
        add({px - 0.2f, 0.0f, cz0 + kWallRadius - 0.4f},
                        {px + 0.2f, kWallTop, cz0 + kWallRadius + 0.4f});
    }

    // Star projector in the middle of the room.
    add({cx0 - 0.9f, 0.0f, cz0 - 0.9f},
                    {cx0 + 0.9f, 2.7f, cz0 + 0.9f});
}

}  // namespace team02
