// Science museum: shell, ground-floor exhibits, spiral stair and colliders.

#include "Museum.h"
#include "Helpers.h"
#include "HandMade.h"
#include "Fossils.h"
#include "Botanical.h"
#include "Wing.h"

namespace team02 {

namespace {

void drawMuseumShell();
void drawDoorRail();
void drawMuseumEntrance();
void drawUpperFloor();
void drawMuseumInterior();
void drawDisplayCases(bool glassPass);

// A display case's position on the floor and the way it faces.
struct CaseSlot {
    float x, z, yawDeg;
};

// Every wall of the ground floor gets a row of cases facing into the room.
std::vector<CaseSlot> museumCaseSlots() {
    std::vector<CaseSlot> slots;
    const float backZ  = -kMuseumInnerZ + kCaseD * 0.5f + 0.02f;
    const float frontZ =  kMuseumInnerZ - kCaseD * 0.5f - 0.02f;
    const float leftX  = -kMuseumInnerX + kCaseD * 0.5f + 0.02f;

    for (int i = 0; i < kBackCases; ++i) {
        slots.push_back({(i - (kBackCases - 1) * 0.5f) * 4.1f, backZ, 0.0f});
    }
    for (int i = 0; i < kSideCases; ++i) {
        const float z = (i - (kSideCases - 1) * 0.5f) * 5.6f;
        slots.push_back({ leftX, z,  90.0f});
        slots.push_back({-leftX, z, -90.0f});
    }
    for (int i = 0; i < kFrontCases; ++i) {
        const float x = 5.7f + i * 3.2f;      // clear of the doorway
        slots.push_back({-x, frontZ, 180.0f});
        slots.push_back({ x, frontZ, 180.0f});
    }
    return slots;
}

// Solid parts of a case: cabinet, back panel, crystals, a rock and glowing
// lights. Origin: floor centre of the footprint, front faces +z. The
// crystals and the rock depend on the case index.
void drawCaseSolid(int index) {
    const Rgb& gem  = kCrystalColors[index % kCrystalColorCount];
    const Rgb& rock = kRockColors[(index * 5 + 2) % kRockColorCount];
    const float lipTop = kCaseBaseH + 0.04f;
    const float shelfY = lipTop + 0.16f;            // top of the velvet riser
    const float capY   = kCaseBaseH + kCaseGlassH + 0.04f;

    glColor3f(0.20f, 0.17f, 0.15f);                 // cabinet
    boxAt(0.0f, kCaseBaseH * 0.5f, 0.0f, kCaseW, kCaseBaseH, kCaseD);
    glColor3f(0.78f, 0.80f, 0.84f);                 // metal lip and cap
    boxAt(0.0f, kCaseBaseH + 0.02f, 0.0f, kCaseW + 0.06f, 0.04f, kCaseD + 0.06f);
    boxAt(0.0f, capY, 0.0f, kCaseW + 0.06f, 0.08f, kCaseD + 0.06f);
    glColor3f(0.06f, 0.07f, 0.14f);                 // dark back panel
    frontQuadAt(0.0f, lipTop + kCaseGlassH * 0.5f, -kCaseD * 0.5f + 0.06f,
                kCaseW, kCaseGlassH);
    glColor3f(0.12f, 0.10f, 0.20f);                 // velvet riser
    boxAt(0.0f, lipTop + 0.08f, 0.0f, 1.9f, 0.16f, 0.7f);

    // Two crystals of different height, width and lean.
    glColor3f(gem.r, gem.g, gem.b);
    for (int k = 0; k < 2; ++k) {
        const float h = 0.55f + 0.12f * ((index + k * 2) % 4);
        const float w = 0.20f + 0.03f * ((index + k) % 3);
        const float lean = (k == 0 ? -8.0f : 10.0f) + (index % 3) * 3.0f;
        glPushMatrix();
        glTranslatef(-0.65f + k * 0.40f, shelfY, 0.0f);
        glRotatef(lean, 0.0f, 0.0f, 1.0f);
        glScalef(w, h, w);
        drawCrystal();
        glPopMatrix();
    }

    // A rough rock: flattened sphere, turned differently in each case.
    glColor3f(rock.r, rock.g, rock.b);
    glPushMatrix();
    glTranslatef(0.50f, shelfY + 0.18f, 0.05f);
    glRotatef(index * 37.0f, 0.0f, 1.0f, 0.0f);
    glScalef(0.36f + 0.04f * (index % 3), 0.24f, 0.30f);
    shapes::sphere(1.0f, 5, 3);
    glPopMatrix();

    // Glowing light bar, tinted by the crystal it lights.
    glDisable(GL_LIGHTING);
    glColor3f(0.5f * gem.r + 0.5f, 0.5f * gem.g + 0.5f, 0.5f * gem.b + 0.5f);
    frontQuadAt(0.0f, lipTop + kCaseGlassH - 0.08f, 0.12f, 1.9f, 0.04f);
    glEnable(GL_LIGHTING);
}

// The glass front of a case (drawn in a separate, blended pass).
void drawCaseGlass() {
    glColor4f(0.70f, 0.90f, 1.0f, 0.18f);
    // Kept 5-10 mm clear of the lip, the cap and the back panel (no z-fighting).
    boxAt(0.0f, kCaseBaseH + 0.04f + (kCaseGlassH - 0.04f) * 0.5f, 0.025f,
          kCaseW - 0.1f, kCaseGlassH - 0.05f, kCaseD - 0.09f);
}

// Round information table with a glowing rim, four tilted screens and a
// sign on a pole. Origin on the floor, centre of the table.
void drawInfoTable() {
    glColor3f(0.20f, 0.24f, 0.32f);
    shapes::cylinder(0.9f, 0.95f, 24, false);   // open below: it stands on the floor
    glPushMatrix();
    glTranslatef(0.0f, 0.95f, 0.0f);
    shapes::disk(0.9f, 24);
    glPopMatrix();              // drum

    glColor3f(0.88f, 0.89f, 0.92f);
    glPushMatrix();
    glTranslatef(0.0f, 0.95f, 0.0f);
    shapes::cylinder(1.7f, 0.10f, 32);              // table top
    glPopMatrix();

    glDisable(GL_LIGHTING);                         // glowing rim
    glColor3f(0.30f, 0.85f, 1.0f);
    glPushMatrix();
    glTranslatef(0.0f, 0.97f, 0.0f);
    shapes::torus(1.72f, 0.025f, 24, 3);
    glPopMatrix();
    glEnable(GL_LIGHTING);

    glColor3f(0.10f, 0.30f, 0.55f);                 // four tilted screens
    for (int k = 0; k < 4; ++k) {
        glPushMatrix();
        glRotatef(k * 90.0f + 45.0f, 0.0f, 1.0f, 0.0f);
        glTranslatef(0.0f, 1.17f, 1.1f);
        glRotatef(35.0f, 1.0f, 0.0f, 0.0f);
        shapes::box(0.6f, 0.04f, 0.4f);
        glPopMatrix();
    }

    glColor3f(0.60f, 0.63f, 0.70f);                 // pole
    glPushMatrix();
    glTranslatef(0.0f, 1.05f, 0.0f);
    shapes::cylinder(0.05f, 1.5f, 8);
    glPopMatrix();

    glColor3f(0.10f, 0.30f, 0.55f);                 // "i" sign, both sides
    boxAt(0.0f, 2.85f, 0.0f, 0.7f, 0.7f, 0.06f);
    glColor3f(1.0f, 1.0f, 1.0f);
    for (int side = -1; side <= 1; side += 2) {
        boxAt(0.0f, 2.78f, side * 0.045f, 0.09f, 0.26f, 0.02f);
        glPushMatrix();
        glTranslatef(0.0f, 3.02f, side * 0.045f);
        shapes::sphere(0.05f, 6, 4);
        glPopMatrix();
    }
}

// Dotted orbit in the xz-plane (unlit line loop).
void drawOrbitLine(float radius) {
    glDisable(GL_LIGHTING);
    glColor3f(0.45f, 0.58f, 0.90f);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < kOrbitLineSegments; ++i) {
        const float a = 2.0f * kPi * i / kOrbitLineSegments;
        glVertex3f(radius * std::cos(a), 0.0f, radius * std::sin(a));
    }
    glEnd();
    glEnable(GL_LIGHTING);
}

// Sun and eight planets hanging from the ceiling slab on thin wires.
// Origin: the building centre at floor level.
void drawSolarSystem() {
    glPushMatrix();
    glTranslatef(0.0f, kSolarY, 0.0f);

    glDisable(GL_LIGHTING);                         // the sun glows
    glColor3f(1.0f, 0.82f, 0.25f);
    shapes::sphere(kSunRadius, 12, 8);
    glEnable(GL_LIGHTING);

    glColor3f(0.35f, 0.37f, 0.42f);                 // sun wire
    glPushMatrix();
    glTranslatef(0.0f, kSunRadius, 0.0f);
    shapes::cylinder(0.02f, kMuseumCeil1 - kSolarY - kSunRadius, 6);
    glPopMatrix();

    int i = 0;
    for (const PlanetSpec& p : kPlanets) {
        const float layerY = (i - 3.5f) * 0.05f;    // orbits hang a hair apart
        glPushMatrix();
        glTranslatef(0.0f, layerY, 0.0f);
        drawOrbitLine(p.orbit);

        const float a = p.phaseDeg * kDegToRad;
        glTranslatef(p.orbit * std::cos(a), 0.0f, p.orbit * std::sin(a));
        glColor3f(p.color.r, p.color.g, p.color.b);
        shapes::sphere(p.radius, 8, 4);

        if (p.ring) {                               // tilted flat ring
            glPushMatrix();
            glRotatef(20.0f, 1.0f, 0.0f, 0.0f);
            glColor3f(0.85f, 0.78f, 0.60f);
            glTranslatef(0.0f, -0.01f, 0.0f);
            shapes::cylinder(p.radius * 2.0f, 0.02f, 16);
            glPopMatrix();
        }

        glColor3f(0.35f, 0.37f, 0.42f);             // wire up to the ceiling
        glPushMatrix();
        glTranslatef(0.0f, p.radius, 0.0f);
        shapes::cylinder(0.015f, kMuseumCeil1 - (kSolarY + layerY) - p.radius, 4, false);
        glPopMatrix();

        glPopMatrix();
        ++i;
    }
    glPopMatrix();
}

// Helical staircase round a centre column. Origin: floor of the stair centre
// (y = 0). Each step is placed by T(rise) * Ry(angle) in the column's frame.
void drawSpiralStair() {
    glColor3f(0.55f, 0.58f, 0.64f);                  // centre column
    glPushMatrix();
    glTranslatef(0.0f, kMuseumBase, 0.0f);
    shapes::cylinder(kStairInnerR, kMuseumFloor2 + kRailH - kMuseumBase, 12);
    glPopMatrix();

    const float chord = (kStairOuterR - 0.08f) * kStairStepDeg * kDegToRad;
    const float slopeDeg = std::atan2(kStairRise, chord) / kDegToRad;
    const float midDeg = 0.5f * kStairTreadDeg;
    const float midRad = midDeg * kDegToRad;
    const float railR = kStairOuterR - 0.08f;

    for (int i = 0; i < kStairSteps; ++i) {
        const float theta = kStairStartDeg + i * kStairStepDeg;
        const float topY = kMuseumBase + (i + 1) * kStairRise;

        glPushMatrix();
        glTranslatef(0.0f, topY, 0.0f);
        glRotatef(-theta, 0.0f, 1.0f, 0.0f);

        if (i % 2 == 0) glColor3f(0.70f, 0.58f, 0.42f);
        else            glColor3f(0.62f, 0.50f, 0.36f);
        drawTread(kStairInnerR, kStairOuterR, kStairTreadDeg, kStairTreadT);

        const float bx = railR * std::cos(midRad);
        const float bz = railR * std::sin(midRad);
        glColor3f(0.20f, 0.22f, 0.26f);
        glPushMatrix();                              // baluster
        glTranslatef(bx, 0.0f, bz);
        shapes::cylinder(0.025f, kStairRailH, 4, false);
        glPopMatrix();

        glPushMatrix();                              // handrail piece
        glTranslatef(bx, kStairRailH, bz);
        glRotatef(-midDeg, 0.0f, 1.0f, 0.0f);        // along the tangent
        glRotatef(-slopeDeg, 1.0f, 0.0f, 0.0f);      // and up the slope
        shapes::box(0.07f, 0.07f, chord * 1.06f);
        glPopMatrix();

        glPopMatrix();
    }
}

// Foundation, walls and the doorway in the middle of the front wall.
void drawMuseumShell() {
    glColor3f(0.34f, 0.36f, 0.40f);
    boxAt(0.0f, kMuseumBase * 0.5f, 0.0f,
          2.0f * kMuseumHalfL + 0.8f, kMuseumBase, 2.0f * kMuseumHalfD + 0.8f);

    glColor3f(0.86f, 0.85f, 0.80f);
    boxAt(0.0f, kMuseumWallMidY, -kMuseumWallZ,
          2.0f * kMuseumHalfL, kMuseumWallH, kMuseumWallT);          // back
    for (int side = -1; side <= 1; side += 2) {
        boxAt(side * kMuseumWallX, kMuseumWallMidY, 0.0f,
              kMuseumWallT, kMuseumWallH, 2.0f * kMuseumHalfD);      // sides
    }

    // Front wall: a pier each side of the doorway and a beam above it.
    const float doorHalf = kMuseumDoorW * 0.5f;
    const float pierW = kMuseumHalfL - doorHalf;
    for (int side = -1; side <= 1; side += 2) {
        boxAt(side * (doorHalf + pierW * 0.5f), kMuseumWallMidY, kMuseumWallZ,
              pierW, kMuseumWallH, kMuseumWallT);
    }
    const float beamH = kMuseumFloor2 - (kMuseumBase + kMuseumDoorH);
    boxAt(0.0f, kMuseumFloor2 - beamH * 0.5f, kMuseumWallZ,
          kMuseumDoorW, beamH, kMuseumWallT);

    // Band between the two storeys on the street side.
    glColor3f(0.30f, 0.33f, 0.38f);
    boxAt(0.0f, kMuseumFloor2 - 0.2f, kMuseumHalfD + 0.1f,
          2.0f * kMuseumHalfL + 0.4f, 0.5f, 0.3f);
}

// Head rail and floor track of a pair of sliding doors (fixed).
void drawDoorRail() {
    const float railW = kMuseumDoorW + 2.0f * kSlideTravel + 0.2f;
    glColor3f(0.30f, 0.33f, 0.38f);
    boxAt(0.0f, kMuseumBase + kMuseumDoorH + 0.11f, kSlideZ, railW, 0.20f, 0.18f);
    boxAt(0.0f, kMuseumBase + 0.01f, kSlideZ, railW, 0.02f, 0.10f);
}

// Steps, door track, sloping canopy (the hand-made wedge) and posts.
void drawMuseumEntrance() {
    glColor3f(0.56f, 0.57f, 0.59f);
    boxAt(0.0f, 0.12f, kMuseumHalfD + 0.65f, 7.0f, 0.24f, 1.0f);
    boxAt(0.0f, 0.06f, kMuseumHalfD + 1.35f, 7.0f, 0.12f, 0.7f);

    drawDoorRail();

    const float canopyY = kMuseumBase + kMuseumDoorH + 0.5f;
    glColor3f(0.78f, 0.82f, 0.88f);
    glPushMatrix();
    glTranslatef(0.0f, canopyY, kMuseumHalfD + kMuseumCanopyD * 0.5f);
    glScalef(kMuseumCanopyW, 0.7f, kMuseumCanopyD);
    drawWedge();
    glPopMatrix();

    glColor3f(0.82f, 0.85f, 0.90f);
    for (int side = -1; side <= 1; side += 2) {
        glPushMatrix();
        glTranslatef(side * (kMuseumCanopyW * 0.5f - 0.4f), 0.03f,
                     kMuseumHalfD + kMuseumCanopyD - 0.6f);
        shapes::cylinder(0.16f, canopyY - 0.03f, 12);
        glPopMatrix();
    }
}

// Upper floor slab with an opening for the stair, and the stair landing.
void drawUpperFloor() {
    const float yMid = kMuseumCeil1 + kMuseumSlab2T * 0.5f;
    // The slab edges stop inside the walls: flush with the outer faces
    // they would z-fight with them all round the building.
    const float inset = 0.05f;
    const float x0 = -kMuseumHalfL + inset;
    const float x1 =  kMuseumHalfL - inset;
    const float z0 = -kMuseumHalfD + inset;
    const float z1 =  kMuseumHalfD - inset;
    const float hx0 = kStairX - kStairHoleHalf;     // hole edges
    const float hx1 = kStairX + kStairHoleHalf;
    const float hz  = kStairHoleHalf;

    glColor3f(0.70f, 0.60f, 0.46f);
    boxAt(0.5f * (x0 + hx0), yMid - 0.005f, 0.0f, hx0 - x0, kMuseumSlab2T, z1 - z0);
    boxAt(0.5f * (hx1 + x1), yMid - 0.005f, 0.0f, x1 - hx1, kMuseumSlab2T, z1 - z0);
    boxAt(kStairX, yMid - 0.005f, 0.5f * (hz + z1), hx1 - hx0, kMuseumSlab2T, z1 - hz);
    boxAt(kStairX, yMid - 0.005f, -0.5f * (hz + z1), hx1 - hx0, kMuseumSlab2T, z1 - hz);

    glColor3f(0.62f, 0.50f, 0.36f);                 // landing
    boxAt((kLandingX0 + kLandingX1) * 0.5f, kMuseumFloor2 - 0.075f,
          (kLandingZ0 + kLandingZ1) * 0.5f,
          kLandingX1 - kLandingX0, 0.15f, kLandingZ1 - kLandingZ0);
}

// Ground-floor floor finish, space-blue inlay under the planets, lights.
void drawMuseumInterior() {
    glColor3f(0.82f, 0.80f, 0.76f);
    flatAt(0.0f, kMuseumBase + 0.01f, 0.0f, 2.0f * kMuseumInnerX, 2.0f * kMuseumInnerZ);

    glPushMatrix();
    glTranslatef(0.0f, kMuseumBase + 0.02f, 0.0f);
    glColor3f(0.08f, 0.10f, 0.22f);
    shapes::disk(7.4f, 48);
    glPopMatrix();

    for (int row = -1; row <= 1; row += 2) {
        for (int i = 0; i < 5; ++i) {
            drawLedStrip(-12.0f + i * 6.0f, kMuseumCeil1 - 0.05f, row * 5.0f, 3.0f);
        }
    }
}

// The solid pass draws cabinets and contents; the glass pass draws the
// see-through panes last, without writing depth, so nothing behind them
// is hidden.
void drawDisplayCases(bool glassPass) {
    const std::vector<CaseSlot> slots = museumCaseSlots();

    if (glassPass) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
    }

