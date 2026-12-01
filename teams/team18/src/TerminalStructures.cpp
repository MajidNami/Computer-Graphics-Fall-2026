#include "TerminalStructures.h"

#include "CustomShapes.h"
#include "TerminalTypes.h"

namespace team18 {
namespace {

using namespace citylab;

void drawBoxAt(float x, float yBase, float z, float w, float h, float d) {
    glPushMatrix();
    glTranslatef(x, yBase + h * 0.5f, z);
    shapes::box(w, h, d);
    glPopMatrix();
}

void drawPlaneAt(float x, float y, float z, float w, float d) {
    glPushMatrix();
    glTranslatef(x, y, z);
    shapes::plane(w, d);
    glPopMatrix();
}

void drawSwingDoorLeaf(float centerX, float hingeX, float hingeZ, float angleDeg, bool glassPass) {
    glPushMatrix();
    glTranslatef(hingeX, 0.0f, hingeZ);            // T(p): move hinge back to pivot location
    glRotatef(angleDeg, 0.0f, 1.0f, 0.0f);         // R: swing door outward around hinge edge
    glTranslatef(-hingeX, 0.0f, -hingeZ);          // T(-p): bring door hinge to origin
    if (glassPass) {
        glColor4f(kGlassTint.r, kGlassTint.g, kGlassTint.b, 0.36f);
        drawBoxAt(centerX, 0.12f, hingeZ, 2.02f, 2.60f, 0.05f);
    } else {
        setColor(kSteelDark);
        drawBoxAt(centerX, 0.04f, hingeZ, 2.10f, 0.08f, 0.08f);
        drawBoxAt(centerX, 2.72f, hingeZ, 2.10f, 0.08f, 0.08f);
        drawBoxAt(hingeX + (centerX > hingeX ? 0.04f : -0.04f), 0.04f, hingeZ, 0.08f, 2.76f, 0.08f);
        drawBoxAt(centerX + (centerX > hingeX ? 1.01f : -1.01f), 0.04f, hingeZ, 0.08f, 2.76f, 0.08f);
        setColor(kTransitOrange);
        drawBoxAt(centerX, 1.15f, hingeZ, 2.06f, 0.12f, 0.11f);
    }
    glPopMatrix();
}

// Level 2A under TerminalRoot: open ground-floor shell, concourse interior, portals, windows, and pivot doors.
void drawTerminalGroundFloor(const InteriorTextures& interiorTextures, GLuint interiorList, float daylight) {
    glPushMatrix();
    // Level 2 frame at y = 0 relative to TerminalRoot

    // Front & rear access ramps (custom shape)
    setColor(kPlazaStone);
    glPushMatrix();
    glTranslatef(0.0f, -kTerminalPlinthY + kPlazaY, 9.6f);
    drawAccessRamp(10.0f, kTerminalPlinthY - kPlazaY, 2.2f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, -kTerminalPlinthY + kConcourseY, -9.6f);
    glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
    drawAccessRamp(10.0f, kTerminalPlinthY - kConcourseY, 2.2f);
    glPopMatrix();

    // Enable local interior point lights (GL_LIGHT1, GL_LIGHT2) while drawing ground concourse.
    enableInteriorLighting(daylight);

    // Interior floor, ceiling, fixtures, counters, desks, ATM, vending, seating, departure board, clerks.
    if (interiorList != 0) {
        glCallList(interiorList);
    } else {
        drawTerminalInterior(interiorTextures);
    }

    // Ground-floor perimeter walls with open front/rear portals and glazed window openings.
    setColor(kConcreteLight);
    for (const float sx : {-15.65f, 15.65f}) {
        drawBoxAt(sx, 0.0f, 0.0f, kTerminalWallT, kTerminalGroundH, 15.6f);
    }
    for (const float wz : {7.65f, -7.65f}) {
        // Outer corner piers
        drawBoxAt(-14.30f, 0.0f, wz, 2.40f, kTerminalGroundH, kTerminalWallT);
        drawBoxAt(14.30f, 0.0f, wz, 2.40f, kTerminalGroundH, kTerminalWallT);
        // Window sills and headers
        for (const float wx : {-10.50f, 10.50f}) {
            drawBoxAt(wx, 0.0f, wz, 5.20f, kTerminalWinMinY, kTerminalWallT);
            drawBoxAt(wx, kTerminalWinMaxY, wz, 5.20f, kTerminalGroundH - kTerminalWinMaxY, kTerminalWallT);
        }
        // Center-flanking piers around the 4.6 m portal
        drawBoxAt(-5.10f, 0.0f, wz, 5.60f, kTerminalGroundH, kTerminalWallT);
        drawBoxAt(5.10f, 0.0f, wz, 5.60f, kTerminalGroundH, kTerminalWallT);
        // Portal header lintel
        drawBoxAt(0.0f, kTerminalDoorH, wz, kTerminalDoorHalfW * 2.0f, kTerminalGroundH - kTerminalDoorH,
                  kTerminalWallT);
    }

    // Level 3 leaves: 4 front facade structural pilasters
    setColor(kConcreteMid);
    for (const float px : {-14.0f, -7.0f, 7.0f, 14.0f}) {
        drawBoxAt(px, 0.0f, 7.85f, 0.90f, kTerminalGroundH, 0.45f);
    }

    // Level 3 leaves: curtain window mullions & perimeter frames (2 front, 2 rear)
    setColor(kSteelDark);
    for (const float wz : {7.66f, -7.66f}) {
        for (const float wx : {-10.5f, 10.5f}) {
            drawBoxAt(wx, kTerminalWinMinY, wz, 5.20f, 0.07f, 0.34f);
            drawBoxAt(wx, kTerminalWinMaxY - 0.07f, wz, 5.20f, 0.07f, 0.34f);
            drawBoxAt(wx, 2.65f, wz, 5.20f, 0.07f, 0.14f);
            drawBoxAt(wx, kTerminalWinMinY, wz, 0.09f, kTerminalWinMaxY - kTerminalWinMinY, 0.14f);
        }
    }

    // Level 3 leaves: open front & rear entrance portal frames
    setColor(kSteelDark);
    for (const float pz : {7.68f, -7.68f}) {
        drawBoxAt(-2.50f, 0.0f, pz, 0.40f, 3.25f, 0.44f);
        drawBoxAt(2.50f, 0.0f, pz, 0.40f, 3.25f, 0.44f);
        drawBoxAt(0.0f, kTerminalDoorH, pz, 5.40f, 0.30f, 0.44f);
    }

    // Level 3 leaves: Pivot Rotation #1 - Front & rear glass swing doors (frames & push bars).
    drawSwingDoorLeaf(-1.25f, -kTerminalDoorHalfW, 7.90f, -kTerminalDoorOpenDeg, false);
    drawSwingDoorLeaf(1.25f, kTerminalDoorHalfW, 7.90f, kTerminalDoorOpenDeg, false);
    drawSwingDoorLeaf(-1.25f, -kTerminalDoorHalfW, -7.90f, kTerminalDoorOpenDeg, false);
    drawSwingDoorLeaf(1.25f, kTerminalDoorHalfW, -7.90f, -kTerminalDoorOpenDeg, false);

    // Translucent glass pass for curtain windows and swing doors (drawn after opaque interior).
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glColor4f(kGlassTint.r, kGlassTint.g, kGlassTint.b, 0.34f);
    for (const float wx : {-10.5f, 10.5f}) {
        drawBoxAt(wx, kTerminalWinMinY + 0.07f, 7.72f, 5.12f, kTerminalWinMaxY - kTerminalWinMinY - 0.14f, 0.06f);
        drawBoxAt(wx, kTerminalWinMinY + 0.07f, -7.72f, 5.12f, kTerminalWinMaxY - kTerminalWinMinY - 0.14f, 0.06f);
    }
    drawSwingDoorLeaf(-1.25f, -kTerminalDoorHalfW, 7.90f, -kTerminalDoorOpenDeg, true);
    drawSwingDoorLeaf(1.25f, kTerminalDoorHalfW, 7.90f, kTerminalDoorOpenDeg, true);
    drawSwingDoorLeaf(-1.25f, -kTerminalDoorHalfW, -7.90f, kTerminalDoorOpenDeg, true);
    drawSwingDoorLeaf(1.25f, kTerminalDoorHalfW, -7.90f, -kTerminalDoorOpenDeg, true);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    disableInteriorLighting();

    glPopMatrix();
}

// Level 2B under TerminalRoot: cantilevered 2nd story, panoramic bays, mullions, and parapet.
void drawTerminalSecondFloor() {
    glPushMatrix();
    glTranslatef(0.0f, kTerminalGroundH, 0.0f);

    // Inter-story slab overhang
    setColor(kConcreteMid);
    drawBoxAt(0.0f, 0.0f, 0.0f, 33.2f, 0.35f, 16.8f);

    // 2nd story core walls
    setColor(kConcreteLight);
    drawBoxAt(0.0f, 0.35f, 0.0f, 31.4f, kTerminalSecondH - 0.35f, 15.2f);

    // Roof fascia parapet band
    setColor(kTransitBlue);
    drawBoxAt(0.0f, kTerminalSecondH - 0.45f, 0.0f, 32.8f, 0.48f, 16.4f);

    // Level 3 leaves: 6 front panoramic upper-story windows
    setColor(kGlassTint);
    for (int i = 0; i < 6; ++i) {
        const float wx = -12.5f + 5.0f * static_cast<float>(i);
        drawBoxAt(wx, 0.85f, 7.62f, 4.0f, 2.15f, 0.08f);
    }

    // Level 3 leaves: 5 vertical architectural steel mullions between upper bays
    setColor(kSteelDark);
    for (int i = 0; i < 5; ++i) {
        const float mx = -10.0f + 5.0f * static_cast<float>(i);
        drawBoxAt(mx, 0.55f, 7.68f, 0.30f, 2.75f, 0.22f);
    }

    // Level 3 leaves: 4 rear upper-story windows facing the boarding platform
    setColor(kGlassTint);
    for (const float wx : {-11.0f, -4.0f, 4.0f, 11.0f}) {
        drawBoxAt(wx, 0.85f, -7.62f, 4.8f, 2.15f, 0.08f);
    }

    glPopMatrix();
}

// Level 2C under TerminalRoot: front entrance wave canopy & tie rods.
void drawTerminalEntranceCanopy() {
    glPushMatrix();
    glTranslatef(0.0f, kTerminalGroundH + 0.15f, 9.6f);

    // Level 3 leaf: custom closed wave canopy
    setColor(kTransitBlue);
    drawWaveCanopySegment(12.0f, 4.2f, 0.24f, 3);

    // Level 3 leaves: 2 angled steel tension tie rods (non-Y rotation)
    setColor(kSteelDark);
    for (const float rx : {-4.8f, 4.8f}) {
        glPushMatrix();
        glTranslatef(rx, 0.12f, 1.1f);
        glRotatef(-42.0f, 1.0f, 0.0f, 0.0f);
        shapes::cylinder(0.06f, 3.6f, 8, true);
        glPopMatrix();
    }

    glPopMatrix();
}

// Level 2D under TerminalRoot: rooftop mechanical penthouse & skylight ribs.
void drawTerminalRoofPenthouse() {
    glPushMatrix();
    glTranslatef(0.0f, kTerminalGroundH + kTerminalSecondH, 0.0f);

    // Main penthouse enclosure
    setColor(kConcreteMid);
    drawBoxAt(0.0f, 0.0f, -0.5f, 14.0f, 1.15f, 6.0f);

    // Level 3 leaves: 3 skylight/louver ribs atop the penthouse
    setColor(kConcreteLight);
    for (const float rx : {-4.2f, 0.0f, 4.2f}) {
        drawBoxAt(rx, 1.15f, -0.5f, 2.4f, 0.25f, 4.8f);
    }

    // Level 3 leaf: front rooftop transit fascia bar
    setColor(kTransitOrange);
    drawBoxAt(0.0f, 0.15f, 7.9f, 12.0f, 0.55f, 0.22f);

    glPopMatrix();
}

}  // namespace

void drawGroundAndCirculation(const PlotInfo& plot) {
    // 1. Base lawn derived dynamically from ctx.plot() dimensions
    setColor(kGrassColor);
    drawPlaneAt(0.0f, kLawnY, 0.0f, plot.width, plot.depth);

    // 2. Bus circulation asphalt: rear apron + left exit lane + right entry lane
    setColor(kAsphaltColor);
    drawPlaneAt(0.0f, kAsphaltY, -26.5f, 72.0f, 35.0f);     // x: -36..+36, z: -44..-9
    drawPlaneAt(-30.0f, kAsphaltY, 7.0f, 12.0f, 36.0f);     // left exit lane: x -36..-24, z -11..+25
    drawPlaneAt(30.0f, kAsphaltY, 7.0f, 12.0f, 36.0f);      // right entry lane: x +24..+36, z -11..+25

    // 3. Painted road markings & bay stalls (breaks up apron surface)
    setColor(kMarkingWhite);
    // Dashed centerlines along left & right bus lanes
    for (int i = 0; i < 6; ++i) {
        const float mz = -8.0f + 5.5f * static_cast<float>(i);
        drawPlaneAt(-30.0f, kMarkingY, mz, 0.22f, 2.6f);
        drawPlaneAt(30.0f, kMarkingY, mz, 0.22f, 2.6f);
    }
    // Horizontal maneuvering lane dividers across apron
    for (int i = 0; i < 9; ++i) {
        const float mx = -28.0f + 7.0f * static_cast<float>(i);
        drawPlaneAt(mx, kMarkingY, -29.5f, 3.6f, 0.24f);
    }
    // Bus bay stall outlines (Bay 1 at x=-10, Bay 2 at x=+10)
    for (const float bx : {-10.0f, 10.0f}) {
        drawPlaneAt(bx - 2.6f, kMarkingY, -17.5f, 0.20f, 12.5f);
        drawPlaneAt(bx + 2.6f, kMarkingY, -17.5f, 0.20f, 12.5f);
        drawPlaneAt(bx, kMarkingY, -23.8f, 5.4f, 0.22f);
    }
    // Pedestrian boarding crosswalk stripes behind platform (z = -10.5)
    setColor(kMarkingYellow);
    for (int i = -6; i <= 6; ++i) {
        drawPlaneAt(2.8f * static_cast<float>(i), kMarkingY, -10.5f, 1.3f, 1.6f);
    }

    // 4. Rear Apron Median Island (20 x 7 m at z = -39.5, breaks rear apron under 20x20 m)
    setColor(kConcreteMid);
    drawBoxAt(0.0f, kAsphaltY, -39.5f, 20.0f, 0.14f, 7.0f);
    setColor(kGrassColor);
    drawBoxAt(0.0f, kAsphaltY + 0.14f, -39.5f, 18.6f, 0.04f, 5.6f);

    // 5. Arrival Plaza, Central Gate Walkway, Side Walkways, and Rear Concourse
    setColor(kPlazaStone);
    drawPlaneAt(0.0f, kPlazaY, 34.0f, 48.0f, 18.0f);       // Arrival Plaza: x -24..+24, z +25..+43

    setColor(kWalkwayStone);
    drawPlaneAt(0.0f, kWalkwayY, 36.5f, 10.0f, 27.0f);    // Gate Walkway: x -5..+5, z +23..+50 (open gate!)
    drawPlaneAt(-18.5f, kWalkwayY, 15.0f, 5.0f, 20.0f);   // Left side path: x -21..-16, z +5..+25
    drawPlaneAt(18.5f, kWalkwayY, 15.0f, 5.0f, 20.0f);    // Right side path: x +16..+21, z +5..+25

    setColor(kPlazaStone);
    drawPlaneAt(0.0f, kConcourseY, 4.0f, 48.0f, 6.0f);    // Rear Concourse: x -24..+24, z +1..+7 (zero gap!)

    // 6. Front landscaped planter beds flanking the gate (outside x in [-5, +5])
    for (const float fx : {-13.5f, 13.5f}) {
        setColor(kConcreteLight);
        drawBoxAt(fx, kLawnY, 46.5f, 12.0f, 0.28f, 3.2f);
        setColor(kGrassColor);
        drawBoxAt(fx, kLawnY + 0.28f, 46.5f, 11.2f, 0.05f, 2.4f);
    }
}

void drawMainTerminalHierarchy(const InteriorTextures& interiorTextures, GLuint interiorList, float daylight) {
    // Level 1 (Root): TerminalRoot frame in plot-local space
    glPushMatrix();
    glTranslatef(kTerminalCenterX, kTerminalPlinthY, kTerminalCenterZ);

    // Base plinth step
    setColor(kConcreteMid);
    drawBoxAt(0.0f, -kTerminalPlinthY, 0.0f, kTerminalWidth + 1.2f, kTerminalPlinthY, kTerminalDepth + 1.2f);

    // Level 2 children: moving TerminalRoot moves all floors, interior, windows, doors, canopy, and penthouse
    drawTerminalGroundFloor(interiorTextures, interiorList, daylight);
    drawTerminalSecondFloor();
    drawTerminalEntranceCanopy();
    drawTerminalRoofPenthouse();

    glPopMatrix();
}

void drawCoveredBoardingPlatform() {
    glPushMatrix();
    glTranslatef(kPlatformCenterX, 0.0f, kPlatformCenterZ);

    // 1. Raised concrete platform deck (44 x 10 m, y = 0 .. 0.25 m)
    setColor(kConcreteLight);
    drawBoxAt(0.0f, 0.0f, 0.0f, kPlatformWidth, kPlatformDeckY, kPlatformDepth);

    // 2 & 3. Safety tactile edge strips along bus side (-z) and concourse side (+z)
    setColor(kMarkingYellow);
    drawBoxAt(0.0f, kPlatformDeckY, -4.75f, kPlatformWidth - 0.4f, 0.02f, 0.40f);
    drawBoxAt(0.0f, kPlatformDeckY, 4.75f, kPlatformWidth - 0.4f, 0.02f, 0.40f);

    // 4, 5, 6. Three custom access ramps (central concourse ramp + left/right end ramps)
    setColor(kPlazaStone);
    glPushMatrix();
    glTranslatef(0.0f, kConcourseY, 6.0f);
    drawAccessRamp(12.0f, kPlatformDeckY - kConcourseY, 2.0f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(-23.0f, kAsphaltY, 0.0f);
    glRotatef(-90.0f, 0.0f, 1.0f, 0.0f);
    drawAccessRamp(4.0f, kPlatformDeckY - kAsphaltY, 2.0f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(23.0f, kAsphaltY, 0.0f);
    glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
    drawAccessRamp(4.0f, kPlatformDeckY - kAsphaltY, 2.0f);
    glPopMatrix();

    // 7. Longitudinal steel spine beam at canopy height
    setColor(kSteelDark);
    drawBoxAt(0.0f, 4.68f, 0.0f, kPlatformWidth - 2.0f, 0.24f, 0.45f);

    // 8. Custom handcrafted Wave Canopy Roof (45 x 10.6 m, 4 waves = 34 closed faces)
    setColor(kTransitBlue);
    glPushMatrix();
    glTranslatef(0.0f, kPlatformRoofY + 0.22f, 0.0f);
    drawWaveCanopySegment(kPlatformWidth + 1.0f, kPlatformDepth + 0.6f, 0.26f, 4);
    glPopMatrix();

    // 9 & 10. Two departure bay gate totems for Bay 1 (x = -10) and Bay 2 (x = +10)
    for (const float bx : {-10.0f, 10.0f}) {
        setColor(kSteelDark);
        drawBoxAt(bx, kPlatformDeckY, -4.1f, 0.22f, 2.4f, 0.22f);
        setColor(kTransitOrange);
        drawBoxAt(bx, kPlatformDeckY + 2.0f, -4.1f, 1.6f, 0.65f, 0.28f);
    }

    glPopMatrix();
}

void drawTicketKiosk() {
    glPushMatrix();
    glTranslatef(kKioskCenterX, kPlazaY, kKioskCenterZ);

    // 1. Stepped base pad
    setColor(kConcreteMid);
    drawBoxAt(0.0f, 0.0f, 0.0f, 6.4f, 0.16f, 5.4f);

    // 2. Main booth body
    setColor(kConcreteLight);
    drawBoxAt(0.0f, 0.16f, 0.0f, 5.6f, 2.95f, 4.6f);

    // 3 & 4. Two corner structural accent pillars
    setColor(kTransitBlue);
    drawBoxAt(-2.85f, 0.16f, 2.35f, 0.36f, 3.10f, 0.36f);
    drawBoxAt(2.85f, 0.16f, 2.35f, 0.36f, 3.10f, 0.36f);

    // 5. Service counter ledge facing +z plaza
    setColor(kWoodWarm);
    drawBoxAt(0.0f, 1.05f, 2.45f, 4.4f, 0.14f, 0.55f);

    // 6 & 7. Two glazed ticket counter windows + central divider mullion
    setColor(kGlassTint);
    drawBoxAt(-1.15f, 1.19f, 2.32f, 1.8f, 1.25f, 0.08f);
    drawBoxAt(1.15f, 1.19f, 2.32f, 1.8f, 1.25f, 0.08f);
    setColor(kSteelDark);
    drawBoxAt(0.0f, 1.19f, 2.33f, 0.18f, 1.25f, 0.12f);

    // 8. Overhanging roof slab + fascia sign header
    setColor(kSteelDark);
    drawBoxAt(0.0f, 3.11f, 0.0f, 6.6f, 0.28f, 5.6f);
    setColor(kTransitOrange);
    drawBoxAt(0.0f, 3.39f, 2.25f, 4.6f, 0.52f, 0.26f);

    // 9. Pivot Rotation #2 - Folding sun awning rotated -28 deg around top wall hinge p = (0, 2.65, 2.32).
    {
        const float px = 0.0f;
        const float py = 2.65f;
        const float pz = 2.32f;
        glPushMatrix();
        glTranslatef(px, py, pz);                  // T(p)
        glRotatef(-28.0f, 1.0f, 0.0f, 0.0f);       // R: tilt awning downward over counter
        glTranslatef(-px, -py, -pz);               // T(-p)
        setColor(kTransitOrange);
        drawBoxAt(0.0f, 2.60f, 3.10f, 4.8f, 0.10f, 1.55f);
        glPopMatrix();
    }

    glPopMatrix();
}

void drawWaitingPavilion() {
    glPushMatrix();
    glTranslatef(kWaitPavilionX, kPlazaY, kWaitPavilionZ);

    // 1. Raised pavilion floor pad
    setColor(kConcreteMid);
    drawBoxAt(0.0f, 0.0f, 0.0f, 8.2f, 0.12f, 5.2f);

    // 2..5. Four steel corner support posts
    setColor(kSteelDark);
    for (const float px : {-3.6f, 3.6f}) {
        for (const float pz : {-2.1f, 2.1f}) {
            drawBoxAt(px, 0.12f, pz, 0.22f, 3.10f, 0.22f);
        }
    }

    // 6. Rear glass windbreak & 7, 8. Two side glass windbreaks
    setColor(kGlassTint);
    drawBoxAt(0.0f, 0.25f, -2.1f, 6.9f, 2.35f, 0.08f);
    drawBoxAt(-3.6f, 0.25f, 0.0f, 0.08f, 2.35f, 3.9f);
    drawBoxAt(3.6f, 0.25f, 0.0f, 0.08f, 2.35f, 3.9f);

    // 9. Route map information board
    setColor(kTransitBlue);
    drawBoxAt(0.0f, 0.90f, -1.96f, 2.8f, 1.45f, 0.14f);

    // 10 & 11. Sloped modern canopy roof (non-Y rotation) + orange transit trim
    glPushMatrix();
    glTranslatef(0.0f, 3.25f, 0.0f);
    glRotatef(-7.0f, 1.0f, 0.0f, 0.0f);
    setColor(kConcreteLight);
    shapes::box(8.8f, 0.22f, 5.8f);
    setColor(kTransitOrange);
    drawBoxAt(0.0f, 0.11f, 2.80f, 8.8f, 0.14f, 0.22f);
    glPopMatrix();

    glPopMatrix();
}

void drawTerminalSignPylon() {
    glPushMatrix();
    glTranslatef(kLandmarkX, kPlazaY, kLandmarkZ);

    // 1 & 2. Two-tier stepped monument plinth
    setColor(kConcreteMid);
    drawBoxAt(0.0f, 0.0f, 0.0f, 3.2f, 0.30f, 1.8f);
    setColor(kConcreteLight);
    drawBoxAt(0.0f, 0.30f, 0.0f, 2.6f, 0.30f, 1.3f);

    // 3 & 4. Twin vertical steel pylon masts
    setColor(kSteelDark);
    drawBoxAt(-0.95f, 0.60f, 0.0f, 0.32f, 5.20f, 0.42f);
    drawBoxAt(0.95f, 0.60f, 0.0f, 0.32f, 5.20f, 0.42f);

    // 5. Vertical sign blade & 6. Horizontal header panel
    setColor(kTransitBlue);
    drawBoxAt(0.0f, 1.40f, 0.0f, 1.55f, 3.60f, 0.26f);
    setColor(kTransitOrange);
    drawBoxAt(0.0f, 4.35f, 0.0f, 2.80f, 0.80f, 0.36f);

    // 7 & 8. Top transit ring emblem & beacon sphere (height reaches 6.5 m)
    setColor(kTransitOrange);
    glPushMatrix();
    glTranslatef(0.0f, 5.85f, 0.0f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    shapes::torus(0.55f, 0.10f, 14, 8);
    glPopMatrix();

    setColor(kLampGlow);
    glPushMatrix();
    glTranslatef(0.0f, 5.85f, 0.0f);
    glScalef(0.28f, 0.35f, 0.22f);  // non-uniform scale
    shapes::sphere(1.0f, 10, 6);
    glPopMatrix();

    glPopMatrix();
}

void drawBusLaneBoomBarrier() {
    glPushMatrix();
    glTranslatef(kBarrierX, kAsphaltY, kBarrierZ);

    // 1. Concrete control island curb
    setColor(kConcreteMid);
    drawBoxAt(-2.2f, 0.0f, 0.0f, 0.90f, 0.20f, 1.10f);

    // 2. Barrier motor housing pedestal
    setColor(kTransitOrange);
    drawBoxAt(-2.2f, 0.20f, 0.0f, 0.48f, 0.95f, 0.48f);

    // 3. Hinge cap cylinder
    setColor(kSteelDark);
    glPushMatrix();
    glTranslatef(-2.2f, 0.95f, 0.25f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    shapes::cylinder(0.12f, 0.50f, 10, true);
    glPopMatrix();

    // 4. Pivot Rotation #3 - Boom barrier arm raised +35 deg around hinge p = (-2.2, 0.95, 0.0).
    {
        const float px = -2.2f;
        const float py = 0.95f;
        const float pz = 0.0f;
        glPushMatrix();
        glTranslatef(px, py, pz);                  // T(p)
        glRotatef(35.0f, 0.0f, 0.0f, 1.0f);        // R: lift arm around Z axis
        glTranslatef(-px, -py, -pz);               // T(-p)
        for (int s = 0; s < 6; ++s) {
            setColor(s % 2 == 0 ? Rgb{0.88f, 0.20f, 0.18f} : kMarkingWhite);
            drawBoxAt(-1.8f + 0.72f * static_cast<float>(s), 0.91f, 0.0f, 0.70f, 0.08f, 0.08f);
        }
        glPopMatrix();
    }

    glPopMatrix();
}

}  // namespace team18
