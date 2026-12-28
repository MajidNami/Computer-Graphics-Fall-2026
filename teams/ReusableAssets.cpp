#include "ReusableAssets.h"

#include <algorithm>

#include <citylab/CityLab.h>

#include "CustomShapes.h"
#include "TerminalAnimation.h"

namespace team18 {
namespace {

using namespace citylab;

void drawBoxAt(float x, float yBase, float z, float w, float h, float d) {
    glPushMatrix();
    glTranslatef(x, yBase + h * 0.5f, z);
    shapes::box(w, h, d);
    glPopMatrix();
}

void drawBusWheelGeometry() {
    glPushAttrib(GL_LIGHTING_BIT);
    // Tire (matte rubber torus in XZ plane rotated into YZ plane)
    applyMaterialSpec(kMatMatte);
    glPushMatrix();
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    setColor(kSteelDark);
    shapes::torus(0.36f, 0.14f, 14, 8);
    glPopMatrix();

    // Inner wheel rim, hub cap, and cross-spoke ribs (polished steel/alloy so rolling shines)
    applyMaterialSpec(kMatSteel);
    glPushMatrix();
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    glTranslatef(0.0f, -0.12f, 0.0f);
    setColor(kConcreteLight);
    shapes::cylinder(0.24f, 0.24f, 12, true);
    glTranslatef(0.0f, 0.22f, 0.0f);
    setColor(kConcreteMid);
    shapes::cylinder(0.10f, 0.06f, 10, true);
    setColor(kSteelDark);
    drawBoxAt(0.0f, 0.012f, 0.0f, 0.42f, 0.025f, 0.045f);
    drawBoxAt(0.0f, 0.012f, 0.0f, 0.045f, 0.025f, 0.42f);
    glPopMatrix();
    glPopAttrib();
}

void drawBusWheelAssembly(float x, float y, float z, bool leftSide, float steerDeg, float wheelSpinDeg,
                          const BusDisplayLists* lists) {
    // Hierarchy: Bus Root -> [Front Steering Pivot Ry(steerDeg)] -> Wheel Spin Rx(wheelSpinDeg) -> Tire/Rim/Hub
    glPushMatrix();
    glTranslatef(x, y, z);
    if (steerDeg != 0.0f) {
        glRotatef(steerDeg, 0.0f, 1.0f, 0.0f);  // steering kingpin yaw around +Y
    }
    glRotatef(wheelSpinDeg, 1.0f, 0.0f, 0.0f);  // rolling spin around local +X wheel axle
    glRotatef(leftSide ? -90.0f : 90.0f, 0.0f, 1.0f, 0.0f);

    if (lists && lists->wheelAssembly != 0) {
        glCallList(lists->wheelAssembly);
    } else {
        drawBusWheelGeometry();
    }

    glPopMatrix();
}

void drawBusDoorFrameGeometry() {
    // Defined in Passenger Door Hinge local space:
    // hinge axis at (0, y, 0), closed door blade spans z in [-1.15, 0.0], y in [0.0, 2.08].
    setColor(kSteelDark);
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.0f);
    shapes::cylinder(0.045f, 2.08f, 10, true);  // vertical hinge post
    glPopMatrix();