    int index = 0;
    for (const CaseSlot& s : slots) {
        glPushMatrix();
        glTranslatef(s.x, kMuseumBase, s.z);
        glRotatef(s.yawDeg, 0.0f, 1.0f, 0.0f);
        if (glassPass) drawCaseGlass();
        else           drawCaseSolid(index);
        glPopMatrix();
        ++index;
    }

    if (glassPass) {
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }
}

}  // namespace

// Science museum (local frame: origin at the centre of the footprint)
//
// Hierarchy: museum frame -> floor / stair / fossil / case frames -> parts.
// Move or rotate only the first translate and everything follows.
void drawMuseum(const Layout& layout, const GLuint* signTextures) {
    glPushMatrix();
    glTranslatef(layout.museumX, 0.0f, layout.museumZ);
    glScalef(kMuseumScale, kMuseumScale, kMuseumScale);   // the museum's root frame carries the scale

    drawMuseumShell();
    drawDoorRail();                              // door between physics and geology
    glPushMatrix();                              // the front entrance is on the physics department
    glTranslatef(0.0f, 0.0f, kWingL);
    drawMuseumEntrance();
    glPopMatrix();
    drawUpperFloor();
    drawBotanicalHall(signTextures);
    drawMuseumInterior();
    drawPhysicsWing();                           // physics department, in front
    drawRoofDoorFrame();

    glPushMatrix();                              // spiral stair, right side
    glTranslatef(kStairX, 0.0f, 0.0f);
    drawSpiralStair();
    glPopMatrix();

    glPushMatrix();                              // info table, left side
    glTranslatef(kInfoTableX, kMuseumBase, 0.0f);
    drawInfoTable();
    glPopMatrix();

    drawSolarSystem();
    drawFossils();

    // All solid cases first, then the transparent glass on top of them.
    drawDisplayCases(false);
    drawDisplayCases(true);

    drawUpperGlass();          // transparent, so drawn after everything solid

    glPopMatrix();
}

// Axis-aligned box around a rectangle turned by yawDeg (museum frame).
void addMuseumBox(Context& ctx, const Layout& layout, float cx, float cz, float hx, float hz, float
                  yawDeg, float height, float bottom) {
    const float a = yawDeg * kDegToRad;
    const float ex = std::fabs(std::cos(a)) * hx + std::fabs(std::sin(a)) * hz;
    const float ez = std::fabs(std::sin(a)) * hx + std::fabs(std::cos(a)) * hz;
    addScaledCollider(ctx, layout.museumX, layout.museumZ, kMuseumScale, 0.0f,
                      {cx - ex, bottom, cz - ez}, {cx + ex, height, cz + ez});
}

void addMuseumColliders(Context& ctx, const Layout& layout) {
    const float top = kEaveY;
    const float t = kMuseumWallT;
    const float doorHalf = kMuseumDoorW * 0.5f;

    // Walls; the doorway in the front wall stays open.
    addMuseumBox(ctx, layout, 0.0f, -kMuseumWallZ, kMuseumHalfL, t * 0.5f, 0.0f, top);
    for (int side = -1; side <= 1; side += 2) {
        addMuseumBox(ctx, layout, side * kMuseumWallX, 0.0f, t * 0.5f, kMuseumHalfD, 0.0f, top);
        if (side > 0) {
            const float pierW = kMuseumHalfL - doorHalf;
            addMuseumBox(ctx, layout, doorHalf + pierW * 0.5f, kMuseumWallZ,
                         pierW * 0.5f, t * 0.5f, 0.0f, top);
            continue;
        }
        // Left pier: the door onto the wing roof leaves a gap of kRoofDoorW in the glass wall.
        const float gapL = kRoofDoorX - 0.5f * kRoofDoorW;
        const float gapR = kRoofDoorX + 0.5f * kRoofDoorW;
        addMuseumBox(ctx, layout, 0.5f * (-kMuseumHalfL + gapL), kMuseumWallZ,
                     0.5f * (gapL + kMuseumHalfL), t * 0.5f, 0.0f, top);
        addMuseumBox(ctx, layout, 0.5f * (gapR - doorHalf), kMuseumWallZ,
                     0.5f * (-doorHalf - gapR), t * 0.5f, 0.0f, top);
        addMuseumBox(ctx, layout, kRoofDoorX, kMuseumWallZ, 0.5f * kRoofDoorW, t * 0.5f,
                     0.0f, kMuseumFloor2);                                        // floor of the doorway
        addMuseumBox(ctx, layout, kRoofDoorX, kMuseumWallZ, 0.5f * kRoofDoorW, t * 0.5f,
                     0.0f, top, kMuseumFloor2 + kRoofDoorH);                      // glass above the door
    }

    // Display cases.
    for (const CaseSlot& s : museumCaseSlots()) {
        addMuseumBox(ctx, layout, s.x, s.z, kCaseW * 0.5f, kCaseD * 0.5f, s.yawDeg, 2.7f);
    }

    // Information table, stair column, fossils.
    addMuseumBox(ctx, layout, kInfoTableX, 0.0f, 1.7f, 1.7f, 0.0f, 1.1f);
    addMuseumBox(ctx, layout, kStairX, 0.0f, kStairInnerR, kStairInnerR, 0.0f,
                 kMuseumFloor2 + kRailH);
    addMuseumBox(ctx, layout, kRexPose.x, kRexPose.z, kRexPlinthHalfX, kRexPlinthHalfZ,
                 kRexPose.yawDeg, 4.0f);
    addMuseumBox(ctx, layout, kAmmonitePose.x, kAmmonitePose.z, kAmmonitePlinthHalfX,
                 kAmmonitePlinthHalfZ, kAmmonitePose.yawDeg, 4.2f);
    addMuseumBox(ctx, layout, kTrilobitePose.x, kTrilobitePose.z, kTrilobitePlinthHalfX,
                 kTrilobitePlinthHalfZ, kTrilobitePose.yawDeg, 1.2f);

    // Ground floor and entrance steps, so the visitor stands on them.
    addMuseumBox(ctx, layout, 0.0f, 0.0f, kMuseumHalfL + 0.4f, kMuseumHalfD + 0.4f,
                 0.0f, kMuseumBase);
    addMuseumBox(ctx, layout, 0.0f, kMuseumHalfD + kWingL + 0.65f, 3.5f, 0.5f, 0.0f, 0.24f);
}

// Each tread gets three small thin boxes along its middle. Their rise
// (about 0.2 m) is below the walker's step height, so they can be climbed.
void addStairColliders(Context& ctx, const Layout& layout) {
    for (int i = 0; i < kStairSteps; ++i) {
        const float a = (kStairStartDeg + i * kStairStepDeg
                         + 0.5f * kStairTreadDeg) * kDegToRad;
        const float top = kMuseumBase + (i + 1) * kStairRise;
        for (float r : {0.7f, 1.15f, 1.6f}) {
            addMuseumBox(ctx, layout, kStairX + r * std::cos(a), r * std::sin(a),
                         0.2f, 0.2f, 0.0f, top, top - kStairTreadT);
        }
    }
}

}  // namespace team02