    // Door frame stiles and rails
    drawBoxAt(0.0f, 0.0f, -0.575f, 0.07f, 0.08f, 1.15f);     // bottom rail
    drawBoxAt(0.0f, 2.00f, -0.575f, 0.07f, 0.08f, 1.15f);    // top rail
    drawBoxAt(0.0f, 0.08f, -1.11f, 0.07f, 1.92f, 0.08f);     // latch stile
    drawBoxAt(0.0f, 0.80f, -0.575f, 0.07f, 0.08f, 1.07f);    // mid transom bar
}

void drawBusDoorSkirtGeometry() {
    // Lower painted door skirt matching caller's bus livery color
    drawBoxAt(0.0f, 0.08f, -0.555f, 0.055f, 0.72f, 1.03f);
}

void drawBusDoorGlassGeometry() {
    // Upper door window glass (translucent like the windshield and cab window)
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glColor4f(kGlassTint.r, kGlassTint.g, kGlassTint.b, 0.28f);
    drawBoxAt(0.0f, 0.88f, -0.555f, 0.045f, 1.12f, 1.03f);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void drawBusPassengerDoorLeaf(const Rgb& stripeColor, const BusDisplayLists* lists) {
    glPushAttrib(GL_LIGHTING_BIT);
    applyMaterialSpec(kMatSteel);
    if (lists && lists->doorFrame != 0) {
        glCallList(lists->doorFrame);
    } else {
        drawBusDoorFrameGeometry();
    }

    applyMaterialSpec(kMatBusBody);
    setColor(stripeColor);
    if (lists && lists->doorSkirt != 0) {
        glCallList(lists->doorSkirt);
    } else {
        drawBusDoorSkirtGeometry();
    }

    applyMaterialSpec(kMatSteel);
    if (lists && lists->doorGlass != 0) {
        glCallList(lists->doorGlass);
    } else {
        drawBusDoorGlassGeometry();
    }
    glPopAttrib();
}

void drawBoardingRampThreshold() {
    // Stage-1 threshold deck attached inside Door Hinge space (x in [0.06, 1.12], z in [-1.06, -0.04]).
    // Sized to match the clear doorway width (1.06 m centered at x = 0.59).
    setColor(kSteelDark);
    drawBoxAt(0.59f, -0.05f, -0.55f, 1.06f, 0.05f, 1.02f);
}

void drawTelescopicBoardingRampLeaf() {
    // Stage-2 telescopic ramp leaf in Boarding Ramp Pivot frame:
    // spans x in [-0.51, +0.51] (1.02 m wide to fit the door), y in [-0.045, 0.0], z in [-1.04, 0.0].
    setColor(kConcreteMid);
    drawBoxAt(0.0f, -0.045f, -0.52f, 1.02f, 0.045f, 1.04f);

    // Left and right safety side curbs
    setColor(kTransitOrange);
    drawBoxAt(-0.485f, 0.0f, -0.52f, 0.05f, 0.045f, 1.04f);
    drawBoxAt(0.485f, 0.0f, -0.52f, 0.05f, 0.045f, 1.04f);

    // High-visibility yellow tactile lip at outer boarding edge
    setColor(kMarkingYellow);
    drawBoxAt(0.0f, 0.0f, -0.98f, 0.92f, 0.015f, 0.12f);
}

void drawBusSteeringWheel() {
    // Defined in Steering Wheel Pivot frame: wheel lies in local XZ plane, hub axis along +Y.
    setColor(kSteelDark);
    shapes::torus(0.21f, 0.024f, 16, 8);  // outer grip rim (0.42 m diameter)

    // Top-center orange alignment band so wheel rotation is clearly visible through the windshield
    setColor(kTransitOrange);
    drawBoxAt(0.0f, -0.025f, 0.21f, 0.06f, 0.05f, 0.052f);

    // Center hub
    setColor(kConcreteMid);
    glPushMatrix();
    glTranslatef(0.0f, -0.02f, 0.0f);
    shapes::cylinder(0.065f, 0.045f, 10, true);
    glPopMatrix();

    // 3 radial spokes connecting hub to rim (0, 120, 240 deg around +Y)
    setColor(kConcreteLight);
    for (int s = 0; s < 3; ++s) {
        glPushMatrix();
        glRotatef(120.0f * static_cast<float>(s), 0.0f, 1.0f, 0.0f);
        drawBoxAt(0.0f, -0.015f, 0.12f, 0.028f, 0.024f, 0.15f);
        glPopMatrix();
    }
}

void drawBusDriverCockpitStatic() {
    // Placed in Bus Root space on the +X (left-hand driver) side of the hollowed front cab.
    // 1. Front dashboard console & glowing instrument cluster
    setColor(kSteelDark);
    drawBoxAt(0.66f, 1.30f, 5.14f, 1.22f, 0.65f, 0.42f);   // main dash body + cowl
    setColor({0.22f, 0.78f, 0.94f});
    drawBoxAt(0.72f, 1.95f, 5.04f, 0.48f, 0.11f, 0.16f);   // illuminated gauge panel

    // Side farebox console
    setColor(kConcreteMid);
    drawBoxAt(0.16f, 1.30f, 4.92f, 0.24f, 0.58f, 0.30f);

    // 2. Driver's seat (pedestal, cushion, angled backrest) at x = +0.72, z = 4.18
    setColor(kSteelDark);
    glPushMatrix();
    glTranslatef(0.72f, 1.30f, 4.18f);
    shapes::cylinder(0.075f, 0.36f, 6, true);
    glPopMatrix();

    setColor(kTransitBlue);
    drawBoxAt(0.72f, 1.66f, 4.22f, 0.48f, 0.10f, 0.46f);   // seat cushion
    glPushMatrix();
    glTranslatef(0.72f, 1.76f, 4.00f);
    glRotatef(-10.0f, 1.0f, 0.0f, 0.0f);                   // recline backrest toward -Z
    setColor(kTransitBlue);
    drawBoxAt(0.0f, 0.0f, 0.0f, 0.46f, 0.64f, 0.09f);      // backrest
    glPopMatrix();

    // 3. Static steering column shaft (animated wheel attaches at tip)
    glPushMatrix();
    glTranslatef(0.72f, 1.80f, 4.94f);
    glRotatef(-38.0f, 1.0f, 0.0f, 0.0f);
    setColor(kSteelDark);
    shapes::cylinder(0.028f, 0.40f, 6, false);
    glPopMatrix();
}

void drawBusSkirtGeometry() {
    // 1. Lower chassis skirt (y = 0.35 .. 1.30), inherits caller stripeColor
    drawBoxAt(0.0f, 0.35f, 0.0f, 2.76f, 0.95f, 10.9f);
}

void drawBusBodyPanelsGeometry() {
    // 2. Rear passenger cabin (z in [-5.475, +3.65]) + hollowed front cab frame (z in [3.65, +5.475])
    // Inherits caller bodyColor.
    drawBoxAt(0.0f, 1.30f, -0.9125f, 2.78f, 1.75f, 9.125f);  // rear passenger cabin
    drawBoxAt(0.0f, 2.88f, 4.5625f, 2.78f, 0.17f, 1.825f);   // cockpit roof slab
    drawBoxAt(0.0f, 1.30f, 5.415f, 2.78f, 0.16f, 0.12f);     // front lower cowl
    drawBoxAt(0.0f, 2.75f, 5.415f, 2.78f, 0.13f, 0.12f);     // front windshield header
    drawBoxAt(1.34f, 1.30f, 4.56f, 0.10f, 0.25f, 1.66f);     // driver-side (+x) window sill
    drawBoxAt(1.34f, 2.60f, 4.56f, 0.10f, 0.28f, 1.66f);     // driver-side (+x) upper header
    drawBoxAt(-1.34f, 1.30f, 3.825f, 0.10f, 1.58f, 0.35f);   // curb-side (-x) solid cab panel behind door
    drawBoxAt(-1.34f, 2.54f, 4.56f, 0.10f, 0.34f, 1.66f);    // curb-side (-x) doorway header
    drawBoxAt(-1.34f, 1.30f, 5.26f, 0.10f, 1.24f, 0.22f);    // curb-side (-x) front corner pillar
    drawBoxAt(1.33f, 1.30f, 3.71f, 0.12f, 1.58f, 0.14f);     // driver-side (+x) cab B-pillar
}

void drawBusStaticNeutralGeometry() {
    glPushAttrib(GL_LIGHTING_BIT);

    applyMaterialSpec(kMatSteel);
    setColor(kSteelDark);
    for (const float sx : {-1.32f, 1.32f}) {
        drawBoxAt(sx, 1.46f, 5.405f, 0.14f, 1.29f, 0.14f);   // front A-pillars
    }
    applyMaterialSpec(kMatMatte);
    drawBoxAt(0.0f, 1.30f, 3.66f, 2.58f, 1.58f, 0.06f);      // interior bulkhead behind driver

    // 3. Roof crown cap (semi-gloss painted fiberglass)
    applyMaterialSpec(kMatPlastic);
    setColor(kConcreteLight);
    drawBoxAt(0.0f, 3.05f, 0.0f, 2.55f, 0.14f, 10.4f);

    // 4 & 5. Two roof HVAC pods (semi-gloss molded plastic)
    setColor(kConcreteMid);
    drawBoxAt(0.0f, 3.19f, -1.8f, 1.40f, 0.24f, 2.1f);
    drawBoxAt(0.0f, 3.19f, 2.0f, 1.40f, 0.24f, 2.1f);

    // 6 & 7. Front and rear bumpers (polished dark steel trim)
    applyMaterialSpec(kMatSteel);
    setColor(kSteelDark);
    drawBoxAt(0.0f, 0.32f, 5.52f, 2.76f, 0.32f, 0.22f);
    drawBoxAt(0.0f, 0.32f, -5.52f, 2.76f, 0.32f, 0.22f);

    // 8. Rear window + panoramic side window strips on the rear passenger cabin (z <= 3.575)
    setColor(kGlassTint);
    drawBoxAt(0.0f, 1.65f, -5.49f, 2.30f, 0.95f, 0.06f);
    drawBoxAt(1.40f, 1.55f, -0.45f, 0.04f, 1.05f, 8.10f);
    drawBoxAt(-1.40f, 1.55f, -0.45f, 0.04f, 1.05f, 8.10f);

    // Curbside passenger doorway frame & lower stepwell backing (z in [3.93, 5.21], x = -1.40)
    setColor(kSteelDark);
    drawBoxAt(-1.38f, 0.42f, 4.56f, 0.04f, 0.88f, 1.20f);   // lower stepwell riser (keeps upper cab open)
    drawBoxAt(-1.395f, 0.40f, 4.57f, 0.07f, 0.06f, 1.28f);  // doorway bottom sill
    drawBoxAt(-1.395f, 0.46f, 3.97f, 0.07f, 2.08f, 0.08f);  // doorway rear jamb
    drawBoxAt(-1.395f, 0.46f, 5.18f, 0.07f, 2.08f, 0.06f);  // doorway front jamb

    // Static driver cockpit assembly (dash, farebox, seat, column shaft)
    applyMaterialSpec(kMatPlastic);
    drawBusDriverCockpitStatic();

    // Front axle tie beam connecting steering knuckles (headlights/taillights drawn dynamically in drawCoachBus)
    applyMaterialSpec(kMatSteel);
    setColor(kSteelDark);
    glPushMatrix();
    glTranslatef(-1.14f, 0.50f, 3.4f);
    glRotatef(-90.0f, 0.0f, 0.0f, 1.0f);
    shapes::cylinder(0.045f, 2.28f, 6, false);
    glPopMatrix();

    glPopAttrib();
}

void drawBusDynamicLights(float daylight) {
    const float nf = computeNightFactor(daylight);
    glPushAttrib(GL_LIGHTING_BIT);
    applyMaterialSpec(kMatPlastic);

    // Front headlights (smooth low-poly icosahedron, dim glass by day -> bright warm beam at night)
    setColor(nf > 0.05f ? kEmitHeadlight : Rgb{0.82f, 0.84f, 0.86f});
    setEmissionRgb(kEmitHeadlight.r * nf * 0.95f,
                   kEmitHeadlight.g * nf * 0.92f,
                   kEmitHeadlight.b * nf * 0.78f);
    for (const float hx : {-0.98f, 0.98f}) {
        glPushMatrix();
        glTranslatef(hx, 0.80f, 5.49f);
        glScalef(0.22f, 0.14f, 0.08f);
        drawSmoothIcoSphere(1.0f);
        glPopMatrix();
    }

    // Rear taillights (dim ruby by day -> glowing red at night)
    setColor(nf > 0.05f ? kEmitTaillight : Rgb{0.58f, 0.14f, 0.12f});
    setEmissionRgb(kEmitTaillight.r * nf * 0.88f,
                   kEmitTaillight.g * nf * 0.25f,
                   kEmitTaillight.b * nf * 0.20f);
    for (const float tx : {-0.98f, 0.98f}) {
        drawBoxAt(tx, 0.72f, -5.50f, 0.36f, 0.22f, 0.06f);
    }

    glPopAttrib();
}

void drawBusStaticGlassGeometry() {
    // Translucent front panoramic windshield & driver-side cab glass (drawn after opaque cockpit)
    glPushAttrib(GL_LIGHTING_BIT);
    applyMaterialSpec(kMatSteel);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glColor4f(kGlassTint.r, kGlassTint.g, kGlassTint.b, 0.28f);
    drawBoxAt(0.0f, 1.46f, 5.44f, 2.50f, 1.29f, 0.04f);    // front panoramic windshield
    drawBoxAt(1.36f, 1.55f, 4.56f, 0.04f, 1.05f, 1.56f);   // driver-side (+x) cab window
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glPopAttrib();
}

template <typename Fn>
GLuint compileList(Fn&& fn) {
    const GLuint id = glGenLists(1);
    glNewList(id, GL_COMPILE);
    fn();
    glEndList();
    return id;
}

}  // namespace

void drawPlatformColumn(float radialScale) {
    glPushAttrib(GL_LIGHTING_BIT);
    // 1. Concrete footing plinth (matte concrete)
    applyMaterialSpec(kMatConcrete);
    setColor(kConcreteMid);
    glPushMatrix();
    glScalef(radialScale, 1.0f, radialScale);
    drawBoxAt(0.0f, 0.0f, 0.0f, 0.90f, 0.45f, 0.90f);
    glPopMatrix();

    // 2. Main vertical steel column shaft (polished structural steel)
    applyMaterialSpec(kMatSteel);
    setColor(kSteelDark);
    glPushMatrix();
    glTranslatef(0.0f, 0.45f, 0.0f);
    glScalef(radialScale, 1.0f, radialScale);
    shapes::cylinder(0.22f, 2.75f, 6, false);
    glPopMatrix();

    // 3. Decorative collar ring (semi-gloss enamel)
    applyMaterialSpec(kMatPlastic);
    setColor(kTransitOrange);
    glPushMatrix();
    glTranslatef(0.0f, 3.15f, 0.0f);
    glScalef(radialScale, 1.0f, radialScale);
    shapes::cylinder(0.28f, 0.20f, 6, false);
    glPopMatrix();

    // 4 & 5. Two angled Y-struts reaching front (-z / +z) to support the canopy (polished steel)
    applyMaterialSpec(kMatSteel);
    setColor(kSteelDark);
    for (const float dir : {-1.0f, 1.0f}) {
        glPushMatrix();
        glTranslatef(0.0f, 3.25f, 0.0f);
        glRotatef(dir * 38.0f, 1.0f, 0.0f, 0.0f);  // non-Y axis rotation
        shapes::cylinder(0.12f, 1.85f, 6, false);
        glPopMatrix();
    }

    // 6. Top spreader beam linking the two strut tips (matte precast concrete)
    applyMaterialSpec(kMatConcrete);
    setColor(kConcreteLight);
    drawBoxAt(0.0f, 4.48f, 0.0f, 0.45f * radialScale, 0.14f, 2.8f);
    glPopAttrib();
}

void drawTransitLamp() {
    glPushAttrib(GL_LIGHTING_BIT);
    // 1. Hexagonal concrete base plinth (matte)
    applyMaterialSpec(kMatConcrete);
    setColor(kConcreteMid);
    shapes::cylinder(0.26f, 0.45f, 6, true);

    // 2. Main steel mast (polished)
    applyMaterialSpec(kMatSteel);
    setColor(kSteelDark);
    glPushMatrix();
    glTranslatef(0.0f, 0.45f, 0.0f);
    shapes::cylinder(0.09f, 4.55f, 6, false);
    glPopMatrix();

    // 3. Cantilever bracket arm reaching toward +z (non-Y rotation)
    glPushMatrix();
    glTranslatef(0.0f, 4.95f, 0.0f);
    glRotatef(75.0f, 1.0f, 0.0f, 0.0f);
    shapes::cylinder(0.06f, 1.35f, 6, false);
    glPopMatrix();

    // 4. Luminaire housing hood (semi-gloss enamel)
    applyMaterialSpec(kMatPlastic);
    setColor(kTransitBlue);
    drawBoxAt(0.0f, 5.26f, 1.35f, 0.46f, 0.14f, 0.85f);

    // 5. Light diffuser lens (unlit base; dynamic night glow drawn in drawNightEmissiveOverlays)
    applyMaterialSpec(kMatMatte);
    setColor({0.86f, 0.85f, 0.80f});
    drawBoxAt(0.0f, 5.19f, 1.35f, 0.36f, 0.07f, 0.70f);
    glPopAttrib();
}

void drawStylizedTree() {
    glPushAttrib(GL_LIGHTING_BIT);
    // 1. Square raised planter curb (matte concrete) & planar soil bed (matte)
    applyMaterialSpec(kMatConcrete);
    setColor(kConcreteLight);
    drawBoxAt(0.0f, 0.0f, 0.0f, 2.2f, 0.30f, 2.2f);

    setColor(kTrunkBrown);
    glPushMatrix();
    glTranslatef(0.0f, 0.305f, 0.0f);
    shapes::plane(1.9f, 1.9f);
    glPopMatrix();

    // 3. Trunk
    glPushMatrix();
    glTranslatef(0.0f, 0.30f, 0.0f);
    shapes::cylinder(0.20f, 2.20f, 6, false);
    glPopMatrix();

    // 4, 5, 6. Three layered foliage clusters (matte foliage)
    applyMaterialSpec(kMatGrass);
    setColor(kLeafGreenA);
    glPushMatrix();
    glTranslatef(0.0f, 3.05f, 0.0f);
    glScalef(1.55f, 1.10f, 1.45f);
    shapes::sphere(1.0f, 10, 6);
    glPopMatrix();

    setColor(kLeafGreenB);
    glPushMatrix();
    glTranslatef(0.55f, 3.60f, 0.35f);
    glScalef(1.05f, 0.90f, 1.05f);
    shapes::sphere(0.95f, 10, 6);
    glPopMatrix();

    setColor(kLeafGreenA);
    glPushMatrix();
    glTranslatef(-0.45f, 4.05f, -0.25f);
    glScalef(0.95f, 1.10f, 0.90f);
    shapes::sphere(0.85f, 10, 6);
    glPopMatrix();
    glPopAttrib();
}

void drawWaitingBenchUnit() {
    glPushAttrib(GL_LIGHTING_BIT);
    // 1 & 2. Two concrete leg pedestals (matte)
    applyMaterialSpec(kMatConcrete);
    setColor(kConcreteMid);
    drawBoxAt(-0.85f, 0.0f, 0.0f, 0.18f, 0.42f, 0.56f);
    drawBoxAt(0.85f, 0.0f, 0.0f, 0.18f, 0.42f, 0.56f);

    // 3. Wooden contoured seat deck (semi-gloss varnished wood)
    applyMaterialSpec(kMatWood);
    setColor(kWoodWarm);
    drawBoxAt(0.0f, 0.42f, 0.0f, 2.10f, 0.06f, 0.46f);

    // 4. Angled backrest (non-Y rotation)
    glPushMatrix();
    glTranslatef(0.0f, 0.72f, -0.25f);
    glRotatef(-14.0f, 1.0f, 0.0f, 0.0f);
    shapes::box(2.10f, 0.38f, 0.06f);
    glPopMatrix();

    // 5. Central metal armrest divider (polished steel)
    applyMaterialSpec(kMatSteel);
    setColor(kSteelDark);
    drawBoxAt(0.0f, 0.48f, -0.02f, 0.06f, 0.22f, 0.48f);
    glPopAttrib();
}

BusDisplayLists buildBusDisplayLists() {
    BusDisplayLists lists;
    lists.staticSkirt = compileList(drawBusSkirtGeometry);
    lists.staticBody = compileList(drawBusBodyPanelsGeometry);
    lists.staticNeutral = compileList(drawBusStaticNeutralGeometry);
    lists.staticGlass = compileList(drawBusStaticGlassGeometry);
    lists.wheelAssembly = compileList(drawBusWheelGeometry);
    lists.steeringWheel = compileList(drawBusSteeringWheel);
    lists.doorFrame = compileList(drawBusDoorFrameGeometry);
    lists.doorSkirt = compileList(drawBusDoorSkirtGeometry);
    lists.doorGlass = compileList(drawBusDoorGlassGeometry);
    lists.rampThreshold = compileList(drawBoardingRampThreshold);
    lists.rampLeaf = compileList(drawTelescopicBoardingRampLeaf);
    return lists;
}

void drawCoachBus(const BusPlacement& spec, const BusDoorAnim& doorAnim, const BusDisplayLists* lists,
                  float daylight) {
    // Level 1 (Root): Bus Root Transform = T(spec.x, spec.y, spec.z) * Ry(spec.yawDeg).
    // Local +Z is forward (windshield/headlights), +Y is up, -X is curbside (passenger side).
    glPushAttrib(GL_LIGHTING_BIT);
    glPushMatrix();
    glTranslatef(spec.x, spec.y, spec.z);
    glRotatef(spec.yawDeg, 0.0f, 1.0f, 0.0f);

    // 1 & 2. Polished livery-colored skirt and body shell + shared static neutral chassis/cockpit/axle
    applyMaterialSpec(kMatBusBody);
    setColor(spec.stripeColor);
    if (lists && lists->staticSkirt != 0) {
        glCallList(lists->staticSkirt);
    } else {
        drawBusSkirtGeometry();
    }

    setColor(spec.bodyColor);
    if (lists && lists->staticBody != 0) {
        glCallList(lists->staticBody);
    } else {
        drawBusBodyPanelsGeometry();
    }

    if (lists && lists->staticNeutral != 0) {
        glCallList(lists->staticNeutral);
    } else {
        drawBusStaticNeutralGeometry();
    }

    // Dynamic day/night-aware emissive headlights & taillights
    drawBusDynamicLights(daylight);

    // Dynamic Steering Wheel Pivot attached at top of tilted steering column:
    //   Level 2: T(0.72, 1.80, 4.94) * Rx(-38 deg)
    //   Level 3: T(0.0, 0.40, 0.0) * Ry(steeringWheelDeg)
    applyMaterialSpec(kMatPlastic);
    glPushMatrix();
    glTranslatef(0.72f, 1.80f, 4.94f);
    glRotatef(-38.0f, 1.0f, 0.0f, 0.0f);
    glTranslatef(0.0f, 0.40f, 0.0f);
    glRotatef(doorAnim.steeringWheelDeg, 0.0f, 1.0f, 0.0f);
    if (lists && lists->steeringWheel != 0) {
        glCallList(lists->steeringWheel);
    } else {
        drawBusSteeringWheel();
    }
    glPopMatrix();

    // 24..27. Four wheel assemblies (hierarchical steering + rolling spin sub-assemblies)
    drawBusWheelAssembly(-1.32f, 0.50f, 3.4f, true, doorAnim.frontSteerDeg, doorAnim.wheelSpinDeg, lists);
    drawBusWheelAssembly(1.32f, 0.50f, 3.4f, false, doorAnim.frontSteerDeg, doorAnim.wheelSpinDeg, lists);
    drawBusWheelAssembly(-1.32f, 0.50f, -3.3f, true, 0.0f, doorAnim.wheelSpinDeg, lists);
    drawBusWheelAssembly(1.32f, 0.50f, -3.3f, false, 0.0f, doorAnim.wheelSpinDeg, lists);

    // Translucent front panoramic windshield & driver-side cab glass (drawn after opaque cockpit)
    if (lists && lists->staticGlass != 0) {
        glCallList(lists->staticGlass);
    } else {
        drawBusStaticGlassGeometry();
    }

    // -----------------------------------------------------------------------
    // 4-Level Moving Hierarchical Passenger Door & Telescopic Boarding Ramp:
    //   Level 1: Bus Root                [T(spec.pos) * Ry(spec.yaw)]
    //   Level 2: Passenger Door Hinge    [T(-1.40, 0.46, 5.15) * Ry(doorAngleDeg)]
    //   Level 3: Door Leaf + Ramp Pivot  [T(0.59, rampY, rampZ) * Rx(-rampTiltDeg)]
    //   Level 4: Boarding Ramp Geometry
    // -----------------------------------------------------------------------
    glPushMatrix();
    glTranslatef(-1.40f, 0.46f, 5.15f);
    glRotatef(doorAnim.doorAngleDeg, 0.0f, 1.0f, 0.0f);

    drawBusPassengerDoorLeaf(spec.stripeColor, lists);
    if (lists && lists->rampThreshold != 0) {
        glCallList(lists->rampThreshold);
    } else {
        drawBoardingRampThreshold();
    }

    // Level 3 -> Level 4: Telescopic Boarding Ramp extending along hinge -Z (outward -X when open).
    const float rampProgress =
        (kBusRampExtendedM > 1e-5f) ? std::clamp(doorAnim.rampExtensionM / kBusRampExtendedM, 0.0f, 1.0f) : 0.0f;
    const float slideU = std::clamp(rampProgress / 0.85f, 0.0f, 1.0f);
    const float liftU = (rampProgress > 0.85f) ? easeInOutCubic((rampProgress - 0.85f) / 0.15f) : 0.0f;
    const float rampZ = -0.02f - 1.038f * slideU;
    const float rampY = -0.052f * (1.0f - liftU);

    glPushMatrix();
    glTranslatef(0.59f, rampY, rampZ);
    glRotatef(-doorAnim.rampTiltDeg, 1.0f, 0.0f, 0.0f);
    if (lists && lists->rampLeaf != 0) {
        glCallList(lists->rampLeaf);
    } else {
        drawTelescopicBoardingRampLeaf();
    }
    glPopMatrix();

    glPopMatrix();  // end Passenger Door Hinge

    glPopMatrix();  // end Bus Root
    glPopAttrib();
}

void drawAllReusableAssets(bool includeBuses) {
    // 1. Platform columns (5 instances)
    for (const auto& col : kPlatformColumns) {
        glPushMatrix();
        glTranslatef(col.x, kPlatformDeckY, col.z);
        glRotatef(col.yawDeg, 0.0f, 1.0f, 0.0f);
        drawPlatformColumn(col.radialScale);
        glPopMatrix();
    }

    // 2. Transit lamps (6 instances)
    for (const auto& lamp : kTransitLamps) {
        glPushMatrix();
        glTranslatef(lamp.x, lamp.y, lamp.z);
        glRotatef(lamp.yawDeg, 0.0f, 1.0f, 0.0f);
        glScalef(lamp.heightScale, lamp.heightScale, lamp.heightScale);
        drawTransitLamp();
        glPopMatrix();
    }

    // 3. Stylized trees (6 instances)
    for (const auto& tree : kStylizedTrees) {
        glPushMatrix();
        glTranslatef(tree.x, tree.y, tree.z);
        glRotatef(tree.yawDeg, 0.0f, 1.0f, 0.0f);
        glScalef(tree.scaleX, tree.scaleY, tree.scaleZ);
        drawStylizedTree();
        glPopMatrix();
    }

    // 4. Waiting benches (5 instances)
    for (const auto& bench : kWaitingBenches) {
        glPushMatrix();
        glTranslatef(bench.x, bench.y, bench.z);
        glRotatef(bench.yawDeg, 0.0f, 1.0f, 0.0f);
        glScalef(bench.lengthScale, 1.0f, 1.0f);
        drawWaitingBenchUnit();
        glPopMatrix();
    }

    // 5. Static coach buses (when compiled into static display list)
    if (includeBuses) {
        for (const auto& bus : kStaticBuses) {
            drawCoachBus(bus);
        }
    }
}

void drawBranchRecursive(int depth, float length, float radius) {
    setColor(kTrunkBrown);
    shapes::cylinder(radius, length, 6, true);

    glPushMatrix();
    glTranslatef(0.0f, length, 0.0f);

    if (depth <= 1) {
        setColor(kLeafGreenA);
        glScalef(1.25f, 0.85f, 1.25f);
        shapes::sphere(length * 0.55f, 6, 4);
        glPopMatrix();
        return;
    }

    for (int i = 0; i < 3; ++i) {
        glPushMatrix();
        const float yawDeg = 120.0f * static_cast<float>(i) + 25.0f * static_cast<float>(depth);
        glRotatef(yawDeg, 0.0f, 1.0f, 0.0f);
        glRotatef(32.0f, 0.0f, 0.0f, 1.0f);
        drawBranchRecursive(depth - 1, length * 0.72f, radius * 0.66f);
        glPopMatrix();
    }
    glPopMatrix();
}

void drawRecursiveTree(int depth) {
    // Optional raised planter base
    setColor(kConcreteLight);
    drawBoxAt(0.0f, 0.0f, 0.0f, 1.8f, 0.25f, 1.8f);

    glPushMatrix();
    glTranslatef(0.0f, 0.25f, 0.0f);
    drawBranchRecursive(depth, 1.35f, 0.14f);
    glPopMatrix();
}

}  // namespace team18
